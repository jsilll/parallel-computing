#include <tsp.hpp>

#include <queue.hpp>

#include <omp.h>

namespace tsp {

Solution Solver::Solve(const double max) const noexcept
{
  // Initialize the solution with the maximum possible cost and an empty path
  auto solution = Solution(max, {});

  // Initialize the priority queue with the root node
  auto queue = PriorityQueue<PartialSolution>();
  queue.push({ _lower_bound, 0, { 0 }, { 1 } });

// Set up OpenMP parallelism
#pragma omp parallel
  {
    // Determine the number of threads and the current thread's ID
    [[maybe_unused]] const int thread_id = omp_get_thread_num();
    [[maybe_unused]] const int num_threads = omp_get_num_threads();
    std::cerr << "Thread " + std::to_string(thread_id) + " of " + std::to_string(num_threads) + "\n";

    // The master thread and worker threads process nodes in the priority queue
    while (true) {
      // Get the node with the lowest bound
      PartialSolution current;

      // If the queue is empty, the thread is done
      // TODO: not really, need to wait for other threads
#pragma omp critical(queue)
      {
        if (!queue.empty()) { current = queue.pop(); }
      }
      if (current.path.empty()) { break; }

      // If the node's bound is higher than the solution cost, no better solution is possible
      // TODO: not really true, need to wait for other threads
      bool done{ false };
#pragma omp critical(solution)
      {
        // If the node's bound is higher than the solution cost, no better solution is possible
        if (current.bound >= solution.cost) { done = true; }
      }
      if (done) { break; }

      // If the node's path includes all nodes, it is a complete solution
      if (current.path.size() == _matrix.size()) {
        // Compute the cost of the solution and update the solution if it is better
        const auto cost = current.cost + _matrix[current.path.back()][0];
        if (cost < solution.cost) {
          current.path.push_back(0);
#pragma omp critical(solution)
          {
            if (cost < solution.cost) { solution = { cost, std::move(current.path) }; }
          }
        }
      } else {
        std::vector<PartialSolution> children;
        children.reserve(_adj[current.path.back()].size());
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

              // Add the neighbor to the list of children
              children.emplace_back(bound, current.cost + edge.cost, std::move(path), visited);
            }
          }
        }
// Add the expanded node to the priority queue
#pragma omp critical(queue)
        {
          for (const auto &child : children) { queue.push(child); }
        }
      }
    }

    // Print a message when the thread is done
    std::cerr << "Thread " + std::to_string(thread_id) + " done\n";
  }

  return solution;
}
}// namespace tsp