#include <tsp.hpp>

tsp::Solution tsp::Solver::Solve([[maybe_unused]] double max) const noexcept { return { 0, _lower_bound, {} }; };