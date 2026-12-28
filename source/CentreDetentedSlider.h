#pragma once

#include <JuceHeader.h>
#include "CentreDetent.h"
#include <algorithm>
#include <functional>

namespace dca
{
class CentreDetentedSlider final : public juce::Slider
{
public:
    std::function<bool()> onSavedStateReset;
    std::function<void()> onInitReset;
    // Call after the attachment has installed its exact parameter range.
    // Explicit internal centres (e.g. 50 for a signed 0-100 MIX) use
    // setCentreDetent instead. Unipolar controls do not get a detent.
    void configureBipolarDetent()
    {
        const auto& range = getNormalisableRange();
        if (range.start < 0.0 && range.end > 0.0)
            setCentreDetent(0.0);
        else if (centreDetentEnabled)
        {
            centreDetentEnabled = false;
            getProperties().set("hasCentreDetent", false);
            repaint();
        }
    }

    void setCentreDetent(double value)
    {
        const auto& range = getNormalisableRange();
        const double tolerance = (range.end - range.start) * centreDetent::positionEpsilon;
        centreDetentEnabled = value > range.start && value < range.end
            && std::abs(range.snapToLegalValue(value) - value) <= tolerance;
        centreDetentValue = value;
        getProperties().set("hasCentreDetent", centreDetentEnabled);
        getProperties().set("centreDetentValue", value);
        repaint();
    }

    double snapValue(double attemptedValue, DragMode dragMode) override
    {
        // JUCE also calls snapValue for typed values, with notDragging.
        // Enable snapping for that mode only within a real wheel event.
        if (!centreDetentEnabled || (dragMode == notDragging && !wheelGesture))
            return attemptedValue;

        const auto& range = getNormalisableRange();
        const auto interaction = wheelGesture ? centreDetent::Interaction::wheel
            : fineDrag ? centreDetent::Interaction::fineDrag
                       : centreDetent::Interaction::drag;
        return centreDetent::snap(
            attemptedValue, centreDetentValue,
            range.convertTo0to1(getValue()),
            range.convertTo0to1(std::clamp(attemptedValue, range.start, range.end)),
            range.convertTo0to1(centreDetentValue), interaction);
    }
    void mouseDown(const juce::MouseEvent& event) override
    {
        middleResetGesture = event.mods.isMiddleButtonDown();
        if (middleResetGesture)
        {
            if (isEnabled() && onInitReset != nullptr)
                onInitReset();
            return;
        }
        // Latch precision for the gesture: changing the native drag
        // sensitivity halfway through an absolute drag would jump the value.
        if (normalDragSensitivity > 0)
            setMouseDragSensitivity(normalDragSensitivity);
        normalDragSensitivity = 0;
        fineDrag = event.mods.isLeftButtonDown() && event.mods.isShiftDown();
        if (fineDrag)
        {
            normalDragSensitivity = getMouseDragSensitivity();
            setMouseDragSensitivity(normalDragSensitivity * 5);
        }
        juce::Slider::mouseDown(event);
    }
    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (! middleResetGesture)
            juce::Slider::mouseDrag(event);
    }
    void mouseUp(const juce::MouseEvent& event) override
    {
        if (middleResetGesture)
        {
            middleResetGesture = false;
            return;
        }
        juce::Slider::mouseUp(event);
        fineDrag = false;
        if (normalDragSensitivity > 0)
        {
            setMouseDragSensitivity(normalDragSensitivity);
            normalDragSensitivity = 0;
        }
    }
    void mouseWheelMove(const juce::MouseEvent& event,
                        const juce::MouseWheelDetails& wheel) override
    {
        // Keep JUCE's native parameter gestures, range mapping and minimum
        // discrete increment; scale only the wheel movement.
        auto adjusted = wheel;
        if (event.mods.isShiftDown())
        {
            adjusted.deltaX *= 0.2f;
            adjusted.deltaY *= 0.2f;
        }
        // Commit pending typed text before scoping the wheel-only detent.
        // The native wheel keeps its legal steps and begin/end host gestures.
        if (centreDetentEnabled && isEnabled() && !event.mods.isAnyMouseButtonDown()
            && (adjusted.deltaX != 0.0f || adjusted.deltaY != 0.0f))
            hideTextBox(false);
        const juce::ScopedValueSetter<bool> wheelScope(wheelGesture, true);
        juce::Slider::mouseWheelMove(event, adjusted);
    }
    void mouseDoubleClick(const juce::MouseEvent& event) override
    {
        if (!event.mods.isLeftButtonDown() || middleResetGesture || event.mods.isMiddleButtonDown() || event.mods.isRightButtonDown())
            return;
        if (onSavedStateReset != nullptr)
        {
            if (onSavedStateReset())
                return;
            if (onInitReset != nullptr)
            {
                onInitReset();
                return;
            }
        }
        juce::Slider::mouseDoubleClick(event);
    }
private:
    double centreDetentValue = 0.0;
    bool fineDrag = false;
    bool wheelGesture = false;
    bool centreDetentEnabled = false;
    bool middleResetGesture = false;
    int normalDragSensitivity = 0;
};
}
