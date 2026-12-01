
#include "input/InputMath.hpp"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>
#include <limits>

using thj::input::InputValue;
using thj::input::InputVector2;

using thj::input::applyDeadzone;
using thj::input::clampInput;
using thj::input::clampIntensity;
using thj::input::composeAxis;
using thj::input::composeMovement;
using thj::input::digitalValue;
using thj::input::limitMagnitude;
using thj::input::normalizeAxis;
using thj::input::normalizeTrigger;

using thj::input::kInputMax;
using thj::input::kInputMin;

namespace {

constexpr std::int64_t magnitudeSquared(InputVector2 vector) noexcept {
    const auto x = static_cast<std::int64_t>(vector.x);

    const auto y = static_cast<std::int64_t>(vector.y);

    return x * x + y * y;
}

constexpr std::int64_t kMaximumSquared = static_cast<std::int64_t>(kInputMax) * kInputMax;

} // namespace

TEST_CASE("Input math clamps signed and unsigned ranges", "[unit][input][math]") {
    STATIC_REQUIRE(clampInput(0) == 0);
    STATIC_REQUIRE(clampInput(100) == 100);
    STATIC_REQUIRE(clampInput(-100) == -100);

    CHECK(clampInput(-32768) == kInputMin);
    CHECK(clampInput(32768) == kInputMax);

    CHECK(clampInput(std::numeric_limits<std::int32_t>::max()) == kInputMax);

    CHECK(clampInput(std::numeric_limits<std::int32_t>::min()) == kInputMin);

    CHECK(clampIntensity(-100) == 0);
    CHECK(clampIntensity(100) == 100);
    CHECK(clampIntensity(50000) == kInputMax);

    CHECK(digitalValue(false) == 0);
    CHECK(digitalValue(true) == kInputMax);
}

TEST_CASE("Input math normalizes axis and trigger boundaries", "[unit][input][math]") {
    CHECK(normalizeAxis(-32768) == kInputMin);
    CHECK(normalizeAxis(-32767) == kInputMin);

    CHECK(normalizeAxis(0) == 0);

    CHECK(normalizeAxis(32767) == kInputMax);
    CHECK(normalizeAxis(32768) == kInputMax);

    CHECK(normalizeTrigger(-32768) == 0);
    CHECK(normalizeTrigger(-1) == 0);
    CHECK(normalizeTrigger(0) == 0);
    CHECK(normalizeTrigger(16384) == 16384);
    CHECK(normalizeTrigger(32767) == kInputMax);
    CHECK(normalizeTrigger(50000) == kInputMax);
}

TEST_CASE("Input math applies symmetric deadzones", "[unit][input][math]") {
    constexpr InputValue threshold = 6000;

    CHECK(applyDeadzone(0, threshold) == 0);

    CHECK(applyDeadzone(5999, threshold) == 0);
    CHECK(applyDeadzone(-5999, threshold) == 0);

    CHECK(applyDeadzone(6000, threshold) == 0);
    CHECK(applyDeadzone(-6000, threshold) == 0);

    CHECK(applyDeadzone(6001, threshold) > 0);
    CHECK(applyDeadzone(-6001, threshold) < 0);

    CHECK(applyDeadzone(15000, threshold) == -applyDeadzone(-15000, threshold));

    CHECK(applyDeadzone(kInputMax, threshold) == kInputMax);

    CHECK(applyDeadzone(kInputMin, threshold) == kInputMin);
}

TEST_CASE("Input math handles deadzone boundary conditions", "[unit][input][math]") {
    CHECK(applyDeadzone(10000, 0) == 10000);

    CHECK(applyDeadzone(-10000, 0) == -10000);

    CHECK(applyDeadzone(10000, -100) == 10000);

    CHECK(applyDeadzone(kInputMax, kInputMax) == 0);

    CHECK(applyDeadzone(kInputMin, kInputMax) == 0);

    CHECK(applyDeadzone(32766, 32766) == 0);

    CHECK(applyDeadzone(kInputMax, 32766) == kInputMax);

    CHECK(applyDeadzone(std::numeric_limits<InputValue>::min(), 0) == kInputMin);
}

TEST_CASE("Input math composes opposing directions", "[unit][input][math]") {
    CHECK(composeAxis(0, 0) == 0);

    CHECK(composeAxis(kInputMax, kInputMax) == 0);

    CHECK(composeAxis(kInputMax, 0) == kInputMin);

    CHECK(composeAxis(0, kInputMax) == kInputMax);

    CHECK(composeAxis(10000, 20000) == 10000);

    CHECK(composeAxis(20000, 10000) == -10000);

    CHECK(composeAxis(-100, 100) == 100);

    CHECK(composeMovement(kInputMax, kInputMax, kInputMax, kInputMax) == InputVector2{});
}

TEST_CASE("Input math limits diagonal movement magnitude", "[unit][input][math]") {
    constexpr auto diagonal = limitMagnitude({kInputMax, kInputMax});

    STATIC_REQUIRE(diagonal.x == diagonal.y);

    CHECK(diagonal.x == 23169);

    CHECK(magnitudeSquared(diagonal) <= kMaximumSquared);

    const auto movement = composeMovement(0, kInputMax, kInputMax, 0);

    CHECK(movement.x == diagonal.x);
    CHECK(movement.y == -diagonal.y);

    CHECK(limitMagnitude({1000, 2000}) == InputVector2{1000, 2000});

    CHECK(limitMagnitude({kInputMax, 0}) == InputVector2{kInputMax, 0});

    CHECK(limitMagnitude({0, kInputMin}) == InputVector2{0, kInputMin});

    CHECK(limitMagnitude(diagonal) == diagonal);
}

TEST_CASE("Input math preserves vector magnitude invariants", "[unit][input][math][stress]") {
    constexpr std::array<InputValue, 13> values{-32768, -32767, -30000, -16384, -6000, -1,   0,
                                                1,      6000,   16384,  30000,  32766, 32767};

    for (const auto x : values) {
        for (const auto y : values) {
            CAPTURE(x, y);

            const auto result = limitMagnitude({x, y});

            CHECK(magnitudeSquared(result) <= kMaximumSquared);

            CHECK(result.x >= kInputMin);
            CHECK(result.y >= kInputMin);

            CHECK((result.x == 0 || (result.x > 0) == (x > 0)));
            CHECK((result.y == 0 || (result.y > 0) == (y > 0)));

            CHECK(limitMagnitude(result) == result);

            const auto clamped = InputVector2{clampInput(x), clampInput(y)};

            if (magnitudeSquared(clamped) <= kMaximumSquared) {
                CHECK(result == clamped);
            }
        }
    }
}
