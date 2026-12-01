
#include "input/InputAction.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <cstdint>
#include <set>
#include <string_view>
#include <type_traits>

using thj::input::actionFromName;
using thj::input::actionIndex;
using thj::input::actionName;
using thj::input::ActionState;
using thj::input::InputAction;
using thj::input::InputFrame;
using thj::input::isValidAction;
using thj::input::kActionCount;
using thj::input::kInputMax;

TEST_CASE("Input actions use stable identifiers", "[unit][input][actions]") {
    STATIC_REQUIRE(std::is_same_v<std::underlying_type_t<InputAction>, std::uint8_t>);

    STATIC_REQUIRE(actionIndex(InputAction::Unknown) == 0);

    STATIC_REQUIRE(actionIndex(InputAction::MoveUp) == 1);

    STATIC_REQUIRE(actionIndex(InputAction::AttackPrimary) == 8);

    STATIC_REQUIRE(actionIndex(InputAction::TacticalPause) == 26);

    STATIC_REQUIRE(actionIndex(InputAction::UICancel) == 33);

    STATIC_REQUIRE(kActionCount == 34);

    CHECK_FALSE(isValidAction(InputAction::Unknown));

    CHECK_FALSE(isValidAction(InputAction::Count));

    CHECK_FALSE(isValidAction(static_cast<InputAction>(255)));

    CHECK(isValidAction(InputAction::MoveUp));
}

TEST_CASE("Input actions have unique round trip names", "[unit][input][actions]") {
    std::set<std::string_view> names;

    for (std::size_t i = 1; i < kActionCount; ++i) {
        const auto action = static_cast<InputAction>(i);

        REQUIRE(isValidAction(action));

        const auto name = actionName(action);

        CHECK_FALSE(name.empty());
        CHECK(name != "unknown");

        REQUIRE(names.insert(name).second);

        CHECK(actionFromName(name) == action);
    }

    CHECK(names.size() == kActionCount - 1);

    CHECK(actionName(InputAction::AttackPrimary) == "attack_primary");

    CHECK(actionFromName("tactical_pause") == InputAction::TacticalPause);

    CHECK(actionFromName("invalid_action") == InputAction::Unknown);

    CHECK(actionFromName("") == InputAction::Unknown);

    CHECK(actionName(static_cast<InputAction>(255)) == "unknown");
}

TEST_CASE("Input frame starts in neutral state", "[unit][input][actions]") {
    constexpr InputFrame frame{};

    STATIC_REQUIRE(frame.tick.value == 0);

    for (std::size_t i = 1; i < kActionCount; ++i) {
        const auto state = frame.get(static_cast<InputAction>(i));

        CHECK(state.value == 0);
        CHECK_FALSE(state.held);
        CHECK_FALSE(state.pressed);
        CHECK_FALSE(state.released);
    }

    CHECK(frame.get(InputAction::Unknown) == ActionState{});
}

TEST_CASE("Input frame stores independent action states", "[unit][input][actions]") {
    InputFrame frame;

    frame.tick = {42};

    const ActionState movement{kInputMax, true, true, false};

    const ActionState attack{12000, true, false, false};

    REQUIRE(frame.set(InputAction::MoveUp, movement));

    REQUIRE(frame.set(InputAction::AttackPrimary, attack));

    CHECK(frame.get(InputAction::MoveUp) == movement);

    CHECK(frame.get(InputAction::AttackPrimary) == attack);

    CHECK(frame.get(InputAction::Dodge) == ActionState{});

    CHECK(frame.tick.value == 42);

    const InputFrame copy = frame;

    CHECK(copy == frame);
}

TEST_CASE("Input frame rejects invalid actions and intensities", "[unit][input][actions]") {
    InputFrame frame;

    const ActionState active{kInputMax, true, true, false};

    CHECK_FALSE(frame.set(InputAction::Unknown, active));

    CHECK_FALSE(frame.set(InputAction::Count, active));

    CHECK_FALSE(frame.set(static_cast<InputAction>(255), active));

    CHECK_FALSE(frame.set(InputAction::MoveLeft, {-1, true, true, false}));

    CHECK_FALSE(frame.set(InputAction::MoveLeft, {0, true, false, false}));

    CHECK_FALSE(frame.set(InputAction::MoveLeft, {100, false, false, false}));

    CHECK(frame.get(InputAction::MoveLeft) == ActionState{});

    REQUIRE(frame.set(InputAction::AttackPrimary, {0, false, true, true}));

    const auto state = frame.get(InputAction::AttackPrimary);

    CHECK(state.pressed);
    CHECK(state.released);
    CHECK_FALSE(state.held);
}

TEST_CASE("Input frame clears transitions without losing held state", "[unit][input][actions]") {
    InputFrame frame;

    frame.tick = {10};

    REQUIRE(frame.set(InputAction::MoveUp, {kInputMax, true, true, false}));

    REQUIRE(frame.set(InputAction::AttackPrimary, {0, false, true, true}));

    frame.clearTransitions();

    const auto movement = frame.get(InputAction::MoveUp);

    CHECK(movement.held);
    CHECK(movement.value == kInputMax);
    CHECK_FALSE(movement.pressed);
    CHECK_FALSE(movement.released);

    CHECK(frame.get(InputAction::AttackPrimary) == ActionState{});

    CHECK(frame.tick.value == 10);

    frame.clear();

    CHECK(frame.get(InputAction::MoveUp) == ActionState{});

    CHECK(frame.tick.value == 10);
}
