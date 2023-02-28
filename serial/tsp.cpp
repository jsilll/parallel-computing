#include <tsp.hpp>

#include <queue.hpp>

tsp::Solution tsp::Solver::Solve(const double max) const noexcept
{
  // Initialize the solution
  auto solution = Solution(max, {});

  // Create the queue and add the first entry
  auto queue = PriorityQueue<QueueEntry>();
  queue.push({ _lower_bound, 0, { 0 }, { 0 } });

  while (!queue.empty()) {

    auto current = queue.pop();

    // If the current bound is greater than the maximum cost, we can stop
    if (current.bound >= solution.cost) {
      // Print the queue using the print method and passing a Printer as an argument
      return solution;
    }

    // If the current path is complete, we can update the solution
    if (current.path.size() == _matrix.size()) {
      // Add the cost of the last edge, it may be infinity
      const auto cost = current.cost + _matrix[current.path.back()][0];
      if (cost < solution.cost) {
        // Update the solution's cost
        solution.cost = cost;
        // Update the solution's path using std::move
        current.path.push_back(0);
        solution.path = std::move(current.path);
      }
    } else {
      // In case the current path is not complete, we can add new nodes that are neighbors of the last node
      for (const auto &edge : _adj[current.path.back()]) {
        // If the node has not been visited, we can add it to the queue
        if (!current.visited.contains(edge.to)) {
          // Update the path cost lower bound
          const auto bound =
            current.bound + _matrix[current.path.back()][edge.to] - AvgCost(current.path.back(), edge.to);
          // If the new bound is less than the current solution's cost, we can add the node to the queue
          if (bound <= solution.cost) {
            // Copy the path and add the new node
            auto path(current.path);
            path.push_back(edge.to);
            // Copy the visited set and add the new node
            auto visited(current.visited);
            visited.insert(edge.to);
            // Add the new entry to the queue
            // Here we use std::move to avoid copying the path and visited set again
            queue.push({ bound, current.cost + edge.cost, std::move(path), std::move(visited) });
          }
        }
      }
    }
  }

  // If the queue is empty return whatever solution we have
  return solution;
}