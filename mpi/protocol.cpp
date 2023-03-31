#include "protocol.hpp"

/// @brief Send a message to a destination
/// @param message The message to send
/// @param dest The destination to send the message to
void tsp::protocol::Send(const Message &message, const int dest)
{
  const auto buffer = message.Serialize();
  if (MPI_Send(buffer.data(), buffer.size(), MPI_BYTE, dest, 0, MPI_COMM_WORLD)) {
    throw std::runtime_error("Failed to send message to " + std::to_string(dest));
  }
}

/// @brief Send a message to a destination
/// @param message The message to send
/// @param dest The destination to send the message to
void tsp::protocol::AsyncSend(const Message &message, const int dest)
{
  const auto buffer = message.Serialize();
  if (MPI_Isend(buffer.data(), buffer.size(), MPI_BYTE, dest, 0, MPI_COMM_WORLD,NULL)) {
    throw std::runtime_error("Failed to send message to " + std::to_string(dest));
  }
}

/// @brief Receive a message from a source
/// @param source The source to receive the message from
/// @return The received message
tsp::protocol::Message tsp::protocol::Receive(const int source)
{
  MPI_Status status{};
  if (MPI_Probe(source, MPI_ANY_TAG, MPI_COMM_WORLD, &status) != MPI_SUCCESS) {
    throw std::runtime_error("Failed to probe for message from " + std::to_string(source));
  }

  int count{};
  if (MPI_Get_count(&status, MPI_BYTE, &count) != MPI_SUCCESS) {
    throw std::runtime_error("Failed to get count of message from " + std::to_string(source));
  }

  auto buffer = std::vector<std::byte>(count);
  if (MPI_Recv(buffer.data(), count, MPI_BYTE, status.MPI_SOURCE, status.MPI_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE)
      != MPI_SUCCESS) {
    throw std::runtime_error("Failed to receive message from " + std::to_string(source));
  }

  return { status.MPI_SOURCE, std::move(buffer) };
}

/// @brief Receive a message from a source
/// @param source The source to receive the message from
/// @return The received message
tsp::protocol::Message tsp::protocol::AsyncReceive(const int source,MPI_Status& status)
{
 
  int count{};
  if (MPI_Get_count(&status, MPI_BYTE, &count) != MPI_SUCCESS) {
    throw std::runtime_error("Failed to get count of message from " + std::to_string(source));
  }

  auto buffer = std::vector<std::byte>(count);
  if (MPI_Recv(buffer.data(), count, MPI_BYTE, status.MPI_SOURCE, status.MPI_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE)
      != MPI_SUCCESS) {
    throw std::runtime_error("Failed to receive message from " + std::to_string(source));
  }

  return { status.MPI_SOURCE, std::move(buffer) };
}


bool tsp::protocol::IsNewSolutionAvailable(const int source,MPI_Status& status)
{
  int flag  = -1;
  if (MPI_Iprobe(source, MPI_ANY_TAG, MPI_COMM_WORLD, &flag,&status) != MPI_SUCCESS) {
    throw std::runtime_error("Failed to probe for message from " + std::to_string(source));
  }
  return flag == 1; // TODO: Check if this comparison is  correct
}



/// @brief Send a partial solution to a destination
/// @param partial The partial solution to send
/// @param dest The destination to send the partial solution to
void tsp::protocol::Send(const PartialSolution &partial, const int dest,Mode mode,bool finished)
{
  if(mode==Mode::Sync)
  {
    Send({ Message::Type::PartialSolution,partial.Serialize() }, dest);
  }
  else
  {
    AsyncSend({ Message::Type::PartialSolution,partial.Serialize() }, dest);
  }
}

/// @brief Send a solution to a destination
/// @param sol The solution to send
/// @param dest The destination to send the solution to
void tsp::protocol::Send(const Solution &solution, const int dest,Mode mode,bool finished) 
{ 
  if(mode==Mode::Sync)
  {
    Send({ Message::Type::Solution, finished,solution.Serialize() }, dest);
  }
  else
  {
    AsyncSend({ Message::Type::Solution, finished,solution.Serialize() }, dest);
  }
  
}

/// @brief Receive a certain type of message from a source or throw an exception otherwise
/// @param type The expected type of the message
/// @param source The source to receive the message from
/// @return The received message in case of success
tsp::protocol::Message tsp::protocol::ReceiveOrThrow(tsp::protocol::Message::Type type, const int source)
{
  const auto message = Receive(source);
  if (message.type != type) {
    throw std::runtime_error(
      "Received unexpected message type " + std::to_string(message.type) + " from " + std::to_string(message.author));
  } else {
    return message;
  }
}

/// @brief Receive a certain type of message from a source or throw an exception otherwise
/// @param type The expected type of the message
/// @param source The source to receive the message from
/// @return The received message in case of success
tsp::protocol::Message tsp::protocol::AsyncReceiveOrThrow(tsp::protocol::Message::Type type, const int source,MPI_Status status)
{
  const auto message = AsyncReceive(source,status);
  if (message.type != type) {
    throw std::runtime_error(
      "[ASYNC] Received unexpected message type " + std::to_string(message.type) + " from " + std::to_string(message.author));
  } else {
    return message;
  }
}

