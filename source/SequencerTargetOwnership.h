#pragma once

#include <array>
#include <cstddef>

namespace dca::targetOwnership
{
struct Location
{
    int bank = -1, slot = -1;
    constexpr bool assigned() const noexcept { return bank >= 0 && slot >= 0; }
    constexpr bool operator==(const Location& other) const noexcept
    { return bank == other.bank && slot == other.slot; }
};

enum class DropKind { invalid, unchanged, full, add, move };
struct DropPlan
{
    DropKind kind = DropKind::invalid;
    Location source {}, destination {};
};

template <std::size_t Banks, std::size_t Slots, std::size_t Targets>
struct Layout
{
    std::array<std::array<int, Slots>, Banks> choices {};
    using Owners = std::array<Location, Targets + 1>;

    static constexpr bool validChoice(int choice) noexcept
    { return choice > 0 && choice <= static_cast<int>(Targets); }

    Owners owners() const noexcept
    {
        Owners result {};
        for (std::size_t bank = 0; bank < Banks; ++bank)
            for (std::size_t slot = 0; slot < Slots; ++slot)
            {
                const int choice = choices[bank][slot];
                if (!validChoice(choice)) continue;
                auto& owner = result[static_cast<std::size_t>(choice)];
                if (!owner.assigned()) owner = { static_cast<int>(bank), static_cast<int>(slot) };
            }
        return result;
    }

    bool valid() const noexcept
    {
        std::array<bool, Targets + 1> used {};
        for (const auto& bank : choices)
            for (const int choice : bank)
            {
                if (choice == 0) continue;
                if (!validChoice(choice) || used[static_cast<std::size_t>(choice)]) return false;
                used[static_cast<std::size_t>(choice)] = true;
            }
        return true;
    }

    DropPlan plan(int choice, int bank) const noexcept
    {
        if (!validChoice(choice) || bank < 0 || bank >= static_cast<int>(Banks) || !valid()) return {};
        const auto owner = owners()[static_cast<std::size_t>(choice)];
        if (owner.bank == bank) return { DropKind::unchanged, owner, owner };
        for (std::size_t slot = 0; slot < Slots; ++slot)
            if (choices[static_cast<std::size_t>(bank)][slot] == 0)
                return { owner.assigned() ? DropKind::move : DropKind::add,
                         owner, { bank, static_cast<int>(slot) } };
        return { DropKind::full, owner, {} };
    }

    // Other banks retain ownership even when disabled. Zero may occur repeatedly.
    // A replacement bank draws available targets without replacement.
    template <typename NextInt>
    std::array<int, Slots> randomBank(int bank, NextInt nextInt) const
    {
        std::array<int, Slots> result {};
        if (bank < 0 || bank >= static_cast<int>(Banks) || !valid()) return result;
        const auto ownership = owners();
        std::array<int, Targets + 1> pool {};
        int count = 1; // empty slot is always available
        for (int choice = 1; choice <= static_cast<int>(Targets); ++choice)
        {
            const auto owner = ownership[static_cast<std::size_t>(choice)];
            if (!owner.assigned() || owner.bank == bank) pool[static_cast<std::size_t>(count++)] = choice;
        }
        for (auto& choice : result)
        {
            const int index = nextInt(count);
            choice = pool[static_cast<std::size_t>(index)];
            if (index != 0) pool[static_cast<std::size_t>(index)] = pool[static_cast<std::size_t>(--count)];
        }
        return result;
    }
};
}
