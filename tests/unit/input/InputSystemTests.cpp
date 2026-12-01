
#include "input/DefaultBindings.hpp"
#include "input/InputSystem.hpp"

#include <catch2/catch_test_macros.hpp>
#include <initializer_list>

#include <stdexcept>
#include <type_traits>
#include <utility>

using namespace thj::input;

namespace {

constexpr auto kMove = InputAction::MoveUp;
constexpr auto kAttack = InputAction::AttackPrimary;

constexpr auto kW = InputControl::key(KeyCode::W);

constexpr auto kUp = InputControl::key(KeyCode::Up);

constexpr auto kMouse = InputControl::mouse(MouseButton::Left);

constexpr auto kWBinding = ActionBinding::digital(kMove, kW);

constexpr auto kUpBinding = ActionBinding::digital(kMove, kUp);

constexpr auto kMouseBinding = ActionBinding::digital(kAttack, kMouse);

constexpr InputDevice kKeyboard{InputDeviceType::Keyboard, kDefaultDeviceId};

} // namespace

TEST_CASE("Input system owns its subsystems and starts neutral", "[unit][input][system]") {
    InputSystem input;

    CHECK(input.currentTick().value == 0);
    CHECK(input.actionMap().bindingCount() == 0);
    CHECK(input.physical().isFocused());

    CHECK(input.get(kMove) == ActionState{});

    STATIC_REQUIRE(std::is_same_v<decltype(input.physical()), const PhysicalInputState &>);

    STATIC_REQUIRE(std::is_same_v<decltype(input.actionMap()), const ActionMap &>);

    STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<InputSystem>);

    auto map = makeDefaultKeyboardMouseMap();

    const auto expectedCount = map.bindingCount();

    InputSystem configured{map};

    map.clear();

    CHECK(configured.actionMap().bindingCount() == expectedCount);
}

TEST_CASE("Input system consumes digital transitions exactly once", "[unit][input][system]") {
    InputSystem input;

    REQUIRE(input.addBinding(kWBinding));

    REQUIRE(input.setDigital(kW, true));

    const auto first = input.consume({1});

    CHECK(first.get(kMove).pressed);
    CHECK(first.get(kMove).held);
    CHECK_FALSE(first.get(kMove).released);

    CHECK_FALSE(input.physical().pressed(kW));

    REQUIRE(input.setDigital(kW, true));
    REQUIRE(input.setDigital(kW, true));

    const auto second = input.consume({2});

    CHECK(second.get(kMove).held);
    CHECK_FALSE(second.get(kMove).pressed);
    CHECK_FALSE(second.get(kMove).released);

    REQUIRE(input.setDigital(kW, false));

    const auto third = input.consume({3});

    CHECK_FALSE(third.get(kMove).held);
    CHECK(third.get(kMove).released);

    REQUIRE(input.setDigital(kW, false));

    const auto fourth = input.consume({4});

    CHECK(fourth.get(kMove) == ActionState{});
}

TEST_CASE("Input system preserves rapid taps between ticks", "[unit][input][system]") {
    InputSystem input;

    REQUIRE(input.addBinding(kMouseBinding));

    REQUIRE(input.setDigital(kMouse, true));
    REQUIRE(input.setDigital(kMouse, false));

    CHECK_FALSE(input.get(kAttack).held);
    CHECK(input.get(kAttack).pressed);
    CHECK(input.get(kAttack).released);

    const auto first = input.consume({1});

    CHECK(first.get(kAttack).value == 0);
    CHECK_FALSE(first.get(kAttack).held);
    CHECK(first.get(kAttack).pressed);
    CHECK(first.get(kAttack).released);

    const auto second = input.consume({2});

    CHECK(second.get(kAttack) == ActionState{});
}

