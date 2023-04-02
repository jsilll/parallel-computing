#include "protocol.hpp"

namespace protocol {
void Send(const Message &message, const int dest)
{
  const auto buffer = message.Serialize();
  if (MPI_Send(buffer.data(), buffer.size(), MPI_BYTE, dest, 0, MPI_COMM_WORLD)) {
    throw std::runtime_error("Failed to send message to " + std::to_string(dest));
  }
}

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

  return { status.MPI_SOURCE, std::move(buffer) };
}

void Broadcast(const Message &message, const int rank)
{
  const auto buffer = message.Serialize();
  if (MPI_Bcast(buffer.data(), buffer.size(), MPI_BYTE, rank, MPI_COMM_WORLD) != MPI_SUCCESS) {
    throw std::runtime_error("Failed to broadcast message");
  }
}
}// namespace protocol