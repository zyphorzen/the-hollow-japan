
#pragma once

#include "input/ActionMap.hpp"
#include "input/ActionTransitionTracker.hpp"
#include "input/PhysicalInputState.hpp"

#include <cstddef>
#include <cstdint>

namespace thj::input {

class InputSystem final {
  public:
    InputSystem() = default;

    explicit InputSystem(ActionMap map);

    ~InputSystem() = default;

    InputSystem(const InputSystem &) = delete;
    InputSystem &operator=(const InputSystem &) = delete;

    InputSystem(InputSystem &&) = delete;
    InputSystem &operator=(InputSystem &&) = delete;

    bool setDigital(InputControl control, bool active) noexcept;

    bool setAnalog(InputControl control, std::int32_t rawValue) noexcept;

    bool connectGamepad(DeviceId deviceId);

    bool disconnectGamepad(DeviceId deviceId) noexcept;

    void setFocused(bool focused) noexcept;

    bool resetDevice(InputDevice device) noexcept;

    void resetAll() noexcept;

    bool addBinding(const ActionBinding &binding);

    bool removeBinding(const ActionBinding &binding);

    bool replaceBinding(const ActionBinding &existing, const ActionBinding &replacement);

    std::size_t clearAction(InputAction action);

    std::size_t clearDevice(InputDevice device);

    void clearBindings() noexcept;

    void setActionMap(ActionMap map) noexcept;

    [[nodiscard]] ActionState get(InputAction action) const noexcept;

    [[nodiscard]] InputFrame pending() const noexcept;

    [[nodiscard]] InputFrame consume(core::SimulationTick tick);

    [[nodiscard]] core::SimulationTick currentTick() const noexcept;

    void discardTransitions() noexcept;

    [[nodiscard]] const PhysicalInputState &physical() const noexcept;

    [[nodiscard]] const ActionMap &actionMap() const noexcept;

  private:
    void refreshActions() noexcept;

    PhysicalInputState physical_{};

    ActionMap map_{};

    ActionTransitionTracker tracker_{};
};

} // namespace thj::input
