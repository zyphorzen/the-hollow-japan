
#include "input/InputSystem.hpp"
#include "input/PhysicalInputState.hpp"
#include "support/DeterministicRandom.hpp"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

using namespace thj::input;
using thj::testing::DeterministicRandom;

namespace {

constexpr std::array<std::uint64_t, 3> kSeeds{0x12345678ULL, 0xCAFEBABEULL, 0xDEADBEEFULL};

constexpr int kIterations = 10000;

constexpr auto kW = InputControl::key(KeyCode::W);

constexpr auto kUp = InputControl::key(KeyCode::Up);

constexpr auto kD = InputControl::key(KeyCode::D);

constexpr auto kQ = InputControl::key(KeyCode::Q);

constexpr auto kMouse = InputControl::mouse(MouseButton::Left);

struct DigitalReference {
    bool held{};
    bool pressed{};
    bool released{};

    void update(bool active) noexcept {
        if (active != held) {
            if (active) {
                pressed = true;
            } else {
                released = true;
            }
        }

        held = active;
    }

    void clear() noexcept {
        pressed = false;
        released = false;
    }

    void checkPhysical(const PhysicalInputState &physical, InputControl control) const {
        const auto state = physical.get(control);

        CHECK(state.held == held);
        CHECK(state.pressed == pressed);
        CHECK(state.released == released);

        CHECK(state.value == (held ? 32767 : 0));
    }

    void checkAction(const ActionState &state) const {
        CHECK(state.held == held);
        CHECK(state.pressed == pressed);
        CHECK(state.released == released);

        CHECK(state.value == (held ? 32767 : 0));
    }
};

void bindDigital(InputSystem &system, InputAction action, InputControl control) {
    REQUIRE(system.addBinding(ActionBinding::digital(action, control)));
}

} // namespace

TEST_CASE("Input audit preserves randomized physical digital invariants",
          "[audit][input][invariants]") {
    constexpr std::array controls{kW, kUp, kD, kMouse};

    for (const auto seed : kSeeds) {
        CAPTURE(seed);

        DeterministicRandom random{seed};

        PhysicalInputState physical;

        std::array<DigitalReference, controls.size()> reference{};

        bool focused = true;

        for (int i = 0; i < kIterations; ++i) {
            CAPTURE(i);

            const auto operation = random.bounded(7);

            const auto index = random.bounded(static_cast<std::uint32_t>(controls.size()));

            switch (operation) {
            case 0:
            case 1:
            case 2: {
                const bool active = random.boolean();

                CHECK(physical.setDigital(controls[index], active) == focused);

                if (focused) {
                    reference[index].update(active);
                }

                break;
            }

            case 3:
                physical.clearTransitions();

                for (auto &model : reference) {
                    model.clear();
                }

                break;

            case 4:
                focused = random.boolean();

                physical.setFocused(focused);

                if (!focused) {
                    for (auto &model : reference) {
                        model.update(false);
                    }
                }

                break;

            case 5:
                physical.resetAll();

                for (auto &model : reference) {
                    model.update(false);
                }

                break;

            case 6:
                REQUIRE(physical.resetDevice({InputDeviceType::Keyboard, kDefaultDeviceId}));

                for (std::size_t j = 0; j < 3; ++j) {
                    reference[j].update(false);
                }

                break;
            }

            CHECK(physical.isFocused() == focused);

            for (std::size_t j = 0; j < controls.size(); ++j) {
                reference[j].checkPhysical(physical, controls[j]);
            }
        }
    }
}

