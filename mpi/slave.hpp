#pragma once

#include <mpi.h>

#include "tsp.hpp"

/// @brief Encapsulates the code executed by the slave
class Slave
{
public:
  /// @brief Construct a new Slave node
  /// @param solver The solver to use
  /// @param max_value The maximum value of the problem
  /// @param world_rank The rank in the mpi world communicator
  /// @param world_size The size of the mpi world communicator
  /// @param master_rank The rank of the master
  Slave(const tsp::Solver &solver,
    const double max_value,
    const int world_rank,
    const int world_size,
    const int master_rank) noexcept
    : _solver(solver), _max_value(max_value), _world_rank(world_rank), _world_size(world_size),
      _master_rank(master_rank)
  {}

  /// @brief Run the slave node
  /// @return Whether the problem was solved successfully
  int Run() const noexcept
  {
    auto solution = Solution(max_value, {});
    while (true) {
      auto partial = PartialSolution{};

      try {
        const auto message = ReceiveOrThrow(Message::Type::PartialSolution, master_rank);
        partial = PartialSolution(message.data);
      } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
      }

      if (partial.path.empty()) { break; }

      const auto new_solution = solver.Solve(solution.cost, partial, world_rank);

      if (solver.IsBetter(new_solution, solution)) {
        // Update the solution and send it to the master
        try {
          solution = new_solution;
          broadcast(solution, world_rank);
        } catch (const std::exception &e) {
          std::cerr << e.what() << '\n';
          return 1;
        }
      } else {
        // Send an empty solution to the master
        try {
          Send(Solution{}, master_rank, protocol::Sync, true);
        } catch (const std::exception &e) {
          std::cerr << e.what() << '\n';
          return 1;
        }
      }
    }

    return 0;
  }

private:
  /// @brief The solver to use
  const tsp::Solver &_solver;
  /// @brief The maximum value of the problem
  const double _max_value;
  /// @brief The rank in the mpi world communicator
  const int _world_rank;
  /// @brief The size of the mpi world communicator
  const int _world_size;
  /// @brief The rank of the master
  const int _master_rank;
};