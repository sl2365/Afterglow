#pragma once
#include "PluginProcessor.h"
#include "CentreDetentedSlider.h"
#include "AfterglowTimingFamilies.h"
#include "SortedChoiceAttachment.h"
#include "CompactRadioStyle.h"
#include "ComponentThemeEditor.h"
#include <cmath>
#include <functional>

class AfterglowAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                            public juce::DragAndDropContainer,
                                            private juce::Timer,
                                            private juce::ListBoxModel
{
public:
    explicit AfterglowAudioProcessorEditor(AfterglowAudioProcessor&);
    ~AfterglowAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseEnter(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;
private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    class DetentedSlider final : public dca::CentreDetentedSlider
    {
    public:
        void setTimingWheel(juce::RangedAudioParameter* parameter, int selectedFamily)
        {
            timingParameter = selectedFamily > 0 ? parameter : nullptr;
            family = selectedFamily;
        }
        void mouseWheelMove(const juce::MouseEvent& event,
                            const juce::MouseWheelDetails& wheel) override
        {
            if (timingParameter == nullptr)
            {
                dca::CentreDetentedSlider::mouseWheelMove(event, wheel);
                return;
            }
            if (!isEnabled() || event.mods.isAnyMouseButtonDown()) return;
            const float delta = wheel.deltaY != 0.0f ? wheel.deltaY : wheel.deltaX;
            if (std::abs(delta) < 0.0001f) return;
            hideTextBox(false);
            const auto list = afterglow::timing::catalogue(family);
            const auto ordinal = list.nearestOrdinal(getValue());
            const int next = list.at(ordinal + (delta > 0.0f ? 1 : -1));
            if (next == list.at(ordinal)) return;
            timingParameter->beginChangeGesture();
            timingParameter->setValueNotifyingHost(timingParameter->convertTo0to1(static_cast<float>(next)));
            timingParameter->endChangeGesture();
        }
    private:
        juce::RangedAudioParameter* timingParameter = nullptr;
        int family = 0;
    };
    using SequencerSlider = dca::CentreDetentedSlider;

    class SteppedComboBox final : public juce::ComboBox
    {
    public:
        void mouseWheelMove(const juce::MouseEvent&,
                            const juce::MouseWheelDetails& wheel) override
        {
            if (! isEnabled() || getNumItems() <= 0
                || std::abs(wheel.deltaY) < 0.0001f)
                return;
            const int direction = wheel.deltaY > 0.0f ? -1 : 1;
            const auto now = juce::Time::getMillisecondCounter();
            if (direction == lastWheelDirection
                && now - lastWheelTimeMs < 100u)
                return;
            lastWheelDirection = direction;
            lastWheelTimeMs = now;
            const int current = getSelectedItemIndex();
            const int next = current < 0
                ? (direction > 0 ? 0 : getNumItems() - 1)
                : juce::jlimit(0, getNumItems() - 1, current + direction);
            if (next != getSelectedItemIndex())
                setSelectedItemIndex(next, juce::sendNotificationSync);
        }
    private:
        juce::uint32 lastWheelTimeMs = 0;
        int lastWheelDirection = 0;
    };

    class PresetDisplayLabel final : public juce::Label
    {
    public:
        std::function<void(int)> onStep;
        std::function<void()> onShowMenu;

        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseWheelMove(const juce::MouseEvent&,
                            const juce::MouseWheelDetails&) override;

    private:
        juce::uint32 lastWheelTimeMs = 0;
        int lastWheelDirection = 0;
    };

    class PresetListBox final : public juce::ListBox
    {
    public:
        using juce::ListBox::ListBox;
        std::function<bool(int)> onHorizontalStep;

        bool keyPressed(const juce::KeyPress& key) override
        {
            int direction = 0;
            if (key.getKeyCode() == juce::KeyPress::leftKey)
                direction = -1;
            else if (key.getKeyCode() == juce::KeyPress::rightKey)
                direction = 1;

            if (direction != 0 && onHorizontalStep != nullptr
                && onHorizontalStep(direction))
                return true;

            return juce::ListBox::keyPressed(key);
        }
    };

    class ParameterDragLabel final : public juce::Label
    {
    public:
        std::function<juce::String()> parameterIdProvider;
        bool fixedCaptionWidth = false;
        bool dragHandleOnly = false;
        bool dragHandleRight = false;
        void setTargetAppearance(bool assigned, juce::Colour accent);
        void refreshThemeColour();
        void paint(juce::Graphics&) override;
        void mouseDrag(const juce::MouseEvent&) override;

    private:
        bool targetAssigned = false;
        juce::Colour targetAccent { 0xff34d6c6 };
    };

    struct Dial
    {
        DetentedSlider slider;
        ParameterDragLabel label;
        std::unique_ptr<SliderAttachment> attachment;
        juce::String help;
        juce::String parameterId;
    };
    class SequencerPanel;
    class MidiLearnOverlay;
    class LookAndFeel final : public juce::LookAndFeel_V4,
                              public afterglowTheme::PaletteProvider
    {
    public:
        explicit LookAndFeel(bool compactPopupFont = false,
                             bool zoomPopup = false);
        void setThemePalette(const afterglowTheme::Palette& palette);
        const afterglowTheme::Palette& getThemePalette() const noexcept override
        {
            return *componentPalette;
        }
        juce::Label* createSliderTextBox(juce::Slider&) override;
        void drawLabel(juce::Graphics&, juce::Label&) override;
        void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
        void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
        void drawComboBoxTextWhenNothingSelected(juce::Graphics&, juce::ComboBox&, juce::Label&) override;

        juce::Font getPopupMenuFont() override;
        juce::Font getComboBoxFont(juce::ComboBox&) override;
        void drawRotarySlider(juce::Graphics&, int, int, int, int,
                              float, float, float, juce::Slider&) override;
        void drawSequencerRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&);
        void drawSequencerToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool);
        void drawLinearSlider(juce::Graphics&, int, int, int, int,
                              float, float, float,
                              juce::Slider::SliderStyle,
                              juce::Slider&) override;
        void drawToggleButton(juce::Graphics&, juce::ToggleButton&,
                              bool, bool) override;
        void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>&,
                               bool, bool, bool, bool, bool,
                               const juce::String&, const juce::String&,
                               const juce::Drawable*, const juce::Colour*) override;
        void drawPopupMenuSectionHeader(
            juce::Graphics&, const juce::Rectangle<int>&,
            const juce::String&) override;
        void getIdealPopupMenuSectionHeaderSizeWithOptions(
            const juce::String&, int, int&, int&,
            const juce::PopupMenu::Options&) override;
        void drawPopupMenuBackground(juce::Graphics&, int, int) override;
        juce::PopupMenu::Options getOptionsForComboBoxPopupMenu(
            juce::ComboBox&, juce::Label&) override;
        void setPopupBorderColour(juce::Colour colour)
        {
            popupBorderColour = colour;
        }
        void setPopupBorderColourProvider(std::function<juce::Colour()> provider)
        { popupBorderColourProvider = std::move(provider); }
        juce::Colour getPopupBorderColour() const
        { return popupBorderColourProvider ? popupBorderColourProvider() : popupBorderColour; }
    private:
        afterglowTheme::Palette initialPalette
            = afterglowTheme::factoryPalette();
        const afterglowTheme::Palette* componentPalette = &initialPalette;
        juce::Colour popupBorderColour { 0xff1479b8 };
        std::function<juce::Colour()> popupBorderColourProvider;
        bool useCompactPopupFont = false;
        bool useZoomPopup = false;
    };
    class FolderTreeItem;
    AfterglowAudioProcessor& processor;
    LookAndFeel lookAndFeel;
    LookAndFeel zoomLookAndFeel { false, true };
    juce::Component content;
    juce::ToggleButton componentThemeButton;
    std::unique_ptr<afterglowTheme::ComponentThemeEditor>
        componentThemeEditor;
    std::uint64_t observedThemeRevision = 0;
    std::vector<std::unique_ptr<Dial>> dials;
    std::vector<Dial*> modeDials;
    juce::ToggleButton twinTapeCharacterPageButton;
    bool twinTapeHeadPageSelected = true;
    bool cycleSettingsPageSelected = true;
    Dial* leftTimeDial = nullptr;
    Dial* rightTimeDial = nullptr;
    Dial* feedbackDial = nullptr;
    Dial* modulationAmountDial = nullptr;
    static constexpr size_t multiTapCount = 4;
    std::array<Dial*, multiTapCount> tapTimeDials {};
    std::array<Dial*, multiTapCount> tapPanDials {};
    std::array<Dial*, multiTapCount> tapLevelDials {};
    Dial* pitchShiftDial = nullptr;
    Dial* pitchDetuneDial = nullptr;
    Dial* lowCutDial = nullptr;
    Dial* highCutDial = nullptr;
    Dial* mixDial = nullptr;
    Dial* themeDial = nullptr;
    Dial* browserMixDial = nullptr;
    juce::Image logoImage;
    juce::Image backgroundImage;
    juce::ToggleButton logoMenuButton;
    juce::Label versionLabel;
    SteppedComboBox modeBox;
    juce::Label modeLabel;
    std::unique_ptr<juce::ParameterAttachment> modeAttachment;
    SteppedComboBox distortionTypeBox;
    juce::Label distortionTypeLabel;
    std::unique_ptr<juce::ParameterAttachment> distortionTypeAttachment;
    class FreezeGestureButton final : public juce::ToggleButton
    {
    public:
        void setToggleMode(bool toggle)
        {
            if (toggleMode == toggle) return;
            releaseMomentary();
            toggleMode = toggle;
            toggleMouseGesture = false;
            setClickingTogglesState(toggle);
        }
        void mouseDown(const juce::MouseEvent& event) override
        {
            if (!isEnabled() || !event.mods.isLeftButtonDown()) return;
            releaseMomentary();
            momentaryGesture = false;
            toggleMouseGesture = toggleMode;
            if (!toggleMode)
            {
                momentaryGesture = true;
                momentaryHeld = true;
                setToggleState(true, juce::sendNotificationSync);
                return;
            }
            // Toggle on the press; releasing the mouse must never toggle again.
            stateBeforePress = getToggleState();
            setToggleState(!stateBeforePress, juce::sendNotificationSync);
        }
        void mouseDrag(const juce::MouseEvent&) override {}
        void mouseUp(const juce::MouseEvent&) override
        {
            if (momentaryGesture)
            {
                momentaryGesture = false;
                releaseMomentary();
                return;
            }
            toggleMouseGesture = false;
        }
        void cancelPressForTargetDrag()
        {
            // A sequencer target drag must not leave the Freeze setting changed.
            releaseMomentary();
            momentaryGesture = false;
            if (toggleMouseGesture)
            {
                toggleMouseGesture = false;
                setToggleState(stateBeforePress, juce::sendNotificationSync);
            }
        }
        void releaseMomentary()
        {
            if (!momentaryHeld) return;
            momentaryHeld = false;
            setToggleState(false, juce::sendNotificationSync);
        }
        void checkMomentaryRelease()
        {
            if (momentaryHeld && (!isShowing() || !isEnabled()
                || !juce::ModifierKeys::getCurrentModifiersRealtime().isLeftButtonDown()))
                releaseMomentary();
        }
        void visibilityChanged() override
        {
            if (!isVisible()) releaseMomentary();
            juce::ToggleButton::visibilityChanged();
        }
        void enablementChanged() override
        {
            if (!isEnabled()) releaseMomentary();
            juce::ToggleButton::enablementChanged();
        }
    private:
        bool toggleMode = false;
        bool momentaryGesture = false;
        bool toggleMouseGesture = false;
        bool stateBeforePress = false;
        bool momentaryHeld = false;
    };

    FreezeGestureButton freezeButton;
    std::unique_ptr<juce::ParameterAttachment> freezeAttachment;
    juce::ToggleButton freezeModeButton;
    std::unique_ptr<juce::ParameterAttachment> freezeModeAttachment;
    Dial* freezeBufferDial = nullptr;
    Dial* freezeTimeDial = nullptr;
    dca::compactRadio::LedLabelToggle freezeSyncButton;
    std::unique_ptr<juce::ParameterAttachment> freezeSyncAttachment;
    class CircularTextToggle final : public juce::ToggleButton
    {
    public:
        bool hitTest(int x, int y) override
        {
            if (!juce::ToggleButton::hitTest(x, y)) return false;
            const auto centre = getLocalBounds().toFloat().getCentre();
            const float dx = static_cast<float>(x) - centre.x;
            const float dy = static_cast<float>(y) - centre.y;
            const float radius = 0.5f * static_cast<float>(juce::jmin(getWidth(), getHeight()));
            return dx * dx + dy * dy <= radius * radius;
        }
    };
    CircularTextToggle linkButton;
    std::unique_ptr<juce::ParameterAttachment> linkAttachment;
    std::array<std::array<dca::compactRadio::LedLabelToggle, 5>, 2> timingRadioButtons;
    std::array<std::unique_ptr<juce::ParameterAttachment>, 3> timingFamilyAttachments;
    void selectTimingMode(int group, int mode);
    int timingMode(int group) const;
    CircularTextToggle externalDuckButton;
    std::unique_ptr<juce::ParameterAttachment> externalDuckAttachment;
    std::unique_ptr<juce::ParameterAttachment> syncLeftAttachment;
    std::unique_ptr<juce::ParameterAttachment> syncRightAttachment;
    CircularTextToggle pingPongButton;
    std::unique_ptr<juce::ParameterAttachment> pingPongAttachment;
    std::unique_ptr<juce::ParameterAttachment> delayStyleAttachment;
    juce::ToggleButton multiTapButton;
    std::unique_ptr<juce::ParameterAttachment> multiTapAttachment;
    SteppedComboBox multiTimingBox;
    std::unique_ptr<juce::ParameterAttachment> multiTapSyncAttachment;
    std::array<juce::ToggleButton, multiTapCount> tapEnableButtons;
    std::array<std::unique_ptr<juce::ParameterAttachment>, multiTapCount>
        tapEnableAttachments;
    // Match the Template: keep paint bounds for the glow, but accept clicks
    // only inside the visible power circle drawn at ledDiameter.
    class BypassToggle final : public juce::ToggleButton
    {
    public:
        bool hitTest(int x, int y) override
        {
            if (!juce::ToggleButton::hitTest(x, y))
                return false;
            const auto centre = getLocalBounds().toFloat().getCentre();
            const float radius = 0.5f * static_cast<float>(
                getProperties().getWithDefault("ledDiameter", 24.0f));
            const float dx = static_cast<float>(x) - centre.x;
            const float dy = static_cast<float>(y) - centre.y;
            return dx * dx + dy * dy <= radius * radius;
        }
    };
    BypassToggle bypassButton;
    std::unique_ptr<juce::ParameterAttachment> bypassAttachment;
    juce::ToggleButton mixLockButton;
    juce::ToggleButton presetBrowserButton;
    juce::ToggleButton previousPresetButton;
    juce::ToggleButton nextPresetButton;
    PresetDisplayLabel currentPresetLabel;
    juce::TreeView presetFolderTree;
    PresetListBox presetList { "Preset list", this };
    juce::Label presetFolderLabel;
    juce::Label presetListLabel;
    juce::ToggleButton presetSaveButton;
    juce::ToggleButton presetSaveAsButton;
    juce::ToggleButton presetOpenFolderButton;
    DetentedSlider echoOffsetSlider;
    juce::Label echoOffsetLabel;
    std::unique_ptr<SliderAttachment> echoOffsetAttachment;
    juce::ToggleButton randomButton { "!!!" };
    juce::ToggleButton midiLearnButton;
    juce::ToggleButton sequencerButton { "SEQ" };
    juce::ToggleButton sequencerPowerButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
        sequencerPowerAttachment;
    std::array<std::unique_ptr<SequencerPanel>, afterglow::sequencer::bankCount> sequencerPanels;
    SequencerPanel* sequencerPanel = nullptr;
    std::unique_ptr<MidiLearnOverlay> midiLearnOverlay;
    std::unique_ptr<FolderTreeItem> presetFolderRoot;
    std::unique_ptr<juce::FileChooser> presetFileChooser;
    std::unique_ptr<juce::AlertWindow> presetFolderNameWindow;
    std::unique_ptr<juce::AlertWindow> presetOverwriteWindow;
    juce::Array<juce::File> visiblePresetFiles;
    juce::File selectedPresetFolder;
    juce::File currentPresetFile;
    juce::File copiedPresetFile;
    juce::StringArray favouritePresetPaths;
    juce::Label information;
    static constexpr int designWidth = 926;
    static constexpr int collapsedDesignHeight = 276;
    static constexpr int expandedDesignHeight = 530;
    int activeDesignHeight() const noexcept
    {
        return sequencerOpen ? expandedDesignHeight : collapsedDesignHeight;
    }
    Dial* addDial(const char*, const char*, const char*, bool attachToParameter = true);
    bool restoreDialFromSavedState(Dial&);
    void showLogoZoomMenu();
    void setZoomPercent(int);
    void synchroniseLinkedTimeControls();
    void synchroniseDelayStyleFromTimingControls();
    void updateTimeControlState();
    void updateModeControlState();
    void updateContextSensitiveHelp(int selectedMode);
    juce::Colour themeAccent() const;
    juce::Colour colourBarColour() const;
    void refreshComponentTheme();
    void paintPanelSurround(juce::Graphics&, juce::Rectangle<float>,
                            float globalY) const;
    void setPresetBrowserOpen(bool);
    void updatePresetBrowserVisibility();
    void rebuildPresetFolderTree();
    void selectPresetFolder(const juce::File&);
    void selectFavouritePresets();
    void refreshPresetList();
    void updatePresetNavigationDisplay();
    void updateEditorResizeLimits();
    void setSequencerOpen(bool);
    void setMidiLearnMode(bool);
    void storeLowerPanelState();
    void restoreLowerPanelView();
    void updateSequencerTargetHighlights();
    void updateAnimatedParameterDisplays();
    void randomiseDelayParameters();
    bool handlePresetCursorKey(int direction);
    void stepPreset(int direction);
    void showPresetQuickMenu();
    void loadPresetFile(const juce::File&);
    void loadPresetAtBrowserCell(int row, int column);
    void showPresetContextMenu(const juce::File&, juce::Point<int>);
    void showPresetFolderContextMenu(const juce::File&, bool,
                                     juce::Point<int>);
    void copyPreset(const juce::File&);
    void pastePresetIntoFolder(const juce::File&);
    void showCreatePresetFolderDialog(const juce::File&);
    void confirmDeletePreset(const juce::File&);
    void confirmDeletePresetFolder(const juce::File&);
    juce::Array<juce::File> favouritePresetFiles() const;
    juce::Array<juce::File> navigationPresetFiles() const;
    bool isPresetFavourite(const juce::File&) const;
    void togglePresetFavourite(const juce::File&);
    void loadFavouritePresets();
    void saveFavouritePresets() const;
    void saveCurrentPreset();
    void requestPresetSave(const juce::File&, bool saveAs);
    void writePresetFile(const juce::File&, bool saveAs,
                         bool overwriteConfirmed);
    void showPresetSaveAs();
    int getNumRows() override;
    void paintListBoxItem(int, juce::Graphics&, int, int, bool) override;
    void listBoxItemClicked(int, const juce::MouseEvent&) override;
    void returnKeyPressed(int) override;
    void selectedRowsChanged(int) override;
    void setFreezeActiveFromUi(bool active);
    void timerCallback() override;
    void saveInterfaceSettings(bool setZoomDefault = false) const;
    bool closingEditor = false;
    int observedEditorWidth = designWidth;
    int stableSettingsTicks = 0;
    bool settingsDirty = false;
    bool updatingFreezeControls = false;
    bool restoringLockedMix = false;
    double lockedMixValue = 35.0;
    bool presetBrowserOpen = false;
    bool favouritesViewSelected = false;
    bool sequencerOpen = false;
    bool envelopeViewSelected = false;
    int selectedSequencerBank = 0;
    bool midiLearnMode = false;
    bool zoomMenuOpen = false;
    bool zoomTrackingReady = false;
    bool previousPresetKeyDown = false;
    bool nextPresetKeyDown = false;
    int selectedPresetBrowserColumn = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AfterglowAudioProcessorEditor)
};