TEST_CASE("Input system tracks aggregate multi binding activation", "[unit][input][system]") {
    InputSystem input;

    REQUIRE(input.addBinding(kWBinding));
    REQUIRE(input.addBinding(kUpBinding));

    REQUIRE(input.setDigital(kW, true));

    const auto first = input.consume({1});

    CHECK(first.get(kMove).pressed);

    REQUIRE(input.setDigital(kUp, true));
    REQUIRE(input.setDigital(kW, false));

    const auto second = input.consume({2});

    CHECK(second.get(kMove).held);
    CHECK_FALSE(second.get(kMove).pressed);
    CHECK_FALSE(second.get(kMove).released);

    REQUIRE(input.setDigital(kUp, false));

    const auto third = input.consume({3});

    CHECK_FALSE(third.get(kMove).held);
    CHECK_FALSE(third.get(kMove).pressed);
    CHECK(third.get(kMove).released);
}

TEST_CASE("Input system distinguishes overlapping and separated handoffs",
          "[unit][input][system]") {
    InputSystem overlapping;
    InputSystem separated;

    for (auto *input : {&overlapping, &separated}) {
        REQUIRE(input->addBinding(kWBinding));
        REQUIRE(input->addBinding(kUpBinding));

        REQUIRE(input->setDigital(kW, true));

        (void)input->consume({1});
    }

    REQUIRE(overlapping.setDigital(kUp, true));
    REQUIRE(overlapping.setDigital(kW, false));

    REQUIRE(separated.setDigital(kW, false));
    REQUIRE(separated.setDigital(kUp, true));

    const auto a = overlapping.consume({2});
    const auto b = separated.consume({2});

    CHECK(a.get(kMove).held);
    CHECK(b.get(kMove).held);

    CHECK_FALSE(a.get(kMove).pressed);
    CHECK_FALSE(a.get(kMove).released);

    CHECK(b.get(kMove).pressed);
    CHECK(b.get(kMove).released);

    CHECK(a.get(kMove).value == b.get(kMove).value);
}

TEST_CASE("Input system tracks analog deadzone transitions", "[unit][input][system]") {
    InputSystem input;

    REQUIRE(input.connectGamepad(1));

    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    constexpr auto action = InputAction::MoveRight;

    REQUIRE(input.addBinding(ActionBinding::positiveAxis(action, axis, 6000)));

    REQUIRE(input.setAnalog(axis, 5000));

    CHECK(input.physical().held(axis));

    CHECK(input.get(action) == ActionState{});

    REQUIRE(input.setAnalog(axis, 6001));

    CHECK(input.get(action).value == 1);
    CHECK(input.get(action).pressed);

    const auto first = input.consume({1});

    CHECK(first.get(action).pressed);

    REQUIRE(input.setAnalog(axis, 24000));

    CHECK(input.get(action).held);
    CHECK_FALSE(input.get(action).pressed);
    CHECK_FALSE(input.get(action).released);

    REQUIRE(input.setAnalog(axis, 6000));

    CHECK(input.physical().held(axis));

    CHECK_FALSE(input.get(action).held);
    CHECK(input.get(action).released);
}

TEST_CASE("Input system tracks analog direction reversal", "[unit][input][system]") {
    InputSystem input;

    REQUIRE(input.connectGamepad(1));

    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    constexpr auto left = InputAction::MoveLeft;
    constexpr auto right = InputAction::MoveRight;

    REQUIRE(input.addBinding(ActionBinding::negativeAxis(left, axis, 0)));

    REQUIRE(input.addBinding(ActionBinding::positiveAxis(right, axis, 0)));

    REQUIRE(input.setAnalog(axis, -20000));

    const auto first = input.consume({1});

    CHECK(first.get(left).pressed);
    CHECK(first.get(left).held);

    REQUIRE(input.setAnalog(axis, 20000));

    CHECK(input.physical().held(axis));
    CHECK_FALSE(input.physical().pressed(axis));
    CHECK_FALSE(input.physical().released(axis));

    const auto second = input.consume({2});

    CHECK(second.get(left).released);
    CHECK_FALSE(second.get(left).held);

    CHECK(second.get(right).pressed);
    CHECK(second.get(right).held);
    CHECK(second.get(right).value == 20000);
}

