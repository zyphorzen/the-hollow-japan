
#include "platform/input/SdlGamepadManager.hpp"

#include "support/VirtualGamepad.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <limits>
#include <type_traits>

using namespace thj::input;
using namespace thj::platform;
using thj::testing::VirtualGamepad;

namespace {

InputDevice gamepadDevice(SDL_JoystickID id) {
    return {InputDeviceType::Gamepad, static_cast<DeviceId>(id)};
}

} // namespace

TEST_CASE("SDL gamepad manager initializes empty ownership", "[unit][platform][gamepad]") {
    InputSystem input;

    {
        SdlGamepadManager manager{input};

        CHECK(manager.count() == 0);

        CHECK_FALSE(manager.firstDevice().has_value());

        CHECK_FALSE(manager.contains(0));

        CHECK_FALSE(manager.open(0));
        CHECK_FALSE(manager.close(0));
        CHECK_FALSE(manager.remap(0));

        CHECK_FALSE(manager.open(std::numeric_limits<SDL_JoystickID>::max()));

        STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<SdlGamepadManager>);

        STATIC_REQUIRE_FALSE(std::is_move_constructible_v<SdlGamepadManager>);

        CHECK((SDL_WasInit(SDL_INIT_GAMEPAD) & SDL_INIT_GAMEPAD) != 0);
    }

    CHECK(input.physical().gamepadCount() == 0);
}

TEST_CASE("SDL gamepad manager opens and closes virtual devices", "[unit][platform][gamepad]") {
    InputSystem input;

    SdlGamepadManager manager{input};

    VirtualGamepad gamepad;

    const auto id = gamepad.id();

    REQUIRE(SDL_IsGamepad(id));

    REQUIRE(manager.open(id));

    CHECK(manager.count() == 1);
    CHECK(manager.contains(id));

    CHECK(input.physical().isConnected(gamepadDevice(id)));

    CHECK_FALSE(manager.open(id));

    CHECK(manager.count() == 1);

    REQUIRE(manager.close(id));

    CHECK_FALSE(manager.contains(id));

    CHECK_FALSE(input.physical().isConnected(gamepadDevice(id)));

    CHECK(manager.count() == 0);

    CHECK_FALSE(manager.close(id));

    REQUIRE(manager.open(id));

    CHECK(manager.count() == 1);

    manager.closeAll();

    CHECK(manager.count() == 0);

    CHECK(input.physical().gamepadCount() == 0);
}

TEST_CASE("SDL gamepad manager discovers existing devices without duplicates",
          "[unit][platform][gamepad]") {
    InputSystem input;

    SdlGamepadManager manager{input};

    VirtualGamepad first;
    VirtualGamepad second;

    const auto opened = manager.discover();

    CHECK(opened >= 2);

    REQUIRE(manager.contains(first.id()));

    REQUIRE(manager.contains(second.id()));

    const auto count = manager.count();

    CHECK(manager.discover() == 0);

    CHECK(manager.count() == count);

    CHECK(input.physical().gamepadCount() == count);

    const auto devices = input.physical().connectedGamepads();

    REQUIRE_FALSE(devices.empty());

    REQUIRE(manager.firstDevice().has_value());

    CHECK(*manager.firstDevice() == devices.front());

    CHECK(std::is_sorted(devices.begin(), devices.end()));
}

TEST_CASE("SDL gamepad manager neutralizes remapped and detached devices",
          "[unit][platform][gamepad]") {
    InputSystem input;

    SdlGamepadManager manager{input};

    VirtualGamepad gamepad;

    const auto id = gamepad.id();

    REQUIRE(manager.open(id));

    const auto control =
        InputControl::gamepadButton(static_cast<DeviceId>(id), GamepadButton::South);

    REQUIRE(input.addBinding(ActionBinding::digital(InputAction::Interact, control)));

    REQUIRE(input.setDigital(control, true));

    (void)input.consume({1});

    REQUIRE(manager.remap(id));

    CHECK_FALSE(input.physical().held(control));

    CHECK(input.get(InputAction::Interact).released);

    CHECK(manager.contains(id));

    (void)input.consume({2});

    REQUIRE(input.setDigital(control, true));

    (void)input.consume({3});

    REQUIRE(gamepad.detach());

    REQUIRE(manager.close(id));

    CHECK_FALSE(manager.contains(id));

    const auto frame = input.consume({4});

    CHECK(frame.get(InputAction::Interact).released);

    CHECK_FALSE(frame.get(InputAction::Interact).held);

    CHECK_FALSE(manager.open(id));
    CHECK_FALSE(manager.remap(id));
}

TEST_CASE("SDL gamepad manager destruction cleans owned devices", "[unit][platform][gamepad]") {
    InputSystem input;

    InputControl control{};

    {
        SdlGamepadManager manager{input};

        VirtualGamepad gamepad;

        REQUIRE(manager.open(gamepad.id()));

        control =
            InputControl::gamepadButton(static_cast<DeviceId>(gamepad.id()), GamepadButton::South);

        REQUIRE(input.addBinding(ActionBinding::digital(InputAction::Interact, control)));

        REQUIRE(input.setDigital(control, true));

        (void)input.consume({1});

        CHECK(input.get(InputAction::Interact).held);
    }

    CHECK(input.physical().gamepadCount() == 0);

    CHECK_FALSE(input.physical().held(control));

    CHECK(input.physical().released(control));

    const auto frame = input.consume({2});

    CHECK(frame.get(InputAction::Interact).released);

    CHECK(input.physical().get(control) == PhysicalControlState{});
}
