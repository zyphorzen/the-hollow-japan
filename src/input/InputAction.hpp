#pragma once

#include "core/time/SimulationTime.hpp"
#include "input/InputTypes.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace thj::input {

enum class InputAction : std::uint8_t {
    Unknown = 0,

    MoveUp = 1,
    MoveDown = 2,
    MoveLeft = 3,
    MoveRight = 4,

    Sneak = 5,
    Run = 6,
    Sprint = 7,

    AttackPrimary = 8,
    AttackSecondary = 9,
    Block = 10,
    Parry = 11,
    Dodge = 12,

    Interact = 13,

    Skill1 = 14,
    Skill2 = 15,
    Skill3 = 16,
    Skill4 = 17,

    QuickSlot1 = 18,
    QuickSlot2 = 19,
    QuickSlot3 = 20,
    QuickSlot4 = 21,

    Inventory = 22,
    Map = 23,
    Character = 24,
    QuestLog = 25,

    TacticalPause = 26,
    Menu = 27,

    UIUp = 28,
    UIDown = 29,
    UILeft = 30,
    UIRight = 31,

    UIConfirm = 32,
    UICancel = 33,

    Count = 34
};

inline constexpr std::size_t kActionCount = static_cast<std::size_t>(InputAction::Count);

[[nodiscard]] constexpr bool isValidAction(InputAction action) noexcept {
    const auto index = static_cast<std::size_t>(action);

    return index > 0 && index < kActionCount;
}

[[nodiscard]] constexpr std::size_t actionIndex(InputAction action) noexcept {
    return static_cast<std::size_t>(action);
}

[[nodiscard]] constexpr std::string_view actionName(InputAction action) noexcept {
    constexpr std::array<std::string_view, kActionCount> names{"unknown",

                                                               "move_up",        "move_down",
                                                               "move_left",      "move_right",

                                                               "sneak",          "run",
                                                               "sprint",

                                                               "attack_primary", "attack_secondary",
                                                               "block",          "parry",
                                                               "dodge",

                                                               "interact",

                                                               "skill_1",        "skill_2",
                                                               "skill_3",        "skill_4",

                                                               "quick_slot_1",   "quick_slot_2",
                                                               "quick_slot_3",   "quick_slot_4",

                                                               "inventory",      "map",
                                                               "character",      "quest_log",

                                                               "tactical_pause", "menu",

                                                               "ui_up",          "ui_down",
                                                               "ui_left",        "ui_right",

                                                               "ui_confirm",     "ui_cancel"};

    if (!isValidAction(action)) {
        return "unknown";
    }

    return names[actionIndex(action)];
}

[[nodiscard]] constexpr InputAction actionFromName(std::string_view name) noexcept {
    for (std::size_t index = 1; index < kActionCount; ++index) {
        const auto action = static_cast<InputAction>(index);

        if (actionName(action) == name) {
            return action;
        }
    }

    return InputAction::Unknown;
}

struct ActionState {
    InputValue value{};

    bool held{};
    bool pressed{};
    bool released{};

    constexpr bool operator==(const ActionState &) const noexcept = default;
};

class InputFrame final {
  public:
    core::SimulationTick tick{};

    [[nodiscard]] constexpr ActionState get(InputAction action) const noexcept {
        if (!isValidAction(action)) {
            return {};
        }

        return actions_[actionIndex(action)];
    }

    constexpr bool set(InputAction action, ActionState state) noexcept {
        if (!isValidAction(action)) {
            return false;
        }

        if (state.value < kInputNeutral) {
            return false;
        }

        if (state.held != (state.value > 0)) {
            return false;
        }

        actions_[actionIndex(action)] = state;

        return true;
    }

    constexpr void clearTransitions() noexcept {
        for (auto &state : actions_) {
            state.pressed = false;
            state.released = false;
        }
    }

    constexpr void clear() noexcept { actions_ = {}; }

    constexpr bool operator==(const InputFrame &) const noexcept = default;

  private:
    std::array<ActionState, kActionCount> actions_{};
};

} // namespace thj::input
