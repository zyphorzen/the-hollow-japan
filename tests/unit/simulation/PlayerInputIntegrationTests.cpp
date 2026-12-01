#include "core/time/FixedTimestep.hpp"
#include "input/DefaultBindings.hpp"
#include "input/InputSystem.hpp"
#include "simulation/Components.hpp"
#include "simulation/SimulationWorld.hpp"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>

#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace thj::input;
using namespace thj::simulation;
using namespace std::chrono_literals;

using thj::core::EntityHandle;
using thj::core::FixedPoint;
using thj::core::FixedTimestep;
using thj::core::i64;
using thj::core::Nanoseconds;
using thj::core::Position2;
using thj::core::SimulationTick;
using thj::core::u64;

namespace {

constexpr auto kD = InputControl::key(KeyCode::D);

constexpr auto kW = InputControl::key(KeyCode::W);

constexpr auto kShift = InputControl::key(KeyCode::LeftShift);

constexpr auto kQ = InputControl::key(KeyCode::Q);

constexpr auto kAxis = InputControl::gamepadAxis(1, GamepadAxis::LeftX);

SimulationWorld::DeferredEntity queuePlayer(SimulationWorld &world) {
    const auto entity = world.queueCreate();

    world.queueEmplace<TransformComponent>(entity, TransformComponent{});

    world.queueEmplace<VelocityComponent>(entity, VelocityComponent{});

    world.queueEmplace<PlayerControlledComponent>(entity, PlayerControlledComponent{});

    return entity;
}

EntityHandle resolvePlayer(const TickReport &report, SimulationWorld::DeferredEntity deferred) {
    const auto resolved = report.beginBarrier.resolve(deferred);

    REQUIRE(resolved.has_value());

    return *resolved;
}

Position2 positionOf(const SimulationWorld &world, EntityHandle player) {
    return world.registry().get<TransformComponent>(player).position;
}

} // namespace

TEST_CASE("Simulation applies input to a newly created player in the same tick",
          "[integration][simulation][player-input]") {
    SimulationWorld world;

    InputSystem controls{makeDefaultKeyboardMouseMap()};

    const auto deferred = queuePlayer(world);

    REQUIRE(controls.setDigital(kD, true));

    const auto frame = controls.consume({1});

    const auto report = world.step({1}, frame);

    const auto player = resolvePlayer(report, deferred);

    REQUIRE(world.registry().isAlive(player));

    CHECK(world.currentTick().value == 1);

    CHECK(world.registry().get<VelocityComponent>(player).x == FixedPoint::fromPixels(64));

    constexpr i64 expected = 64LL * 65536LL / 60LL;

    const auto &transform = world.registry().get<TransformComponent>(player);

    CHECK(transform.position.x.raw() == expected);
    CHECK(transform.position.y.raw() == 0);

    CHECK(transform.previousPosition == Position2{});

    CHECK_FALSE(world.failed());
}

TEST_CASE("Simulation rejects mismatched input before structural playback",
          "[integration][simulation][player-input]") {
    SimulationWorld world;

    const auto deferred = queuePlayer(world);

    const auto pending = world.pendingCommands();

    InputFrame wrong;

    wrong.tick = {2};

    REQUIRE_THROWS_AS(world.step({1}, wrong), std::invalid_argument);

    CHECK(world.currentTick().value == 0);
    CHECK(world.registry().aliveCount() == 0);
    CHECK(world.pendingCommands() == pending);
    CHECK_FALSE(world.failed());
    CHECK_FALSE(world.isStepping());

    InputFrame valid;

    valid.tick = {1};

    const auto report = world.step({1}, valid);

    const auto player = resolvePlayer(report, deferred);

    CHECK(world.registry().isAlive(player));

    CHECK(world.currentTick().value == 1);

    REQUIRE_THROWS_AS(world.step({2}, valid), std::invalid_argument);

    CHECK(world.currentTick().value == 1);
    CHECK_FALSE(world.failed());
}

