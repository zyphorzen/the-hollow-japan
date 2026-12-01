
#include "input/DefaultBindings.hpp"
#include "input/InputContextStack.hpp"
#include "input/InputSystem.hpp"
#include "support/DeterministicRandom.hpp"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace thj::input;
using thj::testing::DeterministicRandom;

namespace {

constexpr auto kW = InputControl::key(KeyCode::W);

constexpr auto kArrow = InputControl::key(KeyCode::Up);

constexpr auto kQ = InputControl::key(KeyCode::Q);

constexpr auto kMouse = InputControl::mouse(MouseButton::Left);

constexpr auto kAxis = InputControl::gamepadAxis(1, GamepadAxis::LeftY);

constexpr std::array kContexts{InputContext::UI, InputContext::Inventory, InputContext::Dialogue,
                               InputContext::TacticalPause, InputContext::PauseMenu};

} // namespace

TEST_CASE("Input audit matches independent context stack model", "[audit][input][contexts]") {
    DeterministicRandom random{0xABCDEF01ULL};

    InputContextStack stack;

    std::vector<InputContext> reference{InputContext::Gameplay};

    for (int i = 0; i < 10000; ++i) {
        CAPTURE(i);

        const auto context = kContexts[random.bounded(5)];

        switch (random.bounded(5)) {
        case 0:
        case 1: {
            const bool exists =
                std::find(reference.begin(), reference.end(), context) != reference.end();

            const bool expected = !exists && reference.size() < 6;

            CHECK(stack.push(context) == expected);

            if (expected) {
                reference.push_back(context);
            }

            break;
        }

        case 2: {
            const bool expected = reference.size() > 1;

            CHECK(stack.pop() == expected);

            if (expected) {
                reference.pop_back();
            }

            break;
        }

        case 3: {
            const bool expected = reference.size() > 1 && reference.back() == context;

            CHECK(stack.pop(context) == expected);

            if (expected) {
                reference.pop_back();
            }

            break;
        }

        case 4:
            stack.reset();

            reference.resize(1);

            break;
        }

        CHECK(stack.size() == reference.size());
        CHECK(stack.top() == reference.back());

        for (std::size_t j = 0; j < reference.size(); ++j) {
            CHECK(stack.at(j) == reference[j]);
        }

        bool gameplayAllowed = true;

        for (const auto value : reference) {

            if (value != InputContext::Gameplay && value != InputContext::UI) {
                gameplayAllowed = false;
            }
        }

        CHECK(stack.allows(InputAction::MoveUp) == gameplayAllowed);

        CHECK(stack.allows(InputAction::AttackPrimary) == gameplayAllowed);

        CHECK(stack.allows(InputAction::UIConfirm) == (reference.size() > 1));

        CHECK(stack.priority(InputAction::UIConfirm) ==
              (reference.size() > 1 ? static_cast<ContextPriority>(reference.size() - 1)
                                    : kBlockedPriority));

        CHECK(stack.priority(InputAction::Menu) == kGlobalPriority);

        CHECK(stack.priority(InputAction::TacticalPause) == kGlobalPriority);
    }
}

TEST_CASE("Input audit matches randomized release to rearm model", "[audit][input][contexts]") {
    constexpr std::array<std::uint64_t, 3> seeds{11, 73, 2026};

    for (const auto seed : seeds) {
        CAPTURE(seed);

        DeterministicRandom random{seed};

        InputSystem input;

        REQUIRE(input.addBinding(ActionBinding::digital(InputAction::MoveUp, kArrow)));

        REQUIRE(input.addBinding(ActionBinding::digital(InputAction::UIUp, kArrow)));

        bool modal = false;
        bool physicalHeld = false;
        bool suppressed = false;

        thj::core::u64 tick = 0;

        for (int i = 0; i < 10000; ++i) {
            CAPTURE(i);

            switch (random.bounded(5)) {
            case 0:
            case 1:
                physicalHeld = random.boolean();

                REQUIRE(input.setDigital(kArrow, physicalHeld));

                if (!physicalHeld) {
                    suppressed = false;
                }

                break;

            case 2:
                if (modal) {
                    REQUIRE(input.popContext(InputContext::Inventory));
                } else {
                    REQUIRE(input.pushContext(InputContext::Inventory));
                }

                modal = !modal;

                if (physicalHeld) {
                    suppressed = true;
                }

                break;

            case 3: {
                const auto frame = input.consume({++tick});

                CHECK(frame.tick.value == tick);

                CHECK(frame.get(InputAction::MoveUp).held ==
                      (!modal && physicalHeld && !suppressed));

                CHECK(frame.get(InputAction::UIUp).held == (modal && physicalHeld && !suppressed));

                break;
            }

            case 4:
                input.resetAll();

                physicalHeld = false;
                suppressed = false;

                break;
            }

            CHECK(input.physical().held(kArrow) == physicalHeld);

            CHECK(input.isSuppressed(kArrow) == suppressed);

            CHECK(input.suppressedCount() == (suppressed ? 1U : 0U));

            CHECK(input.get(InputAction::MoveUp).held == (!modal && physicalHeld && !suppressed));

            CHECK(input.get(InputAction::UIUp).held == (modal && physicalHeld && !suppressed));

            CHECK_FALSE((input.get(InputAction::MoveUp).held && input.get(InputAction::UIUp).held));

            CHECK(input.currentTick().value == tick);
        }
    }
}

