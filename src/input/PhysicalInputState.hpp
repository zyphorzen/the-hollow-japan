
#pragma once

#include "input/InputTypes.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>

namespace thj::input {

struct PhysicalControlState {
    InputValue value{};

    bool held{};
    bool pressed{};
    bool released{};

    constexpr bool operator==(const PhysicalControlState &) const noexcept = default;
};

class PhysicalInputState final {
  public:
    PhysicalInputState() = default;
    ~PhysicalInputState() = default;

    PhysicalInputState(const PhysicalInputState &) = delete;

    PhysicalInputState &operator=(const PhysicalInputState &) = delete;

    PhysicalInputState(PhysicalInputState &&) = delete;

    PhysicalInputState &operator=(PhysicalInputState &&) = delete;

    bool connectGamepad(DeviceId deviceId);

    bool disconnectGamepad(DeviceId deviceId) noexcept;

    [[nodiscard]] bool isConnected(InputDevice device) const noexcept;

    [[nodiscard]] std::size_t gamepadCount() const noexcept;

    [[nodiscard]] std::vector<DeviceId> connectedGamepads() const;

    bool setDigital(InputControl control, bool active) noexcept;

    bool setAnalog(InputControl control, std::int32_t rawValue) noexcept;

    [[nodiscard]] PhysicalControlState get(InputControl control) const noexcept;

    [[nodiscard]] InputValue value(InputControl control) const noexcept;

    [[nodiscard]] bool held(InputControl control) const noexcept;

    [[nodiscard]] bool pressed(InputControl control) const noexcept;

    [[nodiscard]] bool released(InputControl control) const noexcept;

    void setFocused(bool focused) noexcept;

    [[nodiscard]] bool isFocused() const noexcept;

    bool resetDevice(InputDevice device) noexcept;

    void resetAll() noexcept;

    void clearTransitions() noexcept;

  private:
    template <typename Enum>
    static constexpr std::size_t kControlCount = static_cast<std::size_t>(Enum::Count);

    template <typename Enum>
    using StateArray = std::array<PhysicalControlState, kControlCount<Enum>>;

    struct GamepadState {
        StateArray<GamepadButton> buttons{};

        StateArray<GamepadAxis> axes{};

        bool connected{true};
    };

    static void updateState(PhysicalControlState &state, InputValue value) noexcept;

    template <std::size_t N>
    static void resetArray(std::array<PhysicalControlState, N> &states) noexcept {
        for (auto &state : states) {
            updateState(state, kInputNeutral);
        }
    }

    template <std::size_t N>
    static void clearArrayTransitions(std::array<PhysicalControlState, N> &states) noexcept {
        for (auto &state : states) {
            state.pressed = false;
            state.released = false;
        }
    }

    [[nodiscard]] PhysicalControlState *findState(InputControl control) noexcept;

    [[nodiscard]] const PhysicalControlState *findState(InputControl control) const noexcept;

    StateArray<KeyCode> keyboard_{};

    StateArray<MouseButton> mouse_{};

    std::map<DeviceId, GamepadState> gamepads_;

    bool focused_{true};
};

} // namespace thj::input
