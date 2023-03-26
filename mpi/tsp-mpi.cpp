#include "tsp.hpp"

#include <cmath>

#include <omp.h>

#include "queue.hpp"

namespace tsp {

Solution Solver::Solve(const double max, const PartialSolution &partial) const noexcept
{
  // -- Constants --

  const auto COMMUNICATION_PERIOD = 1000;
  const auto MIN_QUEUE_SIZE = std::pow(_matrix.size(), 2);

  // -- Serial Execution --

  // Initialize the solution with the maximum possible cost and an empty path
  auto solution = Solution(max, {});

  // Initialize the priority queue with the root node
  auto queue = PriorityQueue<PartialSolution>();
  queue.push(partial);

  // Process nodes in the priority queue until the queue
  // reaches the minimum size or a solution is found
  while (queue.size() < MIN_QUEUE_SIZE) {
    // Get the node with the lowest bound
    auto current = queue.pop();

    // If the node's bound is higher than the solution cost, no better solution is possible
    if (current.bound >= solution.cost) { return solution; }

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

  // -- Parallel Execution --

  // Load the initial partial solutions into a vector
  // Here the order is important, earlier partial solutions
  // are processed first because they have a lower lower bound
  // which means they are more likely to contain a solution
  auto initials = std::vector<PartialSolution>();
  initials.reserve(queue.size());
  while (!queue.empty()) { initials.push_back(queue.pop()); }

  // Process partial solutions in parallel
#pragma omp parallel for schedule(dynamic)
  for (std::size_t i = 0; i < initials.size(); ++i) {
    // Initialize the thread-local solution
    auto tsolution = Solution();

    // Update the thread-local solution with the current best solution
#pragma omp critical(solution)
    {
      tsolution = solution;
    }

    // Initialize the priority queue with the initial partial solution
    auto queue = PriorityQueue<PartialSolution>();
    queue.push(initials[i]);

    // Process nodes in the priority queue until it is empty or a solution is found
    std::size_t iterations{ 0 };
    while (!queue.empty()) {
      // Periodically update the thread-local solution with the current best solution
      // otherwise, in case the best solution is ours, update the global one.
      if (++iterations % COMMUNICATION_PERIOD == 0) {
#pragma omp critical(solution)
        {
          if (IsBetter(solution, tsolution)) {
            tsolution = solution;
          } else if (IsBetter(tsolution, solution)) {
            solution = tsolution;
            // TODO: MPI_Isend(&tsolution, 1, MPI_SOLUTION, 0, 0, MPI_COMM_WORLD, &request);
          }

          // TODO: if (omp_get_thread_id() == 0) {
          // Use MPI_Test to check if a better solution has been found
          // if (MPI_Test(&request, &flag, &status) == MPI_SUCCESS && flag) {
          //  mpi_solution
          //  if (IsBetter(mpi_solution, solution)) {
          //    solution = mpi_solution;
          //    tsolution = mpi_solution;
          //  }
          // }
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

#pragma omp critical(solution)
    {
      // Update the global solution with the thread-local solution in case it is better
      if (IsBetter(tsolution, solution)) { solution = std::move(tsolution); }
    }
  }

  return solution;
}
}// namespace tsp