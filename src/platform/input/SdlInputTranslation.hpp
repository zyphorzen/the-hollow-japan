#pragma once

#include "input/InputTypes.hpp"

#include <SDL3/SDL.h>

#include <optional>

namespace thj::platform {

[[nodiscard]] input::KeyCode translateScancode(SDL_Scancode scancode) noexcept;

[[nodiscard]] input::MouseButton translateMouseButton(Uint8 button) noexcept;

[[nodiscard]] input::GamepadButton translateGamepadButton(SDL_GamepadButton button) noexcept;

[[nodiscard]] input::GamepadAxis translateGamepadAxis(SDL_GamepadAxis axis) noexcept;

[[nodiscard]] std::optional<input::DeviceId> translateDeviceId(SDL_JoystickID id) noexcept;

} // namespace thj::platform