#include <tsp.hpp>

#include <queue.hpp>

tsp::Solution tsp::Solver::Solve(const double max) const noexcept
{
  auto solution = Solution(max, {});

  auto queue = PriorityQueue<QueueEntry>();

  auto path = std::vector<NodeId>{ 0 };
  path.reserve(_matrix.size());
  queue.push({ _lower_bound, 0, std::move(path), { 1 } });

  while (!queue.empty()) {
    auto current = queue.pop();
    if (current.bound >= solution.cost) {
      return solution;
    } else if (current.path.size() == _matrix.size()) {
      const auto cost = current.cost + _matrix[current.path.back()][0];
      if (cost < solution.cost) {
        current.path.emplace_back(0);
        solution = { cost, std::move(current.path) };
        std::cerr << "New solution: " << solution.cost << '\n';
      }
    } else {
      for (const auto &edge : _adj[current.path.back()]) {
        if (!current.visited[edge.to]) {
          const auto bound =
            current.bound + _matrix[current.path.back()][edge.to] - AvgCost(current.path.back(), edge.to);
          if (bound <= solution.cost) {
            auto path(current.path);
            path.push_back(edge.to);
            auto visited(current.visited);
            visited.set(edge.to);
            queue.push({ bound, current.cost + edge.cost, std::move(path), visited });
          }
        }
      }
    }
  }

  return solution;
}