TEST_CASE("Input audit preserves randomized analog and device invariants",
          "[audit][input][invariants]") {
    constexpr auto stick = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

    constexpr auto trigger = InputControl::gamepadAxis(1, GamepadAxis::RightTrigger);

    constexpr auto otherStick = InputControl::gamepadAxis(2, GamepadAxis::LeftX);

    constexpr std::array controls{stick, trigger};

    struct AnalogReference {
        std::int32_t value{};
        bool pressed{};
        bool released{};

        void update(std::int32_t next) noexcept {
            if (value == 0 && next != 0) {
                pressed = true;
            }

            if (value != 0 && next == 0) {
                released = true;
            }

            value = next;
        }
    };

    for (const auto seed : kSeeds) {
        CAPTURE(seed);

        DeterministicRandom random{seed};

        PhysicalInputState physical;

        REQUIRE(physical.connectGamepad(1));
        REQUIRE(physical.connectGamepad(2));

        REQUIRE(physical.setAnalog(otherStick, 12345));

        std::array<AnalogReference, 2> reference{};

        bool connected = true;

        for (int i = 0; i < kIterations; ++i) {
            CAPTURE(i);

            const auto operation = random.bounded(7);

            const auto index = random.bounded(2);

            switch (operation) {
            case 0:
            case 1:
            case 2: {
                const auto raw = static_cast<std::int32_t>(random.bounded(100001)) - 50000;

                CHECK(physical.setAnalog(controls[index], raw) == connected);

                if (connected) {
                    const std::int32_t minimum = index == 0 ? -32767 : 0;

                    const auto expected = std::clamp(raw, minimum, std::int32_t{32767});

                    reference[index].update(expected);
                }

                break;
            }

            case 3:
                CHECK(physical.disconnectGamepad(1) == connected);

                if (connected) {
                    connected = false;

                    for (auto &model : reference) {
                        model.update(0);
                    }
                }

                break;

            case 4:
                CHECK(physical.connectGamepad(1) == !connected);

                connected = true;

                break;

            case 5:
                physical.clearTransitions();

                for (auto &model : reference) {
                    model.pressed = false;
                    model.released = false;
                }

                break;

            case 6: {
                const auto raw = random.boolean() ? std::numeric_limits<std::int32_t>::max()
                                                  : std::numeric_limits<std::int32_t>::min();

                CHECK(physical.setAnalog(controls[index], raw) == connected);

                if (connected) {
                    const auto expected = raw > 0 ? 32767 : (index == 0 ? -32767 : 0);

                    reference[index].update(expected);
                }

                break;
            }
            }

            CHECK(physical.gamepadCount() == (connected ? 2U : 1U));

            for (std::size_t j = 0; j < controls.size(); ++j) {
                const auto actual = physical.get(controls[j]);

                const auto &expected = reference[j];

                CHECK(actual.value == expected.value);

                CHECK(actual.held == (expected.value != 0));

                CHECK(actual.pressed == expected.pressed);

                CHECK(actual.released == expected.released);
            }

            CHECK(physical.value(otherStick) == 12345);
        }
    }
}

TEST_CASE("Input audit matches independent multi binding transition model",
          "[audit][input][invariants]") {
    for (const auto seed : kSeeds) {
        CAPTURE(seed);

        DeterministicRandom random{seed};

        InputSystem input;

        bindDigital(input, InputAction::MoveUp, kW);

        bindDigital(input, InputAction::MoveUp, kUp);

        bool w = false;
        bool up = false;

        DigitalReference reference;

        thj::core::u64 tick = 0;

        for (int i = 0; i < kIterations; ++i) {
            CAPTURE(i);

            switch (random.bounded(5)) {
            case 0:
                w = random.boolean();

                REQUIRE(input.setDigital(kW, w));

                reference.update(w || up);

                break;

            case 1:
                up = random.boolean();

                REQUIRE(input.setDigital(kUp, up));

                reference.update(w || up);

                break;

            case 2: {
                const auto frame = input.consume({++tick});

                CHECK(frame.tick.value == tick);

                reference.checkAction(frame.get(InputAction::MoveUp));

                reference.clear();

                break;
            }

            case 3:
                input.discardTransitions();

                reference.clear();

                break;

            case 4:
                input.resetAll();

                w = false;
                up = false;

                reference.update(false);

                break;
            }

            reference.checkAction(input.get(InputAction::MoveUp));

            CHECK(input.currentTick().value == tick);
        }
    }
}

TEST_CASE("Input audit separates randomized global and simulation consumption",
          "[audit][input][invariants]") {
    for (const auto seed : kSeeds) {
        CAPTURE(seed);

        DeterministicRandom random{seed};

        InputSystem input;

        bindDigital(input, InputAction::TacticalPause, kQ);

        bindDigital(input, InputAction::MoveUp, kW);

        DigitalReference movement;
        DigitalReference global;

        thj::core::u64 tick = 0;

        for (int i = 0; i < kIterations; ++i) {
            CAPTURE(i);

            switch (random.bounded(5)) {
            case 0: {
                const auto active = random.boolean();

                REQUIRE(input.setDigital(kQ, active));

                global.update(active);

                break;
            }

            case 1: {
                const auto active = random.boolean();

                REQUIRE(input.setDigital(kW, active));

                movement.update(active);

                break;
            }

            case 2: {
                const auto state = input.consumeGlobal(InputAction::TacticalPause);

                global.checkAction(state);

                global.clear();

                break;
            }

            case 3: {
                const auto frame = input.consume({++tick});

                global.checkAction(frame.get(InputAction::TacticalPause));

                movement.checkAction(frame.get(InputAction::MoveUp));

                global.clear();
                movement.clear();

                break;
            }

            case 4:
                CHECK(input.consumeGlobal(InputAction::MoveUp) == ActionState{});

                break;
            }

            global.checkAction(input.get(InputAction::TacticalPause));

            movement.checkAction(input.get(InputAction::MoveUp));

            CHECK(input.currentTick().value == tick);
        }
    }
}
