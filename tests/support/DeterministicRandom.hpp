#pragma once

#include <cstdint>
#include <stdexcept>

namespace thj::testing {

class DeterministicRandom final {
  public:
    explicit constexpr DeterministicRandom(std::uint64_t seed) noexcept : state_(seed) {}

    [[nodiscard]] constexpr std::uint64_t next() noexcept {

        auto value = (state_ += 0x9E3779B97F4A7C15ULL);

        value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;

        value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;

        return value ^ (value >> 31);
    }

    [[nodiscard]] constexpr std::uint32_t bounded(std::uint32_t upperExclusive) {
        if (upperExclusive == 0) {
            throw std::invalid_argument("Random upper bound must be positive");
        }

        return static_cast<std::uint32_t>(next() % upperExclusive);
    }

    [[nodiscard]] constexpr bool boolean() noexcept { return (next() & 1ULL) != 0; }

  private:
    std::uint64_t state_;
};

} // namespace thj::testing