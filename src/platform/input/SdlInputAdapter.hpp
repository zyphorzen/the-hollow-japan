
#pragma once

#include "input/InputSystem.hpp"
#include "platform/input/SdlGamepadManager.hpp"

#include <SDL3/SDL.h>

#include <cstddef>
#include <optional>

namespace thj::platform {

class SdlInputAdapter final {
  public:
    explicit SdlInputAdapter(SDL_WindowID windowId, bool initiallyFocused);

    ~SdlInputAdapter() = default;

    SdlInputAdapter(const SdlInputAdapter &) = delete;

    SdlInputAdapter &operator=(const SdlInputAdapter &) = delete;

    SdlInputAdapter(SdlInputAdapter &&) = delete;

    SdlInputAdapter &operator=(SdlInputAdapter &&) = delete;

    std::size_t discoverGamepads();

    bool processEvent(const SDL_Event &event);

    [[nodiscard]] SDL_WindowID windowId() const noexcept;

    [[nodiscard]] std::optional<input::DeviceId> primaryGamepad() const noexcept;

    [[nodiscard]] std::size_t gamepadCount() const noexcept;

    [[nodiscard]] input::InputSystem &inputSystem() noexcept;

    [[nodiscard]] const input::InputSystem &inputSystem() const noexcept;

  private:
    bool processKeyboard(const SDL_KeyboardEvent &event) noexcept;

    bool processMouseButton(const SDL_MouseButtonEvent &event) noexcept;

    bool processGamepadButton(const SDL_GamepadButtonEvent &event) noexcept;

    bool processGamepadAxis(const SDL_GamepadAxisEvent &event) noexcept;

    void updatePrimaryGamepad();

    SDL_WindowID windowId_{};

    input::InputSystem input_;

    SdlGamepadManager gamepads_;

    std::optional<input::DeviceId> primary_;
};

} // namespace thj::platform
