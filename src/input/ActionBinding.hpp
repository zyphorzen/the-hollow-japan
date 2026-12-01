
#pragma once

#include "input/InputAction.hpp"
#include "input/InputMath.hpp"
#include "input/InputTypes.hpp"

#include <cstdint>

namespace thj::input {

enum class BindingMode : std::uint8_t { Digital = 0, PositiveAxis = 1, NegativeAxis = 2 };

struct ActionBinding {
    InputAction action{InputAction::Unknown};

    InputControl control{};

    BindingMode mode{BindingMode::Digital};

    InputValue deadzone{};

    constexpr bool operator==(const ActionBinding &) const noexcept = default;

    [[nodiscard]] constexpr bool valid() const noexcept {
        if (!isValidAction(action) || !control.valid()) {
            return false;
        }

        switch (mode) {
        case BindingMode::Digital:
            return control.isDigital() && deadzone == 0;

        case BindingMode::PositiveAxis:
        case BindingMode::NegativeAxis:
            if (!control.isAnalog() || deadzone < 0 || deadzone >= kInputMax) {
                return false;
            }

            if (mode == BindingMode::NegativeAxis) {
                const auto axis = static_cast<GamepadAxis>(control.code);

                if (axis == GamepadAxis::LeftTrigger || axis == GamepadAxis::RightTrigger) {
                    return false;
                }
            }

            return true;
        }

        return false;
    }

    [[nodiscard]] constexpr bool sameIdentity(const ActionBinding &other) const noexcept {
        return action == other.action && control == other.control && mode == other.mode;
    }

    [[nodiscard]] static constexpr ActionBinding digital(InputAction action,
                                                         InputControl control) noexcept {
        return {action, control, BindingMode::Digital, 0};
    }

    [[nodiscard]] static constexpr ActionBinding
    positiveAxis(InputAction action, InputControl control,
                 InputValue deadzone = kDefaultDeadzone) noexcept {
        return {action, control, BindingMode::PositiveAxis, deadzone};
    }

    [[nodiscard]] static constexpr ActionBinding
    negativeAxis(InputAction action, InputControl control,
                 InputValue deadzone = kDefaultDeadzone) noexcept {
        return {action, control, BindingMode::NegativeAxis, deadzone};
    }
};

[[nodiscard]] constexpr InputValue evaluateBinding(const ActionBinding &binding,
                                                   InputValue physicalValue) noexcept {
    if (!binding.valid()) {
        return kInputNeutral;
    }

    switch (binding.mode) {
    case BindingMode::Digital:
        return digitalValue(physicalValue > 0);

    case BindingMode::PositiveAxis: {
        const auto filtered = applyDeadzone(physicalValue, binding.deadzone);

        return clampIntensity(filtered);
    }

    case BindingMode::NegativeAxis: {
        const auto filtered = applyDeadzone(physicalValue, binding.deadzone);

        return clampIntensity(-static_cast<std::int32_t>(filtered));
    }
    }

    return kInputNeutral;
}

} // namespace thj::input
