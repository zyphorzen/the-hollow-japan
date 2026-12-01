
#include "input/PhysicalInputState.hpp"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <limits>
#include <type_traits>
#include <vector>

using thj::input::DeviceId;
using thj::input::GamepadAxis;
using thj::input::GamepadButton;
using thj::input::InputControl;
using thj::input::InputDevice;
using thj::input::InputDeviceType;
using thj::input::KeyCode;
using thj::input::MouseButton;

using thj::input::PhysicalControlState;
using thj::input::PhysicalInputState;

using thj::input::kDefaultDeviceId;
using thj::input::kInputMax;
using thj::input::kInputMin;
using thj::input::kInvalidDeviceId;

namespace {

constexpr InputDevice kKeyboard{InputDeviceType::Keyboard, kDefaultDeviceId};

constexpr InputDevice kMouse{InputDeviceType::Mouse, kDefaultDeviceId};

constexpr InputDevice gamepad(DeviceId id) noexcept { return {InputDeviceType::Gamepad, id}; }

} // namespace

TEST_CASE("Physical input starts in neutral state", "[unit][input][physical]") {
    PhysicalInputState input;

    CHECK(input.isFocused());

    CHECK(input.isConnected(kKeyboard));
    CHECK(input.isConnected(kMouse));

    CHECK_FALSE(input.isConnected(gamepad(1)));

    CHECK(input.gamepadCount() == 0);
    CHECK(input.connectedGamepads().empty());

    CHECK(input.get(InputControl::key(KeyCode::W)) == PhysicalControlState{});

    CHECK(input.get(InputControl::mouse(MouseButton::Left)) == PhysicalControlState{});

    STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<PhysicalInputState>);

    STATIC_REQUIRE_FALSE(std::is_move_constructible_v<PhysicalInputState>);
}

TEST_CASE("Physical input tracks keyboard activation", "[unit][input][physical]") {
    PhysicalInputState input;

    constexpr auto key = InputControl::key(KeyCode::W);

    REQUIRE(input.setDigital(key, true));

    CHECK(input.value(key) == kInputMax);
    CHECK(input.held(key));
    CHECK(input.pressed(key));
    CHECK_FALSE(input.released(key));

    input.clearTransitions();

    CHECK(input.held(key));
    CHECK_FALSE(input.pressed(key));

    REQUIRE(input.setDigital(key, false));

    CHECK(input.value(key) == 0);
    CHECK_FALSE(input.held(key));
    CHECK_FALSE(input.pressed(key));
    CHECK(input.released(key));
}

TEST_CASE("Physical input ignores duplicate transition events", "[unit][input][physical]") {
    PhysicalInputState input;

    constexpr auto key = InputControl::key(KeyCode::Space);

    REQUIRE(input.setDigital(key, false));

    CHECK_FALSE(input.released(key));

    REQUIRE(input.setDigital(key, true));

    CHECK(input.pressed(key));

    input.clearTransitions();

    REQUIRE(input.setDigital(key, true));
    REQUIRE(input.setDigital(key, true));

    CHECK(input.held(key));

    CHECK_FALSE(input.pressed(key));
    CHECK_FALSE(input.released(key));

    REQUIRE(input.setDigital(key, false));

    CHECK(input.released(key));

    input.clearTransitions();

    REQUIRE(input.setDigital(key, false));

    CHECK_FALSE(input.pressed(key));
    CHECK_FALSE(input.released(key));
}

TEST_CASE("Physical input accumulates rapid digital transitions", "[unit][input][physical]") {
    PhysicalInputState input;

    constexpr auto key = InputControl::key(KeyCode::E);

    REQUIRE(input.setDigital(key, true));
    REQUIRE(input.setDigital(key, false));

    CHECK_FALSE(input.held(key));

    CHECK(input.pressed(key));
    CHECK(input.released(key));

    REQUIRE(input.setDigital(key, true));

    CHECK(input.held(key));
    CHECK(input.pressed(key));
    CHECK(input.released(key));

    input.clearTransitions();

    CHECK(input.held(key));
    CHECK(input.value(key) == kInputMax);

    CHECK_FALSE(input.pressed(key));
    CHECK_FALSE(input.released(key));
}

TEST_CASE("Physical input isolates keyboard and mouse controls", "[unit][input][physical]") {
    PhysicalInputState input;

    constexpr auto key = InputControl::key(KeyCode::A);

    constexpr auto mouse = InputControl::mouse(MouseButton::Left);

    REQUIRE(input.setDigital(key, true));

    CHECK(input.held(key));
    CHECK_FALSE(input.held(mouse));

    REQUIRE(input.setDigital(mouse, true));
    REQUIRE(input.setDigital(key, false));

    CHECK_FALSE(input.held(key));
    CHECK(input.held(mouse));

    CHECK(input.released(key));
    CHECK_FALSE(input.released(mouse));
}

