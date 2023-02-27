#include <fstream>
#include <iomanip>
#include <iostream>

#include <omp.h>

#include <tsp.hpp>

/// @brief Parses the input file
/// @param file The input file
/// @return The graph as a adjacency list
tsp::Solver ParseInput(std::ifstream &file)
{
  // Read the number of vertices and edges
  std::size_t vertices{}, edges{};
  file >> vertices >> edges;

  // Create the graph
  auto g = std::vector<std::vector<tsp::Edge>>(vertices);
  for (std::size_t i = 0; i < edges; ++i) {
    double weight{};
    std::size_t from{}, to{};
    file >> from >> to >> weight;
    g[from].emplace_back(to, weight);
    g[to].emplace_back(from, weight);
  }

  // Initialize the solver
  auto solver = tsp::Solver(std::move(g));

  return solver;
}

int main(const int argc, const char *argv[])
{
  // Check the number of arguments
  if (argc < 3) {
    std::cerr << "Usage: tsp <cities file> <max-value>\n";
    return 1;
  }

  // Parse the maximum value
  const double max_value = std::stod(argv[2]);
  if (max_value <= 0) {
    std::cerr << "Invalid max value: " << max_value << '\n';
    return 1;
  }

  // Open the file
  auto file = std::ifstream(argv[1]);

  // Check if the file was opened
  if (!file.is_open()) {
    std::cerr << "File '" << argv[1] << "' not found\n";
    return 1;
  }

  // Parse the input
  const auto solver = ParseInput(file);

  // Close the file
  file.close();

  // Setup std::cout and std::cerr decimal precision
  std::cout << std::fixed << std::setprecision(1);
  std::cerr << std::fixed << std::setprecision(1);

  // Solve the problem
  auto exec_time = -omp_get_wtime();
  auto solution = solver.Solve(max_value);
  exec_time += omp_get_wtime();

  // Print the solution
  if (solution.path.empty()) {
    std::cout << "NO SOLUTION\n";
  } else {
    std::cout << solution.weight << "\n";
    while (solution.path.size() > 1) {
      std::cout << solution.path.front() << " ";
      solution.path.pop_front();
    }
    std::cout << solution.path.front();
    std::cout << "\n";
  }

  // Print the execution time
  std::cerr << exec_time << "s\n";

  return 0;
}