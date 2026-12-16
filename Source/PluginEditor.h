#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/PedagogicalLookAndFeel.h"
#include "UI/MultibandDisplay.h"
#include "UI/TransferCurveDisplay.h"
#include "UI/BandControlPanel.h"
#include "UI/CreditsOverlay.h"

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
    OpenMultibandUI::LogoButton logoButton;
    juce::Label titleLabel;
    juce::Label authorLabel;
    juce::ComboBox presetBox;
    juce::Rectangle<int> plaqueBounds;
    juce::Point<float> pilotLedPos;

    juce::ToggleButton autoSpeedBtn { "AUTO SPEED" };
    juce::ToggleButton editAllRelBtn { "EDIT ALL REL" };
    juce::ToggleButton meteringBtn { "METERING" };

    juce::ComboBox rangeLowBox;
    juce::ComboBox rangeHighBox;

    juce::Slider mixSlider;
    juce::Label mixLabel;
    juce::TextButton creditsBtn { "Credits" };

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
    OpenMultibandUI::CreditsOverlay creditsOverlay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenMultibandDynamicsEditor)
};
