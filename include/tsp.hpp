#pragma once

#include <cstdint>
#include <limits>
#include <list>
#include <unordered_set>
#include <vector>
#include <iostream>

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
  Edge(NodeId t, double w) noexcept : to(t), weight(w) {}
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
  Solution(double w, std::list<NodeId> &&p) noexcept : weight(w), path(std::move(p)) {}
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

    /// @brief Constructor for the QueueEntry structure using a path
    /// @param b Lower bound of the path
    /// @param w Cost of the path
    /// @param p Path
    QueueEntry(double b, double w, std::list<NodeId> &&p) noexcept
      : bound(b), weight(w), path(std::move(p)), visited(p.begin(), p.end())
    {}

    /// @brief Constructor for the QueueEntry structure using a path and a set of visited nodes
    /// @param b Lower bound of the path
    /// @param w Cost of the path
    /// @param p Path
    /// @param v Set of visited nodes
    QueueEntry(double b, double w, std::list<NodeId> &&p, std::unordered_set<NodeId> &&v) noexcept
      : bound(b), weight(w), path(std::move(p)), visited(std::move(v))
    {}

    /// @brief Compare two QueueEntry structures
    /// @param other The other QueueEntry structure
    /// @return The result of the comparison
    std::partial_ordering operator<=>(const QueueEntry &other) const noexcept { return bound <=> other.bound; }
  };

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
    : _adj(std::move(adj)), _matrix(_adj.size(), std::vector<double>(_adj.size(), std::numeric_limits<double>::max())),
      _mins(_matrix.size())
  {
    // Fill the matrix
    for (std::size_t i = 0; i < _matrix.size(); ++i) {
      for (auto &j : _adj[i]) { _matrix[i][j.to] = j.weight; }
    }

    // Compute the lower bound
    for (std::size_t i = 0; i < _adj.size(); ++i) {
      double min = std::numeric_limits<double>::max();
      double second_min = std::numeric_limits<double>::max();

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
  /// @param max_weight Maximum value of the path
  /// @return The length of the shortest path
  [[nodiscard]] Solution Solve(double max_weight) const noexcept;
};
}// namespace tsp
