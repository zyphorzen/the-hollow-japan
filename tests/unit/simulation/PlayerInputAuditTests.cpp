#include "core/time/FixedTimestep.hpp"

#include "input/DefaultBindings.hpp"
#include "input/InputSystem.hpp"

#include "simulation/Components.hpp"
#include "simulation/SimulationWorld.hpp"

#include "support/DeterministicRandom.hpp"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>
#include <vector>

using namespace thj::input;
using namespace thj::simulation;

using thj::core::EntityHandle;
using thj::core::FixedTimestep;
using thj::core::i64;
using thj::core::Nanoseconds;
using thj::core::Position2;
using thj::core::SimulationTick;
using thj::core::u64;

using thj::testing::DeterministicRandom;

namespace {

constexpr std::array kDirections{KeyCode::W, KeyCode::A, KeyCode::S, KeyCode::D};

constexpr std::array kModifiers{KeyCode::LeftControl, KeyCode::LeftShift, KeyCode::LeftAlt};

constexpr std::array<i64, 4> kSpeeds{40, 96, 144, 64};

constexpr std::array<int, 4> kDirectionX{0, -1, 0, 1};

constexpr std::array<int, 4> kDirectionY{-1, 0, 1, 0};

constexpr i64 kScale = 65536;

struct MovementBlock {
    std::uint32_t direction{};
    std::uint32_t mode{};
};

SimulationWorld::DeferredEntity queuePlayer(SimulationWorld &world) {
    const auto entity = world.queueCreate();

    world.queueEmplace<TransformComponent>(entity, TransformComponent{});

    world.queueEmplace<VelocityComponent>(entity, VelocityComponent{});

    world.queueEmplace<PlayerControlledComponent>(entity, PlayerControlledComponent{});

    return entity;
}

EntityHandle resolvePlayer(const TickReport &report, SimulationWorld::DeferredEntity token) {
    const auto entity = report.beginBarrier.resolve(token);

    REQUIRE(entity.has_value());

    return *entity;
}

void applyBlock(InputSystem &input, MovementBlock block) {
    for (const auto key : kDirections) {
        REQUIRE(input.setDigital(InputControl::key(key), false));
    }

    for (const auto key : kModifiers) {
        REQUIRE(input.setDigital(InputControl::key(key), false));
    }

    REQUIRE(input.setDigital(InputControl::key(kDirections[block.direction]), true));

    if (block.mode < kModifiers.size()) {
        REQUIRE(input.setDigital(InputControl::key(kModifiers[block.mode]), true));
    }
}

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

std::vector<ReplayState> runReplay(const std::vector<MovementBlock> &blocks, int fps) {
    SimulationWorld world;

    FixedTimestep timestep;

    InputSystem input{makeDefaultKeyboardMouseMap()};

    const auto deferred = queuePlayer(world);

    EntityHandle player{};

    std::vector<ReplayState> result;

    result.reserve(blocks.size() * 60);

    const auto frameCount = static_cast<i64>(blocks.size()) * fps;

    i64 expectedBaseX = 0;
    i64 expectedBaseY = 0;

    for (i64 frame = 0; frame < frameCount; ++frame) {
        constexpr i64 second = 1'000'000'000LL;

        const auto start = frame * second / fps;

        const auto end = (frame + 1) * second / fps;

        timestep.beginFrame(Nanoseconds{end - start});

        while (timestep.hasPendingTick()) {
            const auto tick = timestep.nextTick();

            const auto index = static_cast<std::size_t>((tick.value - 1) / 60);

            const auto offset = static_cast<i64>((tick.value - 1) % 60) + 1;

            REQUIRE(index < blocks.size());

            const auto block = blocks[index];

            if (offset == 1) {
                applyBlock(input, block);
            }

            const auto inputFrame = input.consume(tick);

            const auto report = world.step(tick, inputFrame);

            if (tick.value == 1) {
                player = resolvePlayer(report, deferred);
            }

            const auto &transform = world.registry().get<TransformComponent>(player);

            const auto &velocity = world.registry().get<VelocityComponent>(player);

            const i64 expectedVX = kSpeeds[block.mode] * kScale * kDirectionX[block.direction];

            const i64 expectedVY = kSpeeds[block.mode] * kScale * kDirectionY[block.direction];

            CAPTURE(tick.value);

            CHECK(transform.position.x.raw() == expectedBaseX + expectedVX * offset / 60);

            CHECK(transform.position.y.raw() == expectedBaseY + expectedVY * offset / 60);

            CHECK(velocity.x.raw() == expectedVX);
            CHECK(velocity.y.raw() == expectedVY);

            result.push_back({inputFrame, transform.position, transform.previousPosition,
                              velocity.x.raw(), velocity.y.raw(), velocity.remainderX,
                              velocity.remainderY});

            if (offset == 60) {
                expectedBaseX += expectedVX;
                expectedBaseY += expectedVY;

                CHECK(velocity.remainderX == 0);
                CHECK(velocity.remainderY == 0);
            }

            timestep.consumeTick();
        }

        const auto timing = timestep.endFrame();

        REQUIRE(timing.droppedTicks == 0);
        REQUIRE_FALSE(timing.deltaClamped);
    }

    REQUIRE(result.size() == blocks.size() * 60);

    CHECK(world.currentTick() == input.currentTick());

    CHECK(world.currentTick() == timestep.currentTick());

    CHECK_FALSE(world.failed());

    return result;
}

} // namespace

