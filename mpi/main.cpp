#include <fstream>
#include <iostream>

#include "master.hpp"
#include "slave.hpp"

#define MASTER_RANK 0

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

  return tsp::Solver(std::move(g));
}

/// @brief Exec the program for both the master and the slaves
/// @param argc argc
/// @param argv argv
/// @return The exit code
void Exec(const int argc, const char *argv[])
{
  // Check the number of arguments
  if (argc < 3) { throw std::runtime_error("Usage tsp-mpi <cities file> <max-value>"); }

  // Parse the maximum value
  const double max_value = std::stod(argv[2]);
  if (max_value <= 0) { throw std::runtime_error("Invalid max value"); }

  // Open the file
  auto file = std::ifstream(argv[1]);

  // Check if the file was opened
  if (!file.is_open()) { throw std::runtime_error("File '" + std::string(argv[1]) + "' not found"); }

  // Parse the input
  auto solver = ParseInput(file);

  // Close the file
  file.close();

  // Get the world rank and size
  int world_rank{}, world_size{};
  MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &world_size);

  // Run the master or the slave
  if (world_rank == MASTER_RANK) {
    const auto master = Master(solver, max_value, MASTER_RANK, world_size);
    master.Run();
  } else {
    const auto slave = Slave(solver, max_value, world_rank, world_size, MASTER_RANK);
    slave.Run();
  }
}

int main(const int argc, const char *argv[])
{
  if (MPI_Init(const_cast<int *>(&argc), const_cast<char ***>(&argv)) != MPI_SUCCESS) {
    std::cerr << "MPI_Init failed\n";
    return EXIT_FAILURE;
  }

  try {
    Exec(argc, argv);
  } catch (const std::exception &e) {
    int world_rank{ 0 };
    MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
    if (world_rank == MASTER_RANK) { std::cerr << e.what() << "\n"; }
    MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
  }

  if (MPI_Finalize() != MPI_SUCCESS) {
    std::cerr << "MPI_Finalize failed\n";
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}