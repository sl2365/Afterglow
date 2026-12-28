#pragma once

#include <JuceHeader.h>
#include <charconv>
#include <cmath>
#include <map>
#include <set>

namespace dca::presetState
{
inline bool number(const juce::var& raw, double& value)
{
    const auto text = raw.toString().trim();
    const auto* begin = text.toRawUTF8();
    const auto* end = begin + text.getNumBytesAsUTF8();
    const auto parsed = std::from_chars(begin, end, value);
    return parsed.ec == std::errc{} && parsed.ptr == end && std::isfinite(value);
}

// Only called by preset/host state restoration, never the audio callback.
// The factory tree is captured once, before any instance state is restored.
template <typename TargetLimit, typename IsTarget, typename TargetId>
juce::Result complete(juce::ValueTree& incoming, const juce::ValueTree& factory,
                      juce::AudioProcessorValueTreeState& parameters,
                      int currentSchema, int bankCount, int slots, int sine,
                      TargetLimit targetLimit, IsTarget isTarget, TargetId targetId,
                      const juce::Identifier& zoomProperty, bool hostState)
{
    double version = 0;
    if (!incoming.hasType(factory.getType())
        || (incoming.hasProperty("schemaVersion")
            && incoming.getProperty("schemaVersion").toString().trim().isNotEmpty()
            && (!number(incoming.getProperty("schemaVersion"), version)
                || version < 0 || version > currentSchema || std::floor(version) != version)))
        return juce::Result::fail("Invalid or unsupported preset/state schema.");

    const int schema = static_cast<int>(version);
    const int declaredTargetLimit = targetLimit(schema);
    // Pre-schema and unverified legacy catalogues can still restore stable
    // parameter IDs. Their numeric target indices cannot safely be guessed.
    const bool knownCatalogue = declaredTargetLimit >= 0;
    const int maxTarget = knownCatalogue ? declaredTargetLimit : targetLimit(currentSchema);
    if (maxTarget < 0)
        return juce::Result::fail("Invalid current sequencer target catalogue.");

    auto next = factory.createCopy();
    std::map<juce::String, juce::ValueTree> fields;
    for (int i = 0; i < next.getNumChildren(); ++i)
    {
        auto field = next.getChild(i);
        if (field.hasType("PARAM"))
            fields.emplace(field.getProperty("id").toString(), field);
    }

    std::set<juce::String> seen;
    for (int i = 0; i < incoming.getNumChildren(); ++i)
    {
        const auto source = incoming.getChild(i);
        if (!source.hasType("PARAM")) continue;
        const auto id = source.getProperty("id").toString();
        if (id.isEmpty()) return juce::Result::fail("A preset parameter has no ID.");
        const auto field = fields.find(id);
        if (field == fields.end()) continue; // Obsolete parameter, not part of this product's current layout.
        if (!seen.insert(id).second)
            return juce::Result::fail("Duplicate preset parameter: " + id);

        // A missing PARAM child, missing value attribute, or blank value
        // keeps the immutable factory value rather than the live instance value.
        if (!source.hasProperty("value") || source.getProperty("value").toString().trim().isEmpty())
            continue;
        if (isTarget(id) && !knownCatalogue)
            continue;

        double value = 0;
        if (!number(source.getProperty("value"), value))
            return juce::Result::fail("Invalid preset parameter value: " + id);

        if (isTarget(id))
        {
            if (value < 0 || value > maxTarget || std::floor(value) != value)
                return juce::Result::fail("Invalid sequencer target choice: " + id);
        }

        auto* parameter = parameters.getParameter(id);
        if (parameter == nullptr)
            return juce::Result::fail("Missing current parameter: " + id);

        const auto& range = parameter->getNormalisableRange();
        // Finite values from older, wider ranges adapt to current bounds.
        // In-range actual (not normalised) values are retained exactly.
        if (value < range.start || value > range.end)
            field->second.setProperty("value",
                value < range.start ? range.start : range.end, nullptr);
        else
            field->second.setProperty("value", source.getProperty("value"), nullptr);
    }

    if (seen.empty() && !knownCatalogue)
        return juce::Result::fail("No recognised preset parameters.");

    // Before exclusive ownership, duplicate assignments could be legitimate.
    // Keep the earliest bank/slot for old schemas; current-schema duplicates
    // indicate a conflicting state and must still be rejected.
    std::set<int> owners;
    for (int bank = 0; bank < bankCount; ++bank)
        for (int slot = 0; slot < slots; ++slot)
        {
            const auto field = fields.find(targetId(slot, bank));
            double value = 0;
            if (field == fields.end() || !number(field->second.getProperty("value"), value)
                || value < 0 || value > maxTarget || std::floor(value) != value)
                return juce::Result::fail("Invalid completed sequencer target.");
            const int choice = static_cast<int>(value);
            if (choice != 0 && !owners.insert(choice).second)
            {
                if (schema == currentSchema)
                    return juce::Result::fail("Duplicate sequencer target assignment.");
                field->second.setProperty("value", 0, nullptr);
            }
        }

    for (int bank = 0; bank < bankCount; ++bank)
    {
        const auto key = "waveform" + juce::String(bank + 1);
        double wave = sine;
        if (incoming.hasProperty(key) && incoming.getProperty(key).toString().trim().isNotEmpty()
            && (!number(incoming.getProperty(key), wave)
                || std::floor(wave) != wave || wave < -1 || wave > 13))
            return juce::Result::fail("Invalid saved sequencer waveform.");
        next.setProperty(key, static_cast<int>(wave), nullptr);
    }
    next.setProperty("schemaVersion", currentSchema, nullptr);

    if (hostState)
    {
        // Only DAW state may carry these instance-specific values.
        for (const auto& key : { juce::Identifier("currentPresetPath"), zoomProperty })
            if (incoming.hasProperty(key))
                next.setProperty(key, incoming.getProperty(key), nullptr);

        const auto mappings = incoming.getChildWithName("MidiLearnMappings");
        if (mappings.isValid())
            next.appendChild(mappings.createCopy(), nullptr);
    }

    incoming = next;
    return juce::Result::ok();
}
}
