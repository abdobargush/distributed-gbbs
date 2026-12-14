#include "assignment1/algorithm.h"

#include <cerrno>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <string>

namespace assignment1
{

  namespace
  {

    std::uint64_t read_seed_from_env()
    {
      constexpr std::uint64_t kDefaultSeed = 1;

      const char *value = std::getenv("MIS_SEED");
      if (value == nullptr)
      {
        return kDefaultSeed;
      }

      const std::string text(value);
      if (text.empty() || text[0] == '-')
      {
        throw std::runtime_error(
            "MIS_SEED must be a non-negative 64-bit integer");
      }

      errno = 0;
      char *end = nullptr;
      const unsigned long long parsed = std::strtoull(value, &end, 10);

      if (errno == ERANGE || end == value || *end != '\0' ||
          parsed > std::numeric_limits<std::uint64_t>::max())
      {
        throw std::runtime_error(
            "MIS_SEED must be a non-negative 64-bit integer");
      }

      return static_cast<std::uint64_t>(parsed);
    }

  } // namespace

  std::uint64_t configured_seed()
  {
    static const std::uint64_t seed = read_seed_from_env();
    return seed;
  }

  size_t message_bits(const Message &message, size_t n)
  {
    (void)n;

    switch (message.type)
    {
    case MessageType::PRIORITY:
      // One type bit and one 64-bit priority.
      return 65;

    case MessageType::JOINED_MIS:
      // One type bit.
      return 1;
    }

    return 0;
  }

} // namespace assignment1
