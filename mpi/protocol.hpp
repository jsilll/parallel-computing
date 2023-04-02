#pragma once

#include <cstddef>
#include <iomanip>
#include <queue>
#include <stdexcept>
#include <thread>
#include <vector>

#include <mpi.h>

#include "tsp.hpp"

namespace protocol {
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

// ---- Send Functions ----

/// @brief Send a message to a destination
/// @param message The message to send
/// @param dest The destination to send the message to
void Send(const Message &message, const int dest);

/// @brief Send a partial solution to a destination
/// @param partial The partial solution to send
/// @param dest The destination to send the partial solution to
/// @param finished Whether the process has finished
void Send(const tsp::PartialSolution &partial, const int dest, const bool finished)
{
  Send({ Message::Type::PartialSolution, finished, partial.Serialize() }, dest);
}

/// @brief Send a solution to a destination
/// @param solution The solution to send
/// @param dest The destination to send the solution to
/// @param finished Whether the process has finished
void Send(const tsp::Solution &solution, const int dest, const bool finished)
{
  Send({ Message::Type::Solution, finished, solution.Serialize() }, dest);
}

// ---- Broadcast Functions ----

/// @brief Broadcast a message to all processes
/// @param message The message to broadcast
/// @param rank The rank of the process that will broadcast the message
void Broadcast(const Message &message, const int rank);

/// @brief Broadcast a partial solution to all processes
/// @param message The partial solution to broadcast
/// @param rank The rank of the process that will broadcast the partial solution
void Broadcast(const tsp::PartialSolution &message, const int rank)
{
  Broadcast({ Message::Type::PartialSolution, message.Serialize() }, rank);
}

/// @brief Broadcast a solution to all processes
/// @param message The solution to broadcast
/// @param rank The rank of the process that will broadcast the solution
void Broadcast(const tsp::Solution &message, const int rank)
{
  Broadcast({ Message::Type::Solution, message.Serialize() }, rank);
}

// ---- Receive Functions ----

/// @brief Receive a message from a source
/// @param source The source to receive the message from
/// @return The received message
Message Receive(const int source);

/// @brief Receive a certain type of message from a source or throw an exception otherwise
/// @param type The expected type of the message
/// @param source The source to receive the message from
/// @return The received message in case of success
Message ReceiveOrThrow(const Message::Type type, const int source)
{
  const auto message = Receive(source);
  if (message.type != type) {
    throw std::runtime_error(
      "Received unexpected message type " + std::to_string(message.type) + " from " + std::to_string(message.author));
  } else {
    return message;
  }
}
}// namespace protocol