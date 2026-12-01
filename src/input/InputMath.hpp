
#pragma once

#include "input/InputTypes.hpp"

#include <cstdint>

namespace thj::input {

inline constexpr InputValue kDefaultDeadzone = 6000;

[[nodiscard]] constexpr InputValue clampInput(std::int32_t value) noexcept {
    if (value < kInputMin) {
        return kInputMin;
    }

    if (value > kInputMax) {
        return kInputMax;
    }

    return static_cast<InputValue>(value);
}

[[nodiscard]] constexpr InputValue clampIntensity(std::int32_t value) noexcept {
    if (value <= 0) {
        return kInputNeutral;
    }

    if (value >= kInputMax) {
        return kInputMax;
    }

    return static_cast<InputValue>(value);
}

[[nodiscard]] constexpr InputValue digitalValue(bool active) noexcept {
    return active ? kInputMax : kInputNeutral;
}

[[nodiscard]] constexpr InputValue normalizeAxis(std::int32_t rawValue) noexcept {
    return clampInput(rawValue);
}

[[nodiscard]] constexpr InputValue normalizeTrigger(std::int32_t rawValue) noexcept {
    return clampIntensity(rawValue);
}

[[nodiscard]] constexpr InputValue applyDeadzone(InputValue value,
                                                 InputValue threshold = kDefaultDeadzone) noexcept {
    constexpr std::int32_t maximum = kInputMax;

    const auto normalized = static_cast<std::int32_t>(clampInput(value));

    const auto deadzone = static_cast<std::int32_t>(clampIntensity(threshold));

    const auto magnitude = normalized < 0 ? -normalized : normalized;

    if (deadzone >= maximum || magnitude <= deadzone) {
        return kInputNeutral;
    }

    const auto scaled = (magnitude - deadzone) * maximum / (maximum - deadzone);

    return static_cast<InputValue>(normalized < 0 ? -scaled : scaled);
}

[[nodiscard]] constexpr InputValue composeAxis(InputValue negative, InputValue positive) noexcept {
    const auto lhs = static_cast<std::int32_t>(clampIntensity(negative));

    const auto rhs = static_cast<std::int32_t>(clampIntensity(positive));

    return clampInput(rhs - lhs);
}

namespace detail {

[[nodiscard]] constexpr std::uint32_t integerSqrt(std::uint32_t value) noexcept {
    std::uint32_t low = 0;
    std::uint32_t high = 65535;

    while (low < high) {
        const auto middle = low + (high - low + 1) / 2;

        if (middle <= value / middle) {
            low = middle;
        } else {
            high = middle - 1;
        }
    }

    return low;
}

} // namespace detail

[[nodiscard]] constexpr InputVector2 limitMagnitude(InputVector2 vector) noexcept {
    constexpr std::int64_t maximum = kInputMax;

    const auto x = static_cast<std::int64_t>(clampInput(vector.x));

    const auto y = static_cast<std::int64_t>(clampInput(vector.y));

    const auto squared = static_cast<std::uint32_t>(x * x + y * y);

    constexpr auto maximumSquared = static_cast<std::uint32_t>(maximum * maximum);

    if (squared <= maximumSquared) {
        return {static_cast<InputValue>(x), static_cast<InputValue>(y)};
    }

    auto magnitude = detail::integerSqrt(squared);

    if (static_cast<std::uint64_t>(magnitude) * magnitude < squared) {
        ++magnitude;
    }

    return {static_cast<InputValue>(x * maximum / magnitude),
            static_cast<InputValue>(y * maximum / magnitude)};
}

[[nodiscard]] constexpr InputVector2 composeMovement(InputValue left, InputValue right,
                                                     InputValue up, InputValue down) noexcept {
    return limitMagnitude({composeAxis(left, right), composeAxis(up, down)});
}

} // namespace thj::input
