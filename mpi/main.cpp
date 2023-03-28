#include <fstream>
#include <iomanip>
#include <iostream>

#include "protocol.hpp"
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

int Master(const tsp::Solver &solver, const double max_value, const int world_rank, const int world_size) noexcept
{
  // Setup std::cout and std::cerr decimal precision
  std::cout << std::fixed << std::setprecision(1);
  std::cerr << std::fixed << std::setprecision(1);

  // Initialize the solution variable
  auto solution = tsp::Solution();

  // Start the timer
  auto exec_time = -MPI_Wtime();

  // Solve the problem
  if (world_size == 1) {
    solution = solver.Solve(max_value);
    // Terminate the slaves
    for (int slave = 0; slave < world_size; ++slave) {
      if (slave != world_rank) { tsp::protocol::Send(tsp::PartialSolution{}, slave); }
    }
  } else {
    auto partial = tsp::PartialSolution(2, 2, { 2 }, 2);
    // Breake the problem into subproblems
    // const auto intials = ...

    // Delegate the subproblems to the slaves
    for (int slave = 0; slave < world_size; ++slave) {
      if (slave != world_rank) { tsp::protocol::Send(partial, slave); }
    }

    // Esperar pelas soluções e notificar os escravos
    for (int slave = 0; slave < world_size; ++slave) {
      if (slave != world_rank) {
        try {
          solution = tsp::protocol::ReceiveSolution(slave);
          std::cout << "Received solution from " + std::to_string(slave) + "\n";
        } catch (const std::exception &e) {
          std::cerr << e.what() << '\n';
        }
      }
    }

    // int i = 0;
    // while (i < N) {
    // if (MPI_Recv(); de algum escravo) {
    // if (solution é melhor que a solução atual) {
    // TODO: MPI_Broadcast(); // da nova solução
    // solution = nova solução
    // }
    //   MPI_Send() para o escravo, caso ainda haja mais subproblemas
    //   ++i;
    //  }
    // }

    // Terminate the slaves
    for (int slave = 0; slave < world_size; ++slave) {
      if (slave != world_rank) { tsp::protocol::Send(tsp::PartialSolution{}, slave); }
    }
  }

  // Stop the timer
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

  return 0;
}

int Slave(const tsp::Solver &solver,
  const double max_value,
  const int world_rank,
  const int world_size,
  const int master_rank) noexcept
{
  while (true) {
    auto partial = tsp::PartialSolution();

    try {
      partial = tsp::protocol::ReceivePartialSolution(master_rank);
      if (partial.path.empty()) { break; }
      std::cout << "Slave " + std::to_string(world_rank) + " is solving the problem\n";
    } catch (const std::exception &e) {
      std::cerr << e.what() << '\n';
    }

    const auto solution = tsp::Solution(1, { 1, 2, 3 });
    try {
      tsp::protocol::Send(solution, master_rank);
      std::cout << "Slave " + std::to_string(world_rank) + " sent the solution\n";
    } catch (const std::exception &e) {
      std::cerr << e.what() << '\n';
    }
  }

  std::cout << "Slave " + std::to_string(world_rank) + " is terminating\n";
  return 0;
}

int Init(const int argc, const char *argv[]) noexcept
{
  int world_rank{}, world_size{};
  MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &world_size);

  // Check the number of arguments
  if (argc < 3) {
    if (world_rank == 0) std::cerr << "Usage: tsp-mpi <cities file> <max-value>\n";
    return 1;
  }

  // Parse the maximum value
  const double max_value = std::stod(argv[2]);
  if (max_value <= 0) {
    if (world_rank == 0) std::cerr << "Invalid max value: " << max_value << '\n';
    return 1;
  }

  // Open the file
  auto file = std::ifstream(argv[1]);

  // Check if the file was opened
  if (!file.is_open()) {
    if (world_rank == 0) std::cerr << "File '" << argv[1] << "' not found\n";
    return 1;
  }

  // Parse the input
  const auto solver = ParseInput(file);

  // Close the file
  file.close();

  const int kMasterRank{ 0 };
  if (world_rank == kMasterRank) {
    return Master(solver, max_value, kMasterRank, world_size);
  } else {
    return Slave(solver, max_value, world_rank, world_size, kMasterRank);
  }
}

int main(const int argc, const char *argv[])
{
  MPI_Init(const_cast<int *>(&argc), const_cast<char ***>(&argv));

  const auto res = Init(argc, argv);

  MPI_Finalize();

  return res;
}