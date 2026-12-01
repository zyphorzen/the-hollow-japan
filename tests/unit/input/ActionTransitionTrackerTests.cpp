
#include "input/ActionTransitionTracker.hpp"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <type_traits>

using namespace thj::input;

namespace {

constexpr auto kAction = InputAction::AttackPrimary;

InputFrame snapshot(InputValue value, bool pressed = false, bool released = false) {
    InputFrame frame;

    REQUIRE(frame.set(kAction, ActionState{value, value > 0, pressed, released}));

    return frame;
}

} // namespace

TEST_CASE("Action transition tracker starts neutral", "[unit][input][transitions]") {
    ActionTransitionTracker tracker;

    CHECK(tracker.currentTick().value == 0);

    CHECK(tracker.get(kAction) == ActionState{});

    CHECK(tracker.get(InputAction::Unknown) == ActionState{});

    CHECK(tracker.pending() == InputFrame{});

    STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<ActionTransitionTracker>);

    STATIC_REQUIRE_FALSE(std::is_move_constructible_v<ActionTransitionTracker>);
}

TEST_CASE("Action transition tracker detects logical edges", "[unit][input][transitions]") {
    ActionTransitionTracker tracker;

    tracker.observe(snapshot(10000));

    CHECK(tracker.get(kAction).held);
    CHECK(tracker.get(kAction).pressed);
    CHECK_FALSE(tracker.get(kAction).released);

    const auto first = tracker.consume({1});

    CHECK(first.tick.value == 1);
    CHECK(first.get(kAction).value == 10000);
    CHECK(first.get(kAction).pressed);

    tracker.observe(snapshot(20000));

    CHECK(tracker.get(kAction).held);
    CHECK(tracker.get(kAction).value == 20000);
    CHECK_FALSE(tracker.get(kAction).pressed);
    CHECK_FALSE(tracker.get(kAction).released);

    tracker.observe(snapshot(20000));

    CHECK_FALSE(tracker.get(kAction).pressed);

    tracker.observe(snapshot(0));

    CHECK_FALSE(tracker.get(kAction).held);
    CHECK(tracker.get(kAction).released);

    const auto second = tracker.consume({2});

    CHECK(second.get(kAction).released);
    CHECK_FALSE(second.get(kAction).pressed);

    CHECK(tracker.get(kAction) == ActionState{});
}

TEST_CASE("Action transition tracker accumulates rapid taps", "[unit][input][transitions]") {
    ActionTransitionTracker tracker;

    tracker.observe(snapshot(kInputMax));
    tracker.observe(snapshot(0));

    CHECK_FALSE(tracker.get(kAction).held);
    CHECK(tracker.get(kAction).pressed);
    CHECK(tracker.get(kAction).released);

    tracker.observe(snapshot(kInputMax));

    CHECK(tracker.get(kAction).held);
    CHECK(tracker.get(kAction).pressed);
    CHECK(tracker.get(kAction).released);

    const auto first = tracker.consume({1});

    CHECK(first.get(kAction).held);
    CHECK(first.get(kAction).pressed);
    CHECK(first.get(kAction).released);

    const auto second = tracker.consume({2});

    CHECK(second.get(kAction).held);
    CHECK_FALSE(second.get(kAction).pressed);
    CHECK_FALSE(second.get(kAction).released);

    CHECK(first.get(kAction).pressed);
    CHECK(first.get(kAction).released);
}

TEST_CASE("Action transition tracker ignores incoming snapshot edges",
          "[unit][input][transitions]") {
    ActionTransitionTracker tracker;

    auto incoming = snapshot(0, true, true);

    incoming.tick = {999};

    tracker.observe(incoming);

    CHECK(tracker.currentTick().value == 0);

    CHECK(tracker.get(kAction) == ActionState{});

    tracker.observe(snapshot(10000, false, true));

    CHECK(tracker.get(kAction).held);
    CHECK(tracker.get(kAction).pressed);
    CHECK_FALSE(tracker.get(kAction).released);

    (void)tracker.consume({1});

    tracker.observe(snapshot(10000, true, true));

    CHECK(tracker.get(kAction).held);
    CHECK_FALSE(tracker.get(kAction).pressed);
    CHECK_FALSE(tracker.get(kAction).released);
}

TEST_CASE("Action transition tracker validates ticks and explicit discard",
          "[unit][input][transitions]") {
    ActionTransitionTracker tracker;

    tracker.observe(snapshot(kInputMax));

    const auto original = tracker.pending();

    REQUIRE_THROWS_AS(tracker.consume({0}), std::invalid_argument);

    REQUIRE_THROWS_AS(tracker.consume({2}), std::invalid_argument);

    CHECK(tracker.pending() == original);

    const auto first = tracker.consume({1});

    CHECK(first.get(kAction).pressed);

    REQUIRE_THROWS_AS(tracker.consume({1}), std::invalid_argument);

    tracker.observe(snapshot(0));
    tracker.observe(snapshot(12000));

    CHECK(tracker.get(kAction).pressed);
    CHECK(tracker.get(kAction).released);

    tracker.discardTransitions();

    CHECK(tracker.currentTick().value == 1);
    CHECK(tracker.get(kAction).value == 12000);
    CHECK(tracker.get(kAction).held);
    CHECK_FALSE(tracker.get(kAction).pressed);
    CHECK_FALSE(tracker.get(kAction).released);

    const auto second = tracker.consume({2});

    CHECK(second.tick.value == 2);
    CHECK(second.get(kAction).held);
    CHECK_FALSE(second.get(kAction).pressed);
    CHECK_FALSE(second.get(kAction).released);
}
