#pragma once

#include <vector>
#include <cstdint>
#include <iostream>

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
        std::vector<std::pair<double,double>> mins;
        double initial_lower_bound;

    public:
        /// @brief Constructor for the TSPSolver class
        /// @param g Graph representation
        Solver(std::vector<std::vector<Edge>> &&g) noexcept : _g(std::move(g)), mins(_g.size()) {
            //iterate through all nodes
            double sum = 0;

            // print graph
            for (std::size_t i = 0; i < _g.size(); ++i) {
                std::cout << "Node: " << i << std::endl;
                for (std::size_t j = 0; j < _g[i].size(); ++j) {
                    std::cout << "To: " << _g[i][j].to << " Cost: " << _g[i][j].cost << std::endl;
                }
            }
            for (std::size_t i = 0; i < _g.size(); ++i) {
                double min =10000 ;
                double second_min = 1000;
                //iterate through all edges
                for (std::size_t j = 0; j < _g[i].size(); ++j) {
                    std::cout << "Cost: " << _g[i][j].cost << std::endl;
                    if (_g[i][j].cost < min) {
                        second_min = min;
                        min = _g[i][j].cost;
                    }
                    else if (_g[i][j].cost < second_min) {
                        second_min = _g[i][j].cost;
                    }
                }
                sum += min + second_min;
                mins[i] = std::make_pair(min, second_min);
                std::cout << "Min: " << min << " Second Min: " << second_min << std::endl;
            }

            initial_lower_bound = sum / 2;
            std::cout << "Lower Bound" << this->initial_lower_bound << std::endl;
        }

        /// @brief Solve the TSP problem
        /// @param max_value Maximum value of the path
        /// @return The length of the shortest path
        Solution Solve(double max_value) noexcept;
    };
} // namespace tsp
