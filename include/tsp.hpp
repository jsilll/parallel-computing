#pragma once

#include <cstdint>
#include <iostream>
#include <limits>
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
  std::vector<NodeId> path;

  /// @brief Constructor for the Solution structure
  /// @param w Weight of the path
  /// @param p Path
  Solution(double w, std::vector<NodeId> &&p) noexcept : weight(w), path(std::move(p)) {}
};

/// @brief Class to solve the TSP problem
class Solver
{
private:
  /// @brief Structure to represent an entry in the queue
  struct QueueEntry
  {
    /// @brief Lower bound of the path
    double bound;
    /// @brief Cost of the path
    double weight;
    /// @brief The path
    std::vector<NodeId> path;

    /// @brief Constructor for the QueueEntry structure
    /// @param b Lower bound of the path
    /// @param w Cost of the path
    /// @param p Path
    QueueEntry(double b, double w, std::vector<NodeId> &&p) noexcept
      : bound(b), weight(w), path(std::move(p))
    {}

    /// @brief Overload of the operator< to compare two QueueEntry structures
    /// @param other The other QueueEntry structure
    /// @return True if the current structure is less than the other one, false otherwise
    bool operator<(const QueueEntry &other) const noexcept { return bound > other.bound; }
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
    : _adj(std::move(adj)), _matrix(adj.size(), std::vector<double>(adj.size(), std::numeric_limits<double>::max())),
      _mins(_matrix.size())
  {
    // Fill the matrix
    for (std::size_t i = 0; i < _matrix.size(); ++i) {
      for (auto &j : _adj[i]) { _matrix[i][j.to] = j.weight; }
    }

    // Compute the lower bound
    for (std::size_t i = 0; i < _matrix.size(); ++i) {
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
  /// @param max_value Maximum value of the path
  /// @return The length of the shortest path
  [[nodiscard]] Solution Solve(double max_value) const noexcept;
};
}// namespace tsp
