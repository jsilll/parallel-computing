#include "tsp.hpp"

#include <cmath>
#include "protocol.hpp"

#include <omp.h>

#include "queue.hpp"

namespace tsp {

Solution Solver::Solve(const double max, const PartialSolution &partial) const noexcept
{
  // -- Constants --

  constexpr auto COMMUNICATION_PERIOD{ 1000 };

  // -- Serial Execution --

  auto solution = Solution(max, {});

  const auto subproblems = Divide(partial, solution, omp_get_num_threads());

  // Edge case, if subproblems is empty,
  // then the problem has already been solved
  if (subproblems.empty()) { return solution; }

  // -- Parallel Execution --

  // Process partial solutions in parallel
#pragma omp parallel for schedule(dynamic)
  for (std::size_t i = 0; i < subproblems.size(); ++i) {
    // Initialize the thread-local solution
    auto tsolution = Solution();

    // Update the thread-local solution with the current best solution
#pragma omp critical(solution)
    {
      tsolution = solution;
    }

    // Initialize the priority queue with the initial partial solution
    auto queue = PriorityQueue<PartialSolution>();
    queue.push(subproblems[i]);

    // Process nodes in the priority queue until it is empty or a solution is found
    std::size_t iterations{ 0 };
    while (!queue.empty()) {
      // Periodically update the thread-local solution with the current best solution
      // otherwise, in case the best solution is ours, update the global one.
      if (++iterations % COMMUNICATION_PERIOD == 0) {
#pragma omp critical(solution)
        {
          bool update = false; // to know if we need to send the solution to the master
          if (IsBetter(solution, tsolution)) {
            tsolution = solution;
          } else if (IsBetter(tsolution, solution)) {
            solution = tsolution;
            update = true;
          }


          // make thread 0 resposible for the communication
          if(omp_get_thread_num() == 0){
            if(update){
              auto copy = Solution(tsolution); // copy so that changes to tsolution don't affect what is being sent assynchronously
              protocol::Send(copy, 0,protocol::Mode::Async);
            }

            // TODO: FIX ME
            // if this if fails next try will be in COMMUNICATION_PERIOD iterations
            MPI_Status status;
            if(protocol::IsNewSolutionAvailable(0, status)){
              try
              {
                const auto message = AsyncReceiveOrThrow(protocol::Message::Type::Solution, 0,status);
                auto mpi_solution = Solution(message.data);

                
                if (IsBetter(mpi_solution, solution)) {
                  solution = mpi_solution;
                  tsolution = mpi_solution;
                }


              }
              catch(const std::exception& e)
              {
                std::cerr << e.what() << '\n';
              }
              

            }
          }
        }
      }

      // Get the node with the lowest bound
      auto current = queue.pop();

      // If the node's bound is higher than the solution cost, no better solution is possible
      if (current.bound >= tsolution.cost) { break; }

      // If the node's path includes all nodes, it is a complete solution
      if (current.path.size() == _matrix.size()) {
        // Compute the cost of the solution and update the solution if it is better
        const auto cost = current.cost + _matrix[current.path.back()][0];
        if (cost <= tsolution.cost) {
          if (cost < tsolution.cost) {
            current.path.push_back(0);
            tsolution = { cost, std::move(current.path) };
          } else {
            // We need to handle this special case because in the parallel algorithm
            // the solutions may not come in the same order as in the sequential one
            current.path.push_back(0);
            auto candidate = Solution(cost, std::move(current.path));
            if (IsBetter(candidate, tsolution)) { tsolution = std::move(candidate); }
          }
        }
      } else {
        // Expand the node by considering all unvisited neighbors
        for (const auto &edge : _adj[current.path.back()]) {
          if (!current.visited[edge.to]) {
            // Compute the lower bound for the neighbor and skip it if it is higher than the solution cost
            const auto bound = current.bound + edge.cost - AvgCost(current.path.back(), edge.to);
            if (bound <= tsolution.cost) {
              // Add the neighbor to the path and mark it as visited
              auto path(current.path);
              path.push_back(edge.to);
              auto visited(current.visited);
              visited.set(edge.to);

              // Add the expanded node to the priority queue
              queue.push({ bound, current.cost + edge.cost, std::move(path), visited });
            }
          }
        }
      }
    }

#pragma omp critical(solution)
    {
      // Update the global solution with the thread-local solution in case it is better
      if (IsBetter(tsolution, solution)) { solution = std::move(tsolution); }
    }
  }

  return solution;
}

std::vector<PartialSolution>
  Solver::Divide(const PartialSolution &partial, Solution &solution, const std::size_t min_size) const noexcept
{
  // -- Constants --

  const auto MIN_QUEUE_SIZE =
    std::max(static_cast<std::size_t>(std::pow(_matrix.size() - partial.path.size(), 2)), min_size);

  // -- Serial Execution --

  // Initialize the priority queue with the root node
  auto queue = PriorityQueue<PartialSolution>();
  queue.push(partial);

  // Process nodes in the priority queue until the queue
  // reaches the minimum size or a solution is found
  while (!queue.empty() and queue.size() < MIN_QUEUE_SIZE) {
    // Get the node with the lowest bound
    auto current = queue.pop();

    // If the node's bound is higher than the solution cost, no better solution is possible
    if (current.bound >= solution.cost) { return {}; }

    // If the node's path includes all nodes, it is a complete solution
    if (current.path.size() == _matrix.size()) {
      // Compute the cost of the solution and update the solution if it is better
      const auto cost = current.cost + _matrix[current.path.back()][0];
      if (cost < solution.cost) {
        current.path.push_back(0);
        solution = { cost, std::move(current.path) };
      }
    } else {
      // Expand the node by considering all unvisited neighbors
      for (const auto &edge : _adj[current.path.back()]) {
        if (!current.visited[edge.to]) {
          // Compute the lower bound for the neighbor and skip it if it is higher than the solution cost
          const auto bound = current.bound + edge.cost - AvgCost(current.path.back(), edge.to);
          if (bound <= solution.cost) {
            // Add the neighbor to the path and mark it as visited
            auto path(current.path);
            path.push_back(edge.to);
            auto visited(current.visited);
            visited.set(edge.to);

            // Add the expanded node to the priority queue
            queue.push({ bound, current.cost + edge.cost, std::move(path), visited });
          }
        }
      }
    }
  }

  if (queue.empty()) {
    return {};
  } else {
    auto subproblems = std::vector<PartialSolution>();
    subproblems.reserve(queue.size());
    while (!queue.empty()) { subproblems.push_back(queue.pop()); }
    return subproblems;
  }
}

}// namespace tsp