TEST_CASE("Player moves exactly one second at each configured speed",
          "[integration][simulation][player-input]") {
    struct SpeedCase {
        KeyCode modifier;
        i64 pixels;
    };

    constexpr std::array cases{SpeedCase{KeyCode::Unknown, 64}, SpeedCase{KeyCode::LeftControl, 40},
                               SpeedCase{KeyCode::LeftShift, 96}, SpeedCase{KeyCode::LeftAlt, 144}};

    for (const auto &speedCase : cases) {
        CAPTURE(speedCase.pixels);

        SimulationWorld world;

        InputSystem controls{makeDefaultKeyboardMouseMap()};

        const auto deferred = queuePlayer(world);

        REQUIRE(controls.setDigital(kD, true));

        if (speedCase.modifier != KeyCode::Unknown) {
            REQUIRE(controls.setDigital(InputControl::key(speedCase.modifier), true));
        }

        EntityHandle player{};

        for (u64 tick = 1; tick <= 60; ++tick) {
            const auto frame = controls.consume({tick});

            const auto report = world.step({tick}, frame);

            if (tick == 1) {
                player = resolvePlayer(report, deferred);
            }
        }

        const auto position = positionOf(world, player);

        CHECK(position.x.raw() == speedCase.pixels * 65536LL);

        CHECK(position.y.raw() == 0);

        const auto &velocity = world.registry().get<VelocityComponent>(player);

        CHECK(velocity.remainderX == 0);

        REQUIRE(controls.setDigital(kD, false));

        (void)world.step({61}, controls.consume({61}));

        CHECK(positionOf(world, player) == position);

        CHECK(world.registry().get<VelocityComponent>(player).x.raw() == 0);
    }
}

TEST_CASE("Simulation neutral overload stops players but preserves autonomous movement",
          "[integration][simulation][player-input]") {
    SimulationWorld world;

    const auto deferred = queuePlayer(world);

    const auto npc = world.queueCreate();

    world.queueEmplace<TransformComponent>(npc, TransformComponent{});

    world.queueEmplace<VelocityComponent>(npc,
                                          VelocityComponent{FixedPoint::fromPixels(60), {}, 0, 0});

    InputFrame frame;

    frame.tick = {1};

    REQUIRE(frame.set(InputAction::MoveRight, {kInputMax, true, true, false}));

    const auto first = world.step({1}, frame);

    const auto player = resolvePlayer(first, deferred);

    const auto npcHandle = first.beginBarrier.resolve(npc);

    REQUIRE(npcHandle.has_value());

    const auto playerPosition = positionOf(world, player);

    CHECK(positionOf(world, *npcHandle).x == FixedPoint::fromPixels(1));

    (void)world.step({2});

    CHECK(positionOf(world, player) == playerPosition);

    CHECK(positionOf(world, *npcHandle).x == FixedPoint::fromPixels(2));
}

TEST_CASE("Paused simulation resumes without stale player movement",
          "[integration][simulation][player-input][pause]") {
    SimulationWorld world;

    FixedTimestep timestep;

    InputSystem controls{makeDefaultKeyboardMouseMap()};

    const auto deferred = queuePlayer(world);

    REQUIRE(controls.setDigital(kD, true));

    timestep.beginFrame(17ms);

    REQUIRE(timestep.hasPendingTick());

    const auto firstTick = timestep.nextTick();

    const auto first = world.step(firstTick, controls.consume(firstTick));

    const auto player = resolvePlayer(first, deferred);

    timestep.consumeTick();

    (void)timestep.endFrame();

    const auto beforePause = positionOf(world, player);

    REQUIRE(controls.setDigital(kQ, true));

    REQUIRE(controls.consumeGlobal(InputAction::TacticalPause).pressed);

    REQUIRE(controls.pushContext(InputContext::TacticalPause));

    controls.discardTransitions();

    timestep.setPaused(true);

    timestep.beginFrame(200ms);

    CHECK_FALSE(timestep.hasPendingTick());

    (void)timestep.endFrame();

    CHECK(world.currentTick().value == 1);

    CHECK(controls.currentTick().value == 1);

    CHECK(positionOf(world, player) == beforePause);

    REQUIRE(controls.setDigital(kQ, false));
    REQUIRE(controls.setDigital(kQ, true));

    REQUIRE(controls.consumeGlobal(InputAction::TacticalPause).pressed);

    REQUIRE(controls.popContext(InputContext::TacticalPause));

    controls.discardTransitions();

    timestep.setPaused(false);

    CHECK(controls.isSuppressed(kD));

    timestep.beginFrame(17ms);

    REQUIRE(timestep.hasPendingTick());

    const auto resumedTick = timestep.nextTick();

    (void)world.step(resumedTick, controls.consume(resumedTick));

    timestep.consumeTick();

    (void)timestep.endFrame();

    CHECK(positionOf(world, player) == beforePause);

    REQUIRE(controls.setDigital(kD, false));
    REQUIRE(controls.setDigital(kD, true));

    timestep.beginFrame(17ms);

    REQUIRE(timestep.hasPendingTick());

    const auto freshTick = timestep.nextTick();

    (void)world.step(freshTick, controls.consume(freshTick));

    timestep.consumeTick();

    (void)timestep.endFrame();

    CHECK(positionOf(world, player).x.raw() > beforePause.x.raw());

    CHECK(world.currentTick() == controls.currentTick());

    CHECK(world.currentTick() == timestep.currentTick());
}

