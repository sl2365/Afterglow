#pragma once
#include <algorithm>
#include <cmath>

namespace dca::knobTravel
{
// Match the existing endpoints and midpoint, but use finite, non-zero
// endpoint slopes instead of a power curve's flat/vertical endpoints.
inline double curvature(double midpointFraction) noexcept
{
    const auto m = std::clamp(midpointFraction, 1.0e-6, 1.0 - 1.0e-6);
    return 2.0 * std::log((1.0 - m) / m);
}
inline double fromPosition(double position, double k) noexcept
{
    const auto p = std::clamp(position, 0.0, 1.0);
    if (p == 0.0 || p == 1.0 || std::abs(k) < 1.0e-8) return p;
    return std::expm1(k * p) / std::expm1(k);
}
inline double toPosition(double fraction, double k) noexcept
{
    const auto v = std::clamp(fraction, 0.0, 1.0);
    if (v == 0.0 || v == 1.0 || std::abs(k) < 1.0e-8) return v;
    return std::log1p(v * std::expm1(k)) / k;
}
}
