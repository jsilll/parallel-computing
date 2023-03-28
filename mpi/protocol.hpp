#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

#include <mpi.h>

#include "tsp.hpp"

namespace tsp::protocol {

/// @brief A message that can be sent over MPI
struct Message
{
  /// @brief The type of the message
  enum Type : int { PartialSolution, Solution };

  /// @brief The type of the message
  Type type;
  /// @brief The data of the message
  std::vector<std::byte> data{};

  /// @brief Construct a new Message object
  /// @param buffer The buffer to deserialize the message from
  /// @note Used to deserialize a message
  Message(std::vector<std::byte> &&buffer) noexcept
  {
    std::memcpy(&type, buffer.data(), sizeof(type));
    buffer.erase(buffer.begin(), buffer.begin() + sizeof(type));
    data = std::move(buffer);
  }

  /// @brief Construct a new Message object
  /// @param type The type of the message
  /// @param data The data of the message
  /// @note Used to create a PartialSolution or Solution message
  Message(const Type type, std::vector<std::byte> &&data) noexcept : type(type), data(std::move(data)) {}

  /// @brief Serialize the message
  /// @return The serialized message
  std::vector<std::byte> Serialize() const noexcept
  {
    auto buffer = std::vector<std::byte>(sizeof(type) + data.size());
    std::memcpy(buffer.data(), &type, sizeof(type));
    std::memcpy(buffer.data() + sizeof(type), data.data(), data.size());
    return buffer;
  }
};

/// @brief Send a message to a destination
/// @param message The message to send
/// @param dest The destination to send the message to
void Send(const Message &message, const int dest)
{
  const auto buffer = message.Serialize();
  if (MPI_Send(buffer.data(), buffer.size(), MPI_BYTE, dest, 0, MPI_COMM_WORLD)) {
    throw std::runtime_error("Failed to send message to " + std::to_string(dest));
  }
}

/// @brief Receive a message from a source
/// @param source The source to receive the message from
/// @return The received message
Message Receive(const int source)
{
  MPI_Status status{};
  if (MPI_Probe(source, MPI_ANY_TAG, MPI_COMM_WORLD, &status) != MPI_SUCCESS) {
    throw std::runtime_error("Failed to probe for message from " + std::to_string(source));
  }

  int count{};
  if (MPI_Get_count(&status, MPI_BYTE, &count) != MPI_SUCCESS) {
    throw std::runtime_error("Failed to get count of message from " + std::to_string(source));
  }

  auto buffer = std::vector<std::byte>(count);
  if (MPI_Recv(buffer.data(), count, MPI_BYTE, status.MPI_SOURCE, status.MPI_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE)
      != MPI_SUCCESS) {
    throw std::runtime_error("Failed to receive message from " + std::to_string(source));
  }

  return { std::move(buffer) };
}

/// @brief Send a partial solution to a destination
/// @param partial The partial solution to send
/// @param dest The destination to send the partial solution to
void Send(const PartialSolution &partial, const int dest)
{
  Send({ Message::Type::PartialSolution, partial.Serialize() }, dest);
}

/// @brief Send a solution to a destination
/// @param sol The solution to send
/// @param dest The destination to send the solution to
void Send(const Solution &solution, const int dest) { Send({ Message::Type::Solution, solution.Serialize() }, dest); }

/// @brief Receive a partial solution from a source
/// @param source The source to receive the partial solution from
/// @return The received partial solution
PartialSolution ReceivePartialSolution(const int source)
{
  const auto message = Receive(source);
  if (message.type != Message::Type::PartialSolution) {
    throw std::runtime_error(
      "Received message of type Solution from " + std::to_string(source) + " instead of PartialSolution");
  } else {
    return PartialSolution(message.data);
  }
}

/// @brief Receive a solution from a source
/// @param source The source to receive the solution from 
/// @return The received solution 
Solution ReceiveSolution(const int source)
{
  const auto message = Receive(source);
  if (message.type != Message::Type::Solution) {
    throw std::runtime_error(
      "Received message of type PartialSolution from " + std::to_string(source) + " instead of Solution");
  } else {
    return Solution(message.data);
  }
}

}// namespace tsp::protocol