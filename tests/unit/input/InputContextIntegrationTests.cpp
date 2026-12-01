
#include "core/time/FixedTimestep.hpp"

#include "input/DefaultBindings.hpp"
#include "input/InputSystem.hpp"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <vector>

using namespace thj::input;

using thj::core::FixedTimestep;
using thj::core::i64;
using thj::core::Nanoseconds;
using thj::core::SimulationTick;

namespace {

constexpr auto kW = InputControl::key(KeyCode::W);

constexpr auto kArrow = InputControl::key(KeyCode::Up);

constexpr auto kEscape = InputControl::key(KeyCode::Escape);

constexpr auto kQ = InputControl::key(KeyCode::Q);

constexpr auto kEnter = InputControl::key(KeyCode::Enter);

constexpr auto kBlock = InputControl::key(KeyCode::F);

constexpr auto kMouse = InputControl::mouse(MouseButton::Left);

constexpr auto kCross = InputControl::gamepadButton(1, GamepadButton::South);

constexpr auto kAxis = InputControl::gamepadAxis(1, GamepadAxis::LeftY);

constexpr auto kMove = InputAction::MoveUp;

constexpr auto kUI = InputAction::UIUp;

constexpr auto kAttack = InputAction::AttackPrimary;

} // namespace

TEST_CASE("Input system validates context lifecycle operations", "[integration][input][contexts]") {
    InputSystem input{makeDefaultKeyboardMouseMap()};

    STATIC_REQUIRE(std::is_same_v<decltype(input.contexts()), const InputContextStack &>);

    CHECK(input.contexts().top() == InputContext::Gameplay);

    CHECK(input.suppressedCount() == 0);

    REQUIRE(input.setDigital(kW, true));

    const auto before = input.pending();

    CHECK_FALSE(input.popContext());

    CHECK_FALSE(input.pushContext(InputContext::Global));

    CHECK_FALSE(input.pushContext(InputContext::Unknown));

    CHECK_FALSE(input.pushContext(InputContext::Gameplay));

    CHECK(input.pending() == before);

    REQUIRE(input.pushContext(InputContext::Inventory));

    const auto modal = input.pending();

    CHECK_FALSE(input.pushContext(InputContext::Inventory));

    CHECK_FALSE(input.popContext(InputContext::Dialogue));

    CHECK(input.pending() == modal);

    CHECK(input.isSuppressed(kW));

    CHECK(input.contexts().size() == 2);

    CHECK(input.currentTick().value == 0);
}

TEST_CASE("Input system isolates gameplay from modal UI", "[integration][input][contexts]") {
    InputSystem input{makeDefaultActionMap(1)};

    REQUIRE(input.connectGamepad(1));

    REQUIRE(input.pushContext(InputContext::Inventory));

    REQUIRE(input.setDigital(kW, true));
    REQUIRE(input.setDigital(kMouse, true));
    REQUIRE(input.setDigital(kCross, true));

    CHECK_FALSE(input.get(kMove).held);
    CHECK_FALSE(input.get(kAttack).held);

    CHECK_FALSE(input.get(InputAction::Interact).held);

    CHECK(input.get(InputAction::UIConfirm).pressed);

    REQUIRE(input.setDigital(kArrow, true));

    const auto frame = input.consume({1});

    CHECK(frame.get(kUI).held);
    CHECK(frame.get(kUI).pressed);

    CHECK(frame.get(InputAction::UIConfirm).held);

    CHECK(frame.get(InputAction::Interact) == ActionState{});

    CHECK(frame.get(kMove) == ActionState{});

    CHECK(input.physical().held(kW));
    CHECK(input.physical().held(kMouse));
}

TEST_CASE("Input system suppresses held keys across context changes",
          "[integration][input][contexts]") {
    InputSystem input{makeDefaultKeyboardMouseMap()};

    REQUIRE(input.setDigital(kW, true));

    const auto first = input.consume({1});

    CHECK(first.get(kMove).pressed);
    CHECK(first.get(kMove).held);

    REQUIRE(input.pushContext(InputContext::Inventory));

    CHECK(input.isSuppressed(kW));
    CHECK(input.physical().held(kW));

    CHECK_FALSE(input.get(kMove).held);
    CHECK(input.get(kMove).released);

    const auto second = input.consume({2});

    CHECK(second.get(kMove).released);

    REQUIRE(input.popContext(InputContext::Inventory));

    CHECK(input.isSuppressed(kW));

    REQUIRE(input.setDigital(kW, true));

    const auto third = input.consume({3});

    CHECK(third.get(kMove) == ActionState{});

    REQUIRE(input.setDigital(kW, false));

    CHECK_FALSE(input.isSuppressed(kW));

    REQUIRE(input.setDigital(kW, true));

    const auto fourth = input.consume({4});

    CHECK(fourth.get(kMove).pressed);
    CHECK(fourth.get(kMove).held);
    CHECK_FALSE(fourth.get(kMove).released);
}