TEST_CASE("Input audit randomized movement replay matches displacement oracle",
          "[audit][simulation][player-input][replay]") {
    DeterministicRandom random{0x13579BDFULL};

    std::vector<MovementBlock> blocks;

    blocks.reserve(20);

    for (int i = 0; i < 20; ++i) {
        blocks.push_back({random.bounded(4), random.bounded(4)});
    }

    const auto reference = runReplay(blocks, 60);

    constexpr std::array frameRates{30, 120, 144, 240};

    for (const auto fps : frameRates) {
        CAPTURE(fps);

        const auto replay = runReplay(blocks, fps);

        REQUIRE(replay.size() == reference.size());

        for (std::size_t i = 0; i < reference.size(); ++i) {
            CAPTURE(i);

            REQUIRE(replay[i] == reference[i]);
        }
    }
}

TEST_CASE("Input audit long running movement remains tick synchronized",
          "[audit][simulation][player-input][stress]") {
    SimulationWorld world;

    InputSystem input{makeDefaultKeyboardMouseMap()};

    DeterministicRandom random{0x87654321ULL};

    const auto deferred = queuePlayer(world);

    EntityHandle player{};

    i64 expectedX = 0;
    i64 expectedY = 0;

    u64 tick = 0;

    constexpr int blocks = 100;

    for (int i = 0; i < blocks; ++i) {
        CAPTURE(i);

        const MovementBlock block{random.bounded(4), random.bounded(4)};

        applyBlock(input, block);

        for (int j = 0; j < 60; ++j) {
            ++tick;

            const auto frame = input.consume({tick});

            const auto report = world.step({tick}, frame);

            if (tick == 1) {
                player = resolvePlayer(report, deferred);
            }

            CHECK(world.currentTick() == input.currentTick());

            CHECK(world.registry().aliveCount() == 1);
        }

        expectedX += kSpeeds[block.mode] * kDirectionX[block.direction] * kScale;

        expectedY += kSpeeds[block.mode] * kDirectionY[block.direction] * kScale;

        const auto &transform = world.registry().get<TransformComponent>(player);

        CHECK(transform.position.x.raw() == expectedX);

        CHECK(transform.position.y.raw() == expectedY);
    }

    input.resetAll();

    const auto frame = input.consume({++tick});

    (void)world.step({tick}, frame);

    const auto &velocity = world.registry().get<VelocityComponent>(player);

    const auto &transform = world.registry().get<TransformComponent>(player);

    CHECK(velocity.x.raw() == 0);
    CHECK(velocity.y.raw() == 0);

    CHECK(velocity.remainderX == 0);
    CHECK(velocity.remainderY == 0);

    CHECK(transform.position.x.raw() == expectedX);
    CHECK(transform.position.y.raw() == expectedY);

    CHECK(world.currentTick().value == 6001);

    CHECK_FALSE(world.failed());
}
