
#include "input/DefaultBindings.hpp"

#include <stdexcept>

namespace thj::input {

namespace {

void addRequiredBinding(ActionMap &map, const ActionBinding &binding) {
    if (!map.addBinding(binding)) {
        throw std::logic_error("Invalid or duplicate default action binding");
    }
}

void bindKey(ActionMap &map, InputAction action, KeyCode key) {
    addRequiredBinding(map, ActionBinding::digital(action, InputControl::key(key)));
}

void bindMouse(ActionMap &map, InputAction action, MouseButton button) {
    addRequiredBinding(map, ActionBinding::digital(action, InputControl::mouse(button)));
}

void bindGamepadButton(ActionMap &map, DeviceId device, InputAction action, GamepadButton button) {
    addRequiredBinding(map,
                       ActionBinding::digital(action, InputControl::gamepadButton(device, button)));
}

} // namespace

ActionMap makeDefaultKeyboardMouseMap() {
    ActionMap map;

    map.reserve(37);

    bindKey(map, InputAction::MoveUp, KeyCode::W);
    bindKey(map, InputAction::MoveDown, KeyCode::S);
    bindKey(map, InputAction::MoveLeft, KeyCode::A);
    bindKey(map, InputAction::MoveRight, KeyCode::D);

    bindKey(map, InputAction::MoveUp, KeyCode::Up);
    bindKey(map, InputAction::MoveDown, KeyCode::Down);
    bindKey(map, InputAction::MoveLeft, KeyCode::Left);
    bindKey(map, InputAction::MoveRight, KeyCode::Right);

    bindKey(map, InputAction::Sneak, KeyCode::LeftControl);
    bindKey(map, InputAction::Run, KeyCode::LeftShift);
    bindKey(map, InputAction::Sprint, KeyCode::LeftAlt);

    bindMouse(map, InputAction::AttackPrimary, MouseButton::Left);

    bindMouse(map, InputAction::AttackSecondary, MouseButton::Right);

    bindKey(map, InputAction::Block, KeyCode::F);
    bindKey(map, InputAction::Parry, KeyCode::G);
    bindKey(map, InputAction::Dodge, KeyCode::Space);
    bindKey(map, InputAction::Interact, KeyCode::E);

    bindKey(map, InputAction::Skill1, KeyCode::R);
    bindKey(map, InputAction::Skill2, KeyCode::Z);
    bindKey(map, InputAction::Skill3, KeyCode::X);
    bindKey(map, InputAction::Skill4, KeyCode::V);

    bindKey(map, InputAction::QuickSlot1, KeyCode::Digit1);
    bindKey(map, InputAction::QuickSlot2, KeyCode::Digit2);
    bindKey(map, InputAction::QuickSlot3, KeyCode::Digit3);
    bindKey(map, InputAction::QuickSlot4, KeyCode::Digit4);

    bindKey(map, InputAction::Inventory, KeyCode::I);
    bindKey(map, InputAction::Map, KeyCode::M);
    bindKey(map, InputAction::Character, KeyCode::C);
    bindKey(map, InputAction::QuestLog, KeyCode::J);

    bindKey(map, InputAction::TacticalPause, KeyCode::Q);
    bindKey(map, InputAction::Menu, KeyCode::Escape);

    bindKey(map, InputAction::UIUp, KeyCode::Up);
    bindKey(map, InputAction::UIDown, KeyCode::Down);
    bindKey(map, InputAction::UILeft, KeyCode::Left);
    bindKey(map, InputAction::UIRight, KeyCode::Right);

    bindKey(map, InputAction::UIConfirm, KeyCode::Enter);
    bindKey(map, InputAction::UICancel, KeyCode::Escape);

    return map;
}

ActionMap makeDefaultGamepadMap(DeviceId deviceId) {
    const InputDevice device{InputDeviceType::Gamepad, deviceId};

    if (!device.valid()) {
        throw std::invalid_argument("Invalid default gamepad device ID");
    }

    ActionMap map;

    map.reserve(25);

    const auto leftX = InputControl::gamepadAxis(deviceId, GamepadAxis::LeftX);

    const auto leftY = InputControl::gamepadAxis(deviceId, GamepadAxis::LeftY);

    addRequiredBinding(map, ActionBinding::negativeAxis(InputAction::MoveUp, leftY));

    addRequiredBinding(map, ActionBinding::positiveAxis(InputAction::MoveDown, leftY));

    addRequiredBinding(map, ActionBinding::negativeAxis(InputAction::MoveLeft, leftX));

    addRequiredBinding(map, ActionBinding::positiveAxis(InputAction::MoveRight, leftX));

    bindGamepadButton(map, deviceId, InputAction::Sneak, GamepadButton::LeftStick);

    bindGamepadButton(map, deviceId, InputAction::Run, GamepadButton::RightShoulder);

    bindGamepadButton(map, deviceId, InputAction::Sprint, GamepadButton::LeftShoulder);

    addRequiredBinding(map, ActionBinding::positiveAxis(
                                InputAction::AttackPrimary,
                                InputControl::gamepadAxis(deviceId, GamepadAxis::RightTrigger),
                                kDefaultTriggerDeadzone));

    addRequiredBinding(map, ActionBinding::positiveAxis(
                                InputAction::AttackSecondary,
                                InputControl::gamepadAxis(deviceId, GamepadAxis::LeftTrigger),
                                kDefaultTriggerDeadzone));

    bindGamepadButton(map, deviceId, InputAction::Block, GamepadButton::West);

    bindGamepadButton(map, deviceId, InputAction::Parry, GamepadButton::North);

    bindGamepadButton(map, deviceId, InputAction::Dodge, GamepadButton::East);

    bindGamepadButton(map, deviceId, InputAction::Interact, GamepadButton::South);

    bindGamepadButton(map, deviceId, InputAction::QuickSlot1, GamepadButton::DpadUp);

    bindGamepadButton(map, deviceId, InputAction::QuickSlot2, GamepadButton::DpadRight);

    bindGamepadButton(map, deviceId, InputAction::QuickSlot3, GamepadButton::DpadDown);

    bindGamepadButton(map, deviceId, InputAction::QuickSlot4, GamepadButton::DpadLeft);

    bindGamepadButton(map, deviceId, InputAction::Map, GamepadButton::Back);

    bindGamepadButton(map, deviceId, InputAction::Menu, GamepadButton::Start);

    bindGamepadButton(map, deviceId, InputAction::UIUp, GamepadButton::DpadUp);

    bindGamepadButton(map, deviceId, InputAction::UIDown, GamepadButton::DpadDown);

    bindGamepadButton(map, deviceId, InputAction::UILeft, GamepadButton::DpadLeft);

    bindGamepadButton(map, deviceId, InputAction::UIRight, GamepadButton::DpadRight);

    bindGamepadButton(map, deviceId, InputAction::UIConfirm, GamepadButton::South);

    bindGamepadButton(map, deviceId, InputAction::UICancel, GamepadButton::East);

    return map;
}

ActionMap makeDefaultActionMap(std::optional<DeviceId> gamepadId) {
    auto map = makeDefaultKeyboardMouseMap();

    if (!gamepadId.has_value()) {
        return map;
    }

    const auto gamepadMap = makeDefaultGamepadMap(*gamepadId);

    map.reserve(map.bindingCount() + gamepadMap.bindingCount());

    for (const auto &binding : gamepadMap.bindings()) {
        addRequiredBinding(map, binding);
    }

    return map;
}

} // namespace thj::input
