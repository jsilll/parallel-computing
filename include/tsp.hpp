#pragma once

#include <vector>
#include <cstdint>

namespace tsp
{
    typedef std::uint32_t NodeId;

    /// @brief Structure to represent an edge
    struct Edge
    {
        /// @brief Node to which the edge is connected
        NodeId to;
        /// @brief Weight of the edge
        double cost;

        /// @brief Constructor for the Edge structure
        /// @param to Node to which the edge is connected
        /// @param weight Weight of the edge
        Edge(std::uint32_t to, double cost) noexcept : to(to), cost(cost) {}
    };

    /// @brief Structure to represent a solution
    struct Solution
    {
        /// @brief Cost of the path
        double cost;
        /// @brief Path
        std::vector<NodeId> path;

        /// @brief Constructor for the Solution structure
        /// @param cost Cost of the path
        /// @param path Path
        Solution(double cost, std::vector<NodeId> &&path) noexcept : cost(cost), path(std::move(path)) {}
    };

    /// @brief Class to solve the TSP problem
    class Solver
    {
    private:
        /// @brief Graph representation
        std::vector<std::vector<Edge>> _g;

    public:
        /// @brief Constructor for the TSPSolver class
        /// @param g Graph representation
        Solver(std::vector<std::vector<Edge>> &&g) noexcept : _g(std::move(g)) {}

        /// @brief Solve the TSP problem
        /// @param max_value Maximum value of the path
        /// @return The length of the shortest path
        Solution Solve(double max_value) noexcept { return Solution(1, {1, 2, 3, 4, 5}); }
    };
} // namespace tsp
