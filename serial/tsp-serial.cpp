#include <queue.hpp>
#include <tsp.hpp>

tsp::Solution tsp::Solver::Solve([[maybe_unused]] double max_value) const noexcept { return { 0, std::vector<tsp::NodeId>() }; }