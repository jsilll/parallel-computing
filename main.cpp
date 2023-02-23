/**
 * @file main.cpp
 * @brief Main file for the TSP problem

 * Usage: tsp <file> <max-value>
*/

#include <fstream>
#include <iostream>

#include <tsp.hpp>

std::vector<std::vector<tsp::Edge>> ParseInput(std::ifstream &f)
{
    // Read the number of vertices and edges
    uint32_t vertices, edges;
    f >> vertices >> edges;

    // Create the graph
    std::vector<std::vector<tsp::Edge>> g(vertices);
    for (int i = 0; i < edges; ++i)
    {
        uint32_t from, to;
        double weight;
        f >> from >> to >> weight;
        g[from].push_back(tsp::Edge(to, weight));
        g[to].push_back(tsp::Edge(from, weight));
    }

    // Return the graph with move semantics
    return g;
}

int main(int argc, char *argv[])
{
    // Check the number of arguments
    if (argc < 3)
    {
        std::cerr << "Usage: tsp <file> <max-value>\n";
        return 1;
    }

    // Parse the maximum value
    double max_value = std::stod(argv[2]);
    if (max_value <= 0)
    {
        std::cerr << "Invalid max value: " << max_value << '\n';
        return 1;
    }

    // Open the file
    std::ifstream f(argv[1]);

    // Check if the file was opened
    if (!f.is_open())
    {
        std::cerr << "File '" << argv[1] << "' not found\n";
        return 1;
    }

    // Parse the input
    auto g = ParseInput(f);

    // Close the file
    f.close();

    // Initialize the solver
    tsp::Solver solver(std::move(g));

    // Solve the problem
    const auto solution = solver.Solve(max_value);

    // Print the solution
    std::cout << solution.cost << "\n";
    for (const auto &node : solution.path)
    {
        std::cout << node << ' ';
    }
    std::cout << "\n";
}