
#include "platform/input/SdlInputAdapter.hpp"

#include "input/DefaultBindings.hpp"
#include "platform/input/SdlInputTranslation.hpp"

#include <stdexcept>
#include <utility>

namespace thj::platform {

namespace {

SDL_WindowID validateWindowId(SDL_WindowID id) {
    if (id == 0) {
        throw std::invalid_argument("SDL input adapter requires a valid window ID");
    }

    return id;
}

} // namespace

SdlInputAdapter::SdlInputAdapter(SDL_WindowID windowId, bool initiallyFocused)
    : windowId_(validateWindowId(windowId)), input_(input::makeDefaultKeyboardMouseMap()),
      gamepads_(input_) {
    input_.setFocused(initiallyFocused);
}

std::size_t SdlInputAdapter::discoverGamepads() {
    const auto opened = gamepads_.discover();

    updatePrimaryGamepad();

    return opened;
}

bool SdlInputAdapter::processKeyboard(const SDL_KeyboardEvent &event) noexcept {
    if (event.windowID != windowId_) {
        return false;
    }

    if (event.type == SDL_EVENT_KEY_DOWN && event.repeat) {
        return false;
    }

    const auto key = translateScancode(event.scancode);

    if (key == input::KeyCode::Unknown) {
        return false;
    }

    return input_.setDigital(input::InputControl::key(key), event.type == SDL_EVENT_KEY_DOWN);
}

bool SdlInputAdapter::processMouseButton(const SDL_MouseButtonEvent &event) noexcept {
    if (event.windowID != windowId_) {
        return false;
    }

    if (event.which == SDL_TOUCH_MOUSEID) {
        return false;
    }

    const auto button = translateMouseButton(event.button);

    if (button == input::MouseButton::Unknown) {
        return false;
    }

    return input_.setDigital(input::InputControl::mouse(button),
                             event.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
}

bool SdlInputAdapter::processGamepadButton(const SDL_GamepadButtonEvent &event) noexcept {
    if (!gamepads_.contains(event.which) || event.button >= SDL_GAMEPAD_BUTTON_COUNT) {
        return false;
    }

    const auto deviceId = translateDeviceId(event.which);

    const auto button = translateGamepadButton(static_cast<SDL_GamepadButton>(event.button));

    if (!deviceId.has_value() || button == input::GamepadButton::Unknown) {
        return false;
    }

    return input_.setDigital(input::InputControl::gamepadButton(*deviceId, button),
                             event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN);
}

bool SdlInputAdapter::processGamepadAxis(const SDL_GamepadAxisEvent &event) noexcept {
    if (!gamepads_.contains(event.which) || event.axis >= SDL_GAMEPAD_AXIS_COUNT) {
        return false;
    }

    const auto deviceId = translateDeviceId(event.which);

    const auto axis = translateGamepadAxis(static_cast<SDL_GamepadAxis>(event.axis));

    if (!deviceId.has_value() || axis == input::GamepadAxis::Unknown) {
        return false;
    }

    return input_.setAnalog(input::InputControl::gamepadAxis(*deviceId, axis), event.value);
}

void SdlInputAdapter::updatePrimaryGamepad() {
    auto next = primary_;

    if (next.has_value() && !gamepads_.contains(static_cast<SDL_JoystickID>(*next))) {
        next.reset();
    }

    if (!next.has_value()) {
        next = gamepads_.firstDevice();
    }

    if (next == primary_) {
        return;
    }

    auto replacement = input_.actionMap();

    if (primary_.has_value()) {
        (void)replacement.clearDevice({input::InputDeviceType::Gamepad, *primary_});
    }

    if (next.has_value()) {
        const auto defaults = input::makeDefaultGamepadMap(*next);

        for (const auto &binding : defaults.bindingView()) {

            (void)replacement.addBinding(binding);
        }

        (void)input_.resetDevice({input::InputDeviceType::Gamepad, *next});
    }

    input_.setActionMap(std::move(replacement));

    primary_ = next;

    if (primary_.has_value()) {
        SDL_Log("Primary gamepad assigned: id=%u", static_cast<unsigned int>(*primary_));
    } else {
        SDL_Log("No primary gamepad; keyboard/mouse remain available");
    }
}

bool SdlInputAdapter::processEvent(const SDL_Event &event) {
    switch (event.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        return processKeyboard(event.key);

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        return processMouseButton(event.button);

    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
        return processGamepadButton(event.gbutton);

    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        return processGamepadAxis(event.gaxis);

    case SDL_EVENT_GAMEPAD_ADDED: {
        const bool opened = gamepads_.open(event.gdevice.which);

        updatePrimaryGamepad();

        return opened;
    }

    case SDL_EVENT_GAMEPAD_REMOVED: {
        const bool closed = gamepads_.close(event.gdevice.which);

        updatePrimaryGamepad();

        return closed;
    }

    case SDL_EVENT_GAMEPAD_REMAPPED:
        return gamepads_.remap(event.gdevice.which);

    case SDL_EVENT_WINDOW_FOCUS_LOST:
        if (event.window.windowID != windowId_) {
            return false;
        }

        input_.setFocused(false);

        return true;

    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        if (event.window.windowID != windowId_) {
            return false;
        }

        input_.setFocused(true);

        return true;

    default:
        return false;
    }
}

SDL_WindowID SdlInputAdapter::windowId() const noexcept { return windowId_; }

std::optional<input::DeviceId> SdlInputAdapter::primaryGamepad() const noexcept { return primary_; }

std::size_t SdlInputAdapter::gamepadCount() const noexcept { return gamepads_.count(); }

input::InputSystem &SdlInputAdapter::inputSystem() noexcept { return input_; }

const input::InputSystem &SdlInputAdapter::inputSystem() const noexcept { return input_; }

} // namespace thj::platform
