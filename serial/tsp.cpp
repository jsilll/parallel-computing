#include <queue.hpp>
#include <tsp.hpp>

tsp::Solution tsp::Solver::Solve([[maybe_unused]] double max_value) const noexcept
{
  auto queue = PriorityQueue<QueueEntry>();
  queue.push(QueueEntry(_lower_bound, 0, { 0 }));
  while (!queue.empty()) {
    auto current = queue.pop();

    if (current.bound > max_value) { return { current.bound, current.path }; }
  }

  return tsp::Solution(0, std::vector<tsp::NodeId>());
}