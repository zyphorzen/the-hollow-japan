
#include "platform/input/SdlInputAdapter.hpp"

#include "support/VirtualGamepad.hpp"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

using namespace thj::input;
using namespace thj::platform;
using thj::testing::VirtualGamepad;

namespace {

constexpr SDL_WindowID kWindow = 42;

constexpr SDL_WindowID kOtherWindow = 43;

constexpr auto kW = InputControl::key(KeyCode::W);

constexpr auto kMoveUp = InputAction::MoveUp;

constexpr auto kAttack = InputAction::AttackPrimary;

SDL_Event keyboardEvent(SDL_EventType type, SDL_Scancode scancode, SDL_WindowID window = kWindow,
                        bool repeat = false) {
    SDL_Event event{};

    event.key.type = type;

    event.key.windowID = window;
    event.key.scancode = scancode;
    event.key.down = type == SDL_EVENT_KEY_DOWN;
    event.key.repeat = repeat;

    return event;
}

SDL_Event mouseEvent(SDL_EventType type, Uint8 button, SDL_WindowID window = kWindow,
                     SDL_MouseID mouse = 0) {
    SDL_Event event{};

    event.button.type = type;
    event.button.windowID = window;
    event.button.which = mouse;
    event.button.button = button;
    event.button.down = type == SDL_EVENT_MOUSE_BUTTON_DOWN;

    return event;
}

SDL_Event focusEvent(SDL_EventType type, SDL_WindowID window = kWindow) {
    SDL_Event event{};

    event.window.type = type;
    event.window.windowID = window;

    return event;
}

SDL_Event deviceEvent(SDL_EventType type, SDL_JoystickID id) {
    SDL_Event event{};

    event.gdevice.type = type;
    event.gdevice.which = id;

    return event;
}

SDL_Event gamepadButtonEvent(SDL_EventType type, SDL_JoystickID id, SDL_GamepadButton button) {
    SDL_Event event{};

    event.gbutton.type = type;
    event.gbutton.which = id;

    event.gbutton.button = static_cast<Uint8>(button);

    event.gbutton.down = type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;

    return event;
}

SDL_Event axisEvent(SDL_JoystickID id, SDL_GamepadAxis axis, Sint16 value) {
    SDL_Event event{};

    event.gaxis.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;

    event.gaxis.which = id;

    event.gaxis.axis = static_cast<Uint8>(axis);

    event.gaxis.value = value;

    return event;
}

} // namespace

TEST_CASE("SDL input adapter validates window and initial configuration",
          "[unit][platform][adapter]") {
    REQUIRE_THROWS_AS((SdlInputAdapter{0, true}), std::invalid_argument);

    SdlInputAdapter adapter{kWindow, true};

    CHECK(adapter.windowId() == kWindow);

    CHECK(adapter.gamepadCount() == 0);

    CHECK_FALSE(adapter.primaryGamepad().has_value());

    CHECK(adapter.inputSystem().physical().isFocused());

    CHECK(adapter.inputSystem().actionMap().bindingCount() == 37);

    CHECK(adapter.inputSystem().get(kMoveUp) == ActionState{});

    SDL_Event event{};

    event.type = SDL_EVENT_QUIT;

    CHECK_FALSE(adapter.processEvent(event));

    CHECK(adapter.inputSystem().currentTick().value == 0);
}

TEST_CASE("SDL input adapter routes keyboard input by physical scancode",
          "[unit][platform][adapter]") {
    SdlInputAdapter adapter{kWindow, true};

    auto event = keyboardEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_W);

    event.key.key = SDLK_Z;

    REQUIRE(adapter.processEvent(event));

    CHECK(adapter.inputSystem().physical().held(kW));

    const auto first = adapter.inputSystem().consume({1});

    CHECK(first.get(kMoveUp).pressed);
    CHECK(first.get(kMoveUp).held);

    CHECK(first.get(InputAction::Skill2) == ActionState{});

    REQUIRE(adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_UP, SDL_SCANCODE_W)));

    const auto second = adapter.inputSystem().consume({2});

    CHECK(second.get(kMoveUp).released);
    CHECK_FALSE(second.get(kMoveUp).held);
}

