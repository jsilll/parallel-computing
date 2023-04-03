#pragma once

#include <cstddef>
#include <iomanip>
#include <queue>
#include <stdexcept>
#include <thread>
#include <vector>

#include <mpi.h>

#include "tsp.hpp"

namespace proto {
/// @brief A message that can be sent over MPI
struct Message
{
  /// @brief The type of the message
  enum Type : int { PartialSolution, Solution };
  /// @brief Whether the process has finished
  bool finished;
  /// @brief The author of the message
  /// @note Used only when receiving a message
  int author{};
  /// @brief The type of the message
  Type type;
  /// @brief The data of the message
  std::vector<std::byte> data{};

  /// @brief Construct a new Message object
  /// @param author The author of the message
  /// @param buffer The buffer to deserialize the message from
  /// @note Used to deserialize a message
  Message(int author, std::vector<std::byte> &&buffer) noexcept : author(author)
  {
    std::memcpy(&type, buffer.data(), sizeof(type));
    std::memcpy(&finished, buffer.data() + sizeof(type), sizeof(finished));
    buffer.erase(buffer.begin(), buffer.begin() + sizeof(type) + sizeof(finished));
    data = std::move(buffer);
  }

  /// @brief Construct a new Message object
  /// @param type The type of the message
  /// @param finished Whether the process has finished
  /// @param data The data of the message
  /// @note Used to create a PartialSolution or Solution message
  Message(const Type type, const bool finished, std::vector<std::byte> &&data) noexcept
    : type(type), finished(finished), data(std::move(data))
  {}

  /// @brief Serialize the message(including the type,finshed and data)
  /// @return The serialized message
  std::vector<std::byte> Serialize() const noexcept
  {
    std::vector<std::byte> buffer(sizeof(type) + sizeof(finished) + data.size());
    std::memcpy(buffer.data(), &type, sizeof(type));
    std::memcpy(buffer.data() + sizeof(type), &finished, sizeof(finished));
    std::memcpy(buffer.data() + sizeof(type) + sizeof(finished), data.data(), data.size());
    return buffer;
  }
};

// ---- Send and Receive ----

/// @brief Send a message to a destination
/// @param message The message to send
/// @param dest The destination to send the message to
void Send(const int dest, const Message &message);

/// @brief Send a partial solution to a destination
/// @param partial The partial solution to send
/// @param dest The destination to send the partial solution to
/// @param finished Whether the process has finished
inline void Send(const int dest, const tsp::PartialSolution &partial, const bool finished = false)
{
  Send(dest, { Message::Type::PartialSolution, finished, partial.Serialize() });
}

/// @brief Send a solution to a destination
/// @param solution The solution to send
/// @param dest The destination to send the solution to
/// @param finished Whether the process has finished
inline void Send(const int dest, const tsp::Solution &solution, const bool finished = false)
{
  Send(dest, { Message::Type::Solution, finished, solution.Serialize() });
}

/// @brief Receive a message from a source
/// @param author The author to receive the message from
/// @return The received message
Message Receive(const int author);

/// @brief Receive a certain type of message from a source or throw an exception otherwise
/// @param author The author to receive the message from
/// @param type The expected type of the message
/// @return The received message in case of success
inline Message ReceiveOrThrow(const int author, const Message::Type type)
{
  const auto message = Receive(author);
  if (message.type != type) {
    throw std::runtime_error(
      "Received unexpected message type " + std::to_string(message.type) + " from " + std::to_string(message.author));
  } else {
    return message;
  }
}

// ---- Broadcast ----

/// @brief Broadcast a message to all processes
/// @param author The rank of the process that is broadcasting the message
/// @param message The message to broadcast
void Broadcast(const int author, const Message &message);

/// @brief Broadcast a partial solution to all processes
/// @param author The rank of the process that is broadcasting the partial solution
/// @param message The partial solution to broadcast
/// @param finished Whether the process has finished
inline void Broadcast(const int author, const tsp::PartialSolution &message, const bool finished = false)
{
  Broadcast(author, { Message::Type::PartialSolution, finished, message.Serialize() });
}

/// @brief Broadcast a solution to all processes
/// @param author The rank of the process that is broadcasting the solution
/// @param message The solution to broadcast
/// @param finished Whether the process has finished
inline void Broadcast(const int author, const tsp::Solution &message, const bool finished = false)
{
  Broadcast(author, { Message::Type::Solution, finished, message.Serialize() });
}

/// @brief Receive a broadcast message from a source
/// @param author The author to receive the message from
/// @return The received message
Message ReceiveBroadcast(const int author);

/// @brief Receive a certain type of broadcast message from a source or throw an exception otherwise
/// @param author The author to receive the message from 
/// @param type The expected type of the message 
/// @return The received message in case of success 
inline Message ReceiveBroadcastOrThrow(const int author, const Message::Type type)
{
  const auto message = ReceiveBroadcast(author);
  if (message.type != type) {
    throw std::runtime_error(
      "Received unexpected message type " + std::to_string(message.type) + " from " + std::to_string(message.author));
  } else {
    return message;
  }
}
}// namespace proto