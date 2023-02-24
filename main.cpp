#include <fstream>
#include <iostream>

#include <tsp.hpp>

/// @brief Parses the input file
/// @param f The input file
/// @return The graph as a adjacency list
std::vector<std::vector<tsp::Edge>> ParseInput(std::ifstream &f)
{
  // Read the number of vertices and edges
  std::size_t vertices, edges;
  f >> vertices >> edges;

  // Create the graph
  std::vector<std::vector<tsp::Edge>> g(vertices);
  for (std::size_t i = 0; i < edges; ++i) {
    double weight;
    std::size_t from, to;
    f >> from >> to >> weight;
    g[from].emplace_back(to, weight);
    g[to].emplace_back(from, weight);
  }

  // Return the graph with move semantics
  return g;
}

int main(int argc, char *argv[])
{
  // Check the number of arguments
  if (argc < 3) {
    std::cerr << "Usage: tsp <file> <max-value>\n";
    return 1;
  }

  // Parse the maximum value
  double max_value = std::stod(argv[2]);
  if (max_value <= 0) {
    std::cerr << "Invalid max value: " << max_value << '\n';
    return 1;
  }

  // Open the file
  std::ifstream f(argv[1]);

  // Check if the file was opened
  if (!f.is_open()) {
    std::cerr << "File '" << argv[1] << "' not found\n";
    return 1;
  }

  // Parse the input
  auto g = ParseInput(f);

  // Close the file
  f.close();

  // Initialize the solver
  const auto solver = tsp::Solver(std::move(g));

  // Solve the problem
  const auto solution = solver.Solve(max_value);

  // Print the solution
  if (solution.path.empty()) {
    std::cout << "No solution found\n";
    return 0;
  } else {
    std::cout << solution.weight << "\n";
    for (const auto &node : solution.path) { std::cout << node << ' '; }
    std::cout << "\n";
  }
}