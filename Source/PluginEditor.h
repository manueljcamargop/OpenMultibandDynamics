#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/PedagogicalLookAndFeel.h"
#include "UI/MultibandDisplay.h"
#include "UI/TransferCurveDisplay.h"
#include "UI/BandControlPanel.h"

class OpenMultibandDynamicsEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit OpenMultibandDynamicsEditor(OpenMultibandDynamicsProcessor&);
    ~OpenMultibandDynamicsEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void selectBand(int band);

    OpenMultibandDynamicsProcessor& processor;
    OpenMultibandUI::PedagogicalLookAndFeel lookAndFeel;

    // Top bar controls
    juce::Label titleLabel;
    juce::ComboBox presetBox;

    juce::ToggleButton autoSpeedBtn { "Auto Speed" };
    juce::ToggleButton editAllRelBtn { "Edit All Rel" };
    juce::ToggleButton meteringBtn { "Metering" };

    juce::ComboBox rangeLowBox;
    juce::ComboBox rangeHighBox;

    juce::Slider mixSlider;
    juce::Label mixLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoSpeedAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> editAllRelAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> meteringAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rangeLowAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rangeHighAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAtt;

    // Main panels
    OpenMultibandUI::MultibandDisplay multibandDisplay;
    OpenMultibandUI::TransferCurveDisplay transferCurveDisplay;
    OpenMultibandUI::BandControlPanel bandControlPanel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenMultibandDynamicsEditor)
};
