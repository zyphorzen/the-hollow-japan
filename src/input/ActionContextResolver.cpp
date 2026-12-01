#include "input/ActionContextResolver.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

namespace thj::input {

ContextPriority ActionContextResolver::controlPriority(InputControl control, const ActionMap &map,
                                                       const InputContextStack &contexts) noexcept {
    if (!control.valid()) {
        return kBlockedPriority;
    }

    ContextPriority result = kBlockedPriority;

    for (const auto &binding : map.bindingView()) {
        if (binding.control != control) {
            continue;
        }

        result = std::max(result, contexts.priority(binding.action));

        if (result == kGlobalPriority) {
            break;
        }
    }

    return result;
}

bool ActionContextResolver::routes(const ActionBinding &binding, const ActionMap &map,
                                   const InputContextStack &contexts) noexcept {
    if (!binding.valid()) {
        return false;
    }

    const auto priority = contexts.priority(binding.action);

    if (priority == kBlockedPriority) {
        return false;
    }

    return priority == controlPriority(binding.control, map, contexts);
}

InputContext ActionContextResolver::owner(const ActionBinding &binding, const ActionMap &map,
                                          const InputContextStack &contexts) noexcept {
    if (!routes(binding, map, contexts)) {
        return InputContext::Unknown;
    }

    const auto priority = contexts.priority(binding.action);

    if (priority == kGlobalPriority) {
        return InputContext::Global;
    }

    return contexts.at(static_cast<std::size_t>(priority));
}

bool ActionContextResolver::controlActive(InputControl control, const ActionMap &map,
                                          const PhysicalInputState &physical) noexcept {
    if (!control.valid() || !physical.isFocused() || !physical.isConnected(control.device)) {
        return false;
    }

    const auto raw = physical.value(control);

    for (const auto &binding : map.bindingView()) {
        if (binding.control == control && evaluateBinding(binding, raw) > 0) {
            return true;
        }
    }

    return false;
}

InputFrame ActionContextResolver::capture(core::SimulationTick tick, const ActionMap &map,
                                          const PhysicalInputState &physical,
                                          const InputContextStack &contexts,
                                          std::span<const InputControl> suppressed) noexcept {
    InputFrame frame;

    frame.tick = tick;

    if (!physical.isFocused()) {
        return frame;
    }

    std::array<InputValue, kActionCount> intensities{};

    for (const auto &binding : map.bindingView()) {
        const auto index = actionIndex(binding.action);

        if (intensities[index] == kInputMax) {
            continue;
        }

        if (!routes(binding, map, contexts)) {
            continue;
        }

        if (std::find(suppressed.begin(), suppressed.end(), binding.control) != suppressed.end()) {
            continue;
        }

        if (!physical.isConnected(binding.control.device)) {
            continue;
        }

        const auto intensity = evaluateBinding(binding, physical.value(binding.control));

        intensities[index] = std::max(intensities[index], intensity);
    }

    for (std::size_t index = 1; index < kActionCount; ++index) {
        const auto value = intensities[index];

        (void)frame.set(static_cast<InputAction>(index),
                        ActionState{value, value > 0, false, false});
    }

    return frame;
}

} // namespace thj::input