
#include "core/time/FixedTimestep.hpp"
#include "input/DefaultBindings.hpp"
#include "input/InputSystem.hpp"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <vector>

using namespace thj::input;
using namespace std::chrono_literals;

using thj::core::FixedTimestep;
using thj::core::i64;
using thj::core::Nanoseconds;
using thj::core::SimulationTick;

namespace {

constexpr auto kAttack = InputAction::AttackPrimary;

constexpr auto kMove = InputAction::MoveUp;

constexpr auto kMouse = InputControl::mouse(MouseButton::Left);

constexpr auto kW = InputControl::key(KeyCode::W);

constexpr auto kUp = InputControl::key(KeyCode::Up);

std::vector<InputFrame> advanceFrame(InputSystem &input, FixedTimestep &timestep,
                                     Nanoseconds elapsed) {
    std::vector<InputFrame> frames;

    timestep.beginFrame(elapsed);

    while (timestep.hasPendingTick()) {
        const auto tick = timestep.nextTick();

        frames.push_back(input.consume(tick));

        timestep.consumeTick();
    }

    (void)timestep.endFrame();

    CHECK(input.currentTick() == timestep.currentTick());

    return frames;
}

void applyScript(InputSystem &input, SimulationTick tick) {
    constexpr auto axis = InputControl::gamepadAxis(1, GamepadAxis::LeftY);

    switch (tick.value) {
    case 1:
        REQUIRE(input.setDigital(kW, true));
        break;

    case 5:

        REQUIRE(input.setDigital(kUp, true));
        REQUIRE(input.setDigital(kW, false));
        break;

    case 10:

        REQUIRE(input.setDigital(kMouse, true));
        REQUIRE(input.setDigital(kMouse, false));
        break;

    case 15:

        REQUIRE(input.setDigital(kUp, false));
        REQUIRE(input.setDigital(kW, true));
        break;

    case 20:
        REQUIRE(input.setAnalog(axis, -20000));
        REQUIRE(input.setDigital(kW, false));
        break;

    case 25:

        REQUIRE(input.setAnalog(axis, 20000));
        break;

    case 30:
        REQUIRE(input.setAnalog(axis, 1000));
        break;

    case 35:
        REQUIRE(input.setAnalog(axis, -32767));
        break;

    case 40:
        REQUIRE(input.disconnectGamepad(1));
        break;

    case 45:
        REQUIRE(input.connectGamepad(1));
        REQUIRE(input.setAnalog(axis, -32767));
        break;

    case 50:
        input.setFocused(false);
        break;

    case 51:
        CHECK_FALSE(input.setDigital(kW, true));
        break;

    case 55:
        input.setFocused(true);
        REQUIRE(input.setDigital(kW, true));
        break;

    case 60:
        REQUIRE(input.setDigital(kW, false));
        break;

    default:
        break;
    }
}

std::vector<InputFrame> runReplay(int fps) {
    InputSystem input{makeDefaultActionMap(1)};

    FixedTimestep timestep;

    REQUIRE(input.connectGamepad(1));

    constexpr i64 duration = 1'000'000'000LL;

    std::vector<InputFrame> history;

    history.reserve(60);

    for (int frame = 0; frame < fps; ++frame) {
        const auto start = duration * frame / fps;

        const auto end = duration * (frame + 1) / fps;

        timestep.beginFrame(Nanoseconds{end - start});

        while (timestep.hasPendingTick()) {
            const auto tick = timestep.nextTick();

            applyScript(input, tick);

            history.push_back(input.consume(tick));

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

TEST_CASE("Input transitions survive render frames without ticks", "[integration][input][ticks]") {
    InputSystem input{makeDefaultKeyboardMouseMap()};

    FixedTimestep timestep;

    REQUIRE(input.setDigital(kMouse, true));

    const auto first = advanceFrame(input, timestep, 5ms);

    REQUIRE(first.empty());

    REQUIRE(input.setDigital(kMouse, false));

    const auto second = advanceFrame(input, timestep, 5ms);

    REQUIRE(second.empty());

    CHECK(input.currentTick().value == 0);

    CHECK(input.get(kAttack).pressed);
    CHECK(input.get(kAttack).released);

    const auto third = advanceFrame(input, timestep, 7ms);

    REQUIRE(third.size() == 1);

    CHECK(third.front().tick.value == 1);

    const auto state = third.front().get(kAttack);

    CHECK_FALSE(state.held);
    CHECK(state.pressed);
    CHECK(state.released);

    const auto fourth = advanceFrame(input, timestep, 17ms);

    REQUIRE(fourth.size() == 1);

    CHECK(fourth.front().get(kAttack) == ActionState{});
}

TEST_CASE("Input transitions are consumed once during catch up ticks",
          "[integration][input][ticks]") {
    InputSystem input{makeDefaultKeyboardMouseMap()};

    FixedTimestep timestep;

    REQUIRE(input.setDigital(kW, true));

    REQUIRE(input.setDigital(kMouse, true));
    REQUIRE(input.setDigital(kMouse, false));

    const auto frames = advanceFrame(input, timestep, 100ms);

    REQUIRE(frames.size() == 5);

    CHECK(frames.front().get(kMove).pressed);
    CHECK(frames.front().get(kAttack).pressed);
    CHECK(frames.front().get(kAttack).released);

    for (std::size_t i = 1; i < frames.size(); ++i) {
        CAPTURE(i);

        CHECK(frames[i].get(kMove).held);
        CHECK_FALSE(frames[i].get(kMove).pressed);

        CHECK(frames[i].get(kAttack) == ActionState{});
    }

    CHECK(input.currentTick().value == 5);

    timestep.setPaused(true);

    REQUIRE(input.setDigital(kW, false));

    const auto paused = advanceFrame(input, timestep, 100ms);

    CHECK(paused.empty());
    CHECK(input.currentTick().value == 5);

    CHECK(input.get(kMove).released);

    timestep.setPaused(false);

    const auto resumed = advanceFrame(input, timestep, 17ms);

    REQUIRE(resumed.size() == 1);

    CHECK(resumed.front().tick.value == 6);

    CHECK(resumed.front().get(kMove).released);
    CHECK_FALSE(resumed.front().get(kMove).held);
}

TEST_CASE("Tick indexed input replay is deterministic across frame rates",
          "[integration][input][ticks][replay]") {
    const auto reference = runReplay(60);

    constexpr std::array<int, 4> frameRates{30, 120, 144, 240};

    for (const auto fps : frameRates) {
        CAPTURE(fps);

        const auto history = runReplay(fps);

        REQUIRE(history.size() == reference.size());

        for (std::size_t i = 0; i < history.size(); ++i) {
            CAPTURE(i);

            REQUIRE(history[i] == reference[i]);
        }
    }

    CHECK(reference[0].get(kMove).pressed);

    CHECK(reference[4].get(kMove).held);
    CHECK_FALSE(reference[4].get(kMove).pressed);
    CHECK_FALSE(reference[4].get(kMove).released);

    CHECK(reference[9].get(kAttack).pressed);
    CHECK(reference[9].get(kAttack).released);
    CHECK_FALSE(reference[9].get(kAttack).held);

    CHECK(reference[14].get(kMove).pressed);
    CHECK(reference[14].get(kMove).released);
    CHECK(reference[14].get(kMove).held);

    CHECK(reference[24].get(kMove).released);

    CHECK(reference[24].get(InputAction::MoveDown).pressed);

    CHECK(reference[29].get(InputAction::MoveDown).released);

    CHECK(reference[39].get(kMove).released);

    CHECK(reference[44].get(kMove).pressed);

    CHECK(reference[49].get(kMove).released);

    CHECK(reference[54].get(kMove).pressed);

    CHECK(reference[59].get(kMove).released);
    CHECK_FALSE(reference[59].get(kMove).held);
}
