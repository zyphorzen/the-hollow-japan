
#include "input/ActionMap.hpp"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <vector>

using namespace thj::input;

namespace {

constexpr auto kMoveW = ActionBinding::digital(InputAction::MoveUp, InputControl::key(KeyCode::W));

constexpr auto kMoveArrow =
    ActionBinding::digital(InputAction::MoveUp, InputControl::key(KeyCode::Up));

constexpr InputDevice kKeyboard{InputDeviceType::Keyboard, kDefaultDeviceId};

constexpr InputDevice gamepadDevice(DeviceId id) noexcept { return {InputDeviceType::Gamepad, id}; }

} // namespace

TEST_CASE("Action map starts empty and neutral", "[unit][input][mapping]") {
    ActionMap map;
    PhysicalInputState physical;

    CHECK(map.bindingCount() == 0);
    CHECK(map.bindings().empty());

    CHECK(map.bindingCount(InputAction::MoveUp) == 0);

    CHECK(map.evaluate(InputAction::MoveUp, physical) == 0);

    CHECK(map.evaluateState(InputAction::Unknown, physical) == ActionState{});

    const auto frame = map.capture({42}, physical);

    CHECK(frame.tick.value == 42);

    for (std::size_t index = 1; index < kActionCount; ++index) {
        CHECK(frame.get(static_cast<InputAction>(index)) == ActionState{});
    }
}

TEST_CASE("Action map rejects invalid and duplicate bindings", "[unit][input][mapping]") {
    ActionMap map;

    CHECK_FALSE(map.addBinding(ActionBinding{}));

    REQUIRE(map.addBinding(kMoveW));

    CHECK_FALSE(map.addBinding(kMoveW));
    CHECK(map.contains(kMoveW));

    constexpr auto analog = ActionBinding::negativeAxis(
        InputAction::MoveUp, InputControl::gamepadAxis(1, GamepadAxis::LeftY), 6000);

    auto differentDeadzone = analog;

    differentDeadzone.deadzone = 4000;

    REQUIRE(map.addBinding(analog));

    CHECK_FALSE(map.addBinding(differentDeadzone));

    CHECK(map.contains(differentDeadzone));

    CHECK(map.bindingCount() == 2);

    const auto otherAction = ActionBinding::digital(InputAction::UIUp, kMoveW.control);

    REQUIRE(map.addBinding(otherAction));

    CHECK(map.bindingCount() == 3);

    CHECK(map.bindingCount(InputAction::MoveUp) == 2);
}

TEST_CASE("Action map removes bindings by action and device", "[unit][input][mapping]") {
    ActionMap map;

    constexpr auto mouse =
        ActionBinding::digital(InputAction::AttackPrimary, InputControl::mouse(MouseButton::Left));

    constexpr auto analog = ActionBinding::negativeAxis(
        InputAction::MoveUp, InputControl::gamepadAxis(5, GamepadAxis::LeftY));

    REQUIRE(map.addBinding(kMoveW));
    REQUIRE(map.addBinding(kMoveArrow));
    REQUIRE(map.addBinding(mouse));
    REQUIRE(map.addBinding(analog));

    CHECK(map.removeBinding(kMoveW));
    CHECK_FALSE(map.removeBinding(kMoveW));

    CHECK_FALSE(map.contains(kMoveW));

    auto removalKey = analog;

    removalKey.deadzone = 1000;

    CHECK(map.removeBinding(removalKey));
    CHECK_FALSE(map.contains(analog));

    REQUIRE(map.addBinding(analog));

    CHECK(map.clearDevice(gamepadDevice(5)) == 1);

    CHECK(map.clearDevice(gamepadDevice(99)) == 0);

    CHECK(map.clearDevice(kKeyboard) == 1);

    CHECK(map.bindingCount() == 1);
    CHECK(map.contains(mouse));

    CHECK(map.clearAction(InputAction::AttackPrimary) == 1);

    CHECK(map.bindingCount() == 0);

    CHECK(map.clearAction(InputAction::Unknown) == 0);

    REQUIRE(map.addBinding(kMoveW));

    map.clear();

    CHECK(map.bindingCount() == 0);
}

