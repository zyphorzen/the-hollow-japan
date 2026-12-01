#pragma once

#include "input/InputAction.hpp"

#include <cstdint>
#include <string_view>

namespace thj::input {

enum class InputContext : std::uint8_t {
    Unknown = 0,

    Gameplay = 1,
    UI = 2,
    Inventory = 3,
    Dialogue = 4,
    TacticalPause = 5,
    PauseMenu = 6,
    Global = 7,

    Count = 8
};

[[nodiscard]] constexpr bool isValidContext(InputContext context) noexcept {
    const auto value = static_cast<std::uint8_t>(context);

    return value > 0 && value < static_cast<std::uint8_t>(InputContext::Count);
}

[[nodiscard]] constexpr bool isStackContext(InputContext context) noexcept {
    return isValidContext(context) && context != InputContext::Global;
}

[[nodiscard]] constexpr bool isModalContext(InputContext context) noexcept {
    switch (context) {
    case InputContext::Inventory:
    case InputContext::Dialogue:
    case InputContext::TacticalPause:
    case InputContext::PauseMenu:
        return true;

    default:
        return false;
    }
}

[[nodiscard]] constexpr bool isGlobalAction(InputAction action) noexcept {
    return action == InputAction::Menu || action == InputAction::TacticalPause;
}

[[nodiscard]] constexpr bool isUIAction(InputAction action) noexcept {
    switch (action) {
    case InputAction::UIUp:
    case InputAction::UIDown:
    case InputAction::UILeft:
    case InputAction::UIRight:
    case InputAction::UIConfirm:
    case InputAction::UICancel:
        return true;

    default:
        return false;
    }
}

[[nodiscard]] constexpr bool isGameplayAction(InputAction action) noexcept {
    return isValidAction(action) && !isGlobalAction(action) && !isUIAction(action);
}

[[nodiscard]] constexpr bool contextAllowsAction(InputContext context,
                                                 InputAction action) noexcept {
    if (!isValidAction(action)) {
        return false;
    }

    switch (context) {
    case InputContext::Global:
        return isGlobalAction(action);

    case InputContext::Gameplay:
        return isGameplayAction(action);

    case InputContext::UI:
    case InputContext::Inventory:
    case InputContext::Dialogue:
    case InputContext::TacticalPause:
    case InputContext::PauseMenu:
        return isUIAction(action);

    default:
        return false;
    }
}

[[nodiscard]] constexpr std::string_view contextName(InputContext context) noexcept {
    switch (context) {
    case InputContext::Gameplay:
        return "gameplay";

    case InputContext::UI:
        return "ui";

    case InputContext::Inventory:
        return "inventory";

    case InputContext::Dialogue:
        return "dialogue";

    case InputContext::TacticalPause:
        return "tactical_pause";

    case InputContext::PauseMenu:
        return "pause_menu";

    case InputContext::Global:
        return "global";

    default:
        return "unknown";
    }
}

} // namespace thj::input