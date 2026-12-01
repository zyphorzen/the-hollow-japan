
#include "input/InputContextStack.hpp"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

using namespace thj::input;

TEST_CASE("Input contexts define valid action categories", "[unit][input][context]") {
    STATIC_REQUIRE(isValidContext(InputContext::Gameplay));

    STATIC_REQUIRE(isValidContext(InputContext::Global));

    STATIC_REQUIRE_FALSE(isStackContext(InputContext::Global));

    STATIC_REQUIRE_FALSE(isValidContext(InputContext::Unknown));

    STATIC_REQUIRE_FALSE(isValidContext(InputContext::Count));

    CHECK_FALSE(isValidContext(static_cast<InputContext>(255)));

    CHECK(contextName(InputContext::Inventory) == "inventory");

    CHECK(contextName(static_cast<InputContext>(255)) == "unknown");

    CHECK(isGameplayAction(InputAction::MoveUp));

    CHECK(isGameplayAction(InputAction::AttackPrimary));

    CHECK(isUIAction(InputAction::UIConfirm));

    CHECK(isGlobalAction(InputAction::Menu));

    CHECK(isGlobalAction(InputAction::TacticalPause));

    CHECK_FALSE(isGameplayAction(InputAction::Unknown));

    CHECK_FALSE(contextAllowsAction(InputContext::Gameplay, InputAction::UIUp));

    CHECK(contextAllowsAction(InputContext::Inventory, InputAction::UIUp));
}

TEST_CASE("Input context stack starts with permanent gameplay", "[unit][input][context]") {
    InputContextStack stack;

    CHECK(stack.size() == 1);

    CHECK(stack.top() == InputContext::Gameplay);

    CHECK(stack.at(0) == InputContext::Gameplay);

    CHECK(stack.contains(InputContext::Gameplay));

    CHECK_FALSE(stack.contains(InputContext::UI));

    CHECK_FALSE(stack.pop());

    CHECK_FALSE(stack.pop(InputContext::Gameplay));

    CHECK_FALSE(stack.push(InputContext::Gameplay));

    CHECK(stack.size() == 1);

    REQUIRE_THROWS_AS(stack.at(1), std::out_of_range);

    CHECK(stack.allows(InputAction::MoveUp));

    CHECK_FALSE(stack.allows(InputAction::UIUp));
}

TEST_CASE("Input context stack validates bounded push and pop", "[unit][input][context]") {
    InputContextStack stack;

    CHECK_FALSE(stack.push(InputContext::Unknown));
    CHECK_FALSE(stack.push(InputContext::Global));
    CHECK_FALSE(stack.push(InputContext::Count));

    REQUIRE(stack.push(InputContext::UI));
    REQUIRE(stack.push(InputContext::Inventory));
    REQUIRE(stack.push(InputContext::Dialogue));
    REQUIRE(stack.push(InputContext::TacticalPause));
    REQUIRE(stack.push(InputContext::PauseMenu));

    CHECK(stack.size() == InputContextStack::kCapacity);

    CHECK(stack.top() == InputContext::PauseMenu);

    CHECK_FALSE(stack.push(InputContext::Inventory));

    const auto original = stack;

    CHECK_FALSE(stack.pop(InputContext::Inventory));

    CHECK(stack == original);

    REQUIRE(stack.pop(InputContext::PauseMenu));

    CHECK(stack.top() == InputContext::TacticalPause);

    REQUIRE(stack.push(InputContext::PauseMenu));

    stack.reset();

    CHECK(stack == InputContextStack{});
}

TEST_CASE("Input context stack resolves non modal priority", "[unit][input][context]") {
    InputContextStack stack;

    CHECK(stack.priority(InputAction::MoveUp) == 0);

    REQUIRE(stack.push(InputContext::UI));

    CHECK(stack.priority(InputAction::MoveUp) == 0);

    CHECK(stack.priority(InputAction::UIUp) == 1);

    CHECK(stack.priority(InputAction::AttackPrimary) == 0);

    CHECK_FALSE(isModalContext(InputContext::UI));

    CHECK(stack.allows(InputAction::UIConfirm));
    CHECK(stack.allows(InputAction::Interact));

    REQUIRE(stack.pop());

    CHECK(stack.priority(InputAction::UIConfirm) == kBlockedPriority);
}

TEST_CASE("Input context stack isolates modal contexts", "[unit][input][context]") {
    InputContextStack stack;

    REQUIRE(stack.push(InputContext::Inventory));

    CHECK(isModalContext(InputContext::Inventory));

    CHECK_FALSE(stack.allows(InputAction::MoveUp));
    CHECK_FALSE(stack.allows(InputAction::AttackPrimary));
    CHECK_FALSE(stack.allows(InputAction::Interact));

    CHECK(stack.priority(InputAction::UIUp) == 1);

    // Non-modal overlays cannot bypass a lower modal.
    REQUIRE(stack.push(InputContext::UI));

    CHECK(stack.priority(InputAction::UIUp) == 2);

    CHECK_FALSE(stack.allows(InputAction::MoveUp));

    REQUIRE(stack.push(InputContext::PauseMenu));

    CHECK(stack.priority(InputAction::UIConfirm) == 3);

    REQUIRE(stack.pop(InputContext::PauseMenu));
    REQUIRE(stack.pop(InputContext::UI));

    CHECK(stack.top() == InputContext::Inventory);
    CHECK_FALSE(stack.allows(InputAction::MoveUp));

    REQUIRE(stack.pop(InputContext::Inventory));

    CHECK(stack.allows(InputAction::MoveUp));
    CHECK_FALSE(stack.allows(InputAction::UIUp));
}

TEST_CASE("Input context stack preserves global actions", "[unit][input][context]") {
    InputContextStack stack;

    REQUIRE(stack.push(InputContext::Inventory));
    REQUIRE(stack.push(InputContext::Dialogue));
    REQUIRE(stack.push(InputContext::TacticalPause));
    REQUIRE(stack.push(InputContext::PauseMenu));

    CHECK(stack.priority(InputAction::Menu) == kGlobalPriority);

    CHECK(stack.priority(InputAction::TacticalPause) == kGlobalPriority);

    CHECK(stack.priority(InputAction::Unknown) == kBlockedPriority);

    CHECK(stack.priority(InputAction::Count) == kBlockedPriority);

    CHECK(stack.priority(static_cast<InputAction>(255)) == kBlockedPriority);

    stack.reset();

    CHECK(stack.allows(InputAction::Menu));
    CHECK(stack.allows(InputAction::TacticalPause));
}
