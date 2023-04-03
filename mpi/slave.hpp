#pragma once

#include <atomic>
#include <optional>
#include <thread>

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
  Slave(tsp::Solver &solver,
    const double max,
    const int world_rank,
    const int world_size,
    const int master_rank) noexcept
    : _solver(solver), _max(max), _world_rank(world_rank), _world_size(world_size), _master_rank(master_rank)
  {
    _broadcast_thread = std::thread(&Slave::BroadcastSolution, this);
    _receive_thread = std::thread(&Slave::ReceiveSolution, this);
  }

  ~Slave() noexcept
  {
    _stop = true;
    _receive_thread.join();
    _broadcast_thread.join();
    _solver.ssol_cv().notify_all();
  }

  /// @brief Run the slave node
  void Run() const
  {
    auto solution = tsp::Solution(_max, {});

    while (true) {
#ifdef DEBUG
      std::cerr << "[S" << _world_rank << "] Waiting for partial solution\n";
#endif

      // Wait for a partial solution
      const auto message = _to_read.has_value()
                             ? std::exchange(_to_read, std::nullopt).value()
                             : proto::ReceiveOrThrow(_master_rank, proto::Message::Type::PartialSolution);

#ifdef DEBUG
      std::cerr << "[S" << _world_rank << "] Received partial solution\n";
#endif

      // If the master is done, stop
      if (message.finished) { break; }

      const auto partial = tsp::PartialSolution(message.data);

      auto nsolution = _solver.Solve(solution.cost, partial);

      if (_solver.IsBetter(nsolution, solution)) {
        // Send the new solution to the master
        solution = std::move(nsolution);
        proto::Send(_master_rank, solution, true);
      } else {
        // Send an empty solution to the master
        proto::Send(_master_rank, tsp::Solution{}, true);
      }
    }
  }

private:
  /// @brief Broadcast the solution to the master
  void BroadcastSolution() const noexcept
  {
    auto lock = std::unique_lock(_solver.ssol_mutex());
    _solver.ssol_cv().wait(lock, [&] {
      if (!_stop) {
#ifdef DEBUG
        std::cerr << "[S" << _world_rank << "] Sent an intermediate solution\n";
#endif
        proto::Send(_master_rank, _solver.ReadSSol(), false);
      }
      return _stop.load();
    });
  }

  /// @brief Receive a solution from the master
  void ReceiveSolution() noexcept
  {
    while (!_stop) {
      auto message = proto::Receive(_master_rank);
      if (message.type == proto::Message::Type::Solution) {
#ifdef DEBUG
        std::cerr << "[S" << _world_rank << "] Received an intermediate solution\n";
#endif
        // Update the shared solution without notifying the condition variable
        _solver.UpdateSSol(tsp::Solution(message.data), false);
      } else {
        // Save the message for the main thread to handle
        _to_read.emplace(message);
      }
    }
  }

  /// @brief The solver to use
  tsp::Solver &_solver;
  /// @brief Maximum value for a solution
  const double _max;
  /// @brief The rank in the mpi world communicator
  const int _world_rank;
  /// @brief The size of the mpi world communicator
  const int _world_size;
  /// @brief The rank of the master
  const int _master_rank;

  /// @brief Atomic boolean to stop the threads
  std::atomic_bool _stop{ false };
  /// @brief Thread for broadcasting the solution
  std::thread _broadcast_thread;
  /// @brief Thread for receiving the solution
  std::thread _receive_thread;

  /// @brief The partial solution received from the master, in case the
  /// the receiving thread has received it before
  std::optional<proto::Message> _to_read{};
};