TEST_CASE("Input system prevents held interaction from confirming UI",
          "[integration][input][contexts]") {
    InputSystem input{makeDefaultActionMap(1)};

    REQUIRE(input.connectGamepad(1));

    REQUIRE(input.setDigital(kCross, true));

    CHECK(input.consume({1}).get(InputAction::Interact).pressed);

    REQUIRE(input.pushContext(InputContext::Dialogue));

    CHECK(input.isSuppressed(kCross));

    CHECK(input.get(InputAction::Interact).released);

    CHECK(input.get(InputAction::UIConfirm) == ActionState{});

    REQUIRE(input.setDigital(kCross, false));

    CHECK_FALSE(input.isSuppressed(kCross));

    REQUIRE(input.setDigital(kCross, true));

    const auto second = input.consume({2});

    CHECK(second.get(InputAction::UIConfirm).pressed);

    CHECK_FALSE(second.get(InputAction::Interact).held);

    REQUIRE(input.popContext(InputContext::Dialogue));

    CHECK(input.isSuppressed(kCross));

    CHECK_FALSE(input.get(InputAction::Interact).held);

    CHECK(input.get(InputAction::UIConfirm).released);
}

TEST_CASE("Input system preserves unaffected gameplay bindings", "[integration][input][contexts]") {
    InputSystem input{makeDefaultKeyboardMouseMap()};

    REQUIRE(input.setDigital(kW, true));
    REQUIRE(input.setDigital(kArrow, true));

    (void)input.consume({1});

    REQUIRE(input.pushContext(InputContext::UI));

    CHECK(input.isSuppressed(kArrow));

    CHECK_FALSE(input.isSuppressed(kW));

    CHECK(input.get(kMove).held);

    CHECK_FALSE(input.get(kMove).released);
    CHECK_FALSE(input.get(kMove).pressed);

    CHECK_FALSE(input.get(kUI).held);

    REQUIRE(input.setDigital(kArrow, false));
    REQUIRE(input.setDigital(kArrow, true));

    CHECK(input.get(kUI).pressed);

    REQUIRE(input.setDigital(kW, false));

    CHECK(input.get(kMove).released);
    CHECK_FALSE(input.get(kMove).held);

    CHECK(input.get(kUI).held);

    const auto frame = input.consume({2});

    CHECK(frame.get(kUI).pressed);
    CHECK(frame.get(kMove).released);
}

TEST_CASE("Input system preserves global edges through modal changes",
          "[integration][input][contexts]") {
    InputSystem input{makeDefaultKeyboardMouseMap()};

    REQUIRE(input.setDigital(kEscape, true));
    REQUIRE(input.setDigital(kQ, true));

    REQUIRE(input.pushContext(InputContext::PauseMenu));

    CHECK_FALSE(input.isSuppressed(kEscape));
    CHECK_FALSE(input.isSuppressed(kQ));

    const auto first = input.consume({1});

    CHECK(first.get(InputAction::Menu).held);
    CHECK(first.get(InputAction::Menu).pressed);

    CHECK(first.get(InputAction::TacticalPause).pressed);

    CHECK_FALSE(first.get(InputAction::UICancel).held);

    REQUIRE(input.popContext(InputContext::PauseMenu));

    const auto second = input.consume({2});

    CHECK(second.get(InputAction::Menu).held);

    CHECK_FALSE(second.get(InputAction::Menu).pressed);

    REQUIRE(input.setDigital(kEscape, false));

    CHECK(input.consume({3}).get(InputAction::Menu).released);
}

TEST_CASE("Input system cancels stale presses when action routing changes",
          "[integration][input][contexts]") {
    InputSystem input{makeDefaultKeyboardMouseMap()};

    REQUIRE(input.setDigital(kMouse, true));
    REQUIRE(input.setDigital(kMouse, false));

    REQUIRE(input.setDigital(kEscape, true));
    REQUIRE(input.setDigital(kEscape, false));

    CHECK(input.get(kAttack).pressed);

    CHECK(input.get(InputAction::Menu).pressed);

    REQUIRE(input.pushContext(InputContext::Inventory));

    const auto frame = input.consume({1});

    CHECK_FALSE(frame.get(kAttack).pressed);
    CHECK_FALSE(frame.get(kAttack).held);

    CHECK(frame.get(kAttack).released);

    CHECK(frame.get(InputAction::Menu).pressed);
    CHECK(frame.get(InputAction::Menu).released);

    REQUIRE(input.popContext());

    CHECK_FALSE(input.get(kAttack).pressed);
}