TEST_CASE("Input audit preserves modal isolation through repeated nested contexts",
          "[audit][input][contexts][stress]") {
    InputSystem input{makeDefaultActionMap(1)};

    REQUIRE(input.connectGamepad(1));

    thj::core::u64 tick = 0;

    for (int i = 0; i < 1000; ++i) {
        CAPTURE(i);

        REQUIRE(input.setDigital(kW, true));
        REQUIRE(input.setDigital(kMouse, true));
        REQUIRE(input.setAnalog(kAxis, -32767));

        const auto gameplay = input.consume({++tick});

        CHECK(gameplay.get(InputAction::MoveUp).held);

        CHECK(gameplay.get(InputAction::AttackPrimary).pressed);

        REQUIRE(input.pushContext(InputContext::Inventory));

        REQUIRE(input.pushContext(InputContext::PauseMenu));

        CHECK(input.isSuppressed(kW));
        CHECK(input.isSuppressed(kMouse));
        CHECK(input.isSuppressed(kAxis));

        REQUIRE(input.setDigital(kQ, true));

        const auto global = input.consumeGlobal(InputAction::TacticalPause);

        CHECK(global.pressed);

        REQUIRE(input.setDigital(kQ, false));

        (void)input.consumeGlobal(InputAction::TacticalPause);

        const auto modal = input.consume({++tick});

        CHECK_FALSE(modal.get(InputAction::MoveUp).held);

        CHECK_FALSE(modal.get(InputAction::AttackPrimary).held);

        CHECK_FALSE(modal.get(InputAction::AttackPrimary).pressed);

        REQUIRE(input.popContext(InputContext::PauseMenu));

        REQUIRE(input.popContext(InputContext::Inventory));

        CHECK(input.suppressedCount() == 3);

        const auto resumed = input.consume({++tick});

        CHECK(resumed.get(InputAction::MoveUp) == ActionState{});

        CHECK(resumed.get(InputAction::AttackPrimary) == ActionState{});

        REQUIRE(input.setDigital(kW, false));
        REQUIRE(input.setDigital(kMouse, false));

        REQUIRE(input.setAnalog(kAxis, 32767));

        CHECK(input.isSuppressed(kAxis));

        REQUIRE(input.setAnalog(kAxis, 0));

        CHECK(input.suppressedCount() == 0);

        const auto neutral = input.consume({++tick});

        CHECK(neutral.get(InputAction::MoveUp) == ActionState{});

        CHECK(neutral.get(InputAction::AttackPrimary) == ActionState{});

        CHECK(input.contexts().top() == InputContext::Gameplay);
    }

    CHECK(input.currentTick().value == 4000);
}

TEST_CASE("Input audit documents conservative context edge cancellation",
          "[audit][input][contexts]") {
    InputSystem input{makeDefaultKeyboardMouseMap()};

    REQUIRE(input.setDigital(kW, true));

    CHECK(input.get(InputAction::MoveUp).pressed);

    REQUIRE(input.pushContext(InputContext::UI));

    CHECK_FALSE(input.isSuppressed(kW));

    CHECK(input.get(InputAction::MoveUp).held);

    CHECK_FALSE(input.get(InputAction::MoveUp).pressed);

    CHECK_FALSE(input.get(InputAction::MoveUp).released);

    REQUIRE(input.setDigital(kArrow, true));

    const auto frame = input.consume({1});

    CHECK(frame.get(InputAction::MoveUp).held);
    CHECK(frame.get(InputAction::UIUp).pressed);

    REQUIRE(input.popContext(InputContext::UI));

    CHECK(input.isSuppressed(kArrow));
    CHECK_FALSE(input.isSuppressed(kW));

    CHECK(input.get(InputAction::MoveUp).held);
}
