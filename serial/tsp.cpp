#include <tsp.hpp>
#include <queue.hpp>

tsp::Solution tsp::Solver::Solve(double max_value) noexcept
{
    return tsp::Solution(0, std::vector<tsp::NodeId>());
}