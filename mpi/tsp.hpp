#pragma once

#include <bitset>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <list>
#include <shared_mutex>
#include <vector>

namespace tsp {

/// @brief Maximum number of nodes in the graph
constexpr std::size_t kMaxNodes = 64;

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

  /// @brief Constructor for the Solution structure
  /// @param buffer Bytes of the Solution structure
  Solution(const std::vector<std::byte> &buffer) noexcept
  {
    std::memcpy(&cost, buffer.data(), sizeof(cost));
    std::memcpy(&hash, buffer.data() + sizeof(cost), sizeof(hash));

    std::size_t offset = sizeof(cost) + sizeof(hash);
    std::size_t path_size_bytes = buffer.size() - offset;

    path.resize(path_size_bytes / sizeof(NodeId));
    std::memcpy(path.data(), buffer.data() + offset, path_size_bytes);
  }

  // Copy constructor
  Solution(const Solution &other) noexcept = default;

  /// @brief Overload of the operator== to compare two Solution structures
  /// @param other The other Solution structure
  /// @return True if both Solution structures are equal
  [[nodiscard]] constexpr auto operator==(const Solution &other) const noexcept { return hash == other.hash; }

  /// @brief Overload of the operator!= to compare two Solution structures
  /// @param other The other Solution structure
  /// @return True if the Solution structures are not equal
  [[nodiscard]] constexpr auto operator!=(const Solution &other) const noexcept { return hash != other.hash; }

  /// @brief Serialize the Solution structure
  /// @return Bytes of the Solution structure
  [[nodiscard]] std::vector<std::byte> Serialize() const noexcept
  {
    std::vector<std::byte> buffer(sizeof(cost) + sizeof(hash) + sizeof(NodeId) * path.size());
    std::memcpy(buffer.data(), &cost, sizeof(cost));
    std::memcpy(buffer.data() + sizeof(cost), &hash, sizeof(hash));
    std::memcpy(buffer.data() + sizeof(cost) + sizeof(hash), path.data(), sizeof(NodeId) * path.size());
    return buffer;
  }

#ifdef DEBUG
  /// @brief Overload of the operator<< to print the Solution structure
  /// @param os Output stream
  /// @param solution The Solution structure
  /// @return The output stream
  friend std::ostream &operator<<(std::ostream &os, const Solution &solution) noexcept
  {
    os << "Cost: " << solution.cost << std::endl;
    os << "Hash: " << solution.hash << std::endl;
    os << "Path: ";
    for (const auto &node : solution.path) { os << node << " "; }
    os << std::endl;
    return os;
  }
#endif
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

  /// @brief Constructor for the PartialSolution structure
  /// @param buffer Buffer with the serialized PartialSolution structure
  PartialSolution(const std::vector<std::byte> &buffer) noexcept
  {
    std::memcpy(&bound, buffer.data(), sizeof(bound));
    std::memcpy(&cost, buffer.data() + sizeof(bound), sizeof(cost));
    std::memcpy(&visited, buffer.data() + sizeof(bound) + sizeof(cost), sizeof(visited));

    std::size_t offset = sizeof(bound) + sizeof(cost) + sizeof(visited);
    std::size_t path_size_bytes = (buffer.size() - offset);

    path.resize(path_size_bytes / sizeof(NodeId));
    std::memcpy(path.data(), buffer.data() + offset, path_size_bytes);
  }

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

