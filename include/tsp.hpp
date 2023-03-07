#pragma once

#include <bitset>
#include <cstdint>
#include <iostream>
#include <limits>
#include <list>
#include <vector>

#define MAX_CITIES 32

namespace tsp {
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
  double cost;
  /// @brief The optimal path
  std::vector<NodeId> path;

  /// @brief Constructor for the Solution structure
  /// @param c cost of the path
  /// @param p Path
  Solution(const double c, std::vector<NodeId> &&p) noexcept : cost(c), path(std::move(p)) {}
};

/// @brief Class to solve the TSP problem
class Solver
{
private:
  /// @brief Structure to represent an entry in the queue
  struct QueueEntry
  {
    /// @brief Lower bound of the path
    double bound{};
    /// @brief Cost of the path
    double cost{};
    /// @brief The path
    std::vector<NodeId> path{};
    /// @brief Set of visited nodes
    std::bitset<MAX_CITIES> visited{};

    /// @brief Default constructor for the QueueEntry structure
    QueueEntry() noexcept = default;

    /// @brief Constructor for the QueueEntry structure
    /// @param b Lower bound of the path
    /// @param c Cost of the path
    /// @param p The path
    /// @param v Set of visited nodes
    QueueEntry(const double b, const double w, std::vector<NodeId> &&p, std::bitset<MAX_CITIES> v) noexcept
      : bound(b), cost(w), path(std::move(p)), visited(v)
    {}

    /// @brief Overload of the operator< to compare two QueueEntry structures
    /// @param other The other QueueEntry structure
    /// @return True if the bound of this structure is less than the bound of the other structure
    [[nodiscard]] constexpr auto operator<(const QueueEntry &other) const noexcept
    {
      if (bound == other.bound) {
        return path.back() < other.path.back();
      } else {
        return bound < other.bound;
      }
    }

    /// @brief Overload of the operator> to compare two QueueEntry structures
    /// @param other The other QueueEntry structure
    /// @return True if the bound of this structure is greater than the bound of the other structure
    [[nodiscard]] constexpr auto operator>(const QueueEntry &other) const noexcept
    {
      if (bound == other.bound) {
        return path.back() > other.path.back();
      } else {
        return bound > other.bound;
      }
    }

    /// @brief Structure to print a QueueEntry
    struct [[maybe_unused]] Printer
    {
      /// @brief Overload of the operator() to print a QueueEntry structure
      /// @param entry The QueueEntry structure to print
      void operator()(const tsp::Solver::QueueEntry &entry) const noexcept
      {
        std::cout << "Bound: " << entry.bound << '\n';
        std::cout << "Cost: " << entry.cost << '\n';
        std::cout << "Path: ";
        for (const auto &node : entry.path) { std::cout << node << ' '; }
        std::cout << '\n';
      }
    };
  };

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

  /// @brief Adjacency list representation
  AdjacencyList _adj;
  /// @brief Graph representation
  GraphMatrix _matrix;

  /// @brief Initial lower bound
  double _lower_bound{ 0 };
  /// @brief Vector of minimum edges
  std::vector<std::pair<double, double>> _mins;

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
      for (auto &edge : _adj[i]) { _matrix[i][edge.to] = edge.cost; }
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
};
}// namespace tsp
