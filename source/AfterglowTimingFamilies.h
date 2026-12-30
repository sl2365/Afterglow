#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <algorithm>

namespace afterglow::timing
{
// The released 21-note parameter catalogue is immutable. Families are
// projections of those indices, not new parameter ranges or stored values.
enum class Family { all, straight, dotted, triplets };
inline constexpr std::array<int, 21> all { 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20 };
inline constexpr std::array<int, 11> straight { 0,2,5,8,11,14,16,17,18,19,20 };
inline constexpr std::array<int, 5> dotted { 4,7,10,13,15 };
inline constexpr std::array<int, 5> triplets { 1,3,6,9,12 };
struct Catalogue
{
    const int* entries;
    int count;
    int at(int ordinal) const noexcept { return entries[std::clamp(ordinal, 0, count-1)]; }
    int nearestOrdinal(double index) const noexcept
    {
        int best=0;
        for (int i=1;i<count;++i)
            if (std::abs(index-entries[i]) < std::abs(index-entries[best])) best=i;
        return best;
    }
    double toPosition(double index) const noexcept { return static_cast<double>(nearestOrdinal(index))/(count-1); }
    int fromPosition(double position) const noexcept
    { return at(static_cast<int>(std::lround(std::clamp(position,0.0,1.0)*(count-1)))); }
    int nearest(double index) const noexcept { return at(nearestOrdinal(index)); }
};
inline Catalogue catalogue(int family) noexcept
{
    switch (static_cast<Family>(family))
    {
        case Family::straight: return {straight.data(), static_cast<int>(straight.size())};
        case Family::dotted: return {dotted.data(), static_cast<int>(dotted.size())};
        case Family::triplets: return {triplets.data(), static_cast<int>(triplets.size())};
        default: return {all.data(), static_cast<int>(all.size())};
    }
}
}
