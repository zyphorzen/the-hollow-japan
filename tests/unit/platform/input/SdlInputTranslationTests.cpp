
#include "platform/input/SdlInputTranslation.hpp"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <limits>
#include <set>

using namespace thj::input;
using namespace thj::platform;

TEST_CASE("SDL input translation maps alphabetic scancodes", "[unit][platform][translation]") {
    constexpr std::array scancodes{SDL_SCANCODE_A, SDL_SCANCODE_B, SDL_SCANCODE_C, SDL_SCANCODE_D,
                                   SDL_SCANCODE_E, SDL_SCANCODE_F, SDL_SCANCODE_G, SDL_SCANCODE_H,
                                   SDL_SCANCODE_I, SDL_SCANCODE_J, SDL_SCANCODE_K, SDL_SCANCODE_L,
                                   SDL_SCANCODE_M, SDL_SCANCODE_N, SDL_SCANCODE_O, SDL_SCANCODE_P,
                                   SDL_SCANCODE_Q, SDL_SCANCODE_R, SDL_SCANCODE_S, SDL_SCANCODE_T,
                                   SDL_SCANCODE_U, SDL_SCANCODE_V, SDL_SCANCODE_W, SDL_SCANCODE_X,
                                   SDL_SCANCODE_Y, SDL_SCANCODE_Z};

    for (std::size_t i = 0; i < scancodes.size(); ++i) {
        CAPTURE(i);

        CHECK(translateScancode(scancodes[i]) == static_cast<KeyCode>(i + 1));
    }
}

TEST_CASE("SDL input translation maps numeric and function keys", "[unit][platform][translation]") {
    constexpr std::array digits{SDL_SCANCODE_0, SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3,
                                SDL_SCANCODE_4, SDL_SCANCODE_5, SDL_SCANCODE_6, SDL_SCANCODE_7,
                                SDL_SCANCODE_8, SDL_SCANCODE_9};

    for (std::size_t i = 0; i < digits.size(); ++i) {
        CHECK(translateScancode(digits[i]) ==
              static_cast<KeyCode>(static_cast<std::size_t>(KeyCode::Digit0) + i));
    }

    constexpr std::array functions{SDL_SCANCODE_F1,  SDL_SCANCODE_F2,  SDL_SCANCODE_F3,
                                   SDL_SCANCODE_F4,  SDL_SCANCODE_F5,  SDL_SCANCODE_F6,
                                   SDL_SCANCODE_F7,  SDL_SCANCODE_F8,  SDL_SCANCODE_F9,
                                   SDL_SCANCODE_F10, SDL_SCANCODE_F11, SDL_SCANCODE_F12};

    for (std::size_t i = 0; i < functions.size(); ++i) {
        CHECK(translateScancode(functions[i]) ==
              static_cast<KeyCode>(static_cast<std::size_t>(KeyCode::F1) + i));
    }
}

TEST_CASE("SDL input translation maps special keyboard controls", "[unit][platform][translation]") {
    CHECK(translateScancode(SDL_SCANCODE_SPACE) == KeyCode::Space);
    CHECK(translateScancode(SDL_SCANCODE_RETURN) == KeyCode::Enter);
    CHECK(translateScancode(SDL_SCANCODE_ESCAPE) == KeyCode::Escape);
    CHECK(translateScancode(SDL_SCANCODE_TAB) == KeyCode::Tab);
    CHECK(translateScancode(SDL_SCANCODE_BACKSPACE) == KeyCode::Backspace);

    CHECK(translateScancode(SDL_SCANCODE_LSHIFT) == KeyCode::LeftShift);
    CHECK(translateScancode(SDL_SCANCODE_RSHIFT) == KeyCode::RightShift);
    CHECK(translateScancode(SDL_SCANCODE_LCTRL) == KeyCode::LeftControl);
    CHECK(translateScancode(SDL_SCANCODE_RCTRL) == KeyCode::RightControl);
    CHECK(translateScancode(SDL_SCANCODE_LALT) == KeyCode::LeftAlt);
    CHECK(translateScancode(SDL_SCANCODE_RALT) == KeyCode::RightAlt);

    CHECK(translateScancode(SDL_SCANCODE_UP) == KeyCode::Up);
    CHECK(translateScancode(SDL_SCANCODE_DOWN) == KeyCode::Down);
    CHECK(translateScancode(SDL_SCANCODE_LEFT) == KeyCode::Left);
    CHECK(translateScancode(SDL_SCANCODE_RIGHT) == KeyCode::Right);

    CHECK(translateScancode(SDL_SCANCODE_UNKNOWN) == KeyCode::Unknown);

    CHECK(translateScancode(SDL_SCANCODE_F13) == KeyCode::Unknown);

    std::set<KeyCode> mapped;

    for (int i = 0; i < SDL_SCANCODE_COUNT; ++i) {
        const auto key = translateScancode(static_cast<SDL_Scancode>(i));

        if (key != KeyCode::Unknown) {
            REQUIRE(mapped.insert(key).second);
        }
    }

    CHECK(mapped.size() == static_cast<std::size_t>(KeyCode::Count) - 1);
}

