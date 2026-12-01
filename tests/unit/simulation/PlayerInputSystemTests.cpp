#include "simulation/Components.hpp"
#include "simulation/systems/PlayerInputSystem.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace thj::input;
using namespace thj::simulation;

using thj::core::EntityHandle;
using thj::core::FixedPoint;
using thj::core::i64;
using thj::ecs::Registry;

namespace {

void activate(InputFrame &frame, InputAction action, InputValue value = kInputMax) {
    REQUIRE(frame.set(action, ActionState{value, value > 0, false, false}));
}

EntityHandle createPlayer(Registry &registry) {
    const auto entity = registry.create();

    registry.emplace<PlayerControlledComponent>(entity);

    registry.emplace<TransformComponent>(entity);

    registry.emplace<VelocityComponent>(entity);

    return entity;
}

} // namespace

TEST_CASE("Player input defaults to walking with neutral movement",
          "[unit][simulation][player-input]") {
    Registry registry;

    const auto player = createPlayer(registry);

    const InputFrame frame;

    CHECK(PlayerInputSystem::movementMode(frame) == MovementMode::Walk);

    CHECK(PlayerInputSystem::movementVector(frame) == InputVector2{});

    PlayerInputSystem::update(registry, frame);

    const auto &velocity = registry.get<VelocityComponent>(player);

    CHECK(velocity.x.raw() == 0);
    CHECK(velocity.y.raw() == 0);
}

TEST_CASE("Player input resolves movement mode priority", "[unit][simulation][player-input]") {
    InputFrame frame;

    CHECK(PlayerInputSystem::movementSpeed(MovementMode::Sneak) == 40);

    CHECK(PlayerInputSystem::movementSpeed(MovementMode::Walk) == 64);

    CHECK(PlayerInputSystem::movementSpeed(MovementMode::Run) == 96);

    CHECK(PlayerInputSystem::movementSpeed(MovementMode::Sprint) == 144);

    activate(frame, InputAction::Run);

    CHECK(PlayerInputSystem::movementMode(frame) == MovementMode::Run);

    activate(frame, InputAction::Sprint);

    CHECK(PlayerInputSystem::movementMode(frame) == MovementMode::Sprint);

    activate(frame, InputAction::Sneak);

    CHECK(PlayerInputSystem::movementMode(frame) == MovementMode::Sneak);

    activate(frame, InputAction::Sneak, 0);

    CHECK(PlayerInputSystem::movementMode(frame) == MovementMode::Sprint);
}

TEST_CASE("Player input converts cardinal movement to fixed point velocity",
          "[unit][simulation][player-input]") {
    Registry registry;

    const auto player = createPlayer(registry);

    InputFrame frame;

    activate(frame, InputAction::MoveRight);

    PlayerInputSystem::update(registry, frame);

    CHECK(registry.get<VelocityComponent>(player).x == FixedPoint::fromPixels(64));

    activate(frame, InputAction::Run);

    PlayerInputSystem::update(registry, frame);

    CHECK(registry.get<VelocityComponent>(player).x == FixedPoint::fromPixels(96));

    activate(frame, InputAction::Sprint);

    PlayerInputSystem::update(registry, frame);

    CHECK(registry.get<VelocityComponent>(player).x == FixedPoint::fromPixels(144));

    activate(frame, InputAction::Sneak);

    PlayerInputSystem::update(registry, frame);

    CHECK(registry.get<VelocityComponent>(player).x == FixedPoint::fromPixels(40));

    activate(frame, InputAction::MoveRight, 0);
    activate(frame, InputAction::MoveUp);

    PlayerInputSystem::update(registry, frame);

    const auto &velocity = registry.get<VelocityComponent>(player);

    CHECK(velocity.x.raw() == 0);

    CHECK(velocity.y == FixedPoint::fromPixels(-40));
}

TEST_CASE("Player input limits diagonal velocity and opposing directions",
          "[unit][simulation][player-input]") {
    Registry registry;

    const auto player = createPlayer(registry);

    InputFrame frame;

    activate(frame, InputAction::MoveRight);
    activate(frame, InputAction::MoveUp);

    PlayerInputSystem::update(registry, frame);

    const auto &velocity = registry.get<VelocityComponent>(player);

    constexpr i64 speedRaw = 64LL * 65536LL;

    constexpr i64 diagonalRaw = speedRaw * 23169LL / 32767LL;

    CHECK(velocity.x.raw() == diagonalRaw);
    CHECK(velocity.y.raw() == -diagonalRaw);

    const auto squared = velocity.x.raw() * velocity.x.raw() + velocity.y.raw() * velocity.y.raw();

    CHECK(squared <= speedRaw * speedRaw);

    activate(frame, InputAction::MoveLeft);

    PlayerInputSystem::update(registry, frame);

    CHECK(velocity.x.raw() == 0);
    CHECK(velocity.y.raw() == -speedRaw);
}

TEST_CASE("Player input preserves analog intensity and clears stopped axis remainder",
          "[unit][simulation][player-input]") {
    Registry registry;

    const auto player = createPlayer(registry);

    auto &velocity = registry.get<VelocityComponent>(player);

    velocity.remainderX = 17;
    velocity.remainderY = -21;

    InputFrame frame;

    activate(frame, InputAction::MoveRight, 16384);

    PlayerInputSystem::update(registry, frame);

    constexpr i64 expected = 64LL * 65536LL * 16384LL / 32767LL;

    CHECK(velocity.x.raw() == expected);
    CHECK(velocity.y.raw() == 0);

    CHECK(velocity.remainderX == 17);
    CHECK(velocity.remainderY == 0);

    activate(frame, InputAction::MoveRight, 0);

    PlayerInputSystem::update(registry, frame);

    CHECK(velocity.x.raw() == 0);
    CHECK(velocity.remainderX == 0);
}

TEST_CASE("Player input ignores autonomous and incomplete entities",
          "[unit][simulation][player-input]") {
    Registry registry;

    const auto player = createPlayer(registry);

    const auto autonomous = registry.create();

    registry.emplace<TransformComponent>(autonomous);

    registry.emplace<VelocityComponent>(
        autonomous,
        VelocityComponent{FixedPoint::fromPixels(25), FixedPoint::fromPixels(-10), 4, -8});

    const auto incomplete = registry.create();

    registry.emplace<PlayerControlledComponent>(incomplete);

    registry.emplace<VelocityComponent>(incomplete,
                                        VelocityComponent{FixedPoint::fromPixels(7), {}, 0, 0});

    InputFrame frame;

    activate(frame, InputAction::MoveRight);

    PlayerInputSystem::update(registry, frame);

    CHECK(registry.get<VelocityComponent>(player).x == FixedPoint::fromPixels(64));

    const auto &npcVelocity = registry.get<VelocityComponent>(autonomous);

    CHECK(npcVelocity.x == FixedPoint::fromPixels(25));

    CHECK(npcVelocity.y == FixedPoint::fromPixels(-10));

    CHECK(npcVelocity.remainderX == 4);
    CHECK(npcVelocity.remainderY == -8);

    CHECK(registry.get<VelocityComponent>(incomplete).x == FixedPoint::fromPixels(7));

    CHECK_FALSE(registry.has<TransformComponent>(incomplete));
}