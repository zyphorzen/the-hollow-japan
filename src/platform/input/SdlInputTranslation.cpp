
#include "platform/input/SdlInputTranslation.hpp"

#include <cstdint>

namespace thj::platform {

input::KeyCode translateScancode(SDL_Scancode scancode) noexcept {
    using input::KeyCode;

    switch (scancode) {
    case SDL_SCANCODE_A:
        return KeyCode::A;
    case SDL_SCANCODE_B:
        return KeyCode::B;
    case SDL_SCANCODE_C:
        return KeyCode::C;
    case SDL_SCANCODE_D:
        return KeyCode::D;
    case SDL_SCANCODE_E:
        return KeyCode::E;
    case SDL_SCANCODE_F:
        return KeyCode::F;
    case SDL_SCANCODE_G:
        return KeyCode::G;
    case SDL_SCANCODE_H:
        return KeyCode::H;
    case SDL_SCANCODE_I:
        return KeyCode::I;
    case SDL_SCANCODE_J:
        return KeyCode::J;
    case SDL_SCANCODE_K:
        return KeyCode::K;
    case SDL_SCANCODE_L:
        return KeyCode::L;
    case SDL_SCANCODE_M:
        return KeyCode::M;
    case SDL_SCANCODE_N:
        return KeyCode::N;
    case SDL_SCANCODE_O:
        return KeyCode::O;
    case SDL_SCANCODE_P:
        return KeyCode::P;
    case SDL_SCANCODE_Q:
        return KeyCode::Q;
    case SDL_SCANCODE_R:
        return KeyCode::R;
    case SDL_SCANCODE_S:
        return KeyCode::S;
    case SDL_SCANCODE_T:
        return KeyCode::T;
    case SDL_SCANCODE_U:
        return KeyCode::U;
    case SDL_SCANCODE_V:
        return KeyCode::V;
    case SDL_SCANCODE_W:
        return KeyCode::W;
    case SDL_SCANCODE_X:
        return KeyCode::X;
    case SDL_SCANCODE_Y:
        return KeyCode::Y;
    case SDL_SCANCODE_Z:
        return KeyCode::Z;

    case SDL_SCANCODE_0:
        return KeyCode::Digit0;
    case SDL_SCANCODE_1:
        return KeyCode::Digit1;
    case SDL_SCANCODE_2:
        return KeyCode::Digit2;
    case SDL_SCANCODE_3:
        return KeyCode::Digit3;
    case SDL_SCANCODE_4:
        return KeyCode::Digit4;
    case SDL_SCANCODE_5:
        return KeyCode::Digit5;
    case SDL_SCANCODE_6:
        return KeyCode::Digit6;
    case SDL_SCANCODE_7:
        return KeyCode::Digit7;
    case SDL_SCANCODE_8:
        return KeyCode::Digit8;
    case SDL_SCANCODE_9:
        return KeyCode::Digit9;

    case SDL_SCANCODE_SPACE:
        return KeyCode::Space;
    case SDL_SCANCODE_RETURN:
        return KeyCode::Enter;
    case SDL_SCANCODE_ESCAPE:
        return KeyCode::Escape;
    case SDL_SCANCODE_TAB:
        return KeyCode::Tab;
    case SDL_SCANCODE_BACKSPACE:
        return KeyCode::Backspace;

    case SDL_SCANCODE_LSHIFT:
        return KeyCode::LeftShift;
    case SDL_SCANCODE_RSHIFT:
        return KeyCode::RightShift;
    case SDL_SCANCODE_LCTRL:
        return KeyCode::LeftControl;
    case SDL_SCANCODE_RCTRL:
        return KeyCode::RightControl;
    case SDL_SCANCODE_LALT:
        return KeyCode::LeftAlt;
    case SDL_SCANCODE_RALT:
        return KeyCode::RightAlt;

    case SDL_SCANCODE_UP:
        return KeyCode::Up;
    case SDL_SCANCODE_DOWN:
        return KeyCode::Down;
    case SDL_SCANCODE_LEFT:
        return KeyCode::Left;
    case SDL_SCANCODE_RIGHT:
        return KeyCode::Right;

    case SDL_SCANCODE_F1:
        return KeyCode::F1;
    case SDL_SCANCODE_F2:
        return KeyCode::F2;
    case SDL_SCANCODE_F3:
        return KeyCode::F3;
    case SDL_SCANCODE_F4:
        return KeyCode::F4;
    case SDL_SCANCODE_F5:
        return KeyCode::F5;
    case SDL_SCANCODE_F6:
        return KeyCode::F6;
    case SDL_SCANCODE_F7:
        return KeyCode::F7;
    case SDL_SCANCODE_F8:
        return KeyCode::F8;
    case SDL_SCANCODE_F9:
        return KeyCode::F9;
    case SDL_SCANCODE_F10:
        return KeyCode::F10;
    case SDL_SCANCODE_F11:
        return KeyCode::F11;
    case SDL_SCANCODE_F12:
        return KeyCode::F12;

    default:
        return KeyCode::Unknown;
    }
}

input::MouseButton translateMouseButton(Uint8 button) noexcept {
    using input::MouseButton;

    switch (button) {
    case SDL_BUTTON_LEFT:
        return MouseButton::Left;

    case SDL_BUTTON_MIDDLE:
        return MouseButton::Middle;

    case SDL_BUTTON_RIGHT:
        return MouseButton::Right;

    case SDL_BUTTON_X1:
        return MouseButton::X1;

    case SDL_BUTTON_X2:
        return MouseButton::X2;

    default:
        return MouseButton::Unknown;
    }
}

input::GamepadButton translateGamepadButton(SDL_GamepadButton button) noexcept {
    using input::GamepadButton;

    switch (button) {
    case SDL_GAMEPAD_BUTTON_SOUTH:
        return GamepadButton::South;

    case SDL_GAMEPAD_BUTTON_EAST:
        return GamepadButton::East;

    case SDL_GAMEPAD_BUTTON_WEST:
        return GamepadButton::West;

    case SDL_GAMEPAD_BUTTON_NORTH:
        return GamepadButton::North;

    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
        return GamepadButton::LeftShoulder;

    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
        return GamepadButton::RightShoulder;

    case SDL_GAMEPAD_BUTTON_LEFT_STICK:
        return GamepadButton::LeftStick;

    case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
        return GamepadButton::RightStick;

    case SDL_GAMEPAD_BUTTON_DPAD_UP:
        return GamepadButton::DpadUp;

    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
        return GamepadButton::DpadDown;

    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
        return GamepadButton::DpadLeft;

    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
        return GamepadButton::DpadRight;

    case SDL_GAMEPAD_BUTTON_START:
        return GamepadButton::Start;

    case SDL_GAMEPAD_BUTTON_BACK:
        return GamepadButton::Back;

    case SDL_GAMEPAD_BUTTON_GUIDE:
        return GamepadButton::Guide;

    default:
        return GamepadButton::Unknown;
    }
}

input::GamepadAxis translateGamepadAxis(SDL_GamepadAxis axis) noexcept {
    using input::GamepadAxis;

    switch (axis) {
    case SDL_GAMEPAD_AXIS_LEFTX:
        return GamepadAxis::LeftX;

    case SDL_GAMEPAD_AXIS_LEFTY:
        return GamepadAxis::LeftY;

    case SDL_GAMEPAD_AXIS_RIGHTX:
        return GamepadAxis::RightX;

    case SDL_GAMEPAD_AXIS_RIGHTY:
        return GamepadAxis::RightY;

    case SDL_GAMEPAD_AXIS_LEFT_TRIGGER:
        return GamepadAxis::LeftTrigger;

    case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER:
        return GamepadAxis::RightTrigger;

    default:
        return GamepadAxis::Unknown;
    }
}

std::optional<input::DeviceId> translateDeviceId(SDL_JoystickID id) noexcept {
    if (id == 0) {
        return std::nullopt;
    }

    const auto value = static_cast<std::uint64_t>(id);

    if (value >= input::kInvalidDeviceId) {
        return std::nullopt;
    }

    return static_cast<input::DeviceId>(id);
}

} // namespace thj::platform
