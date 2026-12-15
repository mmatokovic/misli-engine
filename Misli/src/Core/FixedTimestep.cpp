#include "Misli/Core/FixedTimestep.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace misli {

FixedTimestep::FixedTimestep(Duration step, Duration maxFrameTime) : step_(step), maxFrameTime_(maxFrameTime)
{
    if (step_ <= Duration::zero()) {
        throw std::invalid_argument("FixedTimestep: step must be positive");
    }
    if (maxFrameTime_ < step_) {
        throw std::invalid_argument("FixedTimestep: maxFrameTime must be at least one step");
    }
}

FixedTimestep FixedTimestep::FromRate(double updatesPerSecond)
{
    if (!std::isfinite(updatesPerSecond) || updatesPerSecond <= 0.0 || updatesPerSecond > 1e9) {
        throw std::invalid_argument("FixedTimestep: updatesPerSecond must be in (0, 1e9]");
    }
    const auto step = Duration(std::llround(1e9 / updatesPerSecond));
    return FixedTimestep(step, std::max<Duration>(step, std::chrono::milliseconds(250)));
}

int FixedTimestep::Advance(Duration frameTime) noexcept
{
    accumulator_ += std::clamp(frameTime, Duration::zero(), maxFrameTime_);
    const auto steps = accumulator_ / step_;
    accumulator_ -= steps * step_;
    return static_cast<int>(steps);
}

double FixedTimestep::Alpha() const noexcept
{
    return static_cast<double>(accumulator_.count()) / static_cast<double>(step_.count());
}

double FixedTimestep::StepSeconds() const noexcept
{
    return std::chrono::duration<double>(step_).count();
}

} // namespace misli
