#pragma once
#include <cstdint>

namespace dca::interfaceState
{
// A single endpoint-inclusive mapping for all action dropdowns. Empty
// lists have no selection. 64-bit arithmetic also handles large lists.
constexpr int ccIndex(int cc, int count) noexcept
{
    if (count <= 0) return -1;
    cc = cc < 0 ? 0 : (cc > 127 ? 127 : cc);
    return static_cast<int>((static_cast<std::int64_t>(cc) * (count - 1) + 63) / 127);
}

// One absolute CC position increment equals one cell. The signed difference
// also preserves the exact net rotation when intermediate messages coalesce.
constexpr int absoluteNudgeDelta(int previous, int current) noexcept
{
    return current - previous;
}

// A circular nudge uses the source cell before the rotation. Reduce the
// signed displacement first so even large position changes are safe.
constexpr int nudgeSourceIndex(int index, int displacement, int count) noexcept
{
    return count > 0 ? (index - displacement % count + count) % count : 0;
}

// Explicitly unlocking at the default must not immediately re-lock. A
// subsequent departure and return restores the lock automatically.
constexpr bool colourLockAfterChange(bool wasLocked, bool previouslyMatched, bool nowMatches) noexcept
{
    return nowMatches && (wasLocked || !previouslyMatched);
}
}
