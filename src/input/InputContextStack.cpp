#include "input/InputContextStack.hpp"

#include <stdexcept>

namespace thj::input {

bool InputContextStack::push(InputContext context) noexcept {
    if (!isStackContext(context) || context == InputContext::Gameplay || contains(context) ||
        size_ >= kCapacity) {
        return false;
    }

    contexts_[size_] = context;

    ++size_;

    return true;
}

bool InputContextStack::pop() noexcept {
    if (size_ <= 1) {
        return false;
    }

    --size_;

    contexts_[size_] = InputContext::Unknown;

    return true;
}

bool InputContextStack::pop(InputContext expected) noexcept {
    if (top() != expected) {
        return false;
    }

    return pop();
}

void InputContextStack::reset() noexcept {
    contexts_.fill(InputContext::Unknown);

    contexts_[0] = InputContext::Gameplay;

    size_ = 1;
}

InputContext InputContextStack::top() const noexcept { return contexts_[size_ - 1]; }

std::size_t InputContextStack::size() const noexcept { return size_; }

bool InputContextStack::contains(InputContext context) const noexcept {
    for (std::size_t index = 0; index < size_; ++index) {
        if (contexts_[index] == context) {
            return true;
        }
    }

    return false;
}

InputContext InputContextStack::at(std::size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("Input context stack index out of range");
    }

    return contexts_[index];
}

ContextPriority InputContextStack::priority(InputAction action) const noexcept {
    if (!isValidAction(action)) {
        return kBlockedPriority;
    }

    if (isGlobalAction(action)) {
        return kGlobalPriority;
    }

    for (std::size_t index = size_; index > 0; --index) {
        const auto context = contexts_[index - 1];

        if (contextAllowsAction(context, action)) {
            return static_cast<ContextPriority>(index - 1);
        }

        if (isModalContext(context)) {
            return kBlockedPriority;
        }
    }

    return kBlockedPriority;
}

bool InputContextStack::allows(InputAction action) const noexcept {
    return priority(action) != kBlockedPriority;
}

} // namespace thj::input