
#include "input/ActionMap.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace thj::input {

bool ActionMap::addBinding(const ActionBinding &binding) {
    if (!binding.valid() || contains(binding)) {
        return false;
    }

    bindings_.push_back(binding);

    return true;
}

bool ActionMap::removeBinding(const ActionBinding &binding) {
    if (!binding.valid()) {
        return false;
    }

    const auto it =
        std::find_if(bindings_.begin(), bindings_.end(),
                     [&](const ActionBinding &current) { return current.sameIdentity(binding); });

    if (it == bindings_.end()) {
        return false;
    }

    bindings_.erase(it);

    return true;
}

bool ActionMap::replaceBinding(const ActionBinding &existing, const ActionBinding &replacement) {
    if (!existing.valid() || !replacement.valid()) {
        return false;
    }

    if (existing.action != replacement.action) {
        return false;
    }

    const auto it =
        std::find_if(bindings_.begin(), bindings_.end(),
                     [&](const ActionBinding &current) { return current.sameIdentity(existing); });

    if (it == bindings_.end()) {
        return false;
    }

    for (auto current = bindings_.begin(); current != bindings_.end(); ++current) {
        if (current != it && current->sameIdentity(replacement)) {
            return false;
        }
    }

    *it = replacement;

    return true;
}

std::size_t ActionMap::clearAction(InputAction action) {
    if (!isValidAction(action)) {
        return 0;
    }

    return std::erase_if(
        bindings_, [action](const ActionBinding &binding) { return binding.action == action; });
}

std::size_t ActionMap::clearDevice(InputDevice device) {
    if (!device.valid()) {
        return 0;
    }

    return std::erase_if(bindings_, [device](const ActionBinding &binding) {
        return binding.control.device == device;
    });
}

void ActionMap::clear() noexcept { bindings_.clear(); }

void ActionMap::reserve(std::size_t capacity) { bindings_.reserve(capacity); }

bool ActionMap::contains(const ActionBinding &binding) const noexcept {
    if (!binding.valid()) {
        return false;
    }

    return std::any_of(bindings_.begin(), bindings_.end(),
                       [&](const ActionBinding &current) { return current.sameIdentity(binding); });
}

std::size_t ActionMap::bindingCount() const noexcept { return bindings_.size(); }

std::size_t ActionMap::bindingCount(InputAction action) const noexcept {
    if (!isValidAction(action)) {
        return 0;
    }

    return static_cast<std::size_t>(
        std::count_if(bindings_.begin(), bindings_.end(),
                      [action](const ActionBinding &binding) { return binding.action == action; }));
}

std::vector<ActionBinding> ActionMap::bindingsFor(InputAction action) const {
    std::vector<ActionBinding> result;

    if (!isValidAction(action)) {
        return result;
    }

    result.reserve(bindingCount(action));

    for (const auto &binding : bindings_) {
        if (binding.action == action) {
            result.push_back(binding);
        }
    }

    return result;
}

std::vector<ActionBinding> ActionMap::bindings() const { return bindings_; }

InputValue ActionMap::evaluatePhysical(const ActionBinding &binding,
                                       const PhysicalInputState &physical) noexcept {
    if (!physical.isFocused() || !physical.isConnected(binding.control.device)) {
        return kInputNeutral;
    }

    return evaluateBinding(binding, physical.value(binding.control));
}

InputValue ActionMap::evaluate(InputAction action,
                               const PhysicalInputState &physical) const noexcept {
    if (!isValidAction(action)) {
        return kInputNeutral;
    }

    InputValue result = kInputNeutral;

    for (const auto &binding : bindings_) {
        if (binding.action != action) {
            continue;
        }

        result = std::max(result, evaluatePhysical(binding, physical));

        if (result == kInputMax) {
            break;
        }
    }

    return result;
}

ActionState ActionMap::evaluateState(InputAction action,
                                     const PhysicalInputState &physical) const noexcept {
    const auto value = evaluate(action, physical);

    return ActionState{value, value > kInputNeutral, false, false};
}

InputFrame ActionMap::capture(core::SimulationTick tick,
                              const PhysicalInputState &physical) const noexcept {
    InputFrame frame;

    frame.tick = tick;

    std::array<InputValue, kActionCount> intensities{};

    for (const auto &binding : bindings_) {
        const auto index = actionIndex(binding.action);

        if (intensities[index] == kInputMax) {
            continue;
        }

        intensities[index] = std::max(intensities[index], evaluatePhysical(binding, physical));
    }

    for (std::size_t index = 1; index < kActionCount; ++index) {
        const auto value = intensities[index];

        const auto action = static_cast<InputAction>(index);

        (void)frame.set(action, ActionState{value, value > kInputNeutral, false, false});
    }

    return frame;
}

} // namespace thj::input
