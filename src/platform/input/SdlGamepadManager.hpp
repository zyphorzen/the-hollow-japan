
#pragma once

#include "input/InputSystem.hpp"

#include <SDL3/SDL.h>

#include <cstddef>
#include <map>
#include <memory>
#include <optional>

namespace thj::platform {

class SdlGamepadManager final {
  public:
    explicit SdlGamepadManager(input::InputSystem &input);

    ~SdlGamepadManager() noexcept;

    SdlGamepadManager(const SdlGamepadManager &) = delete;

    SdlGamepadManager &operator=(const SdlGamepadManager &) = delete;

    SdlGamepadManager(SdlGamepadManager &&) = delete;

    SdlGamepadManager &operator=(SdlGamepadManager &&) = delete;

    std::size_t discover();

    bool open(SDL_JoystickID instanceId);

    bool close(SDL_JoystickID instanceId) noexcept;

    bool remap(SDL_JoystickID instanceId) noexcept;

    void closeAll() noexcept;

    [[nodiscard]] bool contains(SDL_JoystickID instanceId) const noexcept;

    [[nodiscard]] std::size_t count() const noexcept;

    [[nodiscard]] std::optional<input::DeviceId> firstDevice() const noexcept;

  private:
    struct GamepadDeleter {
        void operator()(SDL_Gamepad *gamepad) const noexcept;
    };

    using GamepadHandle = std::unique_ptr<SDL_Gamepad, GamepadDeleter>;

    input::InputSystem &input_;

    std::map<SDL_JoystickID, GamepadHandle> gamepads_;
};

} // namespace thj::platform
