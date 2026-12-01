#pragma once

#include "input/ActionMap.hpp"
#include "input/InputContextStack.hpp"

#include <span>

namespace thj::input {

class ActionContextResolver final {
  public:
    [[nodiscard]] static ContextPriority
    controlPriority(InputControl control, const ActionMap &map,
                    const InputContextStack &contexts) noexcept;

    [[nodiscard]] static bool routes(const ActionBinding &binding, const ActionMap &map,
                                     const InputContextStack &contexts) noexcept;

    [[nodiscard]] static InputContext owner(const ActionBinding &binding, const ActionMap &map,
                                            const InputContextStack &contexts) noexcept;

    [[nodiscard]] static bool controlActive(InputControl control, const ActionMap &map,
                                            const PhysicalInputState &physical) noexcept;

    [[nodiscard]] static InputFrame capture(core::SimulationTick tick, const ActionMap &map,
                                            const PhysicalInputState &physical,
                                            const InputContextStack &contexts,
                                            std::span<const InputControl> suppressed = {}) noexcept;
};

} // namespace thj::input