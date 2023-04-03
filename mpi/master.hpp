#pragma once

#include <atomic>
#include <iomanip>
#include <thread>

#include <mpi.h>

#include "proto.hpp"

/// @brief The master node
class Master
{
public:
  /// @brief Construct a new Master node
  /// @param solver The solver to use
  /// @param max_value The maximum value of the problem
  /// @param world_rank The rank in the mpi world communicator
  /// @param world_size The size of the mpi world communicator
  Master(tsp::Solver &solver, const double max, const int world_rank, const int world_size) noexcept
    : _solver(solver), _max(max), _world_rank(world_rank), _world_size(world_size)
  {
    _broadcast_thread = std::thread(&Master::BroadcastSolution, this);
  }

  ~Master() noexcept
  {
    _stop = true;
    _solver.ssol_cv().notify_all();
    _broadcast_thread.join();
  }

  /// @brief Run the master node
  void Run()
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
  tsp::Solution SolveWithSlaves()
  {
#ifdef DEBUG
    std::cerr << "[M] Dividing the problem into subproblems\n";
#endif

    // Divide the problem into subproblems
    const auto subproblems = _solver.Divide(_max, { _solver.lower_bound(), 0, { 0 }, { 1 } }, _world_size - 1, true);

    if (!subproblems.empty()) {
#ifdef DEBUG
      std::cerr << "[M] Distributing the subproblems\n";
#endif

      // Keep track of the next subproblem to distribute
      int current{ 0 };

      // Distribute the initial set of subproblems
      // TODO: change this to a broadcast
      for (int slave = 0; slave < _world_size; ++slave) {
        if (slave != _world_rank) { proto::Send(slave, subproblems[current++]); }
      }

      // Dynamically delegate the remaining subproblems to whoever becomes available
      while (current < subproblems.size()) {
        // Wait for a slave to be available
        const auto message = proto::ReceiveOrThrow(MPI_ANY_SOURCE, proto::Message::Type::Solution);

        // If the slave is done, send it a new subproblem
        if (message.finished) { proto::Send(message.author, subproblems[current++]); }


        auto nsolution = tsp::Solution(message.data);

        // Update the shared solution in case the slave found a better one
        _solver.UpdateSSol(std::move(nsolution));
      }

      // Get remaining solutions from slaves
      for (int slave = 0; slave < _world_size; ++slave) {
        if (slave != _world_rank) {
          // Wait for the slave to finish
          const auto message = proto::ReceiveOrThrow(slave, proto::Message::Type::Solution);
          // Update the solution
          auto nsolution = tsp::Solution(message.data);
          _solver.UpdateSSol(std::move(nsolution));
        }
      }
    }

#ifdef DEBUG
    std::cerr << "[M] Joining all slaves\n";
#endif

    for (int slave = 0; slave < _world_size; ++slave) {
      if (slave != _world_rank) {
        proto::Send(slave, tsp::PartialSolution{}, true);
#ifdef DEBUG
        std::cerr << "[M] Joining slave " << slave << "\n";
#endif
      }
    }

    return _solver.ReadSSol();
  }

  /// @brief Broadcasts the shared solution
  void BroadcastSolution() noexcept
  {
    auto lock = std::unique_lock(_solver.ssol_mutex());
    _solver.ssol_cv().wait(lock, [&] {
      if (!_stop) {
#ifdef DEBUG
        std::cerr << "[M] Broadcasting the shared solution\n";
#endif
        proto::Broadcast(_world_rank, _solver.ReadSSol());
      }
      return _stop.load();
    });
  }

  /// @brief The solver to use
  tsp::Solver &_solver;
  /// @brief Maximum value for a solution
  const double _max;
  /// @brief The rank in the mpi world communicator
  const int _world_rank;
  /// @brief The size of the mpi world communicator
  const int _world_size;

  /// @brief Whether the broadcast thread should stop
  std::atomic_bool _stop{ false };
  /// @brief The thread used to broadcast the shared solution
  std::thread _broadcast_thread;
};