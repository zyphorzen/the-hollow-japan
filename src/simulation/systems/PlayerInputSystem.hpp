#pragma once

#include "core/Types.hpp"
#include "ecs/Registry.hpp"
#include "input/InputAction.hpp"
#include "input/InputTypes.hpp"

namespace thj::simulation {

enum class MovementMode : core::u32 { Sneak = 0, Walk = 1, Run = 2, Sprint = 3 };

inline constexpr core::i32 kSneakSpeed = 40;
inline constexpr core::i32 kWalkSpeed = 64;
inline constexpr core::i32 kRunSpeed = 96;
inline constexpr core::i32 kSprintSpeed = 144;

class PlayerInputSystem final {
  public:
    [[nodiscard]] static MovementMode movementMode(const input::InputFrame &frame) noexcept;

    [[nodiscard]] static core::i32 movementSpeed(MovementMode mode) noexcept;

    [[nodiscard]] static input::InputVector2
    movementVector(const input::InputFrame &frame) noexcept;

    static void update(ecs::Registry &registry, const input::InputFrame &frame);
};

} // namespace thj::simulation