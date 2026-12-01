
#include "input/InputSystem.hpp"

#include "input/ActionContextResolver.hpp"
#include "input/InputContext.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

namespace thj::input {

InputSystem::InputSystem(ActionMap map) : map_(std::move(map)) { refreshActions(); }

void InputSystem::releaseNeutralSuppressions() noexcept {
    std::erase_if(suppressedControls_, [this](InputControl control) {
        return !ActionContextResolver::controlActive(control, map_, physical_);
    });
}

void InputSystem::refreshActions() noexcept {

    releaseNeutralSuppressions();

    const auto snapshot = ActionContextResolver::capture(tracker_.currentTick(), map_, physical_,
                                                         contexts_, suppressedControls_);

    tracker_.observe(snapshot);
}

bool InputSystem::setDigital(InputControl control, bool active) noexcept {
    if (!physical_.setDigital(control, active)) {
        return false;
    }

    refreshActions();

    return true;
}

bool InputSystem::setAnalog(InputControl control, std::int32_t rawValue) noexcept {
    if (!physical_.setAnalog(control, rawValue)) {
        return false;
    }

    refreshActions();

    return true;
}

bool InputSystem::connectGamepad(DeviceId deviceId) {
    if (!physical_.connectGamepad(deviceId)) {
        return false;
    }

    refreshActions();

    return true;
}

bool InputSystem::disconnectGamepad(DeviceId deviceId) noexcept {
    if (!physical_.disconnectGamepad(deviceId)) {
        return false;
    }

    refreshActions();

    return true;
}

void InputSystem::setFocused(bool focused) noexcept {
    physical_.setFocused(focused);

    refreshActions();
}

bool InputSystem::resetDevice(InputDevice device) noexcept {
    if (!physical_.resetDevice(device)) {
        return false;
    }

    refreshActions();

    return true;
}

void InputSystem::resetAll() noexcept {
    physical_.resetAll();

    refreshActions();
}

bool InputSystem::addBinding(const ActionBinding &binding) {
    if (!map_.addBinding(binding)) {
        return false;
    }

    refreshActions();

    return true;
}

bool InputSystem::removeBinding(const ActionBinding &binding) {
    if (!map_.removeBinding(binding)) {
        return false;
    }

    refreshActions();

    return true;
}

bool InputSystem::replaceBinding(const ActionBinding &existing, const ActionBinding &replacement) {
    if (!map_.replaceBinding(existing, replacement)) {
        return false;
    }

    refreshActions();

    return true;
}

std::size_t InputSystem::clearAction(InputAction action) {
    const auto removed = map_.clearAction(action);

    if (removed != 0) {
        refreshActions();
    }

    return removed;
}

std::size_t InputSystem::clearDevice(InputDevice device) {
    const auto removed = map_.clearDevice(device);

    if (removed != 0) {
        refreshActions();
    }

    return removed;
}

void InputSystem::clearBindings() noexcept {
    map_.clear();

    refreshActions();
}

void InputSystem::setActionMap(ActionMap map) noexcept {
    map_ = std::move(map);

    refreshActions();
}

bool InputSystem::pushContext(InputContext context) {
    auto next = contexts_;

    if (!next.push(context)) {
        return false;
    }

    applyContexts(next);

    return true;
}

bool InputSystem::popContext() {
    auto next = contexts_;

    if (!next.pop()) {
        return false;
    }

    applyContexts(next);

    return true;
}

bool InputSystem::popContext(InputContext expected) {
    auto next = contexts_;

    if (!next.pop(expected)) {
        return false;
    }

    applyContexts(next);

    return true;
}

void InputSystem::resetContexts() {
    InputContextStack next;

    applyContexts(next);
}

const InputContextStack &InputSystem::contexts() const noexcept { return contexts_; }

void InputSystem::applyContexts(InputContextStack next) {
    if (contexts_ == next) {
        return;
    }

    auto nextSuppressed = suppressedControls_;

    std::array<bool, kActionCount> changedActions{};

    for (const auto &binding : map_.bindingView()) {
        const auto previousOwner = ActionContextResolver::owner(binding, map_, contexts_);

        const auto nextOwner = ActionContextResolver::owner(binding, map_, next);

        if (previousOwner == nextOwner) {
            continue;
        }

        changedActions[actionIndex(binding.action)] = true;

        const auto control = binding.control;

        if (!ActionContextResolver::controlActive(control, map_, physical_)) {
            continue;
        }

        const auto it = std::find(nextSuppressed.begin(), nextSuppressed.end(), control);

        if (it == nextSuppressed.end()) {
            nextSuppressed.push_back(control);
        }
    }

    contexts_ = next;

    suppressedControls_.swap(nextSuppressed);

    for (std::size_t index = 1; index < kActionCount; ++index) {
        if (changedActions[index]) {
            tracker_.discardPressed(static_cast<InputAction>(index));
        }
    }

    refreshActions();
}

bool InputSystem::isSuppressed(InputControl control) const noexcept {
    return std::find(suppressedControls_.begin(), suppressedControls_.end(), control) !=
           suppressedControls_.end();
}

std::size_t InputSystem::suppressedCount() const noexcept { return suppressedControls_.size(); }

ActionState InputSystem::get(InputAction action) const noexcept { return tracker_.get(action); }

InputFrame InputSystem::pending() const noexcept { return tracker_.pending(); }

InputFrame InputSystem::consume(core::SimulationTick tick) {
    auto frame = tracker_.consume(tick);

    physical_.clearTransitions();

    return frame;
}

core::SimulationTick InputSystem::currentTick() const noexcept { return tracker_.currentTick(); }

void InputSystem::discardTransitions() noexcept {
    tracker_.discardTransitions();

    physical_.clearTransitions();
}

const PhysicalInputState &InputSystem::physical() const noexcept { return physical_; }

const ActionMap &InputSystem::actionMap() const noexcept { return map_; }

ActionState InputSystem::consumeGlobal(InputAction action) noexcept {
    if (!isGlobalAction(action)) {
        return {};
    }

    const auto state = tracker_.get(action);

    tracker_.discardTransitions(action);

    return state;
}

} // namespace thj::input
