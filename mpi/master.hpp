#pragma once

#include <iomanip>

#include <mpi.h>

#include "proto.hpp"

/// @brief Encapsulates the code executed by the master
class Master
{
public:
  /// @brief Construct a new Master node
  /// @param solver The solver to use
  /// @param max_value The maximum value of the problem
  /// @param world_rank The rank in the mpi world communicator
  /// @param world_size The size of the mpi world communicator
  Master(tsp::Solver &solver, const double max, const int world_rank, const int world_size) noexcept
    : _solver(solver), _shared_solution(_solver.shared_solution()), _max(max), _world_rank(world_rank),
      _world_size(world_size)
  {}

  /// @brief Run the master node
  void Run() const
  {
    // Setup std::cout and std::cerr decimal precision
    std::cout << std::fixed << std::setprecision(1);
    std::cerr << std::fixed << std::setprecision(1);

    // Solve the problem using slaves
    auto exec_time = -MPI_Wtime();
    const auto solution = _world_size == 1 ? SolveAlone() : SolveWithSlaves();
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
  }

private:
  /// @brief Solves the problem using only the master node
  /// @return The solution
  tsp::Solution SolveAlone() const
  {
#ifdef DEBUG
    std::cerr << "[M] Solving the problem alone\n";
#endif
    return _solver.Solve(_max, { _solver.lower_bound(), 0, { 0 }, { 1 } });
  }

  /// @brief Solves the problem using the master and slaves
  /// @return The solution
  tsp::Solution SolveWithSlaves() const
  {
#ifdef DEBUG
    std::cerr << "[M] Dividing the problem into subproblems\n";
#endif

    // Divide the problem into subproblems
    const auto subproblems = _solver.Divide(_max, { _solver.lower_bound(), 0, { 0 }, { 1 } }, _world_size - 1);

    if (!subproblems.empty()) {
      // Keep track of the next subproblem to distribute
      int current{ 0 };

      // Distribute the initial set of subproblems
      // TODO: change this to a broadcast
      for (int slave = 0; slave < _world_size; ++slave) {
        if (slave != _world_rank) { proto::Send(slave, subproblems[current++]); }
      }

      // Broadcast the current solution in case ours is the best
      // TODO: proto::Broadcast(solution, _world_rank);

      // Dynamically delegate the remaining subproblems to whoever becomes available
      while (current < subproblems.size()) {
        // Wait for a slave to be available
        const auto message = proto::ReceiveOrThrow(MPI_ANY_SOURCE, proto::Message::Type::Solution);

        // If the slave is done, send it a new subproblem
        if (message.finished) { proto::Send(message.author, subproblems[current++]); }


        auto nsolution = tsp::Solution(message.data);

        // Update the shared solution in case the slave found a better one
        {
          auto lock = std::unique_lock<std::mutex>(_shared_solution.mutex);
          if (_solver.IsBetter(nsolution, _shared_solution.solution)) {
            _shared_solution.solution = std::move(nsolution);
            _shared_solution.cv.notify_all();
            // TODO: proto::Broadcast(_world_rank, _shared_solution.solution);
          }
        }
      }

      // Get remaining solutions from slaves
      for (int slave = 0; slave < _world_size; ++slave) {
        if (slave != _world_rank) {
          // Wait for the slave to finish
          const auto message = proto::ReceiveOrThrow(slave, proto::Message::Type::Solution);
          // Update the solution
          auto nsolution = tsp::Solution(message.data);
          {
            auto lock = std::unique_lock<std::mutex>(_shared_solution.mutex);
            if (_solver.IsBetter(nsolution, _shared_solution.solution)) {
              _shared_solution.solution = std::move(nsolution);
              _shared_solution.cv.notify_all();
            }
          }
        }
      }
    }

#ifdef DEBUG
    std::cerr << "[M] Joining all slaves\n";
#endif

    for (int slave = 0; slave < _world_size; ++slave) {
      if (slave != _world_rank) { proto::Send(slave, tsp::Solution{}, false); }
    }

    auto fsolution = tsp::Solution();

    {
      auto lock = std::unique_lock<std::mutex>(_shared_solution.mutex);
      fsolution = _shared_solution.solution;
    }

    return fsolution;
  }

  /// @brief The solver to use
  tsp::Solver &_solver;
  /// @brief The shared solution
  tsp::SharedSolution &_shared_solution;
  /// @brief Maximum value for a solution
  const double _max;
  /// @brief The rank in the mpi world communicator
  const int _world_rank;
  /// @brief The size of the mpi world communicator
  const int _world_size;
};