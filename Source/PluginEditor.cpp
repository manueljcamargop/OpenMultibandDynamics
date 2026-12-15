#include "PluginEditor.h"

OpenMultibandDynamicsEditor::OpenMultibandDynamicsEditor(OpenMultibandDynamicsProcessor& p)
    : AudioProcessorEditor(&p),
      processor(p),
      multibandDisplay(p),
      transferCurveDisplay(p),
      bandControlPanel(p)
{
    setLookAndFeel(&lookAndFeel);

    // Brand Logo (Flat 2D, no box/border) + 2-Line Header Title
    logoButton.onClick = [this]() { creditsOverlay.show(); };
    addAndMakeVisible(logoButton);

    titleLabel.setText("Don - Key Multi Comp", juce::dontSendNotification);
    titleLabel.setFont(OpenMultibandUI::headingFont(15.5f));
    titleLabel.setColour(juce::Label::textColourId, OpenMultibandUI::Colors::textPrimary);
    titleLabel.setJustificationType(juce::Justification::bottomLeft);
    addAndMakeVisible(titleLabel);

    authorLabel.setText("By Manuel Camargo", juce::dontSendNotification);
    authorLabel.setFont(OpenMultibandUI::uiFont(11.5f, true));
    authorLabel.setColour(juce::Label::textColourId, OpenMultibandUI::Colors::accentOrange);
    authorLabel.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(authorLabel);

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
    mixSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 22);
    mixSlider.setColour(juce::Slider::textBoxTextColourId, OpenMultibandUI::Colors::textPrimary);
    mixSlider.setColour(juce::Slider::textBoxBackgroundColourId, OpenMultibandUI::Colors::bgCard);
    mixSlider.setColour(juce::Slider::textBoxOutlineColourId, OpenMultibandUI::Colors::border);
    addAndMakeVisible(mixSlider);

    mixLabel.setText("MIX", juce::dontSendNotification);
    mixLabel.setFont(OpenMultibandUI::technicalFont(10.5f));
    mixLabel.setColour(juce::Label::textColourId, OpenMultibandUI::Colors::accentCyan);
    mixLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(mixLabel);
    mixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mix", mixSlider);

    // Credits Button
    creditsBtn.setButtonText("CREDITS");
    creditsBtn.setColour(juce::TextButton::buttonColourId, OpenMultibandUI::Colors::bgCard);
    creditsBtn.setColour(juce::TextButton::buttonOnColourId, OpenMultibandUI::Colors::accentCyan);
    creditsBtn.setColour(juce::TextButton::textColourOffId, OpenMultibandUI::Colors::accentCyan);
    creditsBtn.setTooltip("Show Don - Key Audio credits and license");
    creditsBtn.onClick = [this]() { creditsOverlay.show(); };
    addAndMakeVisible(creditsBtn);

    // Main Panels
    multibandDisplay.onBandSelected = [this](int band) { selectBand(band); };
    addAndMakeVisible(multibandDisplay);
    addAndMakeVisible(transferCurveDisplay);
    addAndMakeVisible(bandControlPanel);
    addChildComponent(creditsOverlay);

    setSize(1160, 660);
    setResizable(true, true);
    setResizeLimits(1120, 580, 1480, 940);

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
    // Main body background (#151A24)
    g.fillAll(OpenMultibandUI::Colors::bgMain);

    // Deep header strip (#0D1017) separated by 1px border (#2B3548)
    g.setColour(OpenMultibandUI::Colors::bgHeader);
    g.fillRect(0, 0, getWidth(), 68);

    g.setColour(OpenMultibandUI::Colors::border);
    g.drawHorizontalLine(68, 0.0f, static_cast<float>(getWidth()));
}

void OpenMultibandDynamicsEditor::resized()
{
    // Header area (68px tall, generous negative space matching Opto Comp)
    auto header = getLocalBounds().removeFromTop(68).reduced(16, 10);

    // Left: Flat 2D Logo + 2-line Title/Author + Preset selector
    logoButton.setBounds(header.removeFromLeft(50).withSizeKeepingCentre(48, 48));
    header.removeFromLeft(10);

    auto brandText = header.removeFromLeft(168);
    titleLabel.setBounds(brandText.removeFromTop(25));
    authorLabel.setBounds(brandText);

    header.removeFromLeft(10);
    presetBox.setBounds(header.removeFromLeft(168).withSizeKeepingCentre(168, 32));

    // Right: Uniform 32px Opto-style header buttons, range selectors, Mix, Credits
    auto rightControls = header;
    creditsBtn.setBounds(rightControls.removeFromRight(84).withSizeKeepingCentre(84, 32));
    rightControls.removeFromRight(6);
    mixSlider.setBounds(rightControls.removeFromRight(92));
    mixLabel.setBounds(rightControls.removeFromRight(28));
    rightControls.removeFromRight(6);
    rangeHighBox.setBounds(rightControls.removeFromRight(72).withSizeKeepingCentre(72, 32));
    rightControls.removeFromRight(4);
    rangeLowBox.setBounds(rightControls.removeFromRight(78).withSizeKeepingCentre(78, 32));
    rightControls.removeFromRight(6);
    meteringBtn.setBounds(rightControls.removeFromRight(92).withSizeKeepingCentre(92, 32));
    rightControls.removeFromRight(4);
    editAllRelBtn.setBounds(rightControls.removeFromRight(110).withSizeKeepingCentre(110, 32));
    rightControls.removeFromRight(4);
    autoSpeedBtn.setBounds(rightControls.removeFromRight(100).withSizeKeepingCentre(100, 32));

    // Main Body (#151A24) below the 1px separator
    auto body = getLocalBounds().withTrimmedTop(69).reduced(12, 10);

    // Global 5-Band Display (top 48%)
    const int displayHeight = static_cast<int>(body.getHeight() * 0.48f);
    multibandDisplay.setBounds(body.removeFromTop(displayHeight));

    body.removeFromTop(10);

    // Bottom Section: Transfer Curve (42%) + Band Controls (58%)
    const int curveWidth = static_cast<int>(body.getWidth() * 0.42f);
    transferCurveDisplay.setBounds(body.removeFromLeft(curveWidth));
    body.removeFromLeft(10);
    bandControlPanel.setBounds(body);

    creditsOverlay.setBounds(getLocalBounds());
}