TEST_CASE("SDL input translation maps standard mouse buttons", "[unit][platform][translation]") {
    CHECK(translateMouseButton(SDL_BUTTON_LEFT) == MouseButton::Left);
    CHECK(translateMouseButton(SDL_BUTTON_MIDDLE) == MouseButton::Middle);
    CHECK(translateMouseButton(SDL_BUTTON_RIGHT) == MouseButton::Right);
    CHECK(translateMouseButton(SDL_BUTTON_X1) == MouseButton::X1);
    CHECK(translateMouseButton(SDL_BUTTON_X2) == MouseButton::X2);

    CHECK(translateMouseButton(0) == MouseButton::Unknown);
    CHECK(translateMouseButton(255) == MouseButton::Unknown);
}

TEST_CASE("SDL input translation maps standard gamepad buttons", "[unit][platform][translation]") {
    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_SOUTH) == GamepadButton::South);
    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_EAST) == GamepadButton::East);
    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_WEST) == GamepadButton::West);
    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_NORTH) == GamepadButton::North);

    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) == GamepadButton::LeftShoulder);
    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) ==
          GamepadButton::RightShoulder);

    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_LEFT_STICK) == GamepadButton::LeftStick);
    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_RIGHT_STICK) == GamepadButton::RightStick);

    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_DPAD_UP) == GamepadButton::DpadUp);
    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_DPAD_DOWN) == GamepadButton::DpadDown);
    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_DPAD_LEFT) == GamepadButton::DpadLeft);
    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_DPAD_RIGHT) == GamepadButton::DpadRight);

    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_START) == GamepadButton::Start);
    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_BACK) == GamepadButton::Back);
    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_GUIDE) == GamepadButton::Guide);

    CHECK(translateGamepadButton(SDL_GAMEPAD_BUTTON_INVALID) == GamepadButton::Unknown);
}

TEST_CASE("SDL input translation maps axes and validates device IDs",
          "[unit][platform][translation]") {
    CHECK(translateGamepadAxis(SDL_GAMEPAD_AXIS_LEFTX) == GamepadAxis::LeftX);
    CHECK(translateGamepadAxis(SDL_GAMEPAD_AXIS_LEFTY) == GamepadAxis::LeftY);
    CHECK(translateGamepadAxis(SDL_GAMEPAD_AXIS_RIGHTX) == GamepadAxis::RightX);
    CHECK(translateGamepadAxis(SDL_GAMEPAD_AXIS_RIGHTY) == GamepadAxis::RightY);
    CHECK(translateGamepadAxis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER) == GamepadAxis::LeftTrigger);
    CHECK(translateGamepadAxis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) == GamepadAxis::RightTrigger);

    CHECK(translateGamepadAxis(SDL_GAMEPAD_AXIS_INVALID) == GamepadAxis::Unknown);

    CHECK_FALSE(translateDeviceId(0).has_value());

    CHECK_FALSE(translateDeviceId(std::numeric_limits<SDL_JoystickID>::max()).has_value());

    const auto valid = translateDeviceId(42);

    REQUIRE(valid.has_value());

    CHECK(*valid == 42);
}
