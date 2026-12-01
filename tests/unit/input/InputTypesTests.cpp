
#include "input/InputTypes.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <type_traits>

using thj::input::DeviceId;
using thj::input::GamepadAxis;
using thj::input::GamepadButton;
using thj::input::InputControl;
using thj::input::InputControlType;
using thj::input::InputDevice;
using thj::input::InputDeviceType;
using thj::input::InputValue;
using thj::input::InputVector2;
using thj::input::KeyCode;
using thj::input::MouseButton;

using thj::input::kDefaultDeviceId;
using thj::input::kInputMax;
using thj::input::kInputMin;
using thj::input::kInputNeutral;
using thj::input::kInvalidDeviceId;

TEST_CASE("Input primitives use fixed width representations", "[unit][input][types]") {
    STATIC_REQUIRE(std::is_same_v<InputValue, std::int16_t>);

    STATIC_REQUIRE(std::is_same_v<DeviceId, std::uint32_t>);

    STATIC_REQUIRE(kInputMin == -32767);
    STATIC_REQUIRE(kInputMax == 32767);
    STATIC_REQUIRE(kInputNeutral == 0);

    STATIC_REQUIRE(kInputMin == -kInputMax);

    STATIC_REQUIRE(std::is_trivially_copyable_v<InputDevice>);

    STATIC_REQUIRE(std::is_trivially_copyable_v<InputControl>);
}

TEST_CASE("Input devices validate device identity", "[unit][input][types]") {
    constexpr InputDevice keyboard{InputDeviceType::Keyboard, kDefaultDeviceId};

    constexpr InputDevice mouse{InputDeviceType::Mouse, kDefaultDeviceId};

    constexpr InputDevice gamepad{InputDeviceType::Gamepad, 42};

    CHECK(keyboard.valid());
    CHECK(mouse.valid());
    CHECK(gamepad.valid());

    CHECK(keyboard != mouse);
    CHECK(keyboard != gamepad);

    CHECK_FALSE((InputDevice{InputDeviceType::Keyboard, 1}).valid());

    CHECK_FALSE((InputDevice{InputDeviceType::Mouse, 1}).valid());

    CHECK_FALSE((InputDevice{InputDeviceType::Gamepad, kInvalidDeviceId}).valid());

    CHECK_FALSE((InputDevice{static_cast<InputDeviceType>(255), 0}).valid());
}

TEST_CASE("Input controls provide typed factory methods", "[unit][input][types]") {
    constexpr auto key = InputControl::key(KeyCode::W);

    constexpr auto mouse = InputControl::mouse(MouseButton::Left);

    constexpr auto button = InputControl::gamepadButton(7, GamepadButton::South);

    constexpr auto axis = InputControl::gamepadAxis(7, GamepadAxis::LeftX);

    STATIC_REQUIRE(key.valid());
    STATIC_REQUIRE(mouse.valid());
    STATIC_REQUIRE(button.valid());
    STATIC_REQUIRE(axis.valid());

    CHECK(key.type == InputControlType::KeyboardKey);

    CHECK(mouse.type == InputControlType::MouseButton);

    CHECK(button.type == InputControlType::GamepadButton);

    CHECK(axis.type == InputControlType::GamepadAxis);

    CHECK(button.device.id == 7);
    CHECK(axis.device.id == 7);

    CHECK(key.isDigital());
    CHECK(mouse.isDigital());
    CHECK(button.isDigital());

    CHECK_FALSE(axis.isDigital());

    CHECK(axis.isAnalog());
    CHECK_FALSE(button.isAnalog());
}

TEST_CASE("Input controls reject invalid codes and device mismatches", "[unit][input][types]") {
    CHECK_FALSE(InputControl{}.valid());

    CHECK_FALSE(InputControl::key(KeyCode::Unknown).valid());

    CHECK_FALSE(InputControl::key(KeyCode::Count).valid());

    CHECK_FALSE(InputControl::mouse(MouseButton::Count).valid());

    CHECK_FALSE(InputControl::gamepadButton(1, GamepadButton::Unknown).valid());

    CHECK_FALSE(InputControl::gamepadAxis(1, GamepadAxis::Count).valid());

    CHECK_FALSE(InputControl::gamepadAxis(kInvalidDeviceId, GamepadAxis::LeftX).valid());

    InputControl mismatch{{InputDeviceType::Mouse, kDefaultDeviceId},
                          InputControlType::KeyboardKey,
                          static_cast<std::uint16_t>(KeyCode::W)};

    CHECK_FALSE(mismatch.valid());
    CHECK_FALSE(mismatch.isAnalog());
    CHECK_FALSE(mismatch.isDigital());

    mismatch.type = static_cast<InputControlType>(255);

    CHECK_FALSE(mismatch.valid());
}

TEST_CASE("Input controls distinguish physical device instances", "[unit][input][types]") {
    constexpr auto first = InputControl::gamepadButton(1, GamepadButton::South);

    constexpr auto second = InputControl::gamepadButton(2, GamepadButton::South);

    constexpr auto otherButton = InputControl::gamepadButton(1, GamepadButton::East);

    constexpr auto analog = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    CHECK(first != second);
    CHECK(first != otherButton);
    CHECK(first != analog);

    CHECK(first == first);
    CHECK(first < second);

    CHECK(InputControl::key(KeyCode::W) != InputControl::key(KeyCode::S));

    constexpr InputVector2 neutral{};

    STATIC_REQUIRE(neutral.x == 0);
    STATIC_REQUIRE(neutral.y == 0);

    CHECK(neutral != InputVector2{1, 0});
}
