#include "simulation/systems/PlayerInputSystem.hpp"

#include "core/math/FixedPoint.hpp"
#include "input/InputMath.hpp"
#include "simulation/Components.hpp"

namespace thj::simulation {

namespace {

[[nodiscard]] core::FixedPoint axisVelocity(input::InputValue axis, core::i32 speed) noexcept {
    const auto rawSpeed = core::FixedPoint::fromPixels(speed).raw();

    const auto normalized = input::clampInput(axis);

    const auto velocity =
        rawSpeed * static_cast<core::i64>(normalized) / static_cast<core::i64>(input::kInputMax);

    return core::FixedPoint::fromRaw(velocity);
}

} // namespace

MovementMode PlayerInputSystem::movementMode(const input::InputFrame &frame) noexcept {
    using input::InputAction;

    if (frame.get(InputAction::Sneak).held) {
        return MovementMode::Sneak;
    }

    if (frame.get(InputAction::Sprint).held) {
        return MovementMode::Sprint;
    }

    if (frame.get(InputAction::Run).held) {
        return MovementMode::Run;
    }

    return MovementMode::Walk;
}

core::i32 PlayerInputSystem::movementSpeed(MovementMode mode) noexcept {
    switch (mode) {
    case MovementMode::Sneak:
        return kSneakSpeed;

    case MovementMode::Walk:
        return kWalkSpeed;

    case MovementMode::Run:
        return kRunSpeed;

    case MovementMode::Sprint:
        return kSprintSpeed;
    }

    return kWalkSpeed;
}

input::InputVector2 PlayerInputSystem::movementVector(const input::InputFrame &frame) noexcept {
    using input::InputAction;

    return input::composeMovement(
        frame.get(InputAction::MoveLeft).value, frame.get(InputAction::MoveRight).value,
        frame.get(InputAction::MoveUp).value, frame.get(InputAction::MoveDown).value);
}

void PlayerInputSystem::update(ecs::Registry &registry, const input::InputFrame &frame) {
    const auto direction = movementVector(frame);

    const auto speed = movementSpeed(movementMode(frame));

    const auto velocityX = axisVelocity(direction.x, speed);

    const auto velocityY = axisVelocity(direction.y, speed);

    (void)registry.each<PlayerControlledComponent, TransformComponent, VelocityComponent>(
        [&](core::EntityHandle, PlayerControlledComponent &, TransformComponent &,
            VelocityComponent &velocity) {
            velocity.x = velocityX;
            velocity.y = velocityY;

            if (velocityX.raw() == 0) {
                velocity.remainderX = 0;
            }

            if (velocityY.raw() == 0) {
                velocity.remainderY = 0;
            }
        });
}

} // namespace thj::simulation