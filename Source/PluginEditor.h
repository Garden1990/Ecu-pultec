#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <map>

struct UiThemeColors
{
    juce::Colour bgTop;
    juce::Colour bgBottom;
    juce::Colour topBar;
    juce::Colour subBar;
    juce::Colour panelBg;
    juce::Colour screenBg;
    juce::Colour gridLine;
    juce::Colour titleAccent;
    juce::Colour lowAccent;
    juce::Colour highAccent;
    juce::Colour midAccent;
    juce::Colour filterAccent;
    juce::Colour masterAccent;
    juce::Colour curveLine;
    juce::Colour postSpecFill;
};

class VintageKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float rotaryStartAngle,
                           const float rotaryEndAngle, juce::Slider& slider) override;
};

class PultecLilacProAudioProcessorEditor : public juce::AudioProcessorEditor,
                                           private juce::Timer
{
public:
    PultecLilacProAudioProcessorEditor (PultecLilacProAudioProcessor&);
    ~PultecLilacProAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent& event) override;
    void mouseEnter (const juce::MouseEvent& event) override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseWheelMove (const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
    bool keyPressed (const juce::KeyPress& key) override;

private:
    void timerCallback() override;
    void applyTheme (int themeIdx);
    UiThemeColors getThemePalette (int themeIdx) const;
    void setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& name,
                    const juce::String& helpText, double defaultVal, juce::Colour accent);
    void setupCombo (juce::ComboBox& box, const juce::StringArray& items, const juce::String& helpText);
    void registerHelp (juce::Component* comp, const juce::String& text);
    void updateHelpBarForComponent (juce::Component* comp);
    juce::String getLiveValueReadout (juce::Component* comp) const;
    void populatePresetsMenu();
    void promptSaveUserPreset();
    std::vector<juce::String> getLockedParameterIDs() const;

    PultecLilacProAudioProcessor& audioProcessor;
    VintageKnobLookAndFeel vintageLNF;
    UiThemeColors currentTheme;

    juce::ToggleButton bypassBtn { "BYPASS" };
    juce::ComboBox presetCategoryBox, presetItemBox;
    juce::TextButton savePresetBtn { "Guardar" };
    juce::TextButton resetAllBtn { "Reset" };
    juce::TextButton slotABtn { "A" }, slotBBtn { "B" }, copyABBtn { "A > B" };
    juce::TextButton undoBtn { "Undo" }, redoBtn { "Redo" };
    juce::ComboBox smartTargetBox, smartTimeBox;
    juce::TextButton smartAssistBtn { "SMART ASSIST" };

    juce::ComboBox phaseModeBox, stereoModeBox, soloBandBox, themeBox;
    juce::ToggleButton showPreSpectrumBtn { "Espectro Pre/Post" };

    juce::Slider hpfFreqSlider, lpfFreqSlider;
    juce::Label hpfFreqLabel, lpfFreqLabel;
    juce::ComboBox hpfSlopeBox, lpfSlopeBox;

    juce::Slider inputSlider, outputSlider, tubeDriveSlider, toleranceSlider, mixSlider;
    juce::Label inputLabel, outputLabel, tubeDriveLabel, toleranceLabel, mixLabel;
    juce::ToggleButton lockOutputBtn { "Bloquear Out/Mix" };
    juce::ToggleButton gainMatchBtn { "GAIN MATCH" };
    juce::ComboBox analogModeBox, oversamplingBox, headroomBox;

    juce::ToggleButton lowActiveBtn { "ON" };
    juce::ComboBox lowFreqBox;
    juce::Slider lowBoostSlider, lowAttenSlider;
    juce::Label lowBoostLabel, lowAttenLabel;

    juce::ToggleButton highActiveBtn { "ON" };
    juce::ComboBox highFreqBox, highAttenSelBox;
    juce::Slider highBoostSlider, highBandwidthSlider, highAttenSlider;
    juce::Label highBoostLabel, highBandwidthLabel, highAttenLabel;

    juce::ToggleButton meqActiveBtn { "MEQ-5 MEDIOS ON" };
    juce::ComboBox meqLowFreqBox, meqDipFreqBox, meqHighFreqBox;
    juce::Slider meqLowSlider, meqDipSlider, meqHighSlider;
    juce::Label meqLowLabel, meqDipLabel, meqHighLabel;

    juce::Label helpBarLabel;
    std::map<juce::Component*, juce::String> helpTexts;
    juce::Component* hoveredComponent = nullptr;
    std::unique_ptr<juce::ResizableCornerComponent> resizerCorner;
    juce::ComponentBoundsConstrainer boundsConstrainer;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<ButtonAtt> bypassAtt, gainMatchAtt, lowActiveAtt, highActiveAtt, meqActiveAtt;
    std::unique_ptr<SliderAtt> hpfFreqAtt, lpfFreqAtt;
    std::unique_ptr<ComboAtt> hpfSlopeAtt, lpfSlopeAtt;
    std::unique_ptr<SliderAtt> inputAtt, outputAtt, tubeAtt, tolAtt, mixAtt;
    std::unique_ptr<SliderAtt> lowBoostAtt, lowAttenAtt, highBoostAtt, highBwAtt, highAttenAtt;
    std::unique_ptr<SliderAtt> meqLowAtt, meqDipAtt, meqHighAtt;
    std::unique_ptr<ComboAtt> lowFreqAtt, highFreqAtt, highAttenSelAtt, meqLowFreqAtt, meqDipFreqAtt, meqHighFreqAtt;
    std::unique_ptr<ComboAtt> phaseAtt, stereoAtt, soloAtt, analogModeAtt, osAtt, headroomAtt;

    float currentInDb = -60.0f;
    float currentOutDb = -60.0f;
    float currentInPeakDb = -60.0f;
    float currentOutPeakDb = -60.0f;
    float currentInLufs = -60.0f;
    float currentOutLufs = -60.0f;
    bool inClipped = false;
    bool outClipped = false;
    juce::Array<juce::File> cachedUserFiles;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PultecLilacProAudioProcessorEditor)
};
