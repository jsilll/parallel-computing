#pragma once

#include <cstddef>
#include <iomanip>
#include <queue>
#include <stdexcept>
#include <thread>
#include <vector>

#include "tsp.hpp"

namespace proto {
/// @brief The type of message
enum MsgType : int {
  /// @brief A task message
  Task,
  /// @brief A solution message
  Solution,
};

/// @brief A message that contains a partial solution and a solution
class TaskMsg
{
public:
  /// @brief Construct a new Task Message object
  /// @param solution The solution to serialize
  /// @param partial The partial solution to serialize
  TaskMsg(const tsp::Solution &solution, const tsp::PartialSolution &partial, const bool finished) : _finished(finished)
  {
    const auto sol_buffer = solution.Serialize();
    const auto psol_buffer = partial.Serialize();

    if (sol_buffer.size() > std::numeric_limits<std::uint32_t>::max()
        || psol_buffer.size() > std::numeric_limits<std::uint32_t>::max()) {
      throw std::runtime_error("Message buffer is too large");
    }

    _psol_start = sol_buffer.size();
    _data.resize(sol_buffer.size() + psol_buffer.size());
    std::memcpy(_data.data(), sol_buffer.data(), sol_buffer.size());
    std::memcpy(_data.data() + sol_buffer.size(), psol_buffer.data(), psol_buffer.size());
  }

  /// @brief Construct a new Task Message object
  /// @param author The author of the message
  /// @param data The data buffer
  TaskMsg(const int author, const std::vector<std::byte> &data) : _author(author)
  {
    if (data.size() < sizeof(_finished) + sizeof(_psol_start)) {
      throw std::runtime_error("Message buffer is too small");
    }
    std::memcpy(&_finished, data.data(), sizeof(_finished));
    std::memcpy(&_psol_start, data.data() + sizeof(_finished), sizeof(_psol_start));
    _data.resize(data.size() - sizeof(_finished) - sizeof(_psol_start));
    std::memcpy(_data.data(), data.data() + sizeof(_finished) + sizeof(_psol_start), _data.size());
  }

  /// @brief The author of the message
  /// @return The author of the message
  [[nodiscard]] auto author() const noexcept { return _author; }

  /// @brief Whether the sender has finished
  /// @return true if the sender has finished
  [[nodiscard]] auto finished() const noexcept { return _finished; }

  /// @brief Serialize the message
  /// @return The serialized message
  [[nodiscard]] auto Serialize() const noexcept
  {
    const auto type = MsgType::Task;
    auto buffer = std::vector<std::byte>(sizeof(MsgType) + sizeof(_finished) + sizeof(_psol_start) + _data.size());
    std::memcpy(buffer.data(), &type, sizeof(MsgType));
    std::memcpy(buffer.data() + sizeof(MsgType), &_finished, sizeof(_finished));
    std::memcpy(buffer.data() + sizeof(MsgType) + sizeof(_finished), &_psol_start, sizeof(_psol_start));
    std::memcpy(buffer.data() + sizeof(MsgType) + sizeof(_finished) + sizeof(_psol_start), _data.data(), _data.size());
    return buffer;
  }

  /// @brief Deserialize the solution
  /// @return The deserialized solution
  [[nodiscard]] auto DeserializeSolution() const noexcept
  {
    const auto slice = std::vector<std::byte>(_data.begin(), _data.begin() + _psol_start);
    return tsp::Solution(slice);
  }

  /// @brief Deserialize the partial solution
  /// @return The deserialized partial solution
  [[nodiscard]] auto DeserializePartialSolution() const noexcept
  {
    const auto slice = std::vector<std::byte>(_data.begin() + _psol_start, _data.end());
    return tsp::PartialSolution(slice);
  }

private:
  /// @brief The author of the message
  int _author{};
  /// @brief Whether the process has finished
  bool _finished{};
  /// @brief The start of the partial solution in the data buffer
  std::size_t _psol_start{};
  /// @brief The data buffer
  std::vector<std::byte> _data{};
};

/// @brief A message that contains a solution
class SolutionMsg
{
public:
  /// @brief Construct a new Solution Message object
  /// @param solution The solution to serialize
  SolutionMsg(const tsp::Solution &solution) noexcept : _data(solution.Serialize()) {}

