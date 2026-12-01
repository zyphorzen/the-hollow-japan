#pragma once

#include "core/Types.hpp"
#include "core/math/FixedPoint.hpp"
#include "core/world/Coordinates.hpp"

namespace thj::simulation {

struct TransformComponent {
    core::Position2 position{};

    core::Position2 previousPosition{};
};

struct VelocityComponent {
    core::FixedPoint x{};

    core::FixedPoint y{};

    core::i64 remainderX{};

    core::i64 remainderY{};
};

struct LifetimeComponent {
    core::u64 remainingTicks{};
};

struct PlayerControlledComponent {};

} // namespace thj::simulation