TEST_CASE("Input system preserves gameplay cleanup releases", "[integration][input][contexts]") {
    InputSystem input{makeDefaultKeyboardMouseMap()};

    REQUIRE(input.setDigital(kBlock, true));

    const auto first = input.consume({1});

    CHECK(first.get(InputAction::Block).held);

    REQUIRE(input.setDigital(kBlock, false));

    CHECK(input.get(InputAction::Block).released);

    REQUIRE(input.pushContext(InputContext::Inventory));

    const auto second = input.consume({2});

    CHECK_FALSE(second.get(InputAction::Block).held);

    CHECK_FALSE(second.get(InputAction::Block).pressed);

    CHECK(second.get(InputAction::Block).released);

    REQUIRE(input.popContext());

    const auto third = input.consume({3});

    CHECK(third.get(InputAction::Block) == ActionState{});
}

TEST_CASE("Input system suppresses held controls between nested modals",
          "[integration][input][contexts]") {
    InputSystem input{makeDefaultKeyboardMouseMap()};

    REQUIRE(input.pushContext(InputContext::Inventory));

    REQUIRE(input.setDigital(kEnter, true));

    CHECK(input.consume({1}).get(InputAction::UIConfirm).pressed);

    REQUIRE(input.pushContext(InputContext::PauseMenu));

    CHECK(input.isSuppressed(kEnter));

    CHECK(input.get(InputAction::UIConfirm).released);

    CHECK_FALSE(input.get(InputAction::UIConfirm).held);

    (void)input.consume({2});

    REQUIRE(input.popContext(InputContext::PauseMenu));

    CHECK(input.contexts().top() == InputContext::Inventory);

    CHECK(input.isSuppressed(kEnter));

    REQUIRE(input.setDigital(kEnter, false));
    REQUIRE(input.setDigital(kEnter, true));

    const auto third = input.consume({3});

    CHECK(third.get(InputAction::UIConfirm).pressed);

    input.resetContexts();

    CHECK(input.contexts().top() == InputContext::Gameplay);

    CHECK(input.isSuppressed(kEnter));
    CHECK_FALSE(input.get(InputAction::UIConfirm).held);

    REQUIRE(input.setDigital(kEnter, false));

    CHECK_FALSE(input.isSuppressed(kEnter));

    CHECK(input.suppressedCount() == 0);
}

TEST_CASE("Input system rearms analog controls only after neutral input",
          "[integration][input][contexts]") {
    InputSystem input{makeDefaultActionMap(1)};

    REQUIRE(input.connectGamepad(1));

    REQUIRE(input.setAnalog(kAxis, -24000));

    CHECK(input.consume({1}).get(kMove).held);

    REQUIRE(input.pushContext(InputContext::Inventory));

    REQUIRE(input.popContext());

    CHECK(input.isSuppressed(kAxis));

    REQUIRE(input.setAnalog(kAxis, 24000));

    CHECK(input.isSuppressed(kAxis));

    CHECK_FALSE(input.get(InputAction::MoveDown).held);

    REQUIRE(input.setAnalog(kAxis, 6001));

    CHECK(input.isSuppressed(kAxis));

    REQUIRE(input.setAnalog(kAxis, 6000));

    CHECK_FALSE(input.isSuppressed(kAxis));

    REQUIRE(input.setAnalog(kAxis, -20000));

    const auto second = input.consume({2});

    CHECK(second.get(kMove).pressed);
    CHECK(second.get(kMove).held);

    CHECK(second.get(kMove).value == 14000 * 32767 / 26767);
}

TEST_CASE("Input system cleans suppression on focus and device reset",
          "[integration][input][contexts]") {
    InputSystem input{makeDefaultActionMap(1)};

    REQUIRE(input.connectGamepad(1));

    REQUIRE(input.setDigital(kW, true));
    REQUIRE(input.setDigital(kCross, true));

    (void)input.consume({1});

    REQUIRE(input.pushContext(InputContext::Inventory));

    CHECK(input.isSuppressed(kW));
    CHECK(input.isSuppressed(kCross));

    const auto before = input.pending();

    REQUIRE_THROWS_AS(input.consume({3}), std::invalid_argument);

    CHECK(input.pending() == before);
    CHECK(input.suppressedCount() == 2);

    REQUIRE(input.disconnectGamepad(1));

    CHECK_FALSE(input.isSuppressed(kCross));

    CHECK(input.isSuppressed(kW));

    input.setFocused(false);

    CHECK(input.suppressedCount() == 0);

    CHECK_FALSE(input.physical().held(kW));

    CHECK_FALSE(input.setDigital(kW, true));

    input.setFocused(true);

    REQUIRE(input.connectGamepad(1));

    REQUIRE(input.setDigital(kCross, true));

    CHECK(input.get(InputAction::UIConfirm).pressed);

    REQUIRE(input.popContext());

    CHECK(input.isSuppressed(kCross));

    REQUIRE(input.resetDevice({InputDeviceType::Gamepad, 1}));

    CHECK_FALSE(input.isSuppressed(kCross));

    REQUIRE(input.setDigital(kCross, true));

    const auto second = input.consume({2});

    CHECK(second.get(InputAction::Interact).pressed);
}