TEST_CASE("SDL input adapter rejects repeats and foreign window events",
          "[unit][platform][adapter]") {
    SdlInputAdapter adapter{kWindow, true};

    CHECK_FALSE(
        adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_W, kWindow, true)));

    CHECK_FALSE(
        adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_W, kOtherWindow)));

    CHECK_FALSE(adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_UNKNOWN)));

    CHECK(adapter.inputSystem().get(kMoveUp) == ActionState{});

    REQUIRE(adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_W)));

    (void)adapter.inputSystem().consume({1});

    CHECK_FALSE(
        adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_W, kWindow, true)));

    CHECK_FALSE(
        adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_UP, SDL_SCANCODE_W, kOtherWindow)));

    const auto second = adapter.inputSystem().consume({2});

    CHECK(second.get(kMoveUp).held);
    CHECK_FALSE(second.get(kMoveUp).pressed);
    CHECK_FALSE(second.get(kMoveUp).released);
}

TEST_CASE("SDL input adapter preserves rapid mouse taps", "[unit][platform][adapter]") {
    SdlInputAdapter adapter{kWindow, true};

    CHECK_FALSE(adapter.processEvent(
        mouseEvent(SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_BUTTON_LEFT, kOtherWindow)));

    CHECK_FALSE(adapter.processEvent(
        mouseEvent(SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_BUTTON_LEFT, kWindow, SDL_TOUCH_MOUSEID)));

    CHECK_FALSE(adapter.processEvent(mouseEvent(SDL_EVENT_MOUSE_BUTTON_DOWN, 255)));

    REQUIRE(adapter.processEvent(mouseEvent(SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_BUTTON_LEFT)));

    REQUIRE(adapter.processEvent(mouseEvent(SDL_EVENT_MOUSE_BUTTON_UP, SDL_BUTTON_LEFT)));

    const auto first = adapter.inputSystem().consume({1});

    CHECK(first.get(kAttack).pressed);
    CHECK(first.get(kAttack).released);
    CHECK_FALSE(first.get(kAttack).held);

    const auto second = adapter.inputSystem().consume({2});

    CHECK(second.get(kAttack) == ActionState{});
}

TEST_CASE("SDL input adapter neutralizes input on matching focus loss",
          "[unit][platform][adapter]") {
    SdlInputAdapter adapter{kWindow, false};

    CHECK_FALSE(adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_W)));

    REQUIRE(adapter.processEvent(focusEvent(SDL_EVENT_WINDOW_FOCUS_GAINED)));

    REQUIRE(adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_W)));

    (void)adapter.inputSystem().consume({1});

    CHECK_FALSE(adapter.processEvent(focusEvent(SDL_EVENT_WINDOW_FOCUS_LOST, kOtherWindow)));

    CHECK(adapter.inputSystem().get(kMoveUp).held);

    REQUIRE(adapter.processEvent(focusEvent(SDL_EVENT_WINDOW_FOCUS_LOST)));

    CHECK_FALSE(adapter.inputSystem().physical().isFocused());

    CHECK(adapter.inputSystem().get(kMoveUp).released);

    CHECK_FALSE(adapter.processEvent(mouseEvent(SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_BUTTON_LEFT)));

    CHECK_FALSE(adapter.processEvent(focusEvent(SDL_EVENT_WINDOW_FOCUS_GAINED, kOtherWindow)));

    REQUIRE(adapter.processEvent(focusEvent(SDL_EVENT_WINDOW_FOCUS_GAINED)));

    CHECK_FALSE(adapter.inputSystem().get(kMoveUp).held);

    CHECK_FALSE(
        adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_W, kWindow, true)));

    const auto second = adapter.inputSystem().consume({2});

    CHECK(second.get(kMoveUp).released);
    CHECK_FALSE(second.get(kMoveUp).pressed);

    REQUIRE(adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_W)));

    CHECK(adapter.inputSystem().consume({3}).get(kMoveUp).pressed);
}

