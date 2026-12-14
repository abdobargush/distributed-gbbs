#pragma once

#include <cstddef>
#include <cstdint>
#include <random>

#include "framework/message_passing/node_context.h"

namespace assignment1
{

  // Message types

  // You may extend or replace these definitions.
  enum class MessageType
  {
    PRIORITY,
    JOINED_MIS
  };

  struct Message
  {
    MessageType type = MessageType::PRIORITY;

    std::uint64_t priority = 0;
  };

  // Local Vertex State

  // You may extend or replace these definitions.
  enum class Status
  {
    ACTIVE,
    IN_MIS,
    NOT_IN_MIS
  };

  enum class Phase
  {
    ANNOUNCE_PRIORITY,
    RESOLVE_ROUND
  };

  struct State
  {
    Status status = Status::ACTIVE;

    // TODO (students):
    // Add any local variables needed by your MIS algorithm here.
    Phase phase = Phase::ANNOUNCE_PRIORITY;
    std::uint64_t priority = 0;
    std::mt19937_64 rng;
    bool seeded = false;
  };

  // Communication counting
  // Returns the number of bits in the message.
  // The function implementation in algorithm.cpp.
  size_t message_bits(const Message &message, size_t n);

  // Returns the configured base random seed for reproducible runs.
  // Configured via the MIS_SEED environment variable (defaults to 1).
  std::uint64_t configured_seed();

  // Called once per active vertex in every synchronous round.
  // You have to implement the randomized MIS algorithm here.
  // Available operations include:
  //
  //   ctx.id()
  //   ctx.num_nodes()
  //   ctx.state()
  //   ctx.messages()
  //   ctx.send(neighbor, message)
  //   ctx.broadcast(message)
  //   ctx.for_each_neighbor(callback)
  //   ctx.terminate()
  //

  template <class Context>
  void algorithm(Context &ctx)
  {
    // TODO (students):
    // Implement randomized MIS using synchronous rounds.

    auto &state = ctx.state();

    if (state.status != Status::ACTIVE)
    {
      ctx.terminate();
      return;
    }

    if (!state.seeded)
    {
      state.rng.seed(configured_seed() ^ static_cast<std::uint64_t>(ctx.id()));
      state.seeded = true;
    }

    if (state.phase == Phase::ANNOUNCE_PRIORITY)
    {
      for (const auto &envelope : ctx.messages())
      {
        if (envelope.payload.type == MessageType::JOINED_MIS)
        {
          state.status = Status::NOT_IN_MIS;
          ctx.terminate();
          return;
        }
      }

      state.priority = state.rng();
      ctx.broadcast(Message{MessageType::PRIORITY, state.priority});
      state.phase = Phase::RESOLVE_ROUND;
      return;
    }

    bool local_minimum = true;
    const auto my_id = ctx.id();

    for (const auto &envelope : ctx.messages())
    {
      if (envelope.payload.type != MessageType::PRIORITY)
      {
        continue;
      }

      const std::uint64_t neighbor_priority = envelope.payload.priority;
      if (neighbor_priority < state.priority ||
          (neighbor_priority == state.priority && envelope.sender < my_id))
      {
        local_minimum = false;
        break;
      }
    }

    if (local_minimum)
    {
      state.status = Status::IN_MIS;
      // Send before terminating because the runtime forbids sending once terminated.
      ctx.broadcast(Message{MessageType::JOINED_MIS, 0});
      ctx.terminate();
      return;
    }

    state.phase = Phase::ANNOUNCE_PRIORITY;
  }

} // namespace assignment1
