
#include "input/ActionContextResolver.hpp"
#include "input/DefaultBindings.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>

using namespace thj::input;

namespace {

constexpr auto kArrow = InputControl::key(KeyCode::Up);

constexpr auto kW = InputControl::key(KeyCode::W);

constexpr auto kEscape = InputControl::key(KeyCode::Escape);

constexpr auto kMoveArrow = ActionBinding::digital(InputAction::MoveUp, kArrow);

constexpr auto kUIArrow = ActionBinding::digital(InputAction::UIUp, kArrow);

constexpr auto kMoveW = ActionBinding::digital(InputAction::MoveUp, kW);

} // namespace

TEST_CASE("Context resolver filters default gameplay actions", "[unit][input][resolver]") {
    const auto map = makeDefaultKeyboardMouseMap();

    PhysicalInputState physical;
    InputContextStack contexts;

    REQUIRE(physical.setDigital(kArrow, true));

    CHECK(ActionContextResolver::routes(kMoveArrow, map, contexts));

    CHECK_FALSE(ActionContextResolver::routes(kUIArrow, map, contexts));

    const auto frame = ActionContextResolver::capture({42}, map, physical, contexts);

    CHECK(frame.tick.value == 42);

    CHECK(frame.get(InputAction::MoveUp).value == kInputMax);

    CHECK(frame.get(InputAction::MoveUp).held);

    CHECK(frame.get(InputAction::UIUp) == ActionState{});

    CHECK_FALSE(frame.get(InputAction::MoveUp).pressed);
}

TEST_CASE("Context resolver assigns shared controls to higher priority",
          "[unit][input][resolver]") {
    ActionMap map;
    PhysicalInputState physical;
    InputContextStack contexts;

    REQUIRE(map.addBinding(kMoveArrow));
    REQUIRE(map.addBinding(kUIArrow));
    REQUIRE(map.addBinding(kMoveW));

    REQUIRE(contexts.push(InputContext::UI));

    CHECK(ActionContextResolver::controlPriority(kArrow, map, contexts) == 1);

    CHECK(ActionContextResolver::owner(kUIArrow, map, contexts) == InputContext::UI);

    CHECK(ActionContextResolver::owner(kMoveArrow, map, contexts) == InputContext::Unknown);

    REQUIRE(physical.setDigital(kArrow, true));

    auto frame = ActionContextResolver::capture({1}, map, physical, contexts);

    CHECK(frame.get(InputAction::UIUp).held);

    CHECK_FALSE(frame.get(InputAction::MoveUp).held);

    REQUIRE(physical.setDigital(kW, true));

    frame = ActionContextResolver::capture({2}, map, physical, contexts);

    CHECK(frame.get(InputAction::MoveUp).held);
    CHECK(frame.get(InputAction::UIUp).held);
}

TEST_CASE("Context resolver blocks lower actions under modal contexts", "[unit][input][resolver]") {
    const auto map = makeDefaultActionMap(1);

    PhysicalInputState physical;
    InputContextStack contexts;

    REQUIRE(physical.connectGamepad(1));

    constexpr auto cross = InputControl::gamepadButton(1, GamepadButton::South);

    constexpr auto mouse = InputControl::mouse(MouseButton::Left);

    REQUIRE(physical.setDigital(kW, true));
    REQUIRE(physical.setDigital(cross, true));
    REQUIRE(physical.setDigital(mouse, true));

    REQUIRE(contexts.push(InputContext::Inventory));

    const auto frame = ActionContextResolver::capture({1}, map, physical, contexts);

    CHECK_FALSE(frame.get(InputAction::MoveUp).held);

    CHECK_FALSE(frame.get(InputAction::Interact).held);

    CHECK_FALSE(frame.get(InputAction::AttackPrimary).held);

    CHECK(frame.get(InputAction::UIConfirm).held);

    CHECK(physical.held(kW));
    CHECK(physical.held(cross));
    CHECK(physical.held(mouse));
}

TEST_CASE("Context resolver gives global bindings control priority", "[unit][input][resolver]") {
    const auto map = makeDefaultKeyboardMouseMap();

    PhysicalInputState physical;
    InputContextStack contexts;

    REQUIRE(contexts.push(InputContext::PauseMenu));

    REQUIRE(physical.setDigital(kEscape, true));

    REQUIRE(physical.setDigital(InputControl::key(KeyCode::Q), true));

    const auto frame = ActionContextResolver::capture({1}, map, physical, contexts);

    CHECK(ActionContextResolver::controlPriority(kEscape, map, contexts) == kGlobalPriority);

    CHECK(frame.get(InputAction::Menu).held);

    CHECK(frame.get(InputAction::TacticalPause).held);

    CHECK_FALSE(frame.get(InputAction::UICancel).held);
}

TEST_CASE("Context resolver applies suppression and analog deadzones", "[unit][input][resolver]") {
    ActionMap map;
    PhysicalInputState physical;
    InputContextStack contexts;

    REQUIRE(physical.connectGamepad(1));

    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    REQUIRE(map.addBinding(ActionBinding::positiveAxis(InputAction::MoveRight, axis, 6000)));

    REQUIRE(physical.setAnalog(axis, 24000));

    CHECK(ActionContextResolver::controlActive(axis, map, physical));

    constexpr std::array suppressed{axis};

    const auto blocked = ActionContextResolver::capture({1}, map, physical, contexts, suppressed);

    CHECK(blocked.get(InputAction::MoveRight) == ActionState{});

    const auto available = ActionContextResolver::capture({1}, map, physical, contexts);

    CHECK(available.get(InputAction::MoveRight).value == 18000 * 32767 / 26767);

    REQUIRE(physical.setAnalog(axis, 6000));

    CHECK_FALSE(ActionContextResolver::controlActive(axis, map, physical));

    REQUIRE(physical.disconnectGamepad(1));

    CHECK_FALSE(ActionContextResolver::controlActive(axis, map, physical));
}

TEST_CASE("Context resolver preserves deterministic binding aggregation",
          "[unit][input][resolver][replay]") {
    ActionMap forward;
    ActionMap reverse;

    PhysicalInputState physical;
    InputContextStack contexts;

    constexpr auto kUIDownW = ActionBinding::digital(InputAction::UIDown, kW);

    constexpr auto kUIConfirmW = ActionBinding::digital(InputAction::UIConfirm, kW);

    constexpr std::array bindings{kMoveArrow, kMoveW, kUIArrow, kUIDownW, kUIConfirmW};

    for (const auto &binding : bindings) {
        REQUIRE(forward.addBinding(binding));
    }

    for (auto it = bindings.rbegin(); it != bindings.rend(); ++it) {
        REQUIRE(reverse.addBinding(*it));
    }

    REQUIRE(contexts.push(InputContext::UI));

    REQUIRE(physical.setDigital(kW, true));
    REQUIRE(physical.setDigital(kArrow, true));

    const auto first = ActionContextResolver::capture({10}, forward, physical, contexts);

    const auto second = ActionContextResolver::capture({10}, reverse, physical, contexts);

    CHECK(first == second);

    CHECK_FALSE(first.get(InputAction::MoveUp).held);

    CHECK(first.get(InputAction::UIUp).held);
    CHECK(first.get(InputAction::UIDown).held);
    CHECK(first.get(InputAction::UIConfirm).held);

    physical.setFocused(false);

    const auto unfocused = ActionContextResolver::capture({11}, forward, physical, contexts);

    for (std::size_t index = 1; index < kActionCount; ++index) {
        CHECK(unfocused.get(static_cast<InputAction>(index)) == ActionState{});
    }
}