  /// @brief Serialize the PartialSolution structure
  /// @return Bytes of the PartialSolution structure
  [[nodiscard]] std::vector<std::byte> Serialize() const noexcept
  {
    std::vector<std::byte> buffer;
    buffer.reserve(sizeof(bound) + sizeof(cost) + sizeof(visited) + path.size() * sizeof(NodeId));
    buffer.insert(
      buffer.end(), reinterpret_cast<const std::byte *>(&bound), reinterpret_cast<const std::byte *>(&bound + 1));
    buffer.insert(
      buffer.end(), reinterpret_cast<const std::byte *>(&cost), reinterpret_cast<const std::byte *>(&cost + 1));
    buffer.insert(
      buffer.end(), reinterpret_cast<const std::byte *>(&visited), reinterpret_cast<const std::byte *>(&visited + 1));
    buffer.insert(buffer.end(),
      reinterpret_cast<const std::byte *>(path.data()),
      reinterpret_cast<const std::byte *>(path.data() + path.size()));
    return buffer;
  }

#ifdef DEBUG
  /// @brief Overload of the operator<< to print a PartialSolution structure
  /// @param os The output stream
  /// @param entry The PartialSolution structure to print
  /// @return The output stream
  friend std::ostream &operator<<(std::ostream &os, const PartialSolution &entry)
  {
    os << "Bound: " << entry.bound << '\n';
    os << "Cost: " << entry.cost << '\n';
    os << "Path: ";
    for (const auto &node : entry.path) { os << node << ' '; }
    os << '\n';
    return os;
  }

  /// @brief Structure to print a PartialSolution structure
  struct [[maybe_unused]] Printer
  {
    /// @brief Overload of the operator() to print a PartialSolution structure
    /// @param entry The PartialSolution structure to print
    void operator()(const PartialSolution &entry) const noexcept { std::cout << entry; }
  };
#endif
};

/// @brief Class to solve the TSP problem
class Solver
{
public:
  /// @brief Structure to represent the shared solution
  struct SharedSolution
  {
    /// @brief The solution
    Solution solution{};
    /// @brief Condition variable to notify when the solution is updated
    std::condition_variable cv{};
    /// @brief Mutex to protect the condition variable
    mutable std::mutex cv_mutex{};
    /// @brief Mutex to protect the solution
    mutable std::shared_mutex mutex{};
  };

private:
  /// @brief Adjacency list representation
  AdjacencyList _adj;
  /// @brief Graph representation
  GraphMatrix _matrix;
  /// @brief The shared solution
  SharedSolution _shared_solution;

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

