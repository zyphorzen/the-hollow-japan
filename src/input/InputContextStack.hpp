#pragma once

#include "input/InputContext.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace thj::input {

using ContextPriority = std::int32_t;

inline constexpr ContextPriority kBlockedPriority = -1;
inline constexpr ContextPriority kGlobalPriority = 100;

class InputContextStack final {
  public:
    static constexpr std::size_t kCapacity = 6;

    constexpr InputContextStack() noexcept = default;

    bool push(InputContext context) noexcept;

    bool pop() noexcept;

    bool pop(InputContext expected) noexcept;

    void reset() noexcept;

    [[nodiscard]] InputContext top() const noexcept;

    [[nodiscard]] std::size_t size() const noexcept;

    [[nodiscard]] bool contains(InputContext context) const noexcept;

    [[nodiscard]] InputContext at(std::size_t index) const;

    [[nodiscard]] ContextPriority priority(InputAction action) const noexcept;

    [[nodiscard]] bool allows(InputAction action) const noexcept;

    constexpr bool operator==(const InputContextStack &) const noexcept = default;

  private:
    std::array<InputContext, kCapacity> contexts_{InputContext::Gameplay};

    std::size_t size_{1};
};

static_assert(kGlobalPriority > static_cast<ContextPriority>(InputContextStack::kCapacity));

} // namespace thj::input