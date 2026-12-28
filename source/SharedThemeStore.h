#pragma once
#include "ThemePalette.h"

// One per Afterglow module/installation, not one per processor or project.
// The first processor creates it; after construction only GUI/message-thread
// code reads or changes it. It holds no graphics resources, timers or audio state.
namespace afterglowTheme
{
struct SharedThemeStore
{
    explicit SharedThemeStore(juce::File directory)
        : settings(std::move(directory)), currentFile(settings.getChildFile("ActiveTheme.xml"))
    {
        // Prefer the full last-used theme; otherwise load the explicit default.
        if (!readTheme(currentFile, palette, &association))
            readTheme(settings.getChildFile("Theme.xml"), palette);
        if (!palette.themePercent.has_value()) palette.themePercent=50.0;
        lastWrite=currentFile.getLastModificationTime();
        lastSize=currentFile.getSize();
    }

    Palette palette=factoryPalette();
    juce::File association;
    const juce::File settings;

    std::uint64_t revision() const noexcept { return generation; }

    void changed()
    {
        ++generation;
        dirty=true;
        changedAt=juce::Time::getMillisecondCounter();
    }

    void flush()
    {
        if (!dirty) return;
        if (writeTheme(currentFile, palette, &association))
        {
            dirty=false;
            lastWrite=currentFile.getLastModificationTime();
            lastSize=currentFile.getSize();
        }
        else
            changedAt=juce::Time::getMillisecondCounter(); // let the timer retry later
    }

    // Called by open editors. Share a single debounced write and disk check
    // among all editors; file IO never runs in a DSP or host-state callback.
    void service(bool forcePoll=false)
    {
        const auto now=juce::Time::getMillisecondCounter();
        if (dirty)
        {
            if (now-changedAt>=200u || forcePoll) flush();
            return; // local user edits take priority over external snapshots
        }
        if (!forcePoll && now-lastPoll<1000u) return;
        lastPoll=now;
        const auto modified=currentFile.getLastModificationTime();
        const auto size=currentFile.getSize();
        if (modified==lastWrite && size==lastSize) return;
        // Cross-process hosts pick up the last complete atomic snapshot.
        Palette next;
        juce::File nextFile;
        if (readTheme(currentFile, next, &nextFile))
        {
            palette=next;
            association=nextFile;
            ++generation;
        }
        lastWrite=modified;
        lastSize=size;
    }

private:
    const juce::File currentFile;
    juce::Time lastWrite;
    juce::int64 lastSize=0;
    std::uint64_t generation=0;
    juce::uint32 changedAt=0, lastPoll=0;
    bool dirty=false;
};
}
