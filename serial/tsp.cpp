#include <tsp.hpp>

#include <queue.hpp>

tsp::Solution tsp::Solver::Solve(double max_weight) const noexcept
{
  // Create the queue and add the first entry
  auto queue = PriorityQueue<QueueEntry>();
  queue.push({ _lower_bound, 0, { 0 } });

  while (!queue.empty()) {
    auto current = queue.pop();

    // If the current bound is greater than the maximum weight, we can stop
    // Here we use std::move to avoid copying the path
    if (current.bound >= max_weight) { return { current.bound, std::move(current.path) }; }

    // If the current path is complete, we can update the maximum weight
    if (current.path.size() == _matrix.size()) {
      // Add the weight of the last edge, it may be unbounded
      const auto weight = current.weight + _matrix[current.path.back()][0];
      if (weight < max_weight) {
        // Update the maximum weight
        max_weight = weight;
        // Add the first node to the path
        current.path.push_back(0);
      }
    } else {
      // In case the current path is not complete, we can add new nodes that are neighbors of the last node
      for (const auto &edge : _adj[current.path.back()]) {
        // If the node has not been visited, we can add it to the queue
        if (!current.visited.contains(edge.to)) {
          // Update the path cost lower bound
          const auto new_bound = current.bound + _mins[edge.to].first + _mins[edge.to].second;
          // If the new bound is less than the maximum weight, we can add the node to the queue
          if (new_bound <= max_weight) {
            // Add the node to the path
            current.path.push_back(edge.to);
            // Mark the node as visited
            current.visited.insert(edge.to);
            // Add the new entry to the queue
            // Here we use std::move to avoid copying the path and visited set
            queue.push(
              { new_bound, current.weight + edge.weight, std::move(current.path), std::move(current.visited) });
          }
        }
      }
    }
  }

  // If the queue is empty, no solution has been found
  return { max_weight, {} };
}