TEST_CASE("Physical input validates gamepad registration", "[unit][input][physical]") {
    PhysicalInputState input;

    CHECK_FALSE(input.connectGamepad(kInvalidDeviceId));

    CHECK_FALSE(input.disconnectGamepad(99));

    REQUIRE(input.connectGamepad(42));

    CHECK(input.isConnected(gamepad(42)));
    CHECK(input.gamepadCount() == 1);

    CHECK_FALSE(input.connectGamepad(42));
    CHECK(input.gamepadCount() == 1);

    REQUIRE(input.connectGamepad(7));
    REQUIRE(input.connectGamepad(1));

    const std::vector<DeviceId> expected{1, 7, 42};

    CHECK(input.connectedGamepads() == expected);
    CHECK(input.gamepadCount() == 3);
}

TEST_CASE("Physical input isolates multiple gamepad instances", "[unit][input][physical]") {
    PhysicalInputState input;

    REQUIRE(input.connectGamepad(1));
    REQUIRE(input.connectGamepad(2));

    constexpr auto first = InputControl::gamepadButton(1, GamepadButton::South);

    constexpr auto second = InputControl::gamepadButton(2, GamepadButton::South);

    REQUIRE(input.setDigital(first, true));

    CHECK(input.held(first));
    CHECK_FALSE(input.held(second));

    REQUIRE(input.setDigital(second, true));
    REQUIRE(input.setDigital(first, false));

    CHECK_FALSE(input.held(first));
    CHECK(input.held(second));

    constexpr auto axisA = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    constexpr auto axisB = InputControl::gamepadAxis(2, GamepadAxis::LeftX);

    REQUIRE(input.setAnalog(axisA, 12000));
    REQUIRE(input.setAnalog(axisB, -18000));

    CHECK(input.value(axisA) == 12000);
    CHECK(input.value(axisB) == -18000);
}

TEST_CASE("Physical input normalizes signed analog axes", "[unit][input][physical]") {
    PhysicalInputState input;

    REQUIRE(input.connectGamepad(1));

    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    REQUIRE(input.setAnalog(axis, -32768));

    CHECK(input.value(axis) == kInputMin);
    CHECK(input.held(axis));
    CHECK(input.pressed(axis));

    REQUIRE(input.setAnalog(axis, 32768));

    CHECK(input.value(axis) == kInputMax);

    REQUIRE(input.setAnalog(axis, std::numeric_limits<std::int32_t>::max()));

    CHECK(input.value(axis) == kInputMax);

    REQUIRE(input.setAnalog(axis, std::numeric_limits<std::int32_t>::min()));

    CHECK(input.value(axis) == kInputMin);

    REQUIRE(input.setAnalog(axis, 0));

    CHECK_FALSE(input.held(axis));
    CHECK(input.released(axis));
}

TEST_CASE("Physical input normalizes gamepad triggers", "[unit][input][physical]") {
    PhysicalInputState input;

    REQUIRE(input.connectGamepad(1));

    constexpr auto left = InputControl::gamepadAxis(1, GamepadAxis::LeftTrigger);

    constexpr auto right = InputControl::gamepadAxis(1, GamepadAxis::RightTrigger);

    REQUIRE(input.setAnalog(left, -1000));

    CHECK(input.value(left) == 0);
    CHECK_FALSE(input.held(left));

    REQUIRE(input.setAnalog(left, 12345));

    CHECK(input.value(left) == 12345);
    CHECK(input.held(left));
    CHECK(input.pressed(left));

    CHECK(input.value(right) == 0);

    REQUIRE(input.setAnalog(right, 50000));

    CHECK(input.value(right) == kInputMax);

    REQUIRE(input.setAnalog(left, -1));

    CHECK(input.value(left) == 0);
    CHECK(input.released(left));
}

TEST_CASE("Physical input tracks analog activation transitions", "[unit][input][physical]") {
    PhysicalInputState input;

    REQUIRE(input.connectGamepad(1));

    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftY);

    REQUIRE(input.setAnalog(axis, 100));

    CHECK(input.held(axis));
    CHECK(input.pressed(axis));

    input.clearTransitions();

    REQUIRE(input.setAnalog(axis, 12000));
    REQUIRE(input.setAnalog(axis, -12000));

    CHECK(input.held(axis));

    CHECK_FALSE(input.pressed(axis));
    CHECK_FALSE(input.released(axis));

    REQUIRE(input.setAnalog(axis, 0));

    CHECK(input.released(axis));

    REQUIRE(input.setAnalog(axis, -50));

    CHECK(input.held(axis));
    CHECK(input.pressed(axis));
    CHECK(input.released(axis));
}

