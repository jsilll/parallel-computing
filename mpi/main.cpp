#include <fstream>
#include <iomanip>
#include <iostream>

#include <mpi.h>

#include "tsp.hpp"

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
    double cost{};
    tsp::NodeId from{}, to{};
    file >> from >> to >> cost;
    g[from].emplace_back(to, cost);
    g[to].emplace_back(from, cost);
  }

  // Initialize the solver
  auto solver = tsp::Solver(std::move(g));

  return solver;
}

void Master(const tsp::Solver &solver, const double max_value) noexcept
{
  // Setup std::cout and std::cerr decimal precision
  std::cout << std::fixed << std::setprecision(1);
  std::cerr << std::fixed << std::setprecision(1);

  // Solve the problem
  auto exec_time = -MPI_Wtime();
  auto solution = solver.Solve(max_value);
  exec_time += MPI_Wtime();

  // Print the solution
  if (solution.path.empty()) {
    std::cout << "NO SOLUTION\n";
  } else {
    std::cout << solution.cost << "\n";
    for (std::size_t i = 0; i < solution.path.size() - 1; ++i) { std::cout << solution.path[i] << " "; }
    std::cout << solution.path.back() << "\n";
  }

  // Print the execution time
  std::cerr << exec_time << "s\n";
}

void Slave(const int rank, const int size, const tsp::Solver &solver) noexcept {

}

int Init(const int argc, const char *argv[]) noexcept
{
  int rank{}, size{};
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  // Check the number of arguments
  if (argc < 3) {
    if (rank == 0) std::cerr << "Usage: tsp-mpi <cities file> <max-value>\n";
    return 1;
  }

  // Parse the maximum value
  const double max_value = std::stod(argv[2]);
  if (max_value <= 0) {
    if (rank == 0) std::cerr << "Invalid max value: " << max_value << '\n';
    return 1;
  }

  // Open the file
  auto file = std::ifstream(argv[1]);

  // Check if the file was opened
  if (!file.is_open()) {
    if (rank == 0) std::cerr << "File '" << argv[1] << "' not found\n";
    return 1;
  }

  // Parse the input
  const auto solver = ParseInput(file);

  // Close the file
  file.close();

  if (rank == 0) {
    Master(solver, max_value);
  } else {
    Slave(rank, size, solver);
  }

  return 0;
}

int main(const int argc, const char *argv[])
{
  MPI_Init(const_cast<int *>(&argc), const_cast<char ***>(&argv));

  const auto res = Init(argc, argv);

  MPI_Finalize();

  return res;
}