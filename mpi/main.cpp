#include <fstream>
#include <iostream>

#include <mpi.h>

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

/// @brief Initialize the program for both the master and the slaves
/// @param argc argc
/// @param argv argv
/// @return The exit code
int Init(const int argc, const char *argv[]) noexcept
{
  int world_rank{}, world_size{};
  MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &world_size);

  // Check the number of arguments
  if (argc < 3) {
    if (world_rank == MASTER_RANK) std::cerr << "Usage: tsp-mpi <cities file> <max-value>\n";
    return 1;
  }

  // Parse the maximum value
  const double max_value = std::stod(argv[2]);
  if (max_value <= 0) {
    if (world_rank == MASTER_RANK) std::cerr << "Invalid max value: " << max_value << '\n';
    return 1;
  }

  // Open the file
  auto file = std::ifstream(argv[1]);

  // Check if the file was opened
  if (!file.is_open()) {
    if (world_rank == MASTER_RANK) std::cerr << "File '" << argv[1] << "' not found\n";
    return 1;
  }

  // Parse the input
  const auto solver = ParseInput(file);

  // Close the file
  file.close();

  if (world_rank == MASTER_RANK) {
    const auto master = Master(solver, max_value, MASTER_RANK, world_size);
    return master.Run();
    return tsp::protocol::Master(solver, max_value, MASTER_RANK, world_size);
  } else {
    const auto slave = Slave(solver, max_value, world_rank, world_size, MASTER_RANK);
    return slave.Run();
  }
}

int main(const int argc, const char *argv[])
{
  MPI_Init(const_cast<int *>(&argc), const_cast<char ***>(&argv));

  const auto res = Init(argc, argv);

  MPI_Finalize();

  return res;
}