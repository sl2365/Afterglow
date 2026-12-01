#pragma once

#include <JuceHeader.h>
#include <cmath>

namespace dca::compactRadio
{
inline constexpr float diameter = 10.0f;
inline constexpr float optionFontSize = 9.0f;

// A control may keep a larger layout cell for alignment, but only the
// painted LED-to-label span should respond to the mouse.
class LedLabelToggle final : public juce::ToggleButton
{
public:
    explicit LedLabelToggle(const juce::String& text = {})
        : juce::ToggleButton(text)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    bool hitTest(int x, int y) override
    {
        if (! juce::ToggleButton::hitTest(x, y))
            return false;

        const bool compact = static_cast<bool>(
            getProperties().getWithDefault("compactRadioToggle", false));
        const bool sequencer = static_cast<bool>(
            getProperties().getWithDefault("sequencerLabelStyle", false));
        const juce::Font font(compact
            ? juce::FontOptions(optionFontSize, juce::Font::bold)
            : sequencer ? juce::FontOptions(10.5f, juce::Font::bold)
                        : juce::FontOptions(11.0f));
        const float textWidth = juce::GlyphArrangement::getStringWidth(
            font, getButtonText());
        const float fixedCentre = static_cast<float>(
            getProperties().getWithDefault("fixedLedCentreX", -1.0f));
        const float left = fixedCentre >= 0.0f
            ? fixedCentre - diameter * 0.5f
            : (static_cast<float>(getWidth()) - diameter - 5.0f
               - textWidth) * 0.5f;
        const int textX = juce::roundToInt(left + diameter + 5.0f);
        return x >= static_cast<int>(std::floor(left))
            && x < static_cast<int>(std::ceil(
                static_cast<float>(textX) + textWidth));
    }
};
}
