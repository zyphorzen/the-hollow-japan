#pragma once

#include <SDL3/SDL.h>

#include <stdexcept>
#include <string>

namespace thj::testing {

class VirtualGamepad final {
  public:
    VirtualGamepad() {
        SDL_VirtualJoystickDesc description;

        SDL_INIT_INTERFACE(&description);

        description.type = SDL_JOYSTICK_TYPE_GAMEPAD;

        description.name = "THJ Virtual Gamepad";

        description.naxes = 6;
        description.nbuttons = 15;

        description.axis_mask = (1u << 6u) - 1u;

        description.button_mask = (1u << 15u) - 1u;

        id_ = SDL_AttachVirtualJoystick(&description);

        if (id_ == 0) {
            throw std::runtime_error(std::string{"Cannot attach virtual gamepad: "} +
                                     SDL_GetError());
        }
    }

    ~VirtualGamepad() noexcept {
        if (id_ != 0) {
            (void)SDL_DetachVirtualJoystick(id_);
        }
    }

    VirtualGamepad(const VirtualGamepad &) = delete;

    VirtualGamepad &operator=(const VirtualGamepad &) = delete;

    VirtualGamepad(VirtualGamepad &&) = delete;

    VirtualGamepad &operator=(VirtualGamepad &&) = delete;

    [[nodiscard]] SDL_JoystickID id() const noexcept { return id_; }

    bool detach() noexcept {
        if (id_ == 0) {
            return false;
        }

        if (!SDL_DetachVirtualJoystick(id_)) {
            return false;
        }

        id_ = 0;

        return true;
    }

  private:
    SDL_JoystickID id_{};
};

} // namespace thj::testing