#pragma once

#include <cstddef>
#include <queue>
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

/// @brief The code executed by the master
/// @param solver The solver to use
/// @param max_value The maximum value of the problem
/// @param world_rank The rank in the mpi world communicator
/// @param world_size The size of the mpi world communicator
/// @return Whether the problem was solved successfully
int Master(const tsp::Solver &solver, const double max_value, const int world_rank, const int world_size) noexcept
{
  // Setup std::cout and std::cerr decimal precision
  std::cout << std::fixed << std::setprecision(1);
  std::cerr << std::fixed << std::setprecision(1);

  // Initialize the solution variable
  auto solution = tsp::Solution(max_value, {});

  // Start the timer
  auto exec_time = -MPI_Wtime();

  // Solve the problem
  if (world_size == 1) {
    solution = solver.Solve(max_value);
    // Terminate the slaves
    for (int slave = 0; slave < world_size; ++slave) {
      if (slave != world_rank) { Send(tsp::PartialSolution{}, slave); }
    }
  } else {
    // Break the problem into subproblems
    const auto initials = solver.Divide({ solver.lower_bound(), 0, { 0 }, { 1 } }, solution, world_size - 1);

    // Edge case, if initials is empty, the problem has been solved
    if (initials.empty()) {
      // Terminate the slaves
      for (int slave = 0; slave < world_size; ++slave) {
        if (slave != world_rank) { Send(tsp::PartialSolution{}, slave); }
      }
    } else {
      // Initialize the queue of slaves
      auto queue = std::queue<int>{};
      for (int slave = 0; slave < world_size; ++slave) {
        if (slave != world_rank) { queue.push(slave); }
      }

      // Delegate the initial subproblems to the slaves
      for (int slave = 0; slave < world_size; ++slave) {
        if (slave != world_rank) { Send(initials[0], slave); }
      }
      
      // Dynamically delegate the remaining subproblems to who is available
      int initials_idx{ world_size - 1 };
      while (initials_idx < initials.size()) {
      }

      // Wait for all remaining slaves
      for (int slave = 0; slave < world_size; ++slave) {
        if (slave != world_rank) {
          try {
            solution = ReceiveSolution(slave);
            std::cout << "Received solution from " + std::to_string(slave) + "\n";
          } catch (const std::exception &e) {
            std::cerr << e.what() << '\n';
          }
        }
      }

      // int i = 0;
      // while (i < N) {
      // if (MPI_Recv(); de algum escravo) {
      // if (solution é melhor que a solução atual) {
      // TODO: MPI_Broadcast(); // da nova solução
      // solution = nova solução
      // }
      //   MPI_Send() para o escravo, caso ainda haja mais subproblemas
      //   ++i;
      //  }
      // }

      // Terminate the slaves
      for (int slave = 0; slave < world_size; ++slave) {
        if (slave != world_rank) { Send(tsp::PartialSolution{}, slave); }
      }
    }
  }

  // Stop the timer
  exec_time += MPI_Wtime();

  // Print the solution
  if (solution.path.empty()) {
    std::cout << "NO SOLUTION\n";
  } else {
    std::cout << solution.cost << "\n";
    for (std::size_t i = 0; i < solution.path.size() - 1; ++i) { std::cout << solution.path[i] << " "; }
    std::cout << solution.path.back() << "\n";
  }

  // Print the execution time
  std::cerr << exec_time << "s\n";

  return 0;
}

/// @brief The code executed by the slaves
/// @param solver The solver to use
/// @param max_value The maximum value of the problem
/// @param world_rank The rank in the mpi world communicator
/// @param world_size The size of the mpi world communicator
/// @param master_rank The rank of the master in the mpi world communicator
/// @return Whether the problem was solved successfully
int Slave(const tsp::Solver &solver,
  const double max_value,
  const int world_rank,
  const int world_size,
  const int master_rank) noexcept
{
  while (true) {
    auto partial = tsp::PartialSolution();

    try {
      partial = ReceivePartialSolution(master_rank);
      if (partial.path.empty()) { break; }
      std::cout << "Slave " + std::to_string(world_rank) + " is solving the problem\n";
    } catch (const std::exception &e) {
      std::cerr << e.what() << '\n';
    }

    const auto solution = tsp::Solution(1, { 1, 2, 3 });
    try {
      Send(solution, master_rank);
      std::cout << "Slave " + std::to_string(world_rank) + " sent the solution\n";
    } catch (const std::exception &e) {
      std::cerr << e.what() << '\n';
    }
  }

  std::cout << "Slave " + std::to_string(world_rank) + " is terminating\n";
  return 0;
}
}// namespace tsp::protocol