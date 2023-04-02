#pragma once

#include <iomanip>

#include <mpi.h>

#include "protocol.hpp"

/// @brief Encapsulates the code executed by the master
class Master
{
public:
  /// @brief Construct a new Master node
  /// @param solver The solver to use 
  /// @param max_value The maximum value of the problem 
  /// @param world_rank The rank in the mpi world communicator 
  /// @param world_size The size of the mpi world communicator 
  Master(const tsp::Solver &solver, const double max_value, const int world_rank, const int world_size) noexcept
    : _solver(solver), _max_value(max_value), _world_rank(world_rank), _world_size(world_size)
  {}

  /// @brief Run the master node
  /// @return Whether the problem was solved successfully
  int Run() const noexcept
  {
    // Setup std::cout and std::cerr decimal precision
    std::cout << std::fixed << std::setprecision(1);
    std::cerr << std::fixed << std::setprecision(1);

    // Initialize the solution variable
    auto solution = tsp::Solution(_max_value, {});

    // Start the timer
    auto exec_time = -MPI_Wtime();

    // Solve the problem
    if (_world_size == 1) {
      const auto partial = tsp::PartialSolution(_solver.lower_bound(), 0, { 0 }, { 1 });
      solution = _solver.Solve(_max_value, partial, 0);
      // Terminate the slaves
      for (int slave = 0; slave < _world_size; ++slave) {
        if (slave != _world_rank) { protocol::Send(tsp::PartialSolution{}, slave, true); }
      }
    } else {
// Break the problem into subproblems
#ifdef DEBUG
      std::cout << "[MASTER] Dividing the problem into subproblems" << std::endl;
#endif
      const auto subproblems = _solver.Divide({ _solver.lower_bound(), 0, { 0 }, { 1 } }, solution, _world_size - 1);

      // Edge case, if subproblems is empty, the problem has already been solved
      if (subproblems.empty()) {
        // Terminate the slaves
        for (int slave = 0; slave < _world_size; ++slave) {
          if (slave != _world_rank) {
            try {
              protocol::Send(tsp::PartialSolution{}, slave, true);
            } catch (const std::exception &e) {
              std::cerr << e.what() << '\n';
              return 1;
            }
          }
        }
      } else {
        // Keep track of the next subproblem to distribute
        int current{ 0 };

        // Distribute the initial set of subproblems
        for (int slave = 0; slave < _world_size; ++slave) {
          if (slave != _world_rank) {
            try {
#ifdef DEBUG
              std::cout << "[MASTER] Sending subproblem " + std::to_string(current) + "/"
                             + std::to_string(subproblems.size()) + " to " + std::to_string(slave) + "/"
                             + std::to_string(world_size - 1)
                        << '\n';
#endif
              protocol::Send(subproblems[current++], slave, false);
            } catch (const std::exception &e) {
              std::cerr << e.what() << '\n';
              return 1;
            }
          }
        }

        // Dynamically delegate the remaining
        // subproblems to whoever becomes available
        while (current < subproblems.size()) {
          auto new_solution = tsp::Solution{};

          // Wait for a slave to be available
          try {
            const auto message = protocol::ReceiveOrThrow(protocol::Message::Type::Solution, MPI_ANY_SOURCE);
            new_solution = tsp::Solution(message.data);
#ifdef DEBUG
            std::cout << "[MASTER] Sending subproblem " + std::to_string(current) + "/"
                           + std::to_string(subproblems.size()) + " to " + std::to_string(message.author) + "/"
                           + std::to_string(world_size - 1)
                      << '\n';
#endif
            if (message.finished) { protocol::Send(subproblems[current++], message.author, false); }
          } catch (const std::exception &e) {
            std::cerr << e.what() << '\n';
            return 1;
          }

          // Update the solution
          if (_solver.IsBetter(new_solution, solution)) { solution = new_solution; }
        }

        // Join all slaves
        for (int slave = 0; slave < _world_size; ++slave) {
          if (slave != _world_rank) {
            auto new_solution = tsp::Solution{};

            try {
              const auto message = protocol::ReceiveOrThrow(protocol::Message::Type::Solution, slave);
              new_solution = tsp::Solution(message.data);
              protocol::Send(tsp::Solution{}, slave, slave, true);
            } catch (const std::exception &e) {
              std::cerr << e.what() << '\n';
              return 1;
            }

            if (solver.IsBetter(new_solution, solution)) { solution = new_solution; }
          }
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

private:
  /// @brief The solver to use
  const tsp::Solver &_solver;
  /// @brief The maximum value of the problem
  const double _max_value;
  /// @brief The rank in the mpi world communicator
  const int _world_rank;
  /// @brief The size of the mpi world communicator
  const int _world_size;
};