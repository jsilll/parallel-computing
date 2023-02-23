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
  /// @param c Weight of the edge
  Edge(NodeId t, double w) noexcept : to(t), weight(w) {}
};

/// @brief Structure to represent a solution
struct Solution
{
  /// @brief Cost of the path
  double weight;
  /// @brief The optimal path
  std::vector<NodeId> path;

  /// @brief Constructor for the Solution structure
  /// @param cost Cost of the path
  /// @param path Path
  Solution(double w, std::vector<NodeId> &&p) noexcept : weight(w), path(std::move(p)) {}
};

/// @brief Class to solve the TSP problem
class Solver
{
private:
  /// @brief Initial lower bound
  double _lower_bound{ 0 };
  /// @brief Graph representation
  std::vector<std::vector<Edge>> _graph;
  /// @brief Vector of minimum edges
  std::vector<std::pair<double, double>> _mins;

public:
  /// @brief Constructor for the TSPSolver class
  /// @param g Graph representation
  explicit Solver(std::vector<std::vector<Edge>> &&g) noexcept : _graph(std::move(g)), _mins(_graph.size())
  {
    // Compute the lower bound
    for (std::size_t i = 0; i < _graph.size(); ++i) {
      double min = std::numeric_limits<double>::max();
      double second_min = std::numeric_limits<double>::max();

      // Find the minimum and second minimum edge for each node
      for (auto &j : _graph[i]) {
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