TEST_CASE("Physical input rejects invalid control operations", "[unit][input][physical]") {
    PhysicalInputState input;

    constexpr auto key = InputControl::key(KeyCode::W);

    constexpr auto button = InputControl::gamepadButton(1, GamepadButton::South);

    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    CHECK_FALSE(input.setDigital(button, true));
    CHECK_FALSE(input.setAnalog(axis, 1000));

    REQUIRE(input.connectGamepad(1));

    CHECK_FALSE(input.setDigital(axis, true));
    CHECK_FALSE(input.setAnalog(key, 1000));
    CHECK_FALSE(input.setAnalog(button, 1000));

    CHECK_FALSE(input.setDigital(InputControl{}, true));

    CHECK_FALSE(input.setDigital(InputControl::key(KeyCode::Count), true));

    CHECK_FALSE(input.setAnalog(InputControl::gamepadAxis(1, GamepadAxis::Count), 1000));

    CHECK(input.get(key) == PhysicalControlState{});
    CHECK(input.get(axis) == PhysicalControlState{});

    CHECK(input.get(InputControl{}) == PhysicalControlState{});

    CHECK(input.gamepadCount() == 1);
}

TEST_CASE("Physical input releases controls on gamepad disconnect", "[unit][input][physical]") {
    PhysicalInputState input;

    REQUIRE(input.connectGamepad(1));
    REQUIRE(input.connectGamepad(2));

    constexpr auto button = InputControl::gamepadButton(1, GamepadButton::South);

    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    constexpr auto other = InputControl::gamepadButton(2, GamepadButton::South);

    REQUIRE(input.setDigital(button, true));
    REQUIRE(input.setAnalog(axis, -18000));
    REQUIRE(input.setDigital(other, true));

    input.clearTransitions();

    REQUIRE(input.disconnectGamepad(1));

    CHECK_FALSE(input.isConnected(gamepad(1)));

    CHECK(input.gamepadCount() == 1);

    CHECK_FALSE(input.held(button));
    CHECK_FALSE(input.held(axis));

    CHECK(input.value(button) == 0);
    CHECK(input.value(axis) == 0);

    CHECK(input.released(button));
    CHECK(input.released(axis));

    CHECK(input.held(other));
    CHECK_FALSE(input.released(other));

    CHECK_FALSE(input.setDigital(button, true));
    CHECK_FALSE(input.setAnalog(axis, 1000));

    CHECK_FALSE(input.disconnectGamepad(1));

    input.clearTransitions();

    CHECK(input.get(button) == PhysicalControlState{});

    CHECK(input.get(axis) == PhysicalControlState{});

    REQUIRE(input.connectGamepad(1));

    CHECK(input.get(button) == PhysicalControlState{});
}

TEST_CASE("Physical input preserves transitions across immediate reconnect",
          "[unit][input][physical]") {
    PhysicalInputState input;

    REQUIRE(input.connectGamepad(1));

    constexpr auto button = InputControl::gamepadButton(1, GamepadButton::South);

    REQUIRE(input.setDigital(button, true));

    input.clearTransitions();

    REQUIRE(input.disconnectGamepad(1));
    REQUIRE(input.connectGamepad(1));

    CHECK(input.isConnected(gamepad(1)));
    CHECK_FALSE(input.held(button));
    CHECK(input.released(button));

    REQUIRE(input.setDigital(button, true));

    CHECK(input.held(button));
    CHECK(input.pressed(button));
    CHECK(input.released(button));

    input.clearTransitions();

    CHECK(input.held(button));
    CHECK_FALSE(input.pressed(button));
    CHECK_FALSE(input.released(button));
}

