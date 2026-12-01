#pragma once

#include "core/time/SimulationTime.hpp"
#include "input/InputAction.hpp"

namespace thj::input {

class ActionTransitionTracker final {
  public:
    ActionTransitionTracker() = default;
    ~ActionTransitionTracker() = default;

    ActionTransitionTracker(const ActionTransitionTracker &) = delete;

    ActionTransitionTracker &operator=(const ActionTransitionTracker &) = delete;

    ActionTransitionTracker(ActionTransitionTracker &&) = delete;

    ActionTransitionTracker &operator=(ActionTransitionTracker &&) = delete;

    void observe(const InputFrame &snapshot) noexcept;

    [[nodiscard]] ActionState get(InputAction action) const noexcept;

    [[nodiscard]] InputFrame pending() const noexcept;

    [[nodiscard]] InputFrame consume(core::SimulationTick tick);

    [[nodiscard]] core::SimulationTick currentTick() const noexcept;

    void discardTransitions() noexcept;

    void discardTransitions(InputAction action) noexcept;

    void discardPressed(InputAction action) noexcept;

  private:
    InputFrame pending_{};
};

} // namespace thj::input