#include <fstream>
#include <iomanip>
#include <iostream>

#include <mpi.h>
#include "protocol.hpp"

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

int Master(const tsp::Solver &solver, const double max_value, const int world_size) noexcept
{
  // Setup std::cout and std::cerr decimal precision
  std::cout << std::fixed << std::setprecision(1);
  std::cerr << std::fixed << std::setprecision(1);

  auto solution = tsp::Solution();

  // Solve the problem
  auto exec_time = -MPI_Wtime();

  if (world_size == 1) {
    solution = solver.Solve(max_value);
  } else {
    auto partial = tsp::PartialSolution(2, 2, { 2 }, 2);
    for (int slave = 1; slave < world_size; ++slave) {
        tsp::protocol::send(partial, slave);
    }

    auto solution = tsp::Solution(2, { 2 });

    for (int slave = 1; slave < world_size; ++slave) {
      auto message  = tsp::protocol::recv(slave);

      if(message.type == tsp::protocol::Message::Type::Solution){
          solution = tsp::Solution(message.data);
          std::cout << "Slave " << slave << " found a solution:\n" << solution << std::endl;
      }
      else if(message.type == tsp::protocol::Message::Type::PartialSolution)
          // solution = tsp::PartialSolution(buffer);
          std::cerr << "ERROR\n";
    }

    // Partir problema em subproblemas
    // vector

    // Começar a delegar os subproblemas
    // for escravo in escravos:
    //    MPI_Send(vector[i]); // subproblema

    // Esperar pelas soluções e notificar os escravos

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
  }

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

int Slave(const tsp::Solver &solver, const double max_value, const int world_rank, const int world_size) noexcept
{

  auto message  = tsp::protocol::recv(0);
  tsp::PartialSolution partial;
  if(message.type == tsp::protocol::Message::Type::Solution)
          std::cout << "as";
  else if(message.type == tsp::protocol::Message::Type::PartialSolution)
          partial = tsp::PartialSolution(message.data);

  std::cout << partial << std::endl;

  const auto solution = tsp::Solution(1, { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
                                           23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41,
                                           42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60,
                                           61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
                                           80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98,
                                           99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113,
                                           114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128,
                                           129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
                                           144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158,
                                           159, 160, 161, 162, 163, 164, 165, 166, 167,
   });
  const auto buffer2 = solution.Serialize();
  std::cout << "Slave " << world_rank << " sending " << buffer2.size() << " bytes" << std::endl;
  tsp::protocol::send(solution, 0);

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

  if (world_rank == 0) {
    return Master(solver, max_value, world_size);
  } else {
    return Slave(solver, max_value, world_rank, world_size);
  }
}

int main(const int argc, const char *argv[])
{
  MPI_Init(const_cast<int *>(&argc), const_cast<char ***>(&argv));

  const auto res = Init(argc, argv);

  MPI_Finalize();

  return res;
}