#include "input/DefaultBindings.hpp"
#include "input/InputSystem.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace thj::input;

namespace {

constexpr auto kQ = InputControl::key(KeyCode::Q);

constexpr auto kEscape = InputControl::key(KeyCode::Escape);

constexpr auto kW = InputControl::key(KeyCode::W);

constexpr auto kAttack = InputControl::mouse(MouseButton::Left);

} // namespace

TEST_CASE("Global action consumption does not advance simulation ticks", "[unit][input][global]") {
    InputSystem controls{makeDefaultKeyboardMouseMap()};

    REQUIRE(controls.setDigital(kQ, true));

    const auto pause = controls.consumeGlobal(InputAction::TacticalPause);

    CHECK(pause.pressed);
    CHECK(pause.held);
    CHECK_FALSE(pause.released);

    CHECK(controls.currentTick().value == 0);

    const auto repeated = controls.consumeGlobal(InputAction::TacticalPause);

    CHECK(repeated.held);
    CHECK_FALSE(repeated.pressed);

    REQUIRE(controls.setDigital(kQ, false));

    const auto released = controls.consumeGlobal(InputAction::TacticalPause);

    CHECK(released.released);
    CHECK_FALSE(released.held);

    CHECK(controls.currentTick().value == 0);

    const auto frame = controls.consume({1});

    CHECK(frame.tick.value == 1);

    CHECK(frame.get(InputAction::TacticalPause) == ActionState{});
}

TEST_CASE("Global consumption preserves gameplay transitions", "[unit][input][global]") {
    InputSystem controls{makeDefaultKeyboardMouseMap()};

    REQUIRE(controls.setDigital(kW, true));

    REQUIRE(controls.setDigital(kAttack, true));
    REQUIRE(controls.setDigital(kAttack, false));

    REQUIRE(controls.setDigital(kEscape, true));

    const auto menu = controls.consumeGlobal(InputAction::Menu);

    CHECK(menu.pressed);

    CHECK(controls.physical().pressed(kW));

    CHECK(controls.get(InputAction::MoveUp).pressed);

    CHECK(controls.get(InputAction::AttackPrimary).pressed);

    const auto frame = controls.consume({1});

    CHECK(frame.get(InputAction::MoveUp).pressed);

    CHECK(frame.get(InputAction::AttackPrimary).pressed);

    CHECK(frame.get(InputAction::AttackPrimary).released);

    CHECK_FALSE(frame.get(InputAction::Menu).pressed);

    CHECK(frame.get(InputAction::Menu).held);
}

TEST_CASE("Global consumption rejects non global actions", "[unit][input][global]") {
    InputSystem controls{makeDefaultKeyboardMouseMap()};

    REQUIRE(controls.setDigital(kW, true));

    const auto original = controls.pending();

    CHECK(controls.consumeGlobal(InputAction::MoveUp) == ActionState{});

    CHECK(controls.consumeGlobal(InputAction::Unknown) == ActionState{});

    CHECK(controls.consumeGlobal(InputAction::Count) == ActionState{});

    CHECK(controls.pending() == original);
    CHECK(controls.currentTick().value == 0);
}

TEST_CASE("Global pause action can rearm without simulation ticks", "[unit][input][global]") {
    InputSystem controls{makeDefaultKeyboardMouseMap()};

    REQUIRE(controls.setDigital(kQ, true));

    CHECK(controls.consumeGlobal(InputAction::TacticalPause).pressed);

    REQUIRE(controls.pushContext(InputContext::TacticalPause));

    controls.discardTransitions();

    REQUIRE(controls.setDigital(kQ, true));

    CHECK_FALSE(controls.consumeGlobal(InputAction::TacticalPause).pressed);

    REQUIRE(controls.setDigital(kQ, false));
    REQUIRE(controls.setDigital(kQ, true));

    CHECK(controls.consumeGlobal(InputAction::TacticalPause).pressed);

    REQUIRE(controls.popContext(InputContext::TacticalPause));

    controls.discardTransitions();

    CHECK(controls.currentTick().value == 0);

    const auto frame = controls.consume({1});

    CHECK_FALSE(frame.get(InputAction::TacticalPause).pressed);

    CHECK(frame.get(InputAction::TacticalPause).held);
}