#pragma once

#include <chrono>

namespace misli {

/// The classic "fix your timestep" accumulator.
///
/// Turns variable real frame times into a whole number of fixed simulation steps, plus an
/// interpolation factor that rendering can use to smooth motion between two steps.
/// Uses integer nanoseconds, so the arithmetic is exact and deterministic.
class FixedTimestep {
public:
    using Duration = std::chrono::nanoseconds;

    /// Throws std::invalid_argument if `step` is not positive or `maxFrameTime < step`.
    explicit FixedTimestep(Duration step, Duration maxFrameTime = std::chrono::milliseconds(250));

    /// A timestep that runs `updatesPerSecond` simulation steps per second.
    [[nodiscard]] static FixedTimestep FromRate(double updatesPerSecond);

    /// Adds elapsed real time and returns how many fixed steps to simulate now.
    /// Frame times above the maximum are clamped, so a long stall (debugger break,
    /// window drag) cannot cause an endless catch-up, the "spiral of death".
    [[nodiscard]] int Advance(Duration frameTime) noexcept;

    /// Fraction of a step left over in the accumulator, in [0, 1).
    [[nodiscard]] double Alpha() const noexcept;

    /// Real time until the next step is due.
    [[nodiscard]] Duration TimeUntilNextStep() const noexcept { return step_ - accumulator_; }

    [[nodiscard]] Duration Step() const noexcept { return step_; }
    [[nodiscard]] double StepSeconds() const noexcept;

private:
    Duration step_;
    Duration maxFrameTime_;
    Duration accumulator_{0};
};

} // namespace misli
