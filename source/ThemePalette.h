#pragma once
#include <JuceHeader.h>
#include <array>
#include <cstdint>
#include <optional>
#include <charconv>
#include <cmath>

// The SV-Sampler component-palette engine, with Afterglow-specific semantic roles.
// Complete theme values, independent of APVTS, DAW project and sound preset state.
namespace afterglowTheme
{
enum Role : std::size_t { background, panel, inset, border, text, value, track, knob,
    accent, indicator, controls, active, sync, power, bipolar, negative,
    headerFill, headerBorder, activeFill, menuBackground, menuHighlight,
    comboBackground, browserBackground, gridBackground, gateBackground, gridLine,
    targetRow, targetKnob, learnOutline, learnArmed, learnBadge, learnBadgeBorder,
    information, effectAccent, mainPanelBackground, sequencerPanelBackground,
    sequencer1, sequencer2, sequencer3, envelopeInput, envelopeTrace, count };
struct RoleInfo { const char* key; const char* title; std::uint32_t factory; };
inline const std::array<RoleInfo, count> roles {{
    {"background", "Window background", 0xff1b2026},
    {"panel", "Theme editor panels", 0xff24292f},
    {"inset", "Theme editor inset / menus", 0xff171b20},
    {"border", "Theme editor outlines", 0xff41454c},
    {"text", "Control labels", 0xff8d949e},
    {"value", "Values / header text", juce::Colour(0xff8d949e).brighter(0.18f).getARGB()},
    {"track", "Knob tracks / panel outlines", 0xff343940},
    {"knob", "Knob bodies", 0xff2b3036},
    {"accent", "Header / preset accent", 0xff72b9a9},
    {"indicator", "Knob indicators / version", 0xffd2b84f},
    {"controls", "Sequencer controls / targets", 0xff65cbb9},
    {"active", "Radio / active LEDs", 0xffffad42},
    {"sync", "Sync indicators", 0xff55c96b},
    {"power", "Power indicator", 0xff82d16a},
    {"bipolar", "Bipolar indicator", 0xffd96b72},
    {"negative", "Negative polarity indicator", 0xff8f68cf},
    {"headerFill", "Button background", 0xff242a30},
    {"headerBorder", "Button / LED outlines", 0xff59616a},
    {"activeFill", "Active button background", 0xff47432c},
    {"menuBackground", "Menu / preset field background", 0xff14181d},
    {"menuHighlight", "Menu selection", 0xff2a3037},
    {"comboBackground", "Dropdown background", 0xff19151f},
    {"browserBackground", "Preset browser background", 0xff11151a},
    {"gridBackground", "Sequencer / target background", 0xff10151a},
    {"gateBackground", "Gate cell background", 0xff111820},
    {"gridLine", "Sequencer grid lines", 0xff3b4650},
    {"targetRow", "Inactive target row", 0xff171c21},
    {"targetKnob", "Target depth knob body", 0xff090c0f},
    {"learnOutline", "MIDI Learn outlines", 0xff69bfff},
    {"learnArmed", "MIDI Learn armed", 0xffffd46a},
    {"learnBadge", "MIDI Learn badge", 0xff316b9f},
    {"learnBadgeBorder", "MIDI Learn badge outline", 0xffa8d8ff},
    {"information", "Information strip / fallback logo", 0xffd3d3d3},
    {"effectAccent", "Mode accent / popup borders", 0xff1479b8},
    {"mainPanelBackground", "Main control panel backgrounds", 0xff171b20},
    {"sequencerPanelBackground", "Sequencer panel backgrounds", 0xff171b20},
    {"sequencer1", "Sequencer 1", 0xff65cbb9},
    {"sequencer2", "Sequencer 2", 0xff8d9de0},
    {"sequencer3", "Sequencer 3", 0xffdb82af},
    {"envelopeInput", "Envelope detector input", 0xff929ba8},
    {"envelopeTrace", "Envelope follower / targets", 0xffb5d887}
}};
inline constexpr int defaultModeDarkening = 25;
struct Palette
{
    std::array<std::uint32_t, count> colours {};
    std::optional<double> themePercent; // Missing legacy positions use the 50% factory value.
    bool hideBar = false; // Visual theme preference, not a sound/DAW parameter.
    int modeBottomDarkening = defaultModeDarkening;
    std::uint32_t& operator[](std::size_t i) noexcept { return colours[i]; }
    const std::uint32_t& operator[](std::size_t i) const noexcept { return colours[i]; }
};
inline Palette factoryPalette() noexcept
{
    Palette p{};
    for (std::size_t i=0; i<count; ++i) p[i]=roles[i].factory;
    return p;
}
constexpr std::uint32_t opaque(std::uint32_t c) noexcept { return c | 0xff000000u; }
inline juce::Colour colour(const Palette& p, Role r) { return juce::Colour(p[r]); }
// Preserve the exact engine hue at the top; only the lower endpoint is
// adjustable. 0% is the original solid mode colour, 100% is black.
inline juce::Colour modeGradientBottom(juce::Colour modeColour, const Palette& p)
{
    return modeColour.interpolatedWith(juce::Colour(0xff000000),
        static_cast<float>(juce::jlimit(0, 100, p.modeBottomDarkening)) * 0.01f);
}

// Explicit role selection for new components. Existing shared drawing code
// can resolve its documented factory inks through this adapter. Unchanged
// roles keep the original shades and alpha, including disabled states.
inline juce::Colour resolve(const Palette& p, Role r, juce::Colour factory)
{
    return p[r] == roles[r].factory ? factory : colour(p,r).withAlpha(factory.getAlpha());
}
inline juce::Colour mapColour(const Palette& p, juce::Colour factory)
{
    const auto rgb=opaque(factory.getARGB());
    for (std::size_t i=0; i<count; ++i)
        if (rgb==roles[i].factory) return resolve(p,static_cast<Role>(i),factory);
    switch(rgb)
    {
        case 0xff25292e: case 0xff555b63: return resolve(p,track,factory);
        case 0xff202328: case 0xff24282e: return resolve(p,knob,factory);
        case 0xff596069: case 0xff69717b: case 0xff41474e: return resolve(p,headerBorder,factory);
        case 0xff282c31: return resolve(p,headerFill,factory);
        case 0xffb5bac0: return resolve(p,value,factory);
        case 0xffff9363: return resolve(p,active,factory);
        case 0xff101419: return resolve(p,gridBackground,factory);
        case 0xff17201b: return resolve(p,inset,factory);
        default: return factory;
    }
}
inline Role sequencerRole(int bank) noexcept
{ return static_cast<Role>(static_cast<std::size_t>(sequencer1) + static_cast<std::size_t>(juce::jlimit(0, 2, bank))); }
// GUI-owned provider; the underlying theme is shared across Afterglow instances.
struct PaletteProvider
{
    virtual ~PaletteProvider() = default;
    virtual const Palette& getThemePalette() const noexcept = 0;
};
inline const Palette& getPalette(const juce::LookAndFeel& look)
{
    if (const auto* provider=dynamic_cast<const PaletteProvider*>(&look)) return provider->getThemePalette();
    static const Palette defaults=factoryPalette(); // only integral colour values
    return defaults;
}
inline juce::Colour ink(const juce::LookAndFeel& look, juce::Colour factory)
{ return mapColour(getPalette(look),factory); }
inline juce::Colour ink(juce::Component& component, juce::Colour factory)
{ return ink(component.getLookAndFeel(),factory); }
inline juce::Colour ink(juce::TreeViewItem& item, juce::Colour factory)
{ if (auto* view=item.getOwnerView()) return ink(*view,factory); return factory; }

// Complete current XML on save; missing roles in older themes use factory colours.
inline bool writeTheme(const juce::File& target,const Palette& palette,
                       const juce::File* activeAssociation=nullptr)
{
    if (target.getParentDirectory().createDirectory().failed()) return false;
    juce::XmlElement xml("ComponentTheme");
    for(std::size_t i=0;i<count;++i) xml.setAttribute(roles[i].key,juce::Colour(palette[i]).toString());
    xml.setAttribute("hideBar",palette.hideBar ? 1 : 0);
    xml.setAttribute("modeBottomDarkening",juce::jlimit(0,100,palette.modeBottomDarkening));
    xml.setAttribute("themePercent", palette.themePercent.value_or(50.0));
    // Named files remain independent; only the private snapshot stores its association.
    if (activeAssociation != nullptr && *activeAssociation != juce::File{})
        xml.setAttribute("associatedThemePath", activeAssociation->getFullPathName());
    const juce::TemporaryFile temp(target);
    return temp.getFile().replaceWithText(xml.toString()) && temp.overwriteTargetFileWithTemporary();
}
inline bool readTheme(const juce::File& source,Palette& result,
                      juce::File* activeAssociation=nullptr)
{
    if(!source.existsAsFile() || source.getSize()>65536) return false;
    const auto xml=juce::XmlDocument::parse(source);
    if(!xml || !xml->hasTagName("ComponentTheme")) return false;
    auto next=factoryPalette();
    next.themePercent=50.0; // A full load never inherits fields from another theme.
    bool found=false;
    for(std::size_t i=0;i<count;++i)
    {
        if (!xml->hasAttribute(roles[i].key)) continue;
        found=true;
        const auto s=xml->getStringAttribute(roles[i].key);
        if(s.length()!=8 || !s.containsOnly("0123456789abcdefABCDEF")) return false;
        next[i]=opaque(juce::Colour::fromString(s).getARGB());
    }
    if (!found) return false;
    if (xml->hasAttribute("hideBar"))
    {
        const auto hidden=xml->getStringAttribute("hideBar");
        if (hidden!="0" && hidden!="1") return false;
        next.hideBar=(hidden=="1");
    }
    if (xml->hasAttribute("modeBottomDarkening"))
    {
        const auto amount=xml->getStringAttribute("modeBottomDarkening");
        if (amount.length()<1 || amount.length()>3 || !amount.containsOnly("0123456789")) return false;
        const auto percent=amount.getIntValue();
        if (percent<0 || percent>100) return false;
        next.modeBottomDarkening=percent;
    }
    if (xml->hasAttribute("themePercent"))
    {
        const auto text=xml->getStringAttribute("themePercent");
        const auto* begin=text.toRawUTF8();
        const auto* end=begin+text.getNumBytesAsUTF8();
        double value=0.0;
        const auto parsed=std::from_chars(begin,end,value);
        if (parsed.ec!=std::errc{} || parsed.ptr!=end || !std::isfinite(value) || value<0.0 || value>100.0) return false;
        next.themePercent=value;
    }
    if (activeAssociation != nullptr)
    {
        *activeAssociation=juce::File{};
        const auto path=xml->getStringAttribute("associatedThemePath");
        if (path.isNotEmpty() && juce::File::isAbsolutePath(path))
        {
            const juce::File candidate(path);
            if (candidate.hasFileExtension(".xml") && candidate.existsAsFile()
                && candidate != source && candidate != source.getSiblingFile("Theme.xml"))
                *activeAssociation=candidate;
        }
    }
    result=next; return true;
}
}
