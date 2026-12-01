#pragma once

#include <compare>
#include <cstdint>
#include <limits>

namespace thj::input {

using InputValue = std::int16_t;
using DeviceId = std::uint32_t;

inline constexpr InputValue kInputMin = -32767;
inline constexpr InputValue kInputNeutral = 0;
inline constexpr InputValue kInputMax = 32767;

inline constexpr DeviceId kDefaultDeviceId = 0;

inline constexpr DeviceId kInvalidDeviceId = std::numeric_limits<DeviceId>::max();

enum class InputDeviceType : std::uint8_t { Keyboard = 0, Mouse = 1, Gamepad = 2 };

enum class KeyCode : std::uint16_t {
    Unknown = 0,

    A = 1,
    B = 2,
    C = 3,
    D = 4,
    E = 5,
    F = 6,
    G = 7,
    H = 8,
    I = 9,
    J = 10,
    K = 11,
    L = 12,
    M = 13,
    N = 14,
    O = 15,
    P = 16,
    Q = 17,
    R = 18,
    S = 19,
    T = 20,
    U = 21,
    V = 22,
    W = 23,
    X = 24,
    Y = 25,
    Z = 26,

    Digit0 = 27,
    Digit1 = 28,
    Digit2 = 29,
    Digit3 = 30,
    Digit4 = 31,
    Digit5 = 32,
    Digit6 = 33,
    Digit7 = 34,
    Digit8 = 35,
    Digit9 = 36,

    Space = 37,
    Enter = 38,
    Escape = 39,
    Tab = 40,
    Backspace = 41,

    LeftShift = 42,
    RightShift = 43,
    LeftControl = 44,
    RightControl = 45,
    LeftAlt = 46,
    RightAlt = 47,

    Up = 48,
    Down = 49,
    Left = 50,
    Right = 51,

    F1 = 52,
    F2 = 53,
    F3 = 54,
    F4 = 55,
    F5 = 56,
    F6 = 57,
    F7 = 58,
    F8 = 59,
    F9 = 60,
    F10 = 61,
    F11 = 62,
    F12 = 63,

    Count = 64
};

enum class MouseButton : std::uint16_t {
    Unknown = 0,
    Left = 1,
    Middle = 2,
    Right = 3,
    X1 = 4,
    X2 = 5,
    Count = 6
};

enum class GamepadButton : std::uint16_t {
    Unknown = 0,

    South = 1,
    East = 2,
    West = 3,
    North = 4,

    LeftShoulder = 5,
    RightShoulder = 6,

    LeftStick = 7,
    RightStick = 8,

    DpadUp = 9,
    DpadDown = 10,
    DpadLeft = 11,
    DpadRight = 12,

    Start = 13,
    Back = 14,
    Guide = 15,

    Count = 16
};

enum class GamepadAxis : std::uint16_t {
    Unknown = 0,

    LeftX = 1,
    LeftY = 2,
    RightX = 3,
    RightY = 4,

    LeftTrigger = 5,
    RightTrigger = 6,

    Count = 7
};

enum class InputControlType : std::uint8_t {
    KeyboardKey = 0,
    MouseButton = 1,
    GamepadButton = 2,
    GamepadAxis = 3
};

struct InputDevice {
    InputDeviceType type{InputDeviceType::Keyboard};

    DeviceId id{kDefaultDeviceId};

    constexpr auto operator<=>(const InputDevice &) const noexcept = default;

    [[nodiscard]] constexpr bool valid() const noexcept {
        if (id == kInvalidDeviceId) {
            return false;
        }

        switch (type) {
        case InputDeviceType::Keyboard:
        case InputDeviceType::Mouse:

            return id == kDefaultDeviceId;

        case InputDeviceType::Gamepad:
            return true;
        }

        return false;
    }
};

struct InputControl {
    InputDevice device{};

    InputControlType type{InputControlType::KeyboardKey};

    std::uint16_t code{};

    constexpr auto operator<=>(const InputControl &) const noexcept = default;

    [[nodiscard]] constexpr bool valid() const noexcept {
        if (!device.valid() || code == 0) {
            return false;
        }

        switch (type) {
        case InputControlType::KeyboardKey:
            return device.type == InputDeviceType::Keyboard &&
                   code < static_cast<std::uint16_t>(KeyCode::Count);

        case InputControlType::MouseButton:
            return device.type == InputDeviceType::Mouse &&
                   code < static_cast<std::uint16_t>(MouseButton::Count);

        case InputControlType::GamepadButton:
            return device.type == InputDeviceType::Gamepad &&
                   code < static_cast<std::uint16_t>(GamepadButton::Count);

        case InputControlType::GamepadAxis:
            return device.type == InputDeviceType::Gamepad &&
                   code < static_cast<std::uint16_t>(GamepadAxis::Count);
        }

        return false;
    }

    [[nodiscard]] constexpr bool isAnalog() const noexcept {
        return valid() && type == InputControlType::GamepadAxis;
    }

    [[nodiscard]] constexpr bool isDigital() const noexcept {
        return valid() && type != InputControlType::GamepadAxis;
    }

    [[nodiscard]] static constexpr InputControl key(KeyCode key) noexcept {
        return {{InputDeviceType::Keyboard, kDefaultDeviceId},
                InputControlType::KeyboardKey,
                static_cast<std::uint16_t>(key)};
    }

    [[nodiscard]] static constexpr InputControl mouse(MouseButton button) noexcept {
        return {{InputDeviceType::Mouse, kDefaultDeviceId},
                InputControlType::MouseButton,
                static_cast<std::uint16_t>(button)};
    }

    [[nodiscard]] static constexpr InputControl gamepadButton(DeviceId deviceId,
                                                              GamepadButton button) noexcept {
        return {{InputDeviceType::Gamepad, deviceId},
                InputControlType::GamepadButton,
                static_cast<std::uint16_t>(button)};
    }

    [[nodiscard]] static constexpr InputControl gamepadAxis(DeviceId deviceId,
                                                            GamepadAxis axis) noexcept {
        return {{InputDeviceType::Gamepad, deviceId},
                InputControlType::GamepadAxis,
                static_cast<std::uint16_t>(axis)};
    }
};

struct InputVector2 {
    InputValue x{};
    InputValue y{};

    constexpr bool operator==(const InputVector2 &) const noexcept = default;
};

} // namespace thj::input
