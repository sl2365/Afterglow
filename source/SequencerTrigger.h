#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstddef>

namespace dca::sequencerTrigger
{
enum class Mode { normal=0, envPlayed, envStep, played, step };
inline constexpr bool isStep(Mode m) noexcept { return m==Mode::step || m==Mode::envStep; }
inline constexpr bool isPlayed(Mode m) noexcept { return m==Mode::played || m==Mode::envPlayed; }
inline constexpr bool usesEnvelope(Mode m) noexcept { return m==Mode::envPlayed || m==Mode::envStep; }

// One phrase starts when the first key is pressed; overlapping notes, including
// a chord arriving over multiple callbacks, never create extra phrase triggers.
struct MidiPhraseTracker
{
    std::array<std::array<bool,128>,16> notes {};
    int held=0;
    void reset() noexcept { *this={}; }
    bool noteOn(int channel,int note) noexcept
    {
        auto& n=notes[static_cast<std::size_t>(channel-1)][static_cast<std::size_t>(note)];
        if(n) return false;
        n=true;
        return held++==0;
    }
    void noteOff(int channel,int note) noexcept
    {
        auto& n=notes[static_cast<std::size_t>(channel-1)][static_cast<std::size_t>(note)];
        if(n){ n=false; --held; }
    }
    void allOff(int channel) noexcept
    {
        for(auto& n:notes[static_cast<std::size_t>(channel-1)])
            if(n){n=false; --held;}
    }
};

// Hysteresis avoids repeated triggers on a signal hovering around 50%.
struct EnvelopeEdges
{
    bool high=false;
    int rises=0;
    void beginBlock() noexcept { rises=0; }
    void observe(float level) noexcept
    {
        if(!high && level>=0.5f){high=true; ++rises;}
        else if(high && level<=0.45f) high=false;
    }
    void reset() noexcept { *this={}; }
};

struct Clock
{
    double freePhase=0.0;
    bool onceRunning=false;
    int mode=-1, direction=-1;
    std::int64_t stepTick=-1;
    double stepElapsed=0.0;
    bool sourceHeld=false;
    void reset() noexcept { *this={}; }
    bool select(Mode m,int d) noexcept
    {
        if(mode==static_cast<int>(m) && direction==d) return false;
        // Normal direction edits retain the free-running phase, as before.
        const bool preserve=mode==static_cast<int>(Mode::normal) && m==Mode::normal;
        const double previous=freePhase;
        reset(); mode=static_cast<int>(m); direction=d;
        if(preserve) freePhase=previous;
        return true;
    }
    void suspend() noexcept
    {
        if(mode==static_cast<int>(Mode::normal)) { onceRunning=false; sourceHeld=false; }
        else reset();
    }
    void advanceSteps(int count) noexcept
    {
        if(count>0){stepTick+=count; stepElapsed=0.0;}
    }
    void constrainStep(int length,int cycle,bool once) noexcept
    {
        if(stepTick<0) return;
        if(once) stepTick=std::min<std::int64_t>(stepTick,length-1);
        else stepTick%=(std::max)(1,cycle);
    }
};
}