TEST_CASE("Input system preserves held state across intensity changes", "[unit][input][system]") {
    InputSystem input;

    REQUIRE(input.connectGamepad(1));
    REQUIRE(input.addBinding(kWBinding));

    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftY);

    REQUIRE(input.addBinding(ActionBinding::negativeAxis(kMove, axis, 0)));

    REQUIRE(input.setAnalog(axis, -14000));

    const auto first = input.consume({1});

    CHECK(first.get(kMove).value == 14000);
    CHECK(first.get(kMove).pressed);

    REQUIRE(input.setDigital(kW, true));

    CHECK(input.get(kMove).value == kInputMax);

    REQUIRE(input.setDigital(kW, false));

    CHECK(input.get(kMove).value == 14000);

    const auto second = input.consume({2});

    CHECK(second.get(kMove).held);
    CHECK_FALSE(second.get(kMove).pressed);
    CHECK_FALSE(second.get(kMove).released);

    REQUIRE(input.setAnalog(axis, 0));

    CHECK(input.get(kMove).released);
}

TEST_CASE("Input system handles focus loss and cancellation", "[unit][input][system]") {
    InputSystem input;

    REQUIRE(input.addBinding(kWBinding));
    REQUIRE(input.addBinding(kMouseBinding));

    REQUIRE(input.setDigital(kW, true));
    REQUIRE(input.setDigital(kMouse, true));

    input.setFocused(false);

    CHECK_FALSE(input.get(kMove).held);
    CHECK(input.get(kMove).pressed);
    CHECK(input.get(kMove).released);

    CHECK_FALSE(input.get(kAttack).held);
    CHECK(input.get(kAttack).released);

    CHECK_FALSE(input.setDigital(kW, true));

    input.discardTransitions();

    CHECK(input.get(kMove) == ActionState{});
    CHECK(input.get(kAttack) == ActionState{});

    CHECK_FALSE(input.physical().released(kW));

    const auto first = input.consume({1});

    CHECK(first.get(kMove) == ActionState{});
    CHECK(first.get(kAttack) == ActionState{});

    input.setFocused(true);

    CHECK_FALSE(input.get(kMove).held);

    REQUIRE(input.setDigital(kW, true));

    const auto second = input.consume({2});

    CHECK(second.get(kMove).pressed);
    CHECK(second.get(kMove).held);
}

TEST_CASE("Input system tracks aggregate hotplug transitions", "[unit][input][system]") {
    InputSystem input;

    REQUIRE(input.connectGamepad(1));
    REQUIRE(input.addBinding(kWBinding));

    constexpr auto button = InputControl::gamepadButton(1, GamepadButton::South);

    REQUIRE(input.addBinding(ActionBinding::digital(kMove, button)));

    REQUIRE(input.setDigital(kW, true));
    REQUIRE(input.setDigital(button, true));

    (void)input.consume({1});

    REQUIRE(input.disconnectGamepad(1));

    CHECK(input.physical().released(button));

    CHECK(input.get(kMove).held);
    CHECK_FALSE(input.get(kMove).released);

    const auto second = input.consume({2});

    CHECK_FALSE(second.get(kMove).released);

    CHECK(input.physical().get(button) == PhysicalControlState{});

    REQUIRE(input.setDigital(kW, false));

    const auto third = input.consume({3});

    CHECK(third.get(kMove).released);

    REQUIRE(input.connectGamepad(1));
    REQUIRE(input.setDigital(button, true));

    (void)input.consume({4});

    REQUIRE(input.disconnectGamepad(1));
    REQUIRE(input.connectGamepad(1));
    REQUIRE(input.setDigital(button, true));

    const auto fifth = input.consume({5});

    CHECK(fifth.get(kMove).held);
    CHECK(fifth.get(kMove).pressed);
    CHECK(fifth.get(kMove).released);
}

