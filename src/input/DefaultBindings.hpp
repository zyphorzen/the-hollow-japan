#pragma once

#include "input/ActionMap.hpp"

#include <optional>

namespace thj::input {

inline constexpr InputValue kDefaultTriggerDeadzone = 2000;

[[nodiscard]] ActionMap makeDefaultKeyboardMouseMap();

[[nodiscard]] ActionMap makeDefaultGamepadMap(DeviceId deviceId);

[[nodiscard]] ActionMap makeDefaultActionMap(std::optional<DeviceId> gamepadId = std::nullopt);

} // namespace thj::input