namespace {

struct ContextReplayState {
    InputFrame frame{};

    InputContextStack contexts{};

    std::size_t suppressed{};

    bool operator==(const ContextReplayState &) const = default;
};

void applyContextScript(InputSystem &input, SimulationTick tick) {
    switch (tick.value) {
    case 1:
        REQUIRE(input.setDigital(kW, true));
        break;

    case 5:
        REQUIRE(input.pushContext(InputContext::Inventory));
        break;

    case 10:
        REQUIRE(input.setDigital(kArrow, true));
        break;

    case 15:
        REQUIRE(input.pushContext(InputContext::PauseMenu));
        break;

    case 20:
        REQUIRE(input.popContext(InputContext::PauseMenu));
        break;

    case 25:
        REQUIRE(input.setDigital(kArrow, false));
        REQUIRE(input.setDigital(kArrow, true));
        break;

    case 30:
        REQUIRE(input.popContext(InputContext::Inventory));
        break;

    case 35:
        REQUIRE(input.setDigital(kW, false));
        REQUIRE(input.setDigital(kW, true));
        break;

    case 40:
        REQUIRE(input.setDigital(kArrow, false));
        break;

    case 45:
        REQUIRE(input.setDigital(kW, false));
        REQUIRE(input.setDigital(kArrow, true));
        break;

    case 50:
        input.setFocused(false);
        break;

    case 55:
        input.setFocused(true);

        REQUIRE(input.setDigital(kEscape, true));
        REQUIRE(input.setDigital(kEscape, false));

        REQUIRE(input.pushContext(InputContext::PauseMenu));
        break;

    case 60:
        input.resetContexts();
        break;

    default:
        break;
    }
}

std::vector<ContextReplayState> runContextReplay(int fps) {
    InputSystem input{makeDefaultKeyboardMouseMap()};

    FixedTimestep timestep;

    constexpr i64 duration = 1'000'000'000LL;

    std::vector<ContextReplayState> history;

    history.reserve(60);

    for (int frame = 0; frame < fps; ++frame) {
        const auto start = duration * frame / fps;

        const auto end = duration * (frame + 1) / fps;

        timestep.beginFrame(Nanoseconds{end - start});

        while (timestep.hasPendingTick()) {
            const auto tick = timestep.nextTick();

            applyContextScript(input, tick);

            history.push_back({input.consume(tick), input.contexts(), input.suppressedCount()});

            timestep.consumeTick();
        }

        const auto timing = timestep.endFrame();

        CHECK(timing.droppedTicks == 0);
        CHECK_FALSE(timing.deltaClamped);
    }

    REQUIRE(history.size() == 60);

    CHECK(input.currentTick().value == 60);

    CHECK(input.currentTick() == timestep.currentTick());

    return history;
}

} // namespace

TEST_CASE("Input context replay is deterministic across frame rates",
          "[integration][input][contexts][replay]") {
    const auto reference = runContextReplay(60);

    constexpr std::array<int, 4> frameRates{30, 120, 144, 240};

    for (const auto fps : frameRates) {
        CAPTURE(fps);

        const auto replay = runContextReplay(fps);

        REQUIRE(replay.size() == reference.size());

        for (std::size_t index = 0; index < replay.size(); ++index) {
            CAPTURE(index);

            REQUIRE(replay[index] == reference[index]);
        }
    }

    CHECK(reference[0].frame.get(kMove).pressed);

    CHECK(reference[4].frame.get(kMove).released);
    CHECK(reference[4].suppressed == 1);

    CHECK(reference[9].frame.get(kUI).pressed);

    CHECK(reference[14].frame.get(kUI).released);

    CHECK(reference[14].suppressed == 2);

    CHECK(reference[24].frame.get(kUI).pressed);

    CHECK_FALSE(reference[29].frame.get(kMove).held);

    CHECK(reference[29].suppressed == 2);

    CHECK(reference[34].frame.get(kMove).pressed);

    CHECK(reference[44].frame.get(kMove).pressed);
    CHECK(reference[44].frame.get(kMove).released);

    CHECK(reference[49].frame.get(kMove).released);
    CHECK(reference[49].suppressed == 0);

    CHECK(reference[54].frame.get(InputAction::Menu).pressed);

    CHECK(reference[54].frame.get(InputAction::Menu).released);

    CHECK(reference.back().contexts.top() == InputContext::Gameplay);
}
