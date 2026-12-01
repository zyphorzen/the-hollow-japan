
#include "input/DefaultBindings.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <stdexcept>

using namespace thj::input;

TEST_CASE("Default keyboard and mouse map covers all logical actions", "[unit][input][defaults]") {
    const auto map = makeDefaultKeyboardMouseMap();

    CHECK(map.bindingCount() == 37);

    for (std::size_t index = 1; index < kActionCount; ++index) {
        const auto action = static_cast<InputAction>(index);

        REQUIRE(map.bindingCount(action) > 0);
    }

    for (const auto &binding : map.bindings()) {
        CHECK(binding.valid());

        CHECK_FALSE(binding.control.device.type == InputDeviceType::Gamepad);
    }

    CHECK(map.bindingCount(InputAction::MoveUp) == 2);

    CHECK(map.contains(ActionBinding::digital(InputAction::MoveUp, InputControl::key(KeyCode::W))));

    CHECK(map.contains(ActionBinding::digital(InputAction::AttackPrimary,
                                              InputControl::mouse(MouseButton::Left))));
}

TEST_CASE("Default gamepad map uses explicit device identity", "[unit][input][defaults]") {
    constexpr DeviceId id = 42;

    const auto map = makeDefaultGamepadMap(id);

    CHECK(map.bindingCount() == 25);

    for (const auto &binding : map.bindings()) {
        CHECK(binding.valid());

        CHECK(binding.control.device.type == InputDeviceType::Gamepad);

        CHECK(binding.control.device.id == id);
    }

    CHECK(map.contains(ActionBinding::negativeAxis(
        InputAction::MoveUp, InputControl::gamepadAxis(id, GamepadAxis::LeftY))));

    const auto attackBindings = map.bindingsFor(InputAction::AttackPrimary);

    REQUIRE(attackBindings.size() == 1);

    CHECK(attackBindings.front().mode == BindingMode::PositiveAxis);

    CHECK(attackBindings.front().deadzone == kDefaultTriggerDeadzone);

    REQUIRE_THROWS_AS(makeDefaultGamepadMap(kInvalidDeviceId), std::invalid_argument);
}

TEST_CASE("Default combined map supports keyboard and gamepad", "[unit][input][defaults]") {
    PhysicalInputState physical;

    REQUIRE(physical.connectGamepad(7));
    REQUIRE(physical.connectGamepad(8));

    const auto map = makeDefaultActionMap(7);

    CHECK(map.bindingCount() == 62);

    CHECK(makeDefaultActionMap().bindingCount() == 37);

    REQUIRE(physical.setAnalog(InputControl::gamepadAxis(8, GamepadAxis::LeftY), kInputMin));

    CHECK(map.evaluate(InputAction::MoveUp, physical) == 0);

    REQUIRE(physical.setAnalog(InputControl::gamepadAxis(7, GamepadAxis::LeftY), kInputMin));

    CHECK(map.evaluate(InputAction::MoveUp, physical) == kInputMax);

    REQUIRE(physical.setDigital(InputControl::key(KeyCode::W), true));

    REQUIRE(physical.disconnectGamepad(7));

    CHECK(map.evaluate(InputAction::MoveUp, physical) == kInputMax);

    REQUIRE(physical.setDigital(InputControl::key(KeyCode::W), false));

    CHECK(map.evaluate(InputAction::MoveUp, physical) == 0);
}

TEST_CASE("Default action maps produce bounded movement vectors", "[unit][input][defaults]") {
    const auto map = makeDefaultActionMap();

    PhysicalInputState physical;

    REQUIRE(physical.setDigital(InputControl::key(KeyCode::W), true));

    REQUIRE(physical.setDigital(InputControl::key(KeyCode::D), true));

    const auto frame = map.capture({1}, physical);

    const auto movement = composeMovement(
        frame.get(InputAction::MoveLeft).value, frame.get(InputAction::MoveRight).value,
        frame.get(InputAction::MoveUp).value, frame.get(InputAction::MoveDown).value);

    CHECK(movement.x == 23169);
    CHECK(movement.y == -23169);

    REQUIRE(physical.setDigital(InputControl::key(KeyCode::A), true));

    const auto next = map.capture({2}, physical);

    const auto cancelled = composeMovement(
        next.get(InputAction::MoveLeft).value, next.get(InputAction::MoveRight).value,
        next.get(InputAction::MoveUp).value, next.get(InputAction::MoveDown).value);

    CHECK(cancelled.x == 0);
    CHECK(cancelled.y == kInputMin);
}