TEST_CASE("Action map replaces bindings without partial changes", "[unit][input][mapping]") {
    ActionMap map;
    PhysicalInputState physical;

    REQUIRE(map.addBinding(kMoveW));
    REQUIRE(map.addBinding(kMoveArrow));

    const auto original = map.bindings();

    CHECK_FALSE(map.replaceBinding(kMoveW, kMoveArrow));

    CHECK(map.bindings() == original);

    CHECK_FALSE(map.replaceBinding(kMoveW, ActionBinding{}));

    CHECK(map.bindings() == original);

    const auto wrongAction =
        ActionBinding::digital(InputAction::Dodge, InputControl::key(KeyCode::Space));

    CHECK_FALSE(map.replaceBinding(kMoveW, wrongAction));

    CHECK(map.bindings() == original);

    const auto replacement =
        ActionBinding::digital(InputAction::MoveUp, InputControl::key(KeyCode::T));

    REQUIRE(map.replaceBinding(kMoveW, replacement));

    CHECK_FALSE(map.contains(kMoveW));
    CHECK(map.contains(replacement));

    CHECK(map.bindingCount() == 2);

    CHECK_FALSE(map.replaceBinding(kMoveW, replacement));

    REQUIRE(physical.setDigital(kMoveW.control, true));

    CHECK(map.evaluate(InputAction::MoveUp, physical) == 0);

    REQUIRE(physical.setDigital(replacement.control, true));

    CHECK(map.evaluate(InputAction::MoveUp, physical) == kInputMax);

    auto copy = map.bindings();

    copy.clear();

    CHECK(map.bindingCount() == 2);
}

TEST_CASE("Action map aggregates multiple digital bindings", "[unit][input][mapping]") {
    ActionMap map;
    PhysicalInputState physical;

    REQUIRE(map.addBinding(kMoveW));
    REQUIRE(map.addBinding(kMoveArrow));

    REQUIRE(physical.setDigital(kMoveW.control, true));

    REQUIRE(physical.setDigital(kMoveArrow.control, true));

    CHECK(map.evaluate(InputAction::MoveUp, physical) == kInputMax);

    REQUIRE(physical.setDigital(kMoveW.control, false));

    auto state = map.evaluateState(InputAction::MoveUp, physical);

    CHECK(state.held);
    CHECK(state.value == kInputMax);

    CHECK_FALSE(state.pressed);
    CHECK_FALSE(state.released);

    REQUIRE(physical.setDigital(kMoveArrow.control, false));

    state = map.evaluateState(InputAction::MoveUp, physical);

    CHECK_FALSE(state.held);
    CHECK(state.value == 0);
}

TEST_CASE("Action map separates opposing analog directions", "[unit][input][mapping]") {
    ActionMap map;
    PhysicalInputState physical;

    REQUIRE(physical.connectGamepad(1));

    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    REQUIRE(map.addBinding(ActionBinding::negativeAxis(InputAction::MoveLeft, axis, 0)));

    REQUIRE(map.addBinding(ActionBinding::positiveAxis(InputAction::MoveRight, axis, 0)));

    REQUIRE(physical.setAnalog(axis, -18000));

    CHECK(map.evaluate(InputAction::MoveLeft, physical) == 18000);

    CHECK(map.evaluate(InputAction::MoveRight, physical) == 0);

    REQUIRE(physical.setAnalog(axis, 24000));

    CHECK(map.evaluate(InputAction::MoveLeft, physical) == 0);

    CHECK(map.evaluate(InputAction::MoveRight, physical) == 24000);

    REQUIRE(physical.setAnalog(axis, 0));

    CHECK(map.evaluate(InputAction::MoveRight, physical) == 0);
}

TEST_CASE("Action map uses maximum intensity across devices", "[unit][input][mapping]") {
    ActionMap map;
    PhysicalInputState physical;

    REQUIRE(physical.connectGamepad(1));
    REQUIRE(physical.connectGamepad(2));

    constexpr auto firstAxis = InputControl::gamepadAxis(1, GamepadAxis::LeftY);

    constexpr auto secondAxis = InputControl::gamepadAxis(2, GamepadAxis::LeftY);

    REQUIRE(map.addBinding(kMoveW));

    REQUIRE(map.addBinding(ActionBinding::negativeAxis(InputAction::MoveUp, firstAxis, 0)));

    REQUIRE(map.addBinding(ActionBinding::negativeAxis(InputAction::MoveUp, secondAxis, 0)));

    REQUIRE(physical.setAnalog(firstAxis, -10000));

    REQUIRE(physical.setAnalog(secondAxis, -20000));

    CHECK(map.evaluate(InputAction::MoveUp, physical) == 20000);

    REQUIRE(physical.setDigital(kMoveW.control, true));

    CHECK(map.evaluate(InputAction::MoveUp, physical) == kInputMax);

    REQUIRE(physical.setDigital(kMoveW.control, false));

    CHECK(map.evaluate(InputAction::MoveUp, physical) == 20000);
}

