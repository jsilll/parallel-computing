#pragma once

#include <cstddef>
#include <queue>
#include <stdexcept>
#include <thread>
#include <iomanip>
#include <vector>

#include <mpi.h>

#include "tsp.hpp"

namespace tsp::protocol {

  enum Mode : char { Async, Sync };

/// @brief A message that can be sent over MPI
struct Message
{
  /// @brief The type of the message
  enum Type : int { PartialSolution, Solution };
  /// @brief Whether the process has finished
  bool finished{ false };
  /// @brief The author of the message
  /// @note Used only when receiving a message
  int author{};
  /// @brief The type of the message
  Type type;
  /// @brief The data of the message
  std::vector<std::byte> data{};

  /// @brief Construct a new Message object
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
  /// @param data The data of the message
  /// @note Used to create a PartialSolution or Solution message
  Message(const Type type, std::vector<std::byte> &&data) noexcept : type(type), data(std::move(data)) {}

   /// @brief Construct a new Message object
  /// @param type The type of the message
  /// @param data The data of the message
  /// @param finished Whether the process has finished
  /// @note Used to create a PartialSolution or Solution message
  Message(const Type type, bool finished,std::vector<std::byte> &&data) noexcept : type(type), finished(finished),
  data(std::move(data)) {}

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

/// @brief Send a message to a destination
/// @param message The message to send
/// @param dest The destination to send the message to
void Send(const Message &message, const int dest);

/// @brief Send a message to a destination
/// @param message The message to send
/// @param dest The destination to send the message to
void AsyncSend(const Message &message, const int dest);

/// @brief Receive a message from a source
/// @param source The source to receive the message from
/// @return The received message
Message Receive(const int source);

/// @brief Receive a message from a source
/// @param source The source to receive the message from
/// @return The received message
Message AsyncReceive(const int source,MPI_Status& status);


bool IsNewSolutionAvailable(const int source,MPI_Status& status);

void broadcast(const Message &message,int rank);
void broadcast(const PartialSolution &message,int rank);
void broadcast(const Solution &message,int rank);


/// @brief Send a partial solution to a destination
/// @param partial The partial solution to send
/// @param dest The destination to send the partial solution to
void Send(const PartialSolution &partial, const int dest,Mode mode=Mode::Sync,bool finished=false);

/// @brief Send a solution to a destination
/// @param sol The solution to send
/// @param dest The destination to send the solution to
void Send(const Solution &solution, const int dest,Mode mode=Mode::Sync,bool finished=false);

/// @brief Receive a certain type of message from a source or throw an exception otherwise
/// @param type The expected type of the message
/// @param source The source to receive the message from
/// @return The received message in case of success
Message ReceiveOrThrow(Message::Type type, const int source);

/// @brief Receive a certain type of message from a source or throw an exception otherwise
/// @param type The expected type of the message
/// @param source The source to receive the message from
/// @return The received message in case of success
Message AsyncReceiveOrThrow(Message::Type type, const int source,MPI_Status status);

/// @brief The code executed by the master
/// @param solver The solver to use
/// @param max_value The maximum value of the problem
/// @param world_rank The rank in the mpi world communicator
/// @param world_size The size of the mpi world communicator
/// @return Whether the problem was solved successfully
int Master(const Solver &solver, const double max_value, const int world_rank, const int world_size) noexcept;

/// @brief The code executed by the slaves
/// @param solver The solver to use
/// @param max_value The maximum value of the problem
/// @param world_rank The rank in the mpi world communicator
/// @param world_size The size of the mpi world communicator
/// @param master_rank The rank of the master in the mpi world communicator
/// @return Whether the problem was solved successfully
int Slave(const Solver &solver,
  const double max_value,
  const int world_rank,
  const int world_size,
  const int master_rank) noexcept;
}// namespace tsp::protocol
