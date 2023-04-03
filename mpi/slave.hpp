#pragma once

#include <atomic>
#include <optional>
#include <thread>

#include <mpi.h>

#include <omp.h>

#include "tsp.hpp"

/// @brief The slave node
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
    _receive_thread = std::thread(&Slave::ReceiveSolution, this);
    _broadcast_thread = std::thread(&Slave::BroadcastSolution, this);
  }

  ~Slave() noexcept
  {
    _stop = true;
    _receive_thread.join();
    _broadcast_thread.join();
    _solver.ssol_cv().notify_all();
  }

  /// @brief Run the slave node
  void Run()
  {
    while (true) {
#ifdef DEBUG
      std::cerr << "[S" + std::to_string(_world_rank) + "] Waiting for a partial solution\n";
#endif

      // Wait for a partial solution
      const auto message = proto::ReceiveOrThrow(_master_rank, proto::Message::Type::PartialSolution);

#ifdef DEBUG
      std::cerr << "[S" + std::to_string(_world_rank) + "] Received a partial solution\n";
#endif

      // If the master is done, stop
      if (message.finished) { break; }

      const auto partial = tsp::PartialSolution(message.data);

      _solving = true;
#ifdef DEBUG
      std::cerr << "[S" + std::to_string(_world_rank) + "] Starting to solve partial solution\n";
#endif
      [[maybe_unused]] auto nsolution = _solver.Solve(_max, partial);
#ifdef DEBUG
      std::cerr << "[S" + std::to_string(_world_rank) + "] Finished solving partial solution\n";
#endif
      _solving = false;

#ifdef DEBUG
      std::cerr << "[S" + std::to_string(_world_rank) + "] Sending solution\n";
#endif
      proto::Send(_master_rank, _solver.ReadSSol(), true);
#ifdef DEBUG
      std::cerr << "[S" + std::to_string(_world_rank) + "] Sent solution\n";
#endif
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
        std::cerr << "[S" + std::to_string(_world_rank) + "] Sending an intermediate solution\n";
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
      if (_solving) { std::this_thread::sleep_for(std::chrono::milliseconds(250)); }
      auto message = proto::ReceiveBroadcastOrThrow(_master_rank, proto::Message::Type::Solution);
#ifdef DEBUG
      std::cerr << "[S" + std::to_string(_world_rank) + "] Received an intermediate solution\n";
#endif
      // Update the shared solution without notifying the condition variable
      _solver.UpdateSSol(tsp::Solution(message.data), false);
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

  /// @brief Atomic boolean to check if the slave is solving
  std::atomic_bool _solving{ false };
  /// @brief Atomic boolean to stop the threads
  std::atomic_bool _stop{ false };
  /// @brief Thread for broadcasting the solution
  std::thread _broadcast_thread;
  /// @brief Thread for receiving the solution
  std::thread _receive_thread;
};