TEST_CASE("Input system applies binding changes atomically", "[unit][input][system]") {
    InputSystem input;

    REQUIRE(input.addBinding(kWBinding));

    REQUIRE(input.setDigital(kW, true));
    REQUIRE(input.setDigital(kUp, true));

    (void)input.consume({1});

    REQUIRE(input.replaceBinding(kWBinding, kUpBinding));

    CHECK(input.get(kMove).held);
    CHECK_FALSE(input.get(kMove).pressed);
    CHECK_FALSE(input.get(kMove).released);

    const auto original = input.pending();

    CHECK_FALSE(input.replaceBinding(kUpBinding, ActionBinding{}));

    CHECK(input.pending() == original);

    constexpr auto kTBinding = ActionBinding::digital(kMove, InputControl::key(KeyCode::T));

    REQUIRE(input.replaceBinding(kUpBinding, kTBinding));

    CHECK_FALSE(input.get(kMove).held);
    CHECK(input.get(kMove).released);

    REQUIRE(input.setDigital(kTBinding.control, true));

    CHECK(input.get(kMove).pressed);
    CHECK(input.get(kMove).released);

    (void)input.consume({2});

    ActionMap replacement;

    REQUIRE(replacement.addBinding(kWBinding));

    input.setActionMap(std::move(replacement));

    CHECK(input.get(kMove).held);
    CHECK_FALSE(input.get(kMove).pressed);
    CHECK_FALSE(input.get(kMove).released);

    input.clearBindings();

    CHECK_FALSE(input.get(kMove).held);
    CHECK(input.get(kMove).released);
}

TEST_CASE("Input system preserves state on invalid operations", "[unit][input][system]") {
    InputSystem input;

    REQUIRE(input.addBinding(kWBinding));
    REQUIRE(input.addBinding(kMouseBinding));

    REQUIRE(input.setDigital(kW, true));
    REQUIRE(input.setDigital(kMouse, true));

    const auto before = input.pending();

    CHECK_FALSE(input.setDigital(InputControl{}, true));
    CHECK_FALSE(input.setAnalog(kW, 10000));

    CHECK_FALSE(input.connectGamepad(kInvalidDeviceId));

    CHECK_FALSE(input.disconnectGamepad(99));

    CHECK_FALSE(input.addBinding(kWBinding));

    CHECK_FALSE(input.removeBinding(kUpBinding));

    CHECK_FALSE(input.resetDevice({InputDeviceType::Gamepad, 99}));

    REQUIRE_THROWS_AS(input.consume({2}), std::invalid_argument);

    CHECK(input.currentTick().value == 0);
    CHECK(input.pending() == before);
    CHECK(input.physical().pressed(kW));

    (void)input.consume({1});

    REQUIRE(input.resetDevice(kKeyboard));

    CHECK(input.get(kMove).released);
    CHECK(input.get(kAttack).held);
    CHECK_FALSE(input.get(kAttack).released);

    CHECK(input.clearAction(kMove) == 1);

    CHECK(input.clearDevice({InputDeviceType::Mouse, kDefaultDeviceId}) == 1);

    CHECK_FALSE(input.get(kAttack).held);
    CHECK(input.get(kAttack).released);

    REQUIRE(input.addBinding(kMouseBinding));

    CHECK(input.get(kAttack).pressed);

    REQUIRE(input.removeBinding(kMouseBinding));

    CHECK(input.get(kAttack).released);
    CHECK_FALSE(input.get(kAttack).held);

    REQUIRE(input.addBinding(kWBinding));

    REQUIRE(input.setDigital(kW, true));

    input.resetAll();

    CHECK_FALSE(input.physical().held(kW));
    CHECK_FALSE(input.physical().held(kMouse));

    CHECK_FALSE(input.get(kMove).held);
    CHECK(input.get(kMove).released);
}
