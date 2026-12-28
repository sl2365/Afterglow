#pragma once

#include <cmath>

namespace dca::centreDetent
{
enum class Interaction { wheel, fineDrag, drag };

// A small, consistent centre catch measured in the knob's actual normalised
// travel, not its parameter units or increment. Fine drag and scrolling only
// catch a crossing; they can move away by a single legal parameter increment.
inline constexpr double dragRadius = 0.015;
inline constexpr double positionEpsilon = 1.0e-7;

inline double snap(double attemptedValue, double centreValue,
                   double currentPosition, double attemptedPosition,
                   double centrePosition, Interaction interaction) noexcept
{
    const double before = currentPosition - centrePosition;
    const double after = attemptedPosition - centrePosition;
    const double beforeDistance = std::abs(before);
    const double afterDistance = std::abs(after);

    if (afterDistance <= positionEpsilon
        || (before < -positionEpsilon && after > 0.0)
        || (before > positionEpsilon && after < 0.0))
        return centreValue;

    // Avoid pulling a value back to the centre when moving away from it.
    // Only normal drag gets a holding zone; the next wheel event or a
    // Shift-drag can always leave the centre without being trapped.
    if (interaction == Interaction::drag && afterDistance <= dragRadius
        && (beforeDistance <= positionEpsilon || afterDistance < beforeDistance))
        return centreValue;

    return attemptedValue;
}
}