TEST_CASE("SDL input adapter assigns primary gamepad during discovery",
          "[integration][platform][adapter]") {
    SdlInputAdapter adapter{kWindow, true};

    VirtualGamepad gamepad;

    CHECK(adapter.discoverGamepads() >= 1);

    REQUIRE(adapter.primaryGamepad().has_value());

    const auto primary = *adapter.primaryGamepad();

    const auto connected = adapter.inputSystem().physical().connectedGamepads();

    REQUIRE_FALSE(connected.empty());

    CHECK(primary == connected.front());

    CHECK(adapter.gamepadCount() == connected.size());

    CHECK(adapter.inputSystem().actionMap().bindingCount() == 62);

    CHECK_FALSE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_ADDED, gamepad.id())));

    CHECK(adapter.discoverGamepads() == 0);

    CHECK(*adapter.primaryGamepad() == primary);
}

TEST_CASE("SDL input adapter translates gamepad controls into actions",
          "[integration][platform][adapter]") {
    SdlInputAdapter adapter{kWindow, true};

    VirtualGamepad gamepad;

    const auto id = gamepad.id();

    CHECK_FALSE(adapter.processEvent(axisEvent(id, SDL_GAMEPAD_AXIS_INVALID, 20000)));

    CHECK_FALSE(adapter.processEvent(axisEvent(id, SDL_GAMEPAD_AXIS_LEFTY, -20000)));

    REQUIRE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_ADDED, id)));

    REQUIRE(adapter.primaryGamepad().has_value());

    CHECK(*adapter.primaryGamepad() == static_cast<DeviceId>(id));

    CHECK_FALSE(adapter.processEvent(
        gamepadButtonEvent(SDL_EVENT_GAMEPAD_BUTTON_DOWN, id, SDL_GAMEPAD_BUTTON_INVALID)));

    REQUIRE(adapter.processEvent(axisEvent(id, SDL_GAMEPAD_AXIS_LEFTY, -32768)));

    REQUIRE(adapter.processEvent(axisEvent(id, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767)));

    REQUIRE(adapter.processEvent(
        gamepadButtonEvent(SDL_EVENT_GAMEPAD_BUTTON_DOWN, id, SDL_GAMEPAD_BUTTON_SOUTH)));

    auto &input = adapter.inputSystem();

    const auto first = input.consume({1});

    CHECK(first.get(kMoveUp).value == kInputMax);
    CHECK(first.get(kAttack).pressed);

    CHECK(first.get(InputAction::Interact).pressed);

    CHECK_FALSE(first.get(InputAction::UIConfirm).held);

    REQUIRE(input.pushContext(InputContext::Dialogue));

    CHECK_FALSE(input.get(InputAction::UIConfirm).held);

    REQUIRE(adapter.processEvent(
        gamepadButtonEvent(SDL_EVENT_GAMEPAD_BUTTON_UP, id, SDL_GAMEPAD_BUTTON_SOUTH)));

    REQUIRE(adapter.processEvent(
        gamepadButtonEvent(SDL_EVENT_GAMEPAD_BUTTON_DOWN, id, SDL_GAMEPAD_BUTTON_SOUTH)));

    const auto second = input.consume({2});

    CHECK(second.get(InputAction::UIConfirm).pressed);

    CHECK_FALSE(second.get(kMoveUp).held);
    CHECK_FALSE(second.get(kAttack).held);
}

