#pragma once
#include "ThemePalette.h"

namespace afterglowTheme
{
inline float artworkOpacity(float themePercent) noexcept
{
    return 1.0f - juce::jlimit(0.0f, 100.0f, themePercent) * 0.01f;
}

// The same fixed expanded-editor coordinate range is used for both panels.
// Paint one opaque gradient as the base, then fade the artwork over it.
// A missing/invalid image leaves the gradient visible at every knob position.
inline void paintSurround(juce::Graphics& g, juce::Rectangle<float> area,
                          float globalY, int designWidth, int expandedDesignHeight,
                          const juce::Image& artwork, float themePercent, const Palette& palette,
                          juce::Colour modeColour)
{
    g.setGradientFill(juce::ColourGradient(
        modeColour, 0.0f, 52.0f - globalY,
        modeGradientBottom(modeColour, palette), 0.0f,
        static_cast<float>(expandedDesignHeight - 8) - globalY, false));
    g.fillRoundedRectangle(area, 12.0f);

    const auto opacity = artworkOpacity(themePercent);
    if (opacity <= 0.0f || !artwork.isValid()) return;

    juce::Graphics::ScopedSaveState state(g);
    juce::Path clip;
    clip.addRoundedRectangle(area, 12.0f);
    g.reduceClipRegion(clip);
    g.setOpacity(opacity);
    g.drawImage(artwork, juce::roundToInt(area.getX()),
                juce::roundToInt(52.0f - globalY), designWidth - 16,
                expandedDesignHeight - 8 - 52,
                0, 0, artwork.getWidth(), artwork.getHeight());
}

inline void paintColourBar(juce::Graphics& g, juce::Rectangle<float> strip, const Palette& palette,
                           juce::Colour modeColour)
{
    if (palette.hideBar) return;

    g.setColour(modeColour);
    g.fillRoundedRectangle(strip, 3.5f);
    // No outline: the bar should naturally merge with the matching gradient top.
}
}
