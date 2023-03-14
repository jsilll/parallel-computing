#pragma once

#include <bitset>
#include <cstdint>
#include <iostream>
#include <limits>
#include <list>
#include <vector>

namespace tsp {

/// @brief Maximum number of nodes in the graph
constexpr std::size_t kMaxNodes = 32;

/// @brief Type to represent a node id
using NodeId = std::uint_fast16_t;

/// @brief Structure to represent an edge
struct Edge
{
  /// @brief Node to which the edge is connected
  NodeId to;
  /// @brief cost of the edge
  double cost;

  /// @brief Constructor for the Edge structure
  /// @param t Node to which the edge is connected
  /// @param w cost of the edge
  constexpr Edge(const NodeId t, const double w) noexcept : to(t), cost(w) {}
};

/// @brief Type to represent an adjacency list
using AdjacencyList = std::vector<std::vector<Edge>>;

/// @brief Type to represent a graph matrix
using GraphMatrix = std::vector<std::vector<double>>;

/// @brief Structure to represent a solution
struct Solution
{
  /// @brief Cost of the path
  double cost{};
  /// @brief Hash of the path
  std::uint64_t hash{ 0 };
  /// @brief The optimal path
  std::vector<NodeId> path{};

  /// @brief Default constructor for the Solution structure
  Solution() noexcept = default;

  /// @brief Constructor for the Solution structure
  /// @param c cost of the path
  /// @param p Path
  Solution(const double c, std::vector<NodeId> &&p) noexcept : cost(c), path(std::move(p))
  {
    for (const auto &node : path) { hash = (hash << 1) ^ node; }
  }

  /// @brief Overload of the operator== to compare two Solution structures
  /// @param other The other Solution structure
  /// @return True if both Solution structures are equal
  [[nodiscard]] constexpr auto operator==(const Solution &other) const noexcept { return hash == other.hash; }

  /// @brief Overload of the operator!= to compare two Solution structures
  /// @param other The other Solution structure
  /// @return True if the Solution structures are not equal
  [[nodiscard]] constexpr auto operator!=(const Solution &other) const noexcept { return hash != other.hash; }
};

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
    void operator()(const PartialSolution &entry) const noexcept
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

/// @brief Class to solve the TSP problem
class Solver
{
private:
  /// @brief Adjacency list representation
  AdjacencyList _adj;
  /// @brief Graph representation
  GraphMatrix _matrix;

  /// @brief Initial lower bound
  double _lower_bound{ 0 };
  /// @brief Vector of minimum edges
  std::vector<std::pair<double, double>> _mins;

  /// @brief Compute the average cost of the edge between two nodes
  /// @param f First node
  /// @param t Second node
  /// @return The average cost of the edge between the two nodes
  [[nodiscard]] auto AvgCost(const NodeId f, const NodeId t) const noexcept
  {
    const auto cf = _matrix[f][t] >= _mins[f].second ? _mins[f].second : _mins[f].first;
    const auto ct = _matrix[f][t] >= _mins[t].second ? _mins[t].second : _mins[t].first;
    return (cf + ct) / 2;
  }

