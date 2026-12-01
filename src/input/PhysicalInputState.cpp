
#include "input/PhysicalInputState.hpp"

#include "input/InputMath.hpp"

#include <utility>

namespace thj::input {

bool PhysicalInputState::connectGamepad(DeviceId deviceId) {
    const InputDevice device{InputDeviceType::Gamepad, deviceId};

    if (!device.valid()) {
        return false;
    }

    const auto [it, inserted] = gamepads_.try_emplace(deviceId);

    if (inserted) {
        return true;
    }

    auto &gamepad = it->second;

    if (gamepad.connected) {
        return false;
    }

    gamepad.connected = true;

    return true;
}

bool PhysicalInputState::disconnectGamepad(DeviceId deviceId) noexcept {
    const auto it = gamepads_.find(deviceId);

    if (it == gamepads_.end() || !it->second.connected) {
        return false;
    }

    auto &gamepad = it->second;

    resetArray(gamepad.buttons);
    resetArray(gamepad.axes);

    gamepad.connected = false;

    return true;
}

bool PhysicalInputState::isConnected(InputDevice device) const noexcept {
    if (!device.valid()) {
        return false;
    }

    switch (device.type) {
    case InputDeviceType::Keyboard:
    case InputDeviceType::Mouse:
        return true;

    case InputDeviceType::Gamepad: {
        const auto it = gamepads_.find(device.id);

        return it != gamepads_.end() && it->second.connected;
    }
    }

    return false;
}

std::size_t PhysicalInputState::gamepadCount() const noexcept {
    std::size_t count = 0;

    for (const auto &entry : gamepads_) {
        if (entry.second.connected) {
            ++count;
        }
    }

    return count;
}

std::vector<DeviceId> PhysicalInputState::connectedGamepads() const {
    std::vector<DeviceId> result;

    result.reserve(gamepadCount());

    for (const auto &[id, gamepad] : gamepads_) {
        if (gamepad.connected) {
            result.push_back(id);
        }
    }

    return result;
}

const PhysicalControlState *PhysicalInputState::findState(InputControl control) const noexcept {
    if (!control.valid()) {
        return nullptr;
    }

    const auto index = static_cast<std::size_t>(control.code);

    switch (control.type) {
    case InputControlType::KeyboardKey:
        return &keyboard_[index];

    case InputControlType::MouseButton:
        return &mouse_[index];

    case InputControlType::GamepadButton: {
        const auto it = gamepads_.find(control.device.id);

        if (it == gamepads_.end()) {
            return nullptr;
        }

        return &it->second.buttons[index];
    }

    case InputControlType::GamepadAxis: {
        const auto it = gamepads_.find(control.device.id);

        if (it == gamepads_.end()) {
            return nullptr;
        }

        return &it->second.axes[index];
    }
    }

    return nullptr;
}

PhysicalControlState *PhysicalInputState::findState(InputControl control) noexcept {

    return const_cast<PhysicalControlState *>(std::as_const(*this).findState(control));
}

void PhysicalInputState::updateState(PhysicalControlState &state, InputValue newValue) noexcept {
    const bool wasHeld = state.held;

    const bool nowHeld = newValue != kInputNeutral;

    if (!wasHeld && nowHeld) {
        state.pressed = true;
    }

    if (wasHeld && !nowHeld) {
        state.released = true;
    }

    state.value = newValue;

    state.held = nowHeld;
}

bool PhysicalInputState::setDigital(InputControl control, bool active) noexcept {
    if (!focused_ || !control.isDigital() || !isConnected(control.device)) {
        return false;
    }

    auto *state = findState(control);

    if (state == nullptr) {
        return false;
    }

    updateState(*state, digitalValue(active));

    return true;
}

bool PhysicalInputState::setAnalog(InputControl control, std::int32_t rawValue) noexcept {
    if (!focused_ || !control.isAnalog() || !isConnected(control.device)) {
        return false;
    }

    auto *state = findState(control);

    if (state == nullptr) {
        return false;
    }

    const auto axis = static_cast<GamepadAxis>(control.code);

    const bool trigger = axis == GamepadAxis::LeftTrigger || axis == GamepadAxis::RightTrigger;

    const auto normalized = trigger ? normalizeTrigger(rawValue) : normalizeAxis(rawValue);

    updateState(*state, normalized);

    return true;
}

PhysicalControlState PhysicalInputState::get(InputControl control) const noexcept {
    const auto *state = findState(control);

    if (state == nullptr) {
        return {};
    }

    return *state;
}

InputValue PhysicalInputState::value(InputControl control) const noexcept {
    return get(control).value;
}

bool PhysicalInputState::held(InputControl control) const noexcept { return get(control).held; }

bool PhysicalInputState::pressed(InputControl control) const noexcept {
    return get(control).pressed;
}

bool PhysicalInputState::released(InputControl control) const noexcept {
    return get(control).released;
}

void PhysicalInputState::setFocused(bool focused) noexcept {
    if (focused_ == focused) {
        return;
    }

    focused_ = focused;

    if (!focused_) {
        resetAll();
    }
}

bool PhysicalInputState::isFocused() const noexcept { return focused_; }

bool PhysicalInputState::resetDevice(InputDevice device) noexcept {
    if (!isConnected(device)) {
        return false;
    }

    switch (device.type) {
    case InputDeviceType::Keyboard:
        resetArray(keyboard_);
        return true;

    case InputDeviceType::Mouse:
        resetArray(mouse_);
        return true;

    case InputDeviceType::Gamepad: {
        const auto it = gamepads_.find(device.id);

        resetArray(it->second.buttons);
        resetArray(it->second.axes);

        return true;
    }
    }

    return false;
}

void PhysicalInputState::resetAll() noexcept {
    resetArray(keyboard_);
    resetArray(mouse_);

    for (auto &entry : gamepads_) {
        auto &gamepad = entry.second;

        resetArray(gamepad.buttons);
        resetArray(gamepad.axes);
    }
}

void PhysicalInputState::clearTransitions() noexcept {
    clearArrayTransitions(keyboard_);
    clearArrayTransitions(mouse_);

    auto it = gamepads_.begin();

    while (it != gamepads_.end()) {
        auto &gamepad = it->second;

        if (!gamepad.connected) {

            it = gamepads_.erase(it);
            continue;
        }

        clearArrayTransitions(gamepad.buttons);
        clearArrayTransitions(gamepad.axes);

        ++it;
    }
}

} // namespace thj::input
