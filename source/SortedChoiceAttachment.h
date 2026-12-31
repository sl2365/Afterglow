#pragma once
#include <JuceHeader.h>

namespace dca
{
// Alphabetical visual order; choice index remains item ID minus one.
class SortedChoiceAttachment final
{
public:
    SortedChoiceAttachment(juce::RangedAudioParameter& parameter, juce::ComboBox& boxToUse, int hiddenId=0, int replacementId=0)
        : box(boxToUse), attachment(parameter, [this, hiddenId, replacementId](float value)
          { const int id=juce::roundToInt(value)+1; box.setSelectedId(id==hiddenId?replacementId:id, juce::dontSendNotification); })
    {
        box.onChange = [this]
        {
            if (const int id = box.getSelectedId(); id > 0)
                attachment.setValueAsCompleteGesture(static_cast<float>(id - 1));
        };
        attachment.sendInitialUpdate();
    }
    ~SortedChoiceAttachment() { box.onChange = nullptr; }
private:
    juce::ComboBox& box;
    juce::ParameterAttachment attachment;
};
}