TEST_CASE("Action map neutralizes disconnected and unfocused input", "[unit][input][mapping]") {
    ActionMap map;
    PhysicalInputState physical;

    constexpr auto button = InputControl::gamepadButton(1, GamepadButton::South);

    REQUIRE(map.addBinding(ActionBinding::digital(InputAction::Interact, button)));

    CHECK(map.evaluate(InputAction::Interact, physical) == 0);

    REQUIRE(physical.connectGamepad(1));
    REQUIRE(physical.setDigital(button, true));

    CHECK(map.evaluate(InputAction::Interact, physical) == kInputMax);

    REQUIRE(physical.disconnectGamepad(1));

    CHECK(map.evaluate(InputAction::Interact, physical) == 0);

    CHECK(physical.released(button));

    CHECK(map.bindingCount() == 1);

    REQUIRE(physical.connectGamepad(1));

    CHECK(map.evaluate(InputAction::Interact, physical) == 0);

    REQUIRE(physical.setDigital(button, true));

    physical.setFocused(false);

    CHECK(map.evaluate(InputAction::Interact, physical) == 0);

    physical.setFocused(true);

    CHECK(map.evaluate(InputAction::Interact, physical) == 0);

    REQUIRE(physical.setDigital(button, true));

    CHECK(map.evaluate(InputAction::Interact, physical) == kInputMax);
}

TEST_CASE("Action map captures tick indexed logical snapshots", "[unit][input][mapping]") {
    ActionMap map;
    PhysicalInputState physical;

    constexpr auto attack =
        ActionBinding::digital(InputAction::AttackPrimary, InputControl::mouse(MouseButton::Left));

    REQUIRE(map.addBinding(kMoveW));
    REQUIRE(map.addBinding(attack));

    REQUIRE(physical.setDigital(kMoveW.control, true));

    REQUIRE(physical.setDigital(attack.control, true));

    REQUIRE(physical.setDigital(attack.control, false));

    const auto first = map.capture({100}, physical);

    CHECK(first.tick.value == 100);

    CHECK(first.get(InputAction::MoveUp).held);

    CHECK(first.get(InputAction::MoveUp).value == kInputMax);

    CHECK_FALSE(first.get(InputAction::MoveUp).pressed);

    CHECK(first.get(InputAction::AttackPrimary) == ActionState{});

    CHECK(physical.pressed(kMoveW.control));
    CHECK(physical.pressed(attack.control));
    CHECK(physical.released(attack.control));

    const auto second = map.capture({101}, physical);

    CHECK(second.tick.value == 101);

    CHECK(second.get(InputAction::MoveUp) == first.get(InputAction::MoveUp));

    for (std::size_t index = 1; index < kActionCount; ++index) {
        const auto action = static_cast<InputAction>(index);

        CHECK(second.get(action) == map.evaluateState(action, physical));
    }
}

TEST_CASE("Action map preserves deterministic aggregation invariants",
          "[unit][input][mapping][stress]") {
    ActionMap forwardMap;
    ActionMap reverseMap;
    PhysicalInputState physical;

    REQUIRE(physical.connectGamepad(1));

    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftY);

    constexpr std::array bindings{kMoveW, kMoveArrow,
                                  ActionBinding::negativeAxis(InputAction::MoveUp, axis, 0),
                                  ActionBinding::positiveAxis(InputAction::MoveDown, axis, 0)};

    for (const auto &binding : bindings) {
        REQUIRE(forwardMap.addBinding(binding));
    }

    for (auto it = bindings.rbegin(); it != bindings.rend(); ++it) {
        REQUIRE(reverseMap.addBinding(*it));
    }

    auto independentCopy = forwardMap;

    CHECK(independentCopy.clearAction(InputAction::MoveUp) == 3);

    CHECK(forwardMap.bindingCount() == 4);
    CHECK(independentCopy.bindingCount() == 1);

    constexpr std::array<InputValue, 7> values{-32767, -18000, -1, 0, 1, 18000, 32767};

    for (int iteration = 0; iteration < 1000; ++iteration) {
        CAPTURE(iteration);

        const bool wHeld = iteration % 2 == 0;

        const bool arrowHeld = iteration % 3 == 0;

        const auto raw = values[static_cast<std::size_t>(iteration) % values.size()];

        REQUIRE(physical.setDigital(kMoveW.control, wHeld));

        REQUIRE(physical.setDigital(kMoveArrow.control, arrowHeld));

        REQUIRE(physical.setAnalog(axis, raw));

        const auto tick = thj::core::SimulationTick{static_cast<thj::core::u64>(iteration + 1)};

        const auto first = forwardMap.capture(tick, physical);

        const auto second = reverseMap.capture(tick, physical);

        REQUIRE(first == second);

        const int expectedUp =
            (wHeld || arrowHeld) ? kInputMax : (raw < 0 ? -static_cast<int>(raw) : 0);

        const int expectedDown = raw > 0 ? raw : 0;

        CHECK(first.get(InputAction::MoveUp).value == expectedUp);

        CHECK(first.get(InputAction::MoveDown).value == expectedDown);

        CHECK(first.get(InputAction::MoveUp).held == (expectedUp > 0));

        CHECK(first.get(InputAction::MoveDown).held == (expectedDown > 0));

        physical.clearTransitions();
    }
}
