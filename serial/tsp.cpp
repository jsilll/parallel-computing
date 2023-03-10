#include <tsp.hpp>

#include <queue.hpp>

namespace tsp {

Solution Solver::Solve(const double max) const noexcept
{
  // Initialize the solution with the maximum possible cost and an empty path
  auto solution = Solution(max, {});

  // Initialize the priority queue with the root node
  auto queue = PriorityQueue<PartialSolution>();
  queue.push({ _lower_bound, 0, { 0 }, { 1 } });

  // Process nodes in the priority queue until it is empty or a solution is found
  while (!queue.empty()) {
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
          const auto bound =
            current.bound + _matrix[current.path.back()][edge.to] - AvgCost(current.path.back(), edge.to);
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

  return solution;
}
}// namespace tsp