
#include "input/InputSystem.hpp"

#include <utility>

namespace thj::input {

InputSystem::InputSystem(ActionMap map) : map_(std::move(map)) { refreshActions(); }

void InputSystem::refreshActions() noexcept {
    const auto snapshot = map_.capture(tracker_.currentTick(), physical_);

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

} // namespace thj::input