TEST_CASE("SDL input adapter handles remapping and disconnected devices",
          "[integration][platform][adapter]") {
    SdlInputAdapter adapter{kWindow, true};

    VirtualGamepad gamepad;

    const auto id = gamepad.id();

    REQUIRE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_ADDED, id)));

    REQUIRE(adapter.processEvent(axisEvent(id, SDL_GAMEPAD_AXIS_LEFTY, -32767)));

    auto &input = adapter.inputSystem();

    (void)input.consume({1});

    REQUIRE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_REMAPPED, id)));

    CHECK(input.get(kMoveUp).released);

    CHECK_FALSE(input.get(kMoveUp).held);

    CHECK(adapter.gamepadCount() == 1);

    (void)input.consume({2});

    REQUIRE(adapter.processEvent(axisEvent(id, SDL_GAMEPAD_AXIS_LEFTY, -32767)));

    (void)input.consume({3});

    REQUIRE(gamepad.detach());

    REQUIRE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_REMOVED, id)));

    CHECK(adapter.gamepadCount() == 0);

    CHECK_FALSE(adapter.primaryGamepad().has_value());

    CHECK(input.actionMap().bindingCount() == 37);

    const auto fourth = input.consume({4});

    CHECK(fourth.get(kMoveUp).released);

    CHECK_FALSE(fourth.get(kMoveUp).held);

    CHECK_FALSE(adapter.processEvent(axisEvent(id, SDL_GAMEPAD_AXIS_LEFTY, -32767)));

    CHECK_FALSE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_REMOVED, id)));
}

TEST_CASE("SDL input adapter reassigns primary without losing keyboard bindings",
          "[integration][platform][adapter]") {
    SdlInputAdapter adapter{kWindow, true};

    VirtualGamepad first;
    VirtualGamepad second;
    VirtualGamepad third;

    const auto firstId = first.id();
    const auto secondId = second.id();
    const auto thirdId = third.id();

    auto &input = adapter.inputSystem();

    constexpr auto original =
        ActionBinding::digital(InputAction::MoveUp, InputControl::key(KeyCode::W));

    constexpr auto replacement =
        ActionBinding::digital(InputAction::MoveUp, InputControl::key(KeyCode::T));

    REQUIRE(input.replaceBinding(original, replacement));

    REQUIRE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_ADDED, thirdId)));

    REQUIRE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_ADDED, firstId)));

    REQUIRE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_ADDED, secondId)));

    CHECK(adapter.gamepadCount() == 3);

    REQUIRE(adapter.primaryGamepad().has_value());

    CHECK(*adapter.primaryGamepad() == static_cast<DeviceId>(thirdId));

    REQUIRE(adapter.processEvent(axisEvent(firstId, SDL_GAMEPAD_AXIS_LEFTY, -32767)));

    REQUIRE(adapter.processEvent(axisEvent(secondId, SDL_GAMEPAD_AXIS_LEFTY, -32767)));

    CHECK_FALSE(input.get(kMoveUp).held);

    REQUIRE(adapter.processEvent(axisEvent(thirdId, SDL_GAMEPAD_AXIS_LEFTY, -32767)));

    CHECK(input.consume({1}).get(kMoveUp).held);

    REQUIRE(third.detach());

    REQUIRE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_REMOVED, thirdId)));

    REQUIRE(adapter.primaryGamepad().has_value());

    const auto expected = firstId < secondId ? firstId : secondId;

    CHECK(*adapter.primaryGamepad() == static_cast<DeviceId>(expected));

    CHECK(adapter.gamepadCount() == 2);

    CHECK_FALSE(input.get(kMoveUp).held);

    CHECK(input.get(kMoveUp).released);

    CHECK(input.actionMap().contains(replacement));

    CHECK_FALSE(input.actionMap().contains(original));

    CHECK(input.actionMap().bindingCount() == 62);

    REQUIRE(adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_DOWN, SDL_SCANCODE_T)));

    const auto secondFrame = input.consume({2});

    CHECK(secondFrame.get(kMoveUp).pressed);

    CHECK(secondFrame.get(kMoveUp).held);

    REQUIRE(adapter.processEvent(keyboardEvent(SDL_EVENT_KEY_UP, SDL_SCANCODE_T)));

    REQUIRE(adapter.processEvent(axisEvent(expected, SDL_GAMEPAD_AXIS_LEFTY, -32767)));

    CHECK(input.get(kMoveUp).held);
}