  /// @brief Construct a new Solution Message object
  /// @param author The author of the message
  /// @param data The data buffer
  SolutionMsg(const int author, const std::vector<std::byte> &data) : _author(author), _data(data) {}

  /// @brief The author of the message
  /// @return The author of the message
  [[nodiscard]] auto author() const noexcept { return _author; }

  /// @brief Serialize the message
  /// @return The serialized message
  [[nodiscard]] auto Serialize() const noexcept
  {
    const auto type = MsgType::Solution;
    auto buffer = std::vector<std::byte>(sizeof(MsgType) + _data.size());
    std::memcpy(buffer.data(), &type, sizeof(MsgType));
    std::memcpy(buffer.data() + sizeof(MsgType), _data.data(), _data.size());
    return buffer;
  }

  /// @brief Deserialize the solution
  /// @return The deserialized solution
  [[nodiscard]] auto DeserializeSolution() const noexcept { return tsp::Solution(_data); }

private:
  /// @brief The author of the message
  int _author{};
  /// @brief The data buffer
  std::vector<std::byte> _data;
};

/// @brief A message that contains a buffer
class Message
{
public:
  /// @brief Construct a new Message object
  /// @param author The author of the message
  /// @param data The data buffer
  Message(const int author, const std::vector<std::byte> &data) : _author(author)
  {
    if (data.size() < sizeof(_type)) { throw std::runtime_error("Message buffer is too small"); }
    std::memcpy(&_type, data.data(), sizeof(_type));
    _data.resize(data.size() - sizeof(_type));
    std::memcpy(_data.data(), data.data() + sizeof(_type), _data.size());
  }

  /// @brief The type of message
  /// @return The type of message
  [[nodiscard]] auto type() const noexcept { return _type; }

  /// @brief The author of the message
  /// @return The author of the message
  [[nodiscard]] auto author() const noexcept { return _author; }

  /// @brief The data buffer
  /// @return The data buffer
  [[nodiscard]] auto data() const noexcept { return _data; }

  /// @brief Convert the message to a task message
  /// @return The task message
  /// @note This will have undefined behavior if the message is not a task message
  TaskMsg ToTaskMsg() const noexcept { return TaskMsg(_author, _data); }

  /// @brief Convert the message to a solution message
  /// @return The solution message
  /// @note This will have undefined behavior if the message is not a solution message
  SolutionMsg ToSolutionMsg() const noexcept { return SolutionMsg(_author, _data); }

private:
  /// @brief The type of message
  MsgType _type{};
  /// @brief The author of the message
  const int _author;
  /// @brief The buffer
  std::vector<std::byte> _data{};
};

/// @brief Send a message to a destination
/// @param dest The destination to send the message to
/// @param buffer The buffer to send
void Send(int dest, const std::vector<std::byte> &buffer);

/// @brief Send a task message to a destination
/// @param dest The destination to send the message to
/// @param task The task message to send
inline void Send(const int dest, const TaskMsg &task) { Send(dest, task.Serialize()); }

/// @brief Send a solution message to a destination
/// @param dest The destination to send the message to
/// @param solution The solution message to send
inline void Send(const int dest, const SolutionMsg &solution) { Send(dest, solution.Serialize()); }

/// @brief Receive a message from a source
/// @param author The author to receive the message from
/// @return The received message
Message Receive(int author);

/// @brief Receive a certain type of message from a source or throw an exception otherwise
/// @param author The author to receive the message from
/// @param type The expected type of the message
/// @return The received message in case of success
inline Message ReceiveOrThrow(const int author, const MsgType type)
{
  const auto message = Receive(author);
  if (message.type() != type) {
    throw std::runtime_error("Received unexpected message type " + std::to_string(message.type()) + " from "
                             + std::to_string(message.author()));
  } else {
    return message;
  }
}

}// namespace proto