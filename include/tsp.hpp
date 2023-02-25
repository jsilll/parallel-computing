#pragma once

#include <cstdint>
#include <iostream>
#include <limits>
#include <list>
#include <unordered_set>
#include <vector>

namespace tsp {
/// @brief Type to represent a node id
typedef std::size_t NodeId;

/// @brief Structure to represent an edge
struct Edge
{
  /// @brief Node to which the edge is connected
  NodeId to;
  /// @brief Weight of the edge
  double weight;

  /// @brief Constructor for the Edge structure
  /// @param t Node to which the edge is connected
  /// @param w Weight of the edge
  constexpr Edge(const NodeId t, const double w) noexcept : to(t), weight(w) {}
};

/// @brief Type to represent an adjacency list
typedef std::vector<std::vector<Edge>> AdjacencyList;

/// @brief Type to represent a graph matrix
typedef std::vector<std::vector<double>> GraphMatrix;

/// @brief Structure to represent a solution
struct Solution
{
  /// @brief Cost of the path
  double weight;
  /// @brief The optimal path
  std::list<NodeId> path;

  /// @brief Constructor for the Solution structure
  /// @param w Weight of the path
  /// @param p Path
  Solution(const double w, std::list<NodeId> &&p) noexcept : weight(w), path(std::move(p)) {}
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
    double weight{};
    /// @brief The path
    std::list<NodeId> path{};
    /// @brief Set of visited nodes
    std::unordered_set<NodeId> visited{};

    /// @brief Default constructor for the QueueEntry structure
    QueueEntry() noexcept = default;

    /// @brief Constructor for the QueueEntry structure
    /// @param b Lower bound of the path
    /// @param w Cost of the path
    /// @param p The path
    /// @param v Set of visited nodes
    QueueEntry(const double b, const double w, std::list<NodeId> &&p, std::unordered_set<NodeId> &&v) noexcept
      : bound(b), weight(w), path(std::move(p)), visited(std::move(v))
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
  };

  /// @brief Compute the average cost of the edge between two nodes
  /// @param f First node
  /// @param t Second node
  /// @return The average cost of the edge between the two nodes
  [[nodiscard]] constexpr auto AvgCost(const NodeId f, const NodeId t) const noexcept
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
      for (auto &j : _adj[i]) { _matrix[i][j.to] = j.weight; }
    }

    // Compute the lower bound
    for (std::size_t i = 0; i < _adj.size(); ++i) {
      double min = std::numeric_limits<double>::infinity();
      double second_min = std::numeric_limits<double>::infinity();

      // Find the minimum and second minimum edge for each node
      for (auto &j : _adj[i]) {
        if (j.weight < min) {
          second_min = min;
          min = j.weight;
        } else if (j.weight < second_min) {
          second_min = j.weight;
        }
      }

      // Store the minimum and second minimum
      _mins[i] = { min, second_min };

      // Add the minimum and second minimum to the lower bound
      _lower_bound += min + second_min;
    }

    // Divide the lower bound by two because we add each edge twice
    _lower_bound /= 2;
  }

  /// @brief Solve the TSP problem
  /// @param max Maximum weight of the path
  /// @return The length of the shortest path
  [[nodiscard]] Solution Solve(double max) const noexcept;
};
}// namespace tsp
