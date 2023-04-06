#pragma once

#include <atomic>
#include <optional>
#include <thread>

#include "proto.hpp"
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
  {}

  /// @brief Run the slave node
  void Run() const
  {
    // Keep track of the best solution
    auto solution = tsp::Solution(_max, {});

    while (true) {
#ifdef DEBUG
      std::cerr << "[S" + std::to_string(_world_rank) + "] Waiting for a task\n";
#endif

      // Wait for a partial solution
      const auto msg = proto::ReceiveOrThrow(_master_rank, proto::MsgType::Task).ToTaskMsg();

#ifdef DEBUG
      std::cerr << "[S" + std::to_string(_world_rank) + "] Received a task from master\n";
#endif

      // If the master is done, stop
      if (msg.finished()) { break; }

      solution = msg.DeserializeSolution();
      _solver.Solve(msg.DeserializePartialSolution(), solution);

#ifdef DEBUG
      std::cerr << "[S" + std::to_string(_world_rank) + "] Sending solution\n";
#endif
      proto::Send(_master_rank, { solution });
    }

#ifdef DEBUG
    std::cerr << "[S" + std::to_string(_world_rank) + "] Finished\n";
#endif
  }

private:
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
};