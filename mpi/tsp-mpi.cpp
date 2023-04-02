#include "tsp.hpp"

#include <cmath>

#include <omp.h>

#include "proto.hpp"
#include "queue.hpp"

namespace tsp {

Solution Solver::Solve(const double max, const PartialSolution &partial) noexcept
{
  // -- Constants --

  constexpr auto kCommunicationPeriod{ 1000 };

  const auto kNumberOfThreads = omp_get_max_threads();

  // -- Serial Execution --

  {
    // Initialize the shared solution and divide the problem
    auto lock = std::unique_lock<std::mutex>(_shared_solution.mutex);
    if (max < _shared_solution.solution.cost) { _shared_solution.solution = Solution(max, {}); }
  }

  const auto subproblems = Divide(max, partial, kNumberOfThreads);

  // Edge case, if subproblems is empty, then the problem has already been solved
  if (subproblems.empty()) {
    {
      auto lock = std::unique_lock<std::mutex>(_shared_solution.mutex);
      return _shared_solution.solution;
    }
  }

  // -- Parallel Execution --

  // Process partial solutions in parallel
#pragma omp parallel for schedule(dynamic)
  for (std::size_t i = 0; i < subproblems.size(); ++i) {
    const int thread_id = omp_get_thread_num();

    // Initialize the thread-local solution
    auto tsolution = Solution();

    // Update the thread-local solution with the current best solution
    {
      auto lock = std::unique_lock<std::mutex>(_shared_solution.mutex);
      tsolution = _shared_solution.solution;
    }

    // Initialize the priority queue with the initial partial solution
    auto queue = PriorityQueue<PartialSolution>();
    queue.push(subproblems[i]);

    // Process nodes in the priority queue until it is empty or a solution is found
    std::size_t iterations{ 0 };
    while (!queue.empty()) {
      // Periodically update the thread-local solution with the current best solution
      // otherwise, in case the best solution is ours, update the global one.
      if (++iterations % kCommunicationPeriod == 0) {
        {
          auto lock = std::unique_lock<std::mutex>(_shared_solution.mutex);
          if (IsBetter(_shared_solution.solution, tsolution)) {
            tsolution = _shared_solution.solution;
          } else if (IsBetter(tsolution, _shared_solution.solution)) {
            _shared_solution.solution = tsolution;
            _shared_solution.cv.notify_all();
          }
        }
      }

      // Get the node with the lowest bound
      auto current = queue.pop();

      // If the node's bound is higher than the solution cost, no better solution is possible
      if (current.bound >= tsolution.cost) { break; }

      // If the node's path includes all nodes, it is a complete solution
      if (current.path.size() == _matrix.size()) {
        // Compute the cost of the solution and update the solution if it is better
        const auto cost = current.cost + _matrix[current.path.back()][0];
        if (cost <= tsolution.cost) {
          if (cost < tsolution.cost) {
            current.path.push_back(0);
            tsolution = { cost, std::move(current.path) };
          } else {
            // We need to handle this special case because in the parallel algorithm
            // the solutions may not come in the same order as in the sequential one
            current.path.push_back(0);
            auto candidate = Solution(cost, std::move(current.path));
            if (IsBetter(candidate, tsolution)) { tsolution = std::move(candidate); }
          }
        }
      } else {
        // Expand the node by considering all unvisited neighbors
        for (const auto &edge : _adj[current.path.back()]) {
          if (!current.visited[edge.to]) {
            // Compute the lower bound for the neighbor and skip it if it is higher than the solution cost
            const auto bound = current.bound + edge.cost - AvgCost(current.path.back(), edge.to);
            if (bound <= tsolution.cost) {
              // Add the neighbor to the path and mark it as visited
              auto path(current.path);
              path.push_back(edge.to);
              auto visited(current.visited);
              visited.set(edge.to);

              // Add the expanded node to the priority queue
              queue.push({ bound, current.cost + edge.cost, std::move(path), visited });
            }
          }
        }
      }
    }

    {
      // Update the global solution with the thread-local solution in case it is better
      auto lock = std::unique_lock<std::mutex>(_shared_solution.mutex);
      if (IsBetter(tsolution, _shared_solution.solution)) { _shared_solution.solution = std::move(tsolution); }
    }
  }

  auto fsolution = Solution();
  {
    // Read the global solution and return it
    auto lock = std::unique_lock<std::mutex>(_shared_solution.mutex);
    fsolution = _shared_solution.solution;
  }

  return fsolution;
}// namespace tsp

std::vector<PartialSolution>
  Solver::Divide(const double max, const PartialSolution &partial, const std::size_t min_size) const noexcept
{
  // -- Constants --

  const auto kMinQueueSize =
    std::max(static_cast<std::size_t>(std::pow(_matrix.size() - partial.path.size(), 2)), min_size);

  // -- Serial Execution --

  auto solution = Solution(max, {});

  {
    auto lock = std::unique_lock<std::mutex>(_shared_solution.mutex);
    if (IsBetter(_shared_solution.solution, solution)) { solution = _shared_solution.solution; }
  }

  // Initialize the priority queue with the root node
  auto queue = PriorityQueue<PartialSolution>();
  queue.push(partial);

  // Process nodes in the priority queue until the queue
  // reaches the minimum size or a solution is found
  while (!queue.empty() and queue.size() < kMinQueueSize) {
    // Get the node with the lowest bound
    auto current = queue.pop();

    // If the node's bound is higher than the solution cost, no better solution is possible
    if (current.bound >= solution.cost) { return {}; }

    // If the node's path includes all nodes, it is a complete solution
    if (current.path.size() == _matrix.size()) {
      // Compute the cost of the solution and update the solution if it is better
      const auto cost = current.cost + _matrix[current.path.back()][0];
      if (cost < solution.cost) {
        current.path.push_back(0);
        solution = { cost, std::move(current.path) };
      }
    } else {
      // Expand the node by considering all unvisited neighbors
      for (const auto &edge : _adj[current.path.back()]) {
        if (!current.visited[edge.to]) {
          // Compute the lower bound for the neighbor and skip it if it is higher than the solution cost
          const auto bound = current.bound + edge.cost - AvgCost(current.path.back(), edge.to);
          if (bound <= solution.cost) {
            // Add the neighbor to the path and mark it as visited
            auto path(current.path);
            path.push_back(edge.to);
            auto visited(current.visited);
            visited.set(edge.to);

            // Add the expanded node to the priority queue
            queue.push({ bound, current.cost + edge.cost, std::move(path), visited });
          }
        }
      }
    }
  }

  if (queue.empty()) { return {}; }

  auto subproblems = std::vector<PartialSolution>();
  subproblems.reserve(queue.size());
  while (!queue.empty()) { subproblems.push_back(queue.pop()); }

  {
    auto lock = std::unique_lock<std::mutex>(_shared_solution.mutex);
    if (IsBetter(solution, _shared_solution.solution)) {
      _shared_solution.solution = std::move(solution);
      _shared_solution.cv.notify_all();
    }
  }

  return subproblems;
}
}// namespace tsp