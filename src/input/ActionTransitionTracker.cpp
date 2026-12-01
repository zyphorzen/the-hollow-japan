#include "input/ActionTransitionTracker.hpp"

#include <cstddef>
#include <stdexcept>

namespace thj::input {

void ActionTransitionTracker::observe(const InputFrame &snapshot) noexcept {
    for (std::size_t index = 1; index < kActionCount; ++index) {
        const auto action = static_cast<InputAction>(index);

        const auto previous = pending_.get(action);

        const auto current = snapshot.get(action);

        const ActionState updated{current.value, current.held,

                                  previous.pressed || (!previous.held && current.held),

                                  previous.released || (previous.held && !current.held)};

        (void)pending_.set(action, updated);
    }
}

ActionState ActionTransitionTracker::get(InputAction action) const noexcept {
    return pending_.get(action);
}

InputFrame ActionTransitionTracker::pending() const noexcept { return pending_; }

InputFrame ActionTransitionTracker::consume(core::SimulationTick tick) {
    const auto expected = pending_.tick.next();

    if (!expected.has_value()) {
        throw std::overflow_error("Input simulation tick capacity exhausted");
    }

    if (tick != *expected) {
        throw std::invalid_argument("Input simulation ticks must be sequential");
    }

    auto result = pending_;

    result.tick = tick;

    pending_.clearTransitions();

    pending_.tick = tick;

    return result;
}

core::SimulationTick ActionTransitionTracker::currentTick() const noexcept { return pending_.tick; }

void ActionTransitionTracker::discardTransitions() noexcept { pending_.clearTransitions(); }

void ActionTransitionTracker::discardTransitions(InputAction action) noexcept {
    if (!isValidAction(action)) {
        return;
    }

    auto state = pending_.get(action);

    state.pressed = false;
    state.released = false;

    (void)pending_.set(action, state);
}

void ActionTransitionTracker::discardPressed(InputAction action) noexcept {
    if (!isValidAction(action)) {
        return;
    }

    auto state = pending_.get(action);

    state.pressed = false;

    (void)pending_.set(action, state);
}
} // namespace thj::input