  /// @brief Returns whether the first solution is better than the second one
  /// @param s1 First solution
  /// @param s2 Second solution
  /// @return True if the first solution is better than the second one
  /// @note This function is meant to be used for comparing solutions out of order
  [[nodiscard]] auto IsBetter(const Solution &s1, const Solution &s2) const noexcept
  {
    // If they are the same solution, s1 is not better
    if (s1 == s2) { return false; }

    // If s1 is empty, s2 is certainly better or equal
    if (s1.path.empty()) { return false; }

    // Prefer the one that is more complete
    if (s1.path.size() != s2.path.size()) { return s1.path.size() > s2.path.size(); }

    // Prefer the one that is cheaper
    if (s1.cost != s2.cost) { return s1.cost < s2.cost; }

    // Simulate all priority queue comparisons
    // to see which one is assigned as the best solution first
    int idx1{ 0 }, idx2{ 0 };
    const auto max = static_cast<int>(s1.path.size()) - 1;
    auto b1 = _lower_bound + _matrix[s1.path[idx1]][s1.path[idx1 + 1]] - AvgCost(s1.path[idx1], s1.path[idx1 + 1]);
    auto b2 = _lower_bound + _matrix[s2.path[idx2]][s2.path[idx2 + 1]] - AvgCost(s2.path[idx2], s2.path[idx2 + 1]);
    while (true) {
      bool s1_better{ false };
      if (b1 != b2) {
        if (b1 < b2) { s1_better = true; }
      } else {
        if (s1.path[idx1] != s2.path[idx2]) {
          if (s1.path[idx1] < s2.path[idx2]) { s1_better = true; }
        }
      }

#ifdef DEBUG
      if (s1.hash == 208208958 and s2.hash == 10597322) {
        std::cerr << "idx1: " << idx1 << ", idx2: " << idx2 << '\n';
        std::cerr << "node1: " << s1.path[idx1] << ", node2: " << s2.path[idx2] << '\n';
        std::cerr << "b1: " << b1 << ", b2: " << b2 << '\n';
        std::cerr << "s1_better: " << s1_better << '\n';
      }
#endif

      if (s1_better) {
        ++idx1;
        if (idx1 == max) { break; }
        b1 += _matrix[s1.path[idx1]][s1.path[idx1 + 1]] - AvgCost(s1.path[idx1], s1.path[idx1 + 1]);
      } else {
        ++idx2;
        if (idx2 == max) { break; }
        b2 += _matrix[s2.path[idx2]][s2.path[idx2 + 1]] - AvgCost(s2.path[idx2], s2.path[idx2 + 1]);
      }
    }

    return idx1 == max;
  }

public:
  /// @brief Constructor for the TSPSolver class
  /// @param g Graph representation
  explicit Solver(AdjacencyList &&adj) noexcept
    : _adj(std::move(adj)),
      _matrix(_adj.size(), std::vector<double>(_adj.size(), std::numeric_limits<double>::infinity())),
      _mins(_matrix.size())
  {
    // Fill the matrix
    for (std::size_t i = 0; i < _adj.size(); ++i) {
      for (auto &edge : _adj[i]) {
        _matrix[i][edge.to] = edge.cost;
        _matrix[edge.to][i] = edge.cost;
      }
    }

    // Compute the lower bound
    for (std::size_t i = 0; i < _adj.size(); ++i) {
      double min1 = std::numeric_limits<double>::infinity();
      double min2 = std::numeric_limits<double>::infinity();

      // Find the minimum and second minimum edge for each node
      for (auto &j : _adj[i]) {
        if (j.cost < min1) {
          min2 = min1;
          min1 = j.cost;
        } else if (j.cost < min2) {
          min2 = j.cost;
        }
      }

      // Store the minimum and second minimum
      _mins[i] = { min1, min2 };

      // Add the minimum and second minimum to the lower bound
      _lower_bound += min1 + min2;
    }

    // Divide the lower bound by two because we add each edge twice
    _lower_bound /= 2;
  }

  /// @brief Solve the TSP problem
  /// @param max Maximum cost of the path
  /// @return The length of the shortest path
  [[nodiscard]] Solution Solve(double max) const noexcept;

#ifdef DEBUG
  /// @brief Solve the TSP problem
  /// @param os Output stream
  /// @param s TSPSolver class
  /// @return The output stream
  friend std::ostream &operator<<(std::ostream &os, const Solver &s) noexcept
  {
    // Print the adjacency list
    os << "Adjacency List:" << std::endl;
    for (std::size_t i = 0; i < s._adj.size(); ++i) {
      os << i << ": ";
      for (const auto &j : s._adj[i]) { os << j.to << "(" << j.cost << ") "; }
      os << "\n";
    }

    // Print the graph matrix
    os << "Graph Matrix:"
       << "\n";
    for (const auto &row : s._matrix) {
      for (const auto &cost : row) { os << cost << " "; }
      os << "\n";
    }

    // Print the lower bound
    std::cout << "Lower Bound: " << s._lower_bound << "\n";

    // Print the _mins vector
    os << "Mins:" << std::endl;
    for (const auto &[min, second_min] : s._mins) { os << min << " " << second_min << "\n"; }

    return os;
  }
#endif
};
}// namespace tsp
