#include "PluginEditor.h"

OpenMultibandDynamicsEditor::OpenMultibandDynamicsEditor(OpenMultibandDynamicsProcessor& p)
    : AudioProcessorEditor(&p),
      processor(p),
      multibandDisplay(p),
      transferCurveDisplay(p),
      bandControlPanel(p)
{
    setLookAndFeel(&lookAndFeel);

    // Brand & Title (Don - Key Audio)
    titleLabel.setText("DON - KEY  A U D I O   |   OpenMultibandDynamics",
                       juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions("Montserrat", 14.5f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, OpenMultibandUI::Colors::textPrimary);
    addAndMakeVisible(titleLabel);

    // Presets
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem(processor.getProgramName(i), i + 1);
    presetBox.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]()
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            processor.setCurrentProgram(idx);
        repaint();
    };
    addAndMakeVisible(presetBox);

    auto& apvts = processor.getAPVTS();

    // Global Toggles
    autoSpeedBtn.setColour(juce::ToggleButton::tickColourId, OpenMultibandUI::Colors::accentOrange);
    editAllRelBtn.setColour(juce::ToggleButton::tickColourId, OpenMultibandUI::Colors::accentCyan);
    meteringBtn.setColour(juce::ToggleButton::tickColourId, OpenMultibandUI::Colors::boostGreen);

    addAndMakeVisible(autoSpeedBtn);
    addAndMakeVisible(editAllRelBtn);
    addAndMakeVisible(meteringBtn);

    autoSpeedAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "auto_speed", autoSpeedBtn);
    editAllRelAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "edit_all_relative", editAllRelBtn);
    meteringAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "metering_on", meteringBtn);

    // Metering Range Combos
    rangeLowBox.addItemList({ "-120 dB", "-80 dB", "-48 dB", "-24 dB", "-12 dB" }, 1);
    rangeHighBox.addItemList({ "+12 dB", "0 dB", "-12 dB", "-24 dB", "-48 dB" }, 1);
    addAndMakeVisible(rangeLowBox);
    addAndMakeVisible(rangeHighBox);
    rangeLowAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "meter_range_low", rangeLowBox);
    rangeHighAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "meter_range_high", rangeHighBox);

    // Mix Knob
    mixSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    mixSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 18);
    mixSlider.setColour(juce::Slider::textBoxTextColourId, OpenMultibandUI::Colors::textPrimary);
    mixSlider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(mixSlider);
    mixLabel.setText("Mix", juce::dontSendNotification);
    mixLabel.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    mixLabel.setColour(juce::Label::textColourId, OpenMultibandUI::Colors::textMuted);
    addAndMakeVisible(mixLabel);
    mixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mix", mixSlider);

    // Main Panels
    multibandDisplay.onBandSelected = [this](int band) { selectBand(band); };
    addAndMakeVisible(multibandDisplay);
    addAndMakeVisible(transferCurveDisplay);
    addAndMakeVisible(bandControlPanel);

    setSize(940, 620);
    setResizable(true, true);
    setResizeLimits(800, 540, 1400, 900);

    startTimerHz(30);
}

OpenMultibandDynamicsEditor::~OpenMultibandDynamicsEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void OpenMultibandDynamicsEditor::selectBand(int band)
{
    multibandDisplay.setSelectedBand(band);
    transferCurveDisplay.setSelectedBand(band);
    bandControlPanel.setSelectedBand(band);
}

void OpenMultibandDynamicsEditor::timerCallback()
{
    multibandDisplay.repaint();
    transferCurveDisplay.repaint();
}

void OpenMultibandDynamicsEditor::paint(juce::Graphics& g)
{
    g.fillAll(OpenMultibandUI::Colors::bgMain);
}

void OpenMultibandDynamicsEditor::resized()
{
    auto area = getLocalBounds().reduced(10);

    // Top Bar (44px)
    auto topBar = area.removeFromTop(44);
    titleLabel.setBounds(topBar.removeFromLeft(360));
    presetBox.setBounds(topBar.removeFromLeft(180).reduced(4, 8));

    auto rightControls = topBar;
    mixLabel.setBounds(rightControls.removeFromRight(28));
    mixSlider.setBounds(rightControls.removeFromRight(92));
    rangeHighBox.setBounds(rightControls.removeFromRight(76).reduced(2, 8));
    rangeLowBox.setBounds(rightControls.removeFromRight(80).reduced(2, 8));
    meteringBtn.setBounds(rightControls.removeFromRight(68).reduced(2, 8));
    editAllRelBtn.setBounds(rightControls.removeFromRight(80).reduced(2, 8));
    autoSpeedBtn.setBounds(rightControls.removeFromRight(82).reduced(2, 8));

    area.removeFromTop(8);

    // Global 5-Band Display (top 48%)
    const int displayHeight = static_cast<int>(area.getHeight() * 0.48f);
    multibandDisplay.setBounds(area.removeFromTop(displayHeight));

    area.removeFromTop(8);

    // Bottom Section: Transfer Curve (42%) + Band Controls (58%)
    const int curveWidth = static_cast<int>(area.getWidth() * 0.42f);
    transferCurveDisplay.setBounds(area.removeFromLeft(curveWidth));
    area.removeFromLeft(8);
    bandControlPanel.setBounds(area);
}
