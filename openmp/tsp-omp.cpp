#include <tsp.hpp>

#include <cmath>

#include <omp.h>

#include <queue.hpp>

namespace tsp {

Solution Solver::Solve(const double max) const noexcept
{
  // Initialize the solution with the maximum possible cost and an empty path
  auto solution = Solution(max, {});

  // Initialize the priority queue with the root node
  auto queue = PriorityQueue<PartialSolution>();
  queue.push({ _lower_bound, 0, { 0 }, { 1 } });

  // Process nodes in the priority queue until all threads have one node to start with
  const auto min_size = std::pow(_matrix.size(), 2);
  while (queue.size() < min_size) {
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

  // Load the initial partial solutions into a vector
  // Here the order is important, earlier partial solutions
  // are processed first because they have a lower bound
  // which means they are more likely to contain a solution
  auto initials = std::vector<PartialSolution>();
  while (!queue.empty()) { initials.push_back(queue.pop()); }

#ifdef DEBUG
  std::cerr << "Initial partial solutions loaded size: " + std::to_string(initials.size()) + "\n";
#endif

// Process partial solutions in parallel
#pragma omp parallel for schedule(dynamic)
  for (std::size_t i = 0; i < initials.size(); ++i) {
#ifdef DEBUG
    std::cerr << "Thread " + std::to_string(omp_get_thread_num()) + " started with a path of size "
                   + std::to_string(initials[i].path.size()) + "\n";
#endif

    // Initialize the thread-local solution
    auto tsolution = Solution();

    // Update the thread-local solution with the current best solution
#pragma omp critical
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
      if (++iterations % 1000 == 0) {
#pragma omp critical
        {
          if (IsBetter(solution, tsolution)) {
#ifdef DEBUG
            std::cerr << "Thread " + std::to_string(omp_get_thread_num()) + " updated local solution with "
                           + std::to_string(solution.cost) + "\n";
#endif
            tsolution = solution;
          } else if (IsBetter(tsolution, solution)) {
#ifdef DEBUG
            std::cerr << "Thread " + std::to_string(omp_get_thread_num()) + " found a better solution with "
                           + std::to_string(tsolution.cost) + "\n";
#endif
            solution = tsolution;
          }
        }
      }

      // Get the node with the lowest bound
      auto current = queue.pop();

      // If the node's bound is higher than the solution cost, no better solution is possible
      if (current.bound >= tsolution.cost) {
#ifdef DEBUG
        std::cerr << "Thread " + std::to_string(omp_get_thread_num()) + " stopped with " + std::to_string(queue.size())
                       + " nodes in its queue\n";
#endif
        break;
      }

      // If the node's path includes all nodes, it is a complete solution
      if (current.path.size() == _matrix.size()) {
        // Compute the cost of the solution and update the solution if it is better
        const auto cost = current.cost + _matrix[current.path.back()][0];
        if (cost < tsolution.cost) {
          current.path.push_back(0);
          tsolution = { cost, std::move(current.path) };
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

#pragma omp critical
    {
      // Update the global solution with the thread-local solution in case it is better
      if (IsBetter(tsolution, solution)) {
#ifdef DEBUG
        std::cerr << "Thread " + std::to_string(omp_get_thread_num()) + " found a better solution with "
                       + std::to_string(tsolution.cost) + "\n";
#endif
        solution = tsolution;
      }
    }
  }

  return solution;
}
}// namespace tsp