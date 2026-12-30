#pragma once

#include <algorithm>
#include <cmath>

namespace afterglow::knobTravel
{
// Do not change the processor's normalisation: the DAW, MIDI and previously
// assigned sequencers keep their original mappings. This curve is for the
// visible knob only. Its largest increment is no more than half a pixel of
// a normal 80-pixel drag, where the original resolution makes that possible.
inline constexpr double maximumStepTravel = 0.00625;

// The same offset formula supports logarithmic and power-shaped travel.
// A positive offset keeps the endpoint derivative finite, rather than
// replacing the original curve with a long linear/dead region.
struct SmoothCurve
{
    double span = 1.0;
    double scale = 1.0;
    double exponent = 0.0; // 0 = logarithmic, positive = softened power
    double denominator = std::log1p(1.0);

    static double numerator(double distance, double scale, double exponent) noexcept
    {
        const double logarithm = std::log1p(distance / scale);
        return exponent > 0.0 ? std::expm1(exponent * logarithm) : logarithm;
    }

    double position(double distance) const noexcept
    {
        if (distance <= 0.0) return 0.0;
        if (distance >= span) return 1.0;
        return numerator(distance, scale, exponent) / denominator;
    }

    double distance(double proportion) const noexcept
    {
        if (proportion <= 0.0) return 0.0;
        if (proportion >= 1.0) return span;
        const double n = proportion * denominator;
        return scale * std::expm1(exponent > 0.0 ? std::log1p(n) / exponent : n);
    }
};

inline SmoothCurve limitFirstIncrement(double span, double interval, double exponent,
                                      double preferredScale, double limit) noexcept
{
    if (!(span > 0.0)) return {};
    const auto firstStepTravel = [span, interval, exponent](double scale)
    {
        return SmoothCurve::numerator(interval, scale, exponent)
             / SmoothCurve::numerator(span, scale, exponent);
    };

    double chosen = preferredScale;
    // Coarse choice grids cannot satisfy this target; these are normally
    // excluded before calling this function.
    const double maximumScale = span * 1000000.0;
    if (interval / span >= limit)
        chosen = maximumScale;
    else if (firstStepTravel(chosen) > limit)
    {
        double low = chosen, high = chosen;
        while (high < maximumScale && firstStepTravel(high) > limit)
            high = (std::min)(maximumScale, high * 2.0);
        for (int i = 0; i < 40; ++i)
        {
            const double mid = low + (high - low) * 0.5;
            if (firstStepTravel(mid) > limit) low = mid;
            else high = mid;
        }
        chosen = high;
    }
    return { span, chosen, exponent, SmoothCurve::numerator(span, chosen, exponent) };
}

// Keep the original power exponent and soften only as much as needed to
// avoid the endpoint jump. Derive the exponent from the original midpoint,
// which also handles the existing setSkewForCentre ranges.
inline SmoothCurve makeOffsetPower(double span, double interval,
                                  double oldMidpoint, double limit = maximumStepTravel) noexcept
{
    if (!(span > 0.0)) return {};
    const double proportion = std::clamp(oldMidpoint / span, 1e-12, 0.5);
    const double exponent = std::log(0.5) / std::log(proportion);
    return limitFirstIncrement(span, interval, exponent, span * 1e-12, limit);
}

// Freeze Time already has logarithmic travel; preserve its curve type and
// increase its scale only until the INF-to-first-step travel is acceptable.
inline SmoothCurve makeOffsetLog(double span, double interval,
                                double oldMidpoint, double limit = maximumStepTravel) noexcept
{
    if (!(span > 0.0)) return {};
    const double middle = std::clamp(oldMidpoint, span * 0.000001,
                                    span * 0.499999);
    const double preferred = middle * middle / (span - 2.0 * middle);
    return limitFirstIncrement(span, interval, 0.0, preferred, limit);
}

struct DisplayCurve
{
    SmoothCurve travel;
    double minimum = 0.0;
    double maximum = 1.0;
    bool reverse = false;
    bool bipolar = false;
    bool bipolarLinear = false;

    double toPosition(double value) const noexcept
    {
        value = std::clamp(value, minimum, maximum);
        if (bipolarLinear)
            return value < 0.0 ? 0.5 + 0.5 * value / -minimum
                               : 0.5 + 0.5 * value / maximum;
        if (bipolar)
            return 0.5 + 0.5 * std::copysign(travel.position(std::abs(value)), value);
        return reverse ? 1.0 - travel.position(maximum - value)
                       : travel.position(value - minimum);
    }

    double fromPosition(double proportion) const noexcept
    {
        proportion = std::clamp(proportion, 0.0, 1.0);
        if (bipolarLinear)
            return proportion < 0.5 ? minimum * (1.0 - 2.0 * proportion)
                                    : maximum * (2.0 * proportion - 1.0);
        if (bipolar)
        {
            const double signedPosition = 2.0 * proportion - 1.0;
            return std::copysign(travel.distance(std::abs(signedPosition)), signedPosition);
        }
        return reverse ? maximum - travel.distance(1.0 - proportion)
                       : minimum + travel.distance(proportion);
    }
};
}