TEST_CASE("Physical input neutralizes devices on focus loss", "[unit][input][physical]") {
    PhysicalInputState input;

    REQUIRE(input.connectGamepad(1));

    constexpr auto key = InputControl::key(KeyCode::W);

    constexpr auto mouse = InputControl::mouse(MouseButton::Left);

    constexpr auto button = InputControl::gamepadButton(1, GamepadButton::South);

    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    REQUIRE(input.setDigital(key, true));
    REQUIRE(input.setDigital(mouse, true));
    REQUIRE(input.setDigital(button, true));
    REQUIRE(input.setAnalog(axis, 20000));

    input.clearTransitions();

    input.setFocused(false);

    CHECK_FALSE(input.isFocused());

    const std::array controls{key, mouse, button, axis};

    for (const auto control : controls) {
        CHECK(input.value(control) == 0);
        CHECK_FALSE(input.held(control));
        CHECK(input.released(control));
        CHECK_FALSE(input.pressed(control));
    }

    CHECK(input.isConnected(gamepad(1)));

    CHECK_FALSE(input.setDigital(key, true));
    CHECK_FALSE(input.setDigital(mouse, true));
    CHECK_FALSE(input.setDigital(button, true));
    CHECK_FALSE(input.setAnalog(axis, 30000));

    input.setFocused(false);

    CHECK(input.released(key));

    input.clearTransitions();

    input.setFocused(true);

    CHECK(input.isFocused());
    CHECK_FALSE(input.held(key));
    CHECK_FALSE(input.released(key));

    REQUIRE(input.setDigital(key, true));

    CHECK(input.held(key));
    CHECK(input.pressed(key));

    CHECK_FALSE(input.held(axis));
}

TEST_CASE("Physical input supports isolated and global reset", "[unit][input][physical]") {
    PhysicalInputState input;

    REQUIRE(input.connectGamepad(1));

    constexpr auto key = InputControl::key(KeyCode::A);

    constexpr auto mouse = InputControl::mouse(MouseButton::Right);

    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::RightX);

    REQUIRE(input.setDigital(key, true));
    REQUIRE(input.setDigital(mouse, true));
    REQUIRE(input.setAnalog(axis, -20000));

    input.clearTransitions();

    REQUIRE(input.resetDevice(kKeyboard));

    CHECK_FALSE(input.held(key));
    CHECK(input.released(key));

    CHECK(input.held(mouse));
    CHECK(input.held(axis));

    CHECK_FALSE(input.resetDevice(gamepad(99)));

    REQUIRE(input.resetDevice(gamepad(1)));

    CHECK_FALSE(input.held(axis));
    CHECK(input.released(axis));

    CHECK(input.held(mouse));
    CHECK(input.isConnected(gamepad(1)));

    input.resetAll();

    CHECK_FALSE(input.held(mouse));
    CHECK(input.released(mouse));

    CHECK(input.isFocused());
    CHECK(input.gamepadCount() == 1);

    input.clearTransitions();

    CHECK(input.get(key) == PhysicalControlState{});
    CHECK(input.get(mouse) == PhysicalControlState{});
    CHECK(input.get(axis) == PhysicalControlState{});
}

TEST_CASE("Physical input preserves state during repeated device events",
          "[unit][input][physical][stress]") {
    PhysicalInputState input;

    constexpr DeviceId deviceCount = 8;

    constexpr int iterationCount = 1000;

    for (DeviceId id = 1; id <= deviceCount; ++id) {
        REQUIRE(input.connectGamepad(id));
    }

    for (int iteration = 0; iteration < iterationCount; ++iteration) {
        CAPTURE(iteration);

        const auto id = static_cast<DeviceId>(iteration % deviceCount + 1);

        const auto button = InputControl::gamepadButton(id, GamepadButton::South);

        const auto axis = InputControl::gamepadAxis(id, GamepadAxis::LeftX);

        const int rawValue = iteration % 2 == 0 ? 32768 : -32768;

        REQUIRE(input.setDigital(button, true));
        REQUIRE(input.setAnalog(axis, rawValue));

        CHECK(input.held(button));
        CHECK(input.held(axis));

        CHECK(input.pressed(button));
        CHECK(input.pressed(axis));

        CHECK(input.value(axis) == (rawValue > 0 ? kInputMax : kInputMin));

        REQUIRE(input.setDigital(button, false));

        CHECK(input.pressed(button));
        CHECK(input.released(button));

        REQUIRE(input.disconnectGamepad(id));

        CHECK(input.released(axis));
        CHECK(input.value(axis) == 0);

        CHECK(input.gamepadCount() == deviceCount - 1);

        input.clearTransitions();

        CHECK(input.get(button) == PhysicalControlState{});

        CHECK(input.get(axis) == PhysicalControlState{});

        REQUIRE(input.connectGamepad(id));

        CHECK(input.gamepadCount() == deviceCount);

        CHECK(input.get(button) == PhysicalControlState{});

        for (const auto connectedId : input.connectedGamepads()) {
            CHECK(input.isConnected(gamepad(connectedId)));
        }
    }
}
