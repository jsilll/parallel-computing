#include <tsp.hpp>

#include <queue.hpp>

namespace tsp {
/// @brief Structure to represent a partial solution in the branch and bound algorithm
struct PartialSolution 
{
  /// @brief Lower bound of the path
  double bound{};
  /// @brief Cost of the path
  double cost{};
  /// @brief The path
  std::vector<NodeId> path{};
  /// @brief Set of visited nodes
  std::bitset<kMaxNodes> visited{};

  /// @brief Default constructor for the PartialSolution structure
  PartialSolution() noexcept = default;

  /// @brief Constructor for the PartialSolution structure
  /// @param b Lower bound of the path
  /// @param c Cost of the path
  /// @param p The path
  /// @param v Set of visited nodes
  PartialSolution(const double b, const double w, std::vector<NodeId> &&p, std::bitset<kMaxNodes> v) noexcept
    : bound(b), cost(w), path(std::move(p)), visited(v)
  {}

  /// @brief Overload of the operator> to compare two PartialSolution structures
  /// @param other The other PartialSolution structure
  /// @return True if the bound of this structure is greater than the bound of the other structure
  [[nodiscard]] constexpr auto operator>(const PartialSolution &other) const noexcept
  {
    if (bound == other.bound) {
      return path.back() > other.path.back();
    } else {
      return bound > other.bound;
    }
  }

#ifdef DEBUG
  /// @brief Structure to print a PartialSolution structure 
  struct [[maybe_unused]] Printer
  {
    /// @brief Overload of the operator() to print a PartialSolution structure
    /// @param entry The PartialSolution structure to print
    void operator()(const Solver::PartialSolution &entry) const noexcept
    {
      std::cout << "Bound: " << entry.bound << '\n';
      std::cout << "Cost: " << entry.cost << '\n';
      std::cout << "Path: ";
      for (const auto &node : entry.path) { std::cout << node << ' '; }
      std::cout << '\n';
    }
  };
#endif
};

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