/// @brief The code executed by the master
/// @param solver The solver to use
/// @param max_value The maximum value of the problem
/// @param world_rank The rank in the mpi world communicator
/// @param world_size The size of the mpi world communicator
/// @return Whether the problem was solved successfully
int tsp::protocol::Master(const Solver &solver, const double max_value, const int world_rank, const int world_size) noexcept
{
  // Setup std::cout and std::cerr decimal precision
  std::cout << std::fixed << std::setprecision(1);
  std::cerr << std::fixed << std::setprecision(1);

  // Initialize the solution variable
  auto solution = Solution(max_value, {});

  // Start the timer
  auto exec_time = -MPI_Wtime();

  // Solve the problem
  if (world_size == 1) {
    const auto partial = PartialSolution(solver.lower_bound(), 0, { 0 }, { 1 });
    solution = solver.Solve(max_value,partial,0);
    // Terminate the slaves
    for (int slave = 0; slave < world_size; ++slave) {
      if (slave != world_rank) { Send(PartialSolution{}, slave); }
    }
  } else {
// Break the problem into subproblems
#ifdef DEBUG
    std::cout << "[MASTER] Dividing the problem into subproblems" << std::endl;
#endif
    const auto subproblems = solver.Divide({ solver.lower_bound(), 0, { 0 }, { 1 } }, solution, world_size - 1);

    // Edge case, if subproblems is empty, the problem has already been solved
    if (subproblems.empty()) {
      // Terminate the slaves
      for (int slave = 0; slave < world_size; ++slave) {
        if (slave != world_rank) {
          try {
            Send(PartialSolution{}, slave);
          } catch (const std::exception &e) {
            std::cerr << e.what() << '\n';
            return 1;
          }
        }
      }
    } else {
      // Keep track of the next subproblem to distribute
      int current{ 0 };

      // Distribute the initial set of subproblems
      for (int slave = 0; slave < world_size; ++slave) {
        if (slave != world_rank) {
          try {
#ifdef DEBUG
            std::cout << "[MASTER] Sending subproblem " + std::to_string(current) + "/" + std::to_string(subproblems.size())
                           + " to " + std::to_string(slave) + "/" + std::to_string(world_size - 1)
                      << '\n';
#endif
            Send(subproblems[current++], slave);
          } catch (const std::exception &e) {
            std::cerr << e.what() << '\n';
            return 1;
          }
        }
      }

      // Dynamically delegate the remaining
      // subproblems to whoever becomes available
      while (current < subproblems.size()) {
        auto new_solution = Solution{};

        // Wait for a slave to be available
        try {
          const auto message = ReceiveOrThrow(Message::Type::Solution, MPI_ANY_SOURCE);
          new_solution = Solution(message.data);
#ifdef DEBUG
          std::cout << "[MASTER] Sending subproblem " + std::to_string(current) + "/" + std::to_string(subproblems.size())
                         + " to " + std::to_string(message.author) + "/" + std::to_string(world_size - 1)
                    << '\n';
#endif
          if(message.finished)  Send(subproblems[current++], message.author);
        } catch (const std::exception &e) {
          std::cerr << e.what() << '\n';
          return 1;
        }

        // Update the solution
        if (solver.IsBetter(new_solution, solution)) { solution = new_solution; }
      }

      // Join all slaves
      for (int slave = 0; slave < world_size; ++slave) {
        if (slave != world_rank) {
          auto new_solution = Solution{};

          try {
            const auto message = ReceiveOrThrow(Message::Type::Solution, slave);
            new_solution = Solution(message.data);
            tsp::protocol::Send(Solution{}, slave,protocol::Sync,true);
          } catch (const std::exception &e) {
            std::cerr << e.what() << '\n';
            return 1;
          }

          if (solver.IsBetter(new_solution, solution)) { solution = new_solution; }
        }
      }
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

/// @brief The code executed by the slaves
/// @param solver The solver to use
/// @param max_value The maximum value of the problem
/// @param world_rank The rank in the mpi world communicator
/// @param world_size The size of the mpi world communicator
/// @param master_rank The rank of the master in the mpi world communicator
/// @return Whether the problem was solved successfully
int tsp::protocol::Slave(const Solver &solver,
  const double max_value,
  const int world_rank,
  const int world_size,
  const int master_rank) noexcept
{
  auto solution = Solution(max_value, {});
  while (true) {
    auto partial = PartialSolution{};

    try {
      const auto message = ReceiveOrThrow(Message::Type::PartialSolution, master_rank);
      partial = PartialSolution(message.data);
    } catch (const std::exception &e) {
      std::cerr << e.what() << '\n';
      return 1;
    }

    if (partial.path.empty()) { break; }

    const auto new_solution = solver.Solve(solution.cost, partial,world_rank);

    if (solver.IsBetter(new_solution, solution)) {
      // Update the solution and send it to the master
      try {
        solution = new_solution;
        broadcast(solution, world_rank);
      } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
      }
    } else {
      // Send an empty solution to the master
      try {
        Send(Solution{}, master_rank,protocol::Sync,true);
      } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
      }
    }
  }

  return 0;
}

void tsp::protocol::broadcast(const  Message &message,int rank){
  const auto buffer = message.Serialize();
  MPI_Bcast(buffer.data(), buffer.size(), MPI_BYTE, rank, MPI_COMM_WORLD);
}

void tsp::protocol::broadcast(const PartialSolution &message,int rank){
    broadcast({ Message::Type::PartialSolution,message.Serialize() },rank);
}

void tsp::protocol::broadcast(const Solution &message,int rank){
    broadcast({ Message::Type::Solution,message.Serialize() },rank);
}