
#include "input/ActionBinding.hpp"

#include <catch2/catch_test_macros.hpp>

#include <limits>

using namespace thj::input;

TEST_CASE("Action binding validates digital controls", "[unit][input][binding]") {
    constexpr auto keyboard =
        ActionBinding::digital(InputAction::MoveUp, InputControl::key(KeyCode::W));

    constexpr auto mouse =
        ActionBinding::digital(InputAction::AttackPrimary, InputControl::mouse(MouseButton::Left));

    constexpr auto gamepad = ActionBinding::digital(
        InputAction::Interact, InputControl::gamepadButton(1, GamepadButton::South));

    STATIC_REQUIRE(keyboard.valid());
    STATIC_REQUIRE(mouse.valid());
    STATIC_REQUIRE(gamepad.valid());

    CHECK(keyboard.mode == BindingMode::Digital);
    CHECK(keyboard.deadzone == 0);

    CHECK_FALSE(ActionBinding::digital(InputAction::MoveUp,
                                       InputControl::gamepadAxis(1, GamepadAxis::LeftY))
                    .valid());

    auto invalid = keyboard;

    invalid.deadzone = 100;

    CHECK_FALSE(invalid.valid());
}

TEST_CASE("Action binding validates analog modes and deadzones", "[unit][input][binding]") {
    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    constexpr auto positive = ActionBinding::positiveAxis(InputAction::MoveRight, axis);

    constexpr auto negative = ActionBinding::negativeAxis(InputAction::MoveLeft, axis);

    STATIC_REQUIRE(positive.valid());
    STATIC_REQUIRE(negative.valid());

    CHECK(positive.deadzone == kDefaultDeadzone);

    CHECK_FALSE(ActionBinding::positiveAxis(InputAction::MoveRight, axis, -1).valid());

    CHECK_FALSE(ActionBinding::positiveAxis(InputAction::MoveRight, axis, kInputMax).valid());

    CHECK(ActionBinding::positiveAxis(InputAction::MoveRight, axis, 0).valid());

    CHECK(ActionBinding::negativeAxis(InputAction::MoveLeft, axis, 32766).valid());

    CHECK_FALSE(
        ActionBinding::negativeAxis(InputAction::MoveLeft, InputControl::key(KeyCode::A)).valid());
}

TEST_CASE("Action binding rejects invalid actions and controls", "[unit][input][binding]") {
    CHECK_FALSE(ActionBinding{}.valid());

    CHECK_FALSE(
        ActionBinding::digital(InputAction::Unknown, InputControl::key(KeyCode::W)).valid());

    CHECK_FALSE(ActionBinding::digital(InputAction::Count, InputControl::key(KeyCode::W)).valid());

    CHECK_FALSE(
        ActionBinding::digital(InputAction::MoveUp, InputControl::key(KeyCode::Count)).valid());

    CHECK_FALSE(
        ActionBinding::positiveAxis(InputAction::MoveRight,
                                    InputControl::gamepadAxis(kInvalidDeviceId, GamepadAxis::LeftX))
            .valid());

    auto invalid = ActionBinding::digital(InputAction::MoveUp, InputControl::key(KeyCode::W));

    invalid.mode = static_cast<BindingMode>(255);

    CHECK_FALSE(invalid.valid());

    CHECK(evaluateBinding(invalid, kInputMax) == 0);
}

TEST_CASE("Action binding evaluates digital intensity", "[unit][input][binding]") {
    constexpr auto binding =
        ActionBinding::digital(InputAction::Dodge, InputControl::key(KeyCode::Space));

    STATIC_REQUIRE(evaluateBinding(binding, 0) == 0);

    STATIC_REQUIRE(evaluateBinding(binding, kInputMax) == kInputMax);

    CHECK(evaluateBinding(binding, 1) == kInputMax);

    CHECK(evaluateBinding(binding, kInputMin) == 0);
}

TEST_CASE("Action binding evaluates signed analog directions", "[unit][input][binding]") {
    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    constexpr auto positive = ActionBinding::positiveAxis(InputAction::MoveRight, axis, 0);

    constexpr auto negative = ActionBinding::negativeAxis(InputAction::MoveLeft, axis, 0);

    CHECK(evaluateBinding(positive, 12000) == 12000);
    CHECK(evaluateBinding(positive, -12000) == 0);

    CHECK(evaluateBinding(negative, -12000) == 12000);
    CHECK(evaluateBinding(negative, 12000) == 0);

    CHECK(evaluateBinding(negative, 0) == 0);

    CHECK(evaluateBinding(negative, std::numeric_limits<InputValue>::min()) == kInputMax);

    constexpr auto filtered = ActionBinding::positiveAxis(InputAction::MoveRight, axis, 6000);

    CHECK(evaluateBinding(filtered, 6000) == 0);
    CHECK(evaluateBinding(filtered, 6001) == 1);

    CHECK(evaluateBinding(filtered, 20000) == 14000 * 32767 / 26767);

    CHECK(evaluateBinding(filtered, kInputMax) == kInputMax);
}

TEST_CASE("Action binding validates triggers and stable identity", "[unit][input][binding]") {
    constexpr auto trigger = InputControl::gamepadAxis(7, GamepadAxis::RightTrigger);

    constexpr auto first = ActionBinding::positiveAxis(InputAction::AttackPrimary, trigger, 2000);

    constexpr auto updated = ActionBinding::positiveAxis(InputAction::AttackPrimary, trigger, 4000);

    STATIC_REQUIRE(first.valid());
    STATIC_REQUIRE(updated.valid());

    CHECK(first != updated);

    CHECK(first.sameIdentity(updated));

    CHECK(evaluateBinding(first, 2000) == 0);
    CHECK(evaluateBinding(first, -10000) == 0);

    CHECK(evaluateBinding(first, kInputMax) == kInputMax);

    CHECK_FALSE(ActionBinding::negativeAxis(InputAction::AttackPrimary, trigger).valid());

    constexpr auto anotherAction =
        ActionBinding::positiveAxis(InputAction::AttackSecondary, trigger, 2000);

    CHECK_FALSE(first.sameIdentity(anotherAction));
}
