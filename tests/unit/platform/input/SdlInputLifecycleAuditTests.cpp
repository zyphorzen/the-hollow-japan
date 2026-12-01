
#include "platform/input/SdlGamepadManager.hpp"
#include "platform/input/SdlInputAdapter.hpp"

#include "input/InputSystem.hpp"
#include "support/VirtualGamepad.hpp"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

using namespace thj::input;
using namespace thj::platform;

using thj::testing::VirtualGamepad;

namespace {

constexpr SDL_WindowID kWindow = 42;

SDL_Event deviceEvent(SDL_EventType type, SDL_JoystickID id) {
    SDL_Event event{};

    event.gdevice.type = type;
    event.gdevice.which = id;

    return event;
}

SDL_Event axisEvent(SDL_JoystickID id, Sint16 value) {
    SDL_Event event{};

    event.gaxis.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;

    event.gaxis.which = id;

    event.gaxis.axis = SDL_GAMEPAD_AXIS_LEFTY;

    event.gaxis.value = value;

    return event;
}

SDL_Event focusEvent(SDL_EventType type) {
    SDL_Event event{};

    event.window.type = type;

    event.window.windowID = kWindow;

    return event;
}

InputDevice device(SDL_JoystickID id) {
    return {InputDeviceType::Gamepad, static_cast<DeviceId>(id)};
}

} // namespace

TEST_CASE("Input audit repeatedly acquires and destroys native gamepad handles",
          "[audit][platform][gamepad][stress]") {
    InputSystem input;

    thj::core::u64 tick = 0;

    constexpr int iterations = 100;

    for (int i = 0; i < iterations; ++i) {
        CAPTURE(i);

        {
            SdlGamepadManager manager{input};

            VirtualGamepad gamepad;

            const auto id = gamepad.id();

            REQUIRE(manager.open(id));

            CHECK(manager.count() == 1);

            CHECK(input.physical().isConnected(device(id)));

            CHECK_FALSE(manager.open(id));

            const auto control =
                InputControl::gamepadButton(static_cast<DeviceId>(id), GamepadButton::South);

            REQUIRE(input.addBinding(ActionBinding::digital(InputAction::Interact, control)));

            REQUIRE(input.setDigital(control, true));

            const auto first = input.consume({++tick});

            CHECK(first.get(InputAction::Interact).held);

            CHECK(first.get(InputAction::Interact).pressed);

            if (i % 2 == 0) {
                REQUIRE(gamepad.detach());

                REQUIRE(manager.close(id));

                CHECK_FALSE(manager.close(id));

                CHECK(manager.count() == 0);
            }
        }

        CHECK(input.physical().gamepadCount() == 0);

        const auto released = input.consume({++tick});

        CHECK(released.get(InputAction::Interact).released);

        CHECK_FALSE(released.get(InputAction::Interact).held);

        input.clearBindings();

        CHECK(input.actionMap().bindingCount() == 0);
    }

    CHECK(input.currentTick().value == 200);
}

TEST_CASE("Input audit preserves adapter invariants through repeated hotplug",
          "[audit][platform][adapter][stress]") {
    SdlInputAdapter adapter{kWindow, true};

    auto &input = adapter.inputSystem();

    const auto keyboardBindingCount = input.actionMap().bindingCount();

    thj::core::u64 tick = 0;

    constexpr int iterations = 100;

    for (int i = 0; i < iterations; ++i) {
        CAPTURE(i);

        VirtualGamepad first;
        VirtualGamepad second;

        const auto primaryId = first.id();
        const auto standbyId = second.id();

        REQUIRE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_ADDED, primaryId)));

        REQUIRE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_ADDED, standbyId)));

        REQUIRE(adapter.primaryGamepad().has_value());

        CHECK(*adapter.primaryGamepad() == static_cast<DeviceId>(primaryId));

        CHECK(adapter.gamepadCount() == 2);

        REQUIRE(adapter.processEvent(axisEvent(standbyId, -32767)));

        CHECK_FALSE(input.get(InputAction::MoveUp).held);

        REQUIRE(adapter.processEvent(axisEvent(primaryId, -32767)));

        const auto active = input.consume({++tick});

        CHECK(active.get(InputAction::MoveUp).held);

        REQUIRE(first.detach());

        REQUIRE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_REMOVED, primaryId)));

        REQUIRE(adapter.primaryGamepad().has_value());

        CHECK(*adapter.primaryGamepad() == static_cast<DeviceId>(standbyId));

        CHECK(adapter.gamepadCount() == 1);

        CHECK_FALSE(input.get(InputAction::MoveUp).held);

        const auto disconnected = input.consume({++tick});

        CHECK(disconnected.get(InputAction::MoveUp).released);

        CHECK_FALSE(adapter.processEvent(axisEvent(primaryId, -32767)));

        REQUIRE(adapter.processEvent(axisEvent(standbyId, -32767)));

        CHECK(input.consume({++tick}).get(InputAction::MoveUp).held);

        REQUIRE(adapter.processEvent(focusEvent(SDL_EVENT_WINDOW_FOCUS_LOST)));

        CHECK_FALSE(input.physical().isFocused());

        CHECK_FALSE(adapter.processEvent(axisEvent(standbyId, -32767)));

        REQUIRE(adapter.processEvent(focusEvent(SDL_EVENT_WINDOW_FOCUS_GAINED)));

        CHECK_FALSE(input.get(InputAction::MoveUp).held);

        const auto focusReset = input.consume({++tick});

        CHECK(focusReset.get(InputAction::MoveUp).released);

        REQUIRE(second.detach());

        REQUIRE(adapter.processEvent(deviceEvent(SDL_EVENT_GAMEPAD_REMOVED, standbyId)));

        CHECK(adapter.gamepadCount() == 0);

        CHECK_FALSE(adapter.primaryGamepad().has_value());

        CHECK(input.physical().gamepadCount() == 0);

        CHECK(input.actionMap().bindingCount() == keyboardBindingCount);

        CHECK(input.suppressedCount() == 0);

        (void)input.consume({++tick});
    }

    CHECK(input.currentTick().value == 500);
}
