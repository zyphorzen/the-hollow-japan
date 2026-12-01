
#include "input/DefaultBindings.hpp"
#include "input/InputSystem.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>

using namespace thj::input;

namespace {

using Clock = std::chrono::steady_clock;

constexpr std::size_t kSamples = 7;
constexpr std::size_t kWarmupOperations = 2000;
constexpr std::size_t kMeasuredOperations = 20000;

constexpr auto kW = InputControl::key(KeyCode::W);

constexpr auto kArrow = InputControl::key(KeyCode::Up);

constexpr auto kAxis = InputControl::gamepadAxis(1, GamepadAxis::LeftY);

enum class Workload { Keyboard, Combined, Context, Consume };

struct Measurement {
    double nsPerOperation{};

    std::uint64_t checksum{};
};

void require(bool condition) {
    if (!condition) {
        throw std::runtime_error("Input benchmark invariant failed");
    }
}

Measurement run(Workload workload, std::size_t operations, bool combined) {
    InputSystem input{combined ? makeDefaultActionMap(1) : makeDefaultKeyboardMouseMap()};

    if (combined) {
        require(input.connectGamepad(1));
    }

    std::uint64_t checksum = 0;

    thj::core::u64 tick = 0;

    const auto begin = Clock::now();

    for (std::size_t i = 0; i < operations; ++i) {
        switch (workload) {
        case Workload::Keyboard:
            require(input.setDigital(kW, i % 2 == 0));

            break;

        case Workload::Combined:
            if (i % 2 == 0) {
                require(input.setDigital(kW, i % 4 == 0));
            } else {
                const auto value = i % 4 == 1 ? -24000 : 0;

                require(input.setAnalog(kAxis, value));
            }

            break;

        case Workload::Context:

            if (i % 2 == 0) {
                require(input.pushContext(InputContext::Inventory));
            } else {
                require(input.popContext(InputContext::Inventory));
            }

            break;

        case Workload::Consume: {
            const auto frame = input.consume({++tick});

            checksum += frame.tick.value;

            break;
        }
        }

        const auto state = input.get(InputAction::MoveUp);

        checksum += static_cast<std::uint64_t>(state.value);

        checksum += state.pressed ? 1ULL : 0ULL;
        checksum += state.released ? 1ULL : 0ULL;
    }

    const auto end = Clock::now();

    require(input.currentTick().value == tick);

    if (workload == Workload::Context) {
        require(input.contexts().top() ==
                (operations % 2 == 0 ? InputContext::Gameplay : InputContext::Inventory));
    }

    if (workload == Workload::Keyboard) {
        require(input.get(InputAction::MoveUp).held == (operations % 2 != 0));
    }

    const auto elapsed = std::chrono::duration<double, std::nano>(end - begin).count();

    return {elapsed / static_cast<double>(operations), checksum};
}

Measurement runHeldContext(std::size_t operations) {
    InputSystem input{makeDefaultKeyboardMouseMap()};

    require(input.setDigital(kArrow, true));

    (void)input.consume({1});

    std::uint64_t checksum = 0;

    const auto begin = Clock::now();

    for (std::size_t i = 0; i < operations; ++i) {

        require(input.pushContext(InputContext::Inventory));

        require(input.popContext(InputContext::Inventory));

        require(input.isSuppressed(kArrow));

        checksum += input.suppressedCount();

        require(input.setDigital(kArrow, false));

        require(input.setDigital(kArrow, true));

        const auto frame = input.consume({static_cast<thj::core::u64>(i) + 2});

        checksum += static_cast<std::uint64_t>(frame.get(InputAction::MoveUp).value);
    }

    const auto end = Clock::now();

    require(input.suppressedCount() == 0);

    require(input.contexts().top() == InputContext::Gameplay);

    require(input.currentTick().value == operations + 1);

    const auto elapsed = std::chrono::duration<double, std::nano>(end - begin).count();

    return {elapsed / static_cast<double>(operations), checksum};
}

template <typename Runner>
void benchmark(std::string_view name, std::size_t bindings, Runner &&runner) {
    (void)runner(kWarmupOperations);

    std::array<double, kSamples> samples{};

    std::uint64_t checksum = 0;

    for (std::size_t i = 0; i < samples.size(); ++i) {
        const auto result = runner(kMeasuredOperations);

        samples[i] = result.nsPerOperation;

        if (i == 0) {
            checksum = result.checksum;
        } else {
            require(result.checksum == checksum);
        }
    }

    std::sort(samples.begin(), samples.end());

    const auto median = samples[kSamples / 2];

    const auto throughput = median > 0.0 ? 1'000'000'000.0 / median : 0.0;

    std::cout << name << ',' << bindings << ',' << kMeasuredOperations << ',' << kSamples << ','
              << samples.front() << ',' << median << ',' << samples.back() << ',' << throughput
              << ',' << checksum << '\n';
}

} // namespace

int main() {
    try {
        std::cout << std::fixed << std::setprecision(3);

        std::cout << "workload,"
                  << "bindings,"
                  << "operations_per_sample,"
                  << "samples,"
                  << "min_ns_per_op,"
                  << "median_ns_per_op,"
                  << "max_ns_per_op,"
                  << "median_ops_per_second,"
                  << "checksum\n";

        const auto keyboardCount = makeDefaultKeyboardMouseMap().bindingCount();

        const auto combinedCount = makeDefaultActionMap(1).bindingCount();

        benchmark("keyboard_default", keyboardCount,
                  [](std::size_t count) { return run(Workload::Keyboard, count, false); });

        benchmark("keyboard_combined_map", combinedCount,
                  [](std::size_t count) { return run(Workload::Keyboard, count, true); });

        benchmark("mixed_keyboard_gamepad", combinedCount,
                  [](std::size_t count) { return run(Workload::Combined, count, true); });

        benchmark("context_switch", combinedCount,
                  [](std::size_t count) { return run(Workload::Context, count, true); });

        benchmark("tick_consume", combinedCount,
                  [](std::size_t count) { return run(Workload::Consume, count, true); });

        benchmark("held_context_roundtrip", keyboardCount,
                  [](std::size_t count) { return runHeldContext(count); });

        return EXIT_SUCCESS;
    } catch (const std::exception &error) {
        std::cerr << "Benchmark failed: " << error.what() << '\n';

        return EXIT_FAILURE;
    }
}
