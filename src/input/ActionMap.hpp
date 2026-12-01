#pragma once

#include "input/ActionBinding.hpp"
#include "input/InputAction.hpp"
#include "input/PhysicalInputState.hpp"

#include <cstddef>
#include <span>
#include <vector>

namespace thj::input {

class ActionMap final {
  public:
    ActionMap() = default;
    ~ActionMap() = default;

    ActionMap(const ActionMap &) = default;
    ActionMap &operator=(const ActionMap &) = default;

    ActionMap(ActionMap &&) noexcept = default;
    ActionMap &operator=(ActionMap &&) noexcept = default;

    bool addBinding(const ActionBinding &binding);

    bool removeBinding(const ActionBinding &binding);

    bool replaceBinding(const ActionBinding &existing, const ActionBinding &replacement);

    std::size_t clearAction(InputAction action);

    std::size_t clearDevice(InputDevice device);

    void clear() noexcept;

    void reserve(std::size_t capacity);

    [[nodiscard]] bool contains(const ActionBinding &binding) const noexcept;

    [[nodiscard]] std::size_t bindingCount() const noexcept;

    [[nodiscard]] std::size_t bindingCount(InputAction action) const noexcept;

    [[nodiscard]] std::vector<ActionBinding> bindingsFor(InputAction action) const;

    [[nodiscard]] std::vector<ActionBinding> bindings() const;

    [[nodiscard]] std::span<const ActionBinding> bindingView() const noexcept { return bindings_; }

    [[nodiscard]] InputValue evaluate(InputAction action,
                                      const PhysicalInputState &physical) const noexcept;

    [[nodiscard]] ActionState evaluateState(InputAction action,
                                            const PhysicalInputState &physical) const noexcept;

    [[nodiscard]] InputFrame capture(core::SimulationTick tick,
                                     const PhysicalInputState &physical) const noexcept;

  private:
    [[nodiscard]] static InputValue evaluatePhysical(const ActionBinding &binding,
                                                     const PhysicalInputState &physical) noexcept;

    std::vector<ActionBinding> bindings_;
};

} // namespace thj::input