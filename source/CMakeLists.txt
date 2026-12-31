cmake_minimum_required(VERSION 3.25)
project(Afterglow VERSION 1.98.10 LANGUAGES C CXX)

set(JUCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../_Tools/JUCE/_9.0.4")
if(NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE 9.0.4 not found at: ${JUCE_DIR}")
endif()
add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")

juce_add_plugin(Afterglow
    VERSION 1.98.10
    COMPANY_NAME "sl23"
    BUNDLE_ID "com.sl23.afterglow"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_AUTO_MANIFEST FALSE
    PLUGIN_MANUFACTURER_CODE sl23
    PLUGIN_CODE afg1
    FORMATS VST3
    VST3_CATEGORIES Fx Delay
    PRODUCT_NAME "Afterglow")

set(ARTWORK_SOURCES "${CMAKE_CURRENT_LIST_DIR}/../Resources/logo.png")
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/../Resources/background.png")
    list(APPEND ARTWORK_SOURCES "${CMAKE_CURRENT_LIST_DIR}/../Resources/background.png")
    target_compile_definitions(Afterglow PRIVATE DCA_HAS_BACKGROUND_PNG=1)
elseif(EXISTS "${CMAKE_CURRENT_LIST_DIR}/../Resources/background.jpg")
    list(APPEND ARTWORK_SOURCES "${CMAKE_CURRENT_LIST_DIR}/../Resources/background.jpg")
    target_compile_definitions(Afterglow PRIVATE DCA_HAS_BACKGROUND_JPG=1)
endif()
juce_add_binary_data(AfterglowResources SOURCES ${ARTWORK_SOURCES})

juce_generate_juce_header(Afterglow)
target_sources(Afterglow PRIVATE
    PluginProcessor.cpp PluginProcessor.h
    PluginEditor.cpp PluginEditor.h MidiLearnIcon.h CompactRadioStyle.h
    AfterglowSequencer.h AfterglowTimingFamilies.h AfterglowWetFreeze.h AfterglowCycleReverse.h ThemePalette.h SharedThemeStore.h ThemeBackdrop.h ComponentThemeEditor.h
    SequencerTargetOwnership.h InterfaceStateLogic.h SortedChoiceAttachment.h
    CentreDetent.h CentreDetentedSlider.h ContinuousKnobTravel.h SmoothKnobTravel.h PresetStateCompatibility.h
    SequencerTrigger.h TemplateEnvelope.h)
target_compile_features(Afterglow PRIVATE cxx_std_17)
target_compile_definitions(Afterglow PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Afterglow PRIVATE juce::juce_audio_utils AfterglowResources
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags
           juce::juce_recommended_lto_flags)