namespace {

struct ReplayState {
    InputFrame frame{};

    Position2 position{};

    Position2 previousPosition{};

    i64 velocityX{};
    i64 velocityY{};

    i64 remainderX{};
    i64 remainderY{};

    bool operator==(const ReplayState &) const = default;
};

void applyScript(InputSystem &controls, SimulationTick tick) {
    switch (tick.value) {
    case 1:
        REQUIRE(controls.setDigital(kD, true));
        break;

    case 31:
        REQUIRE(controls.setDigital(kShift, true));
        break;

    case 61:
        REQUIRE(controls.setDigital(kShift, false));

        REQUIRE(controls.setDigital(kW, true));
        break;

    case 91:
        REQUIRE(controls.setDigital(kD, false));
        REQUIRE(controls.setDigital(kW, false));

        REQUIRE(controls.setAnalog(kAxis, -20000));
        break;

    case 121:
        REQUIRE(controls.setAnalog(kAxis, 24000));
        break;

    case 151:
        REQUIRE(controls.disconnectGamepad(1));
        break;

    default:
        break;
    }
}

std::vector<ReplayState> runReplay(int fps) {
    SimulationWorld world;

    FixedTimestep timestep;

    InputSystem controls{makeDefaultActionMap(1)};

    REQUIRE(controls.connectGamepad(1));

    const auto deferred = queuePlayer(world);

    EntityHandle player{};

    std::vector<ReplayState> history;

    history.reserve(180);

    constexpr i64 second = 1'000'000'000LL;

    for (int renderFrame = 0; renderFrame < fps * 3; ++renderFrame) {
        const auto start = second * renderFrame / fps;

        const auto end = second * (renderFrame + 1) / fps;

        timestep.beginFrame(Nanoseconds{end - start});

        while (timestep.hasPendingTick()) {
            const auto tick = timestep.nextTick();

            applyScript(controls, tick);

            const auto frame = controls.consume(tick);

            const auto report = world.step(tick, frame);

            if (tick.value == 1) {
                player = resolvePlayer(report, deferred);
            }

            const auto &transform = world.registry().get<TransformComponent>(player);

            const auto &velocity = world.registry().get<VelocityComponent>(player);

            history.push_back({frame, transform.position, transform.previousPosition,
                               velocity.x.raw(), velocity.y.raw(), velocity.remainderX,
                               velocity.remainderY});

            timestep.consumeTick();
        }

        const auto timing = timestep.endFrame();

        CHECK(timing.droppedTicks == 0);
        CHECK_FALSE(timing.deltaClamped);
    }

    REQUIRE(history.size() == 180);

    CHECK(world.currentTick().value == 180);

    CHECK(world.currentTick() == timestep.currentTick());

    CHECK(world.currentTick() == controls.currentTick());

    return history;
}

} // namespace

TEST_CASE("Player simulation replay is deterministic across render frame rates",
          "[integration][simulation][player-input][replay]") {
    const auto reference = runReplay(60);

    constexpr std::array<int, 4> frameRates{30, 120, 144, 240};

    for (const auto fps : frameRates) {
        CAPTURE(fps);

        const auto replay = runReplay(fps);

        REQUIRE(replay.size() == reference.size());

        for (std::size_t index = 0; index < reference.size(); ++index) {
            CAPTURE(index);

            REQUIRE(replay[index] == reference[index]);
        }
    }

    CHECK(reference[29].position.x == FixedPoint::fromPixels(32));

    CHECK(reference[59].position.x == FixedPoint::fromPixels(80));

    CHECK(reference[60].velocityX > 0);
    CHECK(reference[60].velocityY < 0);

    CHECK(reference[90].velocityX < 0);
    CHECK(reference[90].velocityY == 0);

    CHECK(reference[120].velocityX > 0);

    CHECK(reference[150].velocityX == 0);
    CHECK(reference[150].velocityY == 0);

    CHECK(reference[150].remainderX == 0);

    CHECK(reference.back().position == reference[149].position);
}