#pragma once

#include <atomic>
#include <cmath>
#include <iomanip>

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
    auto solution = tsp::Solution(_max, {});
    _solver.Solve({ _solver.lower_bound(), 0, { 0 }, { 1 } }, solution);
    return solution;
  }

  /// @brief Solves the problem using the master and slaves
  /// @return The solution
  tsp::Solution SolveWithSlaves() const
  {
#ifdef DEBUG
    std::cerr << "[M] Dividing the problem into subproblems\n";
#endif

    // Keep track of the current best solution
    auto solution = tsp::Solution(_max, {});

    // Divide the problem into subproblems
    const auto min_size = static_cast<std::size_t>(std::pow(_solver.nodes(), 4));
    const auto subproblems = _solver.Divide({ _solver.lower_bound(), 0, { 0 }, { 1 } }, solution, min_size);

    int last{ 0 };
    if (!subproblems.empty()) {
#ifdef DEBUG
      std::cerr << "[M] Distributing the subproblems\n";
#endif

      // Keep track of the next subproblem to distribute
      int current{ 0 };

      // Distribute the initial set of subproblems
      for (int slave = 0; slave < _world_size; ++slave) {
        if (slave != _world_rank) {
#ifdef DEBUG
          std::cerr << "[M] Sending subproblem " << current << " to slave " << slave << "\n";
#endif
          proto::Send(slave, { solution, subproblems[current++], false });
        }
      }

      // Dynamically delegate the remaining subproblems to whoever becomes available
      while (current < subproblems.size()) {
        // Wait for a slave to be available
        const auto msg = proto::ReceiveOrThrow(MPI_ANY_SOURCE, proto::MsgType::Solution).ToSolutionMsg();
        last = msg.author();

        auto nsolution = msg.DeserializeSolution();

        // Update the solution
        if (_solver.IsBetter(nsolution, solution)) { solution = std::move(nsolution); }

        // Prune the subproblem if it is not worth exploring
        while (current < subproblems.size() && subproblems[current].bound >= solution.cost) { ++current; }

        // If the slave is done, send it a new subproblem
        if (current < subproblems.size()) {
          proto::Send(msg.author(), { solution, subproblems[current++], false });
        } else {
          // Otherwise, send it a termination message
          proto::Send(msg.author(), { tsp::Solution{}, tsp::PartialSolution{}, true });
        }
      }

      // Get remaining solutions from slaves
      for (int slave = 0; slave < _world_size; ++slave) {
        if (slave != _world_rank and slave != last) {
#ifdef DEBUG
          std::cerr << "[M] Waiting for slave " + std::to_string(slave) + " to finish\n";
#endif

          // Wait for the slave to finish
          const auto msg = proto::ReceiveOrThrow(slave, proto::MsgType::Solution).ToSolutionMsg();

          auto nsolution = msg.DeserializeSolution();

          // Update the solution
          if (_solver.IsBetter(nsolution, solution)) { solution = std::move(nsolution); }
        }
      }
    } else {
#ifdef DEBUG
      std::cerr << "[M] No subproblems to distribute\n";
#endif
    }

#ifdef DEBUG
    std::cerr << "[M] Joining all slaves\n";
#endif

    for (int slave = 0; slave < _world_size; ++slave) {
      if (slave != _world_rank and slave != last) {
        proto::Send(slave, { tsp::Solution{}, tsp::PartialSolution{}, true });
      }
    }

    return solution;
  }

  /// @brief The solver to use
  tsp::Solver &_solver;
  /// @brief Maximum value for a solution
  const double _max;
  /// @brief The rank in the mpi world communicator
  const int _world_rank;
  /// @brief The size of the mpi world communicator
  const int _world_size;
};