    _shared_solution.solution = { std::numeric_limits<double>::infinity(), {} };
  }

  /// @brief Returns the size of the graph
  /// @return The size of the graph
  [[nodiscard]] auto size() const noexcept { return _adj.size(); }

  /// @brief Returns the lower bound
  /// @return The lower bound
  [[nodiscard]] auto lower_bound() const noexcept { return _lower_bound; }

  /// @brief Returns the condition variable to the shared solution
  /// @return The condition variable to the shared solution
  [[nodiscard]] auto &ssol_cv() noexcept { return _shared_solution.cv; }

  /// @brief Returns the mutex to the shared solution
  /// @return The mutex to the shared solution
  [[nodiscard]] auto &ssol_mutex() noexcept { return _shared_solution.cv_mutex; }

  /// @brief Reads the solution
  /// @return The solution
  Solution ReadSSol() noexcept
  {
    std::shared_lock<std::shared_mutex> lock(_shared_solution.mutex);
    return _shared_solution.solution;
  }

  /// @brief Updates the solution if it is better and notifies all the threads
  /// @param nsolution The solution
  /// @param notify If true, notify all the threads
  void UpdateSSol(const Solution &nsolution, const bool notify = true) noexcept
  {
    std::unique_lock<std::shared_mutex> lock(_shared_solution.mutex);
    if (IsBetter(nsolution, _shared_solution.solution)) {
      _shared_solution.solution = nsolution;
      if (notify) { _shared_solution.cv.notify_all(); }
    }
  }

  /// @brief Updates the solution if it is better and notifies all the threads
  /// @param nsolution The solution
  /// @param notify If true, notify all the threads
  void UpdateSSol(Solution &&nsolution, const bool notify = true) noexcept
  {
    std::unique_lock<std::shared_mutex> lock(_shared_solution.mutex);
    if (IsBetter(nsolution, _shared_solution.solution)) {
      _shared_solution.solution = std::move(nsolution);
      if (notify) { _shared_solution.cv.notify_all(); }
    }
  }

  /// @brief Updates the solution if it is better and notifies all the threads
  /// @param nsolution The solution
  /// @param notify If true, notify all the threads
  /// @return The updated solution
  Solution UpdateSSolAndReturn(const Solution &nsolution, const bool notify = true) noexcept
  {
    std::unique_lock<std::shared_mutex> lock(_shared_solution.mutex);
    if (IsBetter(nsolution, _shared_solution.solution)) {
      _shared_solution.solution = nsolution;
      if (notify) { _shared_solution.cv.notify_all(); }
    }
    return _shared_solution.solution;
  }

  /// @brief Updates the solution if it is better and notifies all the threads
  /// @param nsolution The solution
  /// @param notify If true, notify all the threads
  /// @return The updated solution
  Solution UpdateSSolAndReturn(Solution &&nsolution, const bool notify = true) noexcept
  {
    std::unique_lock<std::shared_mutex> lock(_shared_solution.mutex);
    if (IsBetter(nsolution, _shared_solution.solution)) {
      _shared_solution.solution = std::move(nsolution);
      if (notify) { _shared_solution.cv.notify_all(); }
    }
    return _shared_solution.solution;
  }

  /// @brief Solve the TSP problem
  /// @param max Maximum cost of the path
  /// @param partial Partial solution
  /// @return The length of the shortest path
  [[nodiscard]] Solution Solve(double max, const PartialSolution &partial) noexcept;

  /// @brief Divide the problem into subproblems
  /// @param max Maximum cost of the path
  /// @param partial Partial solution
  /// @param min_size Minimum size of the subproblems
  /// @param also_max Whether to also consider min_size as the maximum size of the subproblems
  /// @return The subproblems
  /// @note The current solution after the initial exploration is written to the solution parameter
  [[nodiscard]] std::vector<PartialSolution>
    Divide(double max, const PartialSolution &partial, std::size_t min_size, bool also_max = false) noexcept;

  /// @brief Returns whether the first solution is better than the second one
  /// @param s1 First solution
  /// @param s2 Second solution
  /// @return True if the first solution is better than the second one
  /// @note This function is meant to be used for comparing solutions out of order
  [[nodiscard]] bool IsBetter(const Solution &s1, const Solution &s2) const noexcept
  {
    // If they are the same solution, s1 is not better
    if (s1 == s2) { return false; }

    // Prefer the one that is more complete
    if (s1.path.size() != s2.path.size()) { return s1.path.size() > s2.path.size(); }

    // Prefer the one that is cheaper
    if (s1.cost != s2.cost) { return s1.cost < s2.cost; }

    // Simulate all priority queue comparisons
    // to see which one is assigned as the best solution first
    int idx1{ 0 }, idx2{ 0 };
    auto b1 = _lower_bound, b2 = _lower_bound;
    const auto max = static_cast<int>(s1.path.size()) - 1;
    while (true) {
      bool s1_better{ false };
      if (b1 != b2) {
        if (b1 < b2) { s1_better = true; }
      } else {
        if (s1.path[idx1] != s2.path[idx2]) {
          if (s1.path[idx1] < s2.path[idx2]) { s1_better = true; }
        }
      }

      if (s1_better) {
        b1 += _matrix[s1.path[idx1]][s1.path[idx1 + 1]] - AvgCost(s1.path[idx1], s1.path[idx1 + 1]);
        if (++idx1 == max) { break; }
      } else {
        b2 += _matrix[s2.path[idx2]][s2.path[idx2 + 1]] - AvgCost(s2.path[idx2], s2.path[idx2 + 1]);
        if (++idx2 == max) { break; }
      }
    }

    return idx1 == max;
  }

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
