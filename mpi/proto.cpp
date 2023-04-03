#include "proto.hpp"

namespace proto {
/// @brief Send a message to a destination
/// @param dest The destination
/// @param message The message to send
void Send(const int dest, const Message &message)
{
  const auto buffer = message.Serialize();
  if (MPI_Send(buffer.data(), buffer.size(), MPI_BYTE, dest, 0, MPI_COMM_WORLD)) {
    throw std::runtime_error("Failed to send message to " + std::to_string(dest));
  }
}

/// @brief Receive a message from a source
/// @param source The source
/// @return The message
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
  if (MPI_Recv(buffer.data(), buffer.size(), MPI_BYTE, status.MPI_SOURCE, status.MPI_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE)
      != MPI_SUCCESS) {
    throw std::runtime_error("Failed to receive message from " + std::to_string(source));
  }

  return { status.MPI_SOURCE, std::move(buffer) };
}

void Broadcast(const int author, const Message &message)
{
  auto buffer = message.Serialize();
  if (MPI_Bcast(buffer.data(), buffer.size(), MPI_BYTE, author, MPI_COMM_WORLD) != MPI_SUCCESS) {
    throw std::runtime_error("Failed to broadcast message");
  }
}

Message ReceiveBroadcast(const int author) {
  MPI_Status status{};
  if (MPI_Probe(author, MPI_ANY_TAG, MPI_COMM_WORLD, &status) != MPI_SUCCESS) {
    throw std::runtime_error("Failed to probe for message from " + std::to_string(author));
  }

  int count{};
  if (MPI_Get_count(&status, MPI_BYTE, &count) != MPI_SUCCESS) {
    throw std::runtime_error("Failed to get count of message from " + std::to_string(author));
  }

  auto buffer = std::vector<std::byte>(count);
  if (MPI_Bcast(buffer.data(), buffer.size(), MPI_BYTE, author, MPI_COMM_WORLD) != MPI_SUCCESS) {
    throw std::runtime_error("Failed to receive broadcast message from " + std::to_string(author));
  }

  return { author, std::move(buffer) };
}

}// namespace proto