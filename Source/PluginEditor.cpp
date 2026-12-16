#include "PluginEditor.h"

OpenMultibandDynamicsEditor::OpenMultibandDynamicsEditor(OpenMultibandDynamicsProcessor& p)
    : AudioProcessorEditor(&p),
      processor(p),
      multibandDisplay(p),
      transferCurveDisplay(p),
      bandControlPanel(p)
{
    setLookAndFeel(&lookAndFeel);

    // Brand Logo (vector wings in #e07a3f, #f2c572, #e8ecf0) + Recessed Title Plaque
    logoButton.onClick = [this]() { creditsOverlay.show(); };
    addAndMakeVisible(logoButton);

    titleLabel.setText("Don - Key Multi Comp", juce::dontSendNotification);
    titleLabel.setFont(OpenMultibandUI::headingFont(15.0f));
    titleLabel.setColour(juce::Label::textColourId, OpenMultibandUI::Colors::textPrimary);
    titleLabel.setJustificationType(juce::Justification::bottomLeft);
    addAndMakeVisible(titleLabel);

    authorLabel.setText("By Manuel Camargo", juce::dontSendNotification);
    authorLabel.setFont(OpenMultibandUI::uiFont(11.0f, true));
    authorLabel.setColour(juce::Label::textColourId, OpenMultibandUI::Colors::textSecondary);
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

    // Global Toggles (dark hardware switches with integrated LEDs)
    autoSpeedBtn.setColour(juce::ToggleButton::tickColourId, OpenMultibandUI::Colors::knobIndicatorAccent);
    editAllRelBtn.setColour(juce::ToggleButton::tickColourId, OpenMultibandUI::Colors::vuBgLight);
    meteringBtn.setColour(juce::ToggleButton::tickColourId, OpenMultibandUI::Colors::ledPowerOn);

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

    // Mix Knob (recessed #11161d readout)
    mixSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    mixSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 22);
    mixSlider.setColour(juce::Slider::textBoxTextColourId, OpenMultibandUI::Colors::textPrimary);
    mixSlider.setColour(juce::Slider::textBoxBackgroundColourId, OpenMultibandUI::Colors::readoutBg);
    mixSlider.setColour(juce::Slider::textBoxOutlineColourId, OpenMultibandUI::Colors::borderDivider);
    addAndMakeVisible(mixSlider);

    mixLabel.setText("MIX", juce::dontSendNotification);
    mixLabel.setFont(OpenMultibandUI::technicalFont(10.5f));
    mixLabel.setColour(juce::Label::textColourId, OpenMultibandUI::Colors::textPrimary);
    mixLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(mixLabel);
    mixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mix", mixSlider);

    // Credits Button
    creditsBtn.setButtonText("CREDITS");
    creditsBtn.setColour(juce::TextButton::textColourOffId, OpenMultibandUI::Colors::vuBgLight);
    creditsBtn.setTooltip("Show Don - Key Audio credits and license");
    creditsBtn.onClick = [this]() { creditsOverlay.show(); };
    addAndMakeVisible(creditsBtn);

    // Main Panels
    multibandDisplay.onBandSelected = [this](int band) { selectBand(band); };
    addAndMakeVisible(multibandDisplay);
    addAndMakeVisible(transferCurveDisplay);
    addAndMakeVisible(bandControlPanel);
    addChildComponent(creditsOverlay);

    setSize(1180, 670);
    setResizable(true, true);
    setResizeLimits(980, 560, 1600, 1000);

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
    // 1. Outer rack canvas (--bg-canvas #121212)
    g.fillAll(OpenMultibandUI::Colors::bgCanvas);

    // 2. Classic Pultec Blue Rack Faceplate (#4d7496 -> #3b5d7a -> #1e3244)
    const auto plate = getLocalBounds().toFloat().reduced(3.0f);
    {
        juce::ColourGradient chassisGrad(OpenMultibandUI::Colors::chassisHighlight, plate.getX(), plate.getY(),
                                         OpenMultibandUI::Colors::chassisDarkEdge,  plate.getX(), plate.getBottom(), false);
        chassisGrad.addColour(0.38, OpenMultibandUI::Colors::chassisPrimary);
        g.setGradientFill(chassisGrad);
        g.fillRoundedRectangle(plate, 6.0f);
    }

    // 3. Subtle horizontal metallic brushed grain (white at 3%) clipped to plate
    {
        g.saveState();
        juce::Path clip;
        clip.addRoundedRectangle(plate, 6.0f);
        g.reduceClipRegion(clip);

        g.setColour(juce::Colours::white.withAlpha(0.03f));
        for (int y = static_cast<int>(plate.getY()); y < static_cast<int>(plate.getBottom()); y += 2)
            g.drawHorizontalLine(y, plate.getX(), plate.getRight());

        // Top highlight bevel & bottom dark edge
        g.setColour(juce::Colours::white.withAlpha(0.22f));
        g.drawHorizontalLine(static_cast<int>(plate.getY()) + 1, plate.getX() + 4.0f, plate.getRight() - 4.0f);

        g.setColour(OpenMultibandUI::Colors::chassisDarkEdge);
        g.drawHorizontalLine(static_cast<int>(plate.getBottom()) - 1, plate.getX() + 4.0f, plate.getRight() - 4.0f);
        g.restoreState();
    }

    // Thin perimeter frame
    g.setColour(OpenMultibandUI::Colors::borderDivider);
    g.drawRoundedRectangle(plate, 6.0f, 1.0f);

    // Subtle header divider line
    const int headerBottom = 74;
    g.setColour(OpenMultibandUI::Colors::chassisDarkEdge.withAlpha(0.65f));
    g.drawHorizontalLine(headerBottom, plate.getX() + 18.0f, plate.getRight() - 18.0f);
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawHorizontalLine(headerBottom + 1, plate.getX() + 18.0f, plate.getRight() - 18.0f);

    // 4. Recessed Title Plaque (#16202a -> #11161d, --border-divider, #e07a3f -> #f2c572 fillet)
    if (!plaqueBounds.isEmpty())
    {
        const auto plaque = plaqueBounds.toFloat();
        juce::ColourGradient plaqueGrad(OpenMultibandUI::Colors::panelInset, plaque.getX(), plaque.getY(),
                                        OpenMultibandUI::Colors::readoutBg,  plaque.getX(), plaque.getBottom(), false);
        g.setGradientFill(plaqueGrad);
        g.fillRoundedRectangle(plaque, 5.0f);

        g.setColour(OpenMultibandUI::Colors::borderDivider);
        g.drawRoundedRectangle(plaque, 5.0f, 1.0f);

        juce::ColourGradient filletGrad(OpenMultibandUI::Colors::knobIndicatorAccent, plaque.getX() + 4.0f, plaque.getY(),
                                        OpenMultibandUI::Colors::vuBgLight,           plaque.getRight() - 4.0f, plaque.getY(), false);
        g.setGradientFill(filletGrad);
        g.fillRoundedRectangle(plaque.getX() + 1.0f, plaque.getY() + 1.0f,
                               plaque.getWidth() - 2.0f, 2.5f, 1.5f);
    }

    // 5. Pilot Power LED (#ff4d36 with subtle radial glow)
    {
        const float lx = pilotLedPos.x;
        const float ly = pilotLedPos.y;
        juce::ColourGradient glow(OpenMultibandUI::Colors::ledPowerOn.withAlpha(0.50f), lx, ly,
                                  OpenMultibandUI::Colors::ledPowerOn.withAlpha(0.0f),  lx + 11.0f, ly + 11.0f, true);
        g.setGradientFill(glow);
        g.fillEllipse(lx - 11.0f, ly - 11.0f, 22.0f, 22.0f);

        // Chrome/dark bezel
        g.setColour(OpenMultibandUI::Colors::panelInset);
        g.fillEllipse(lx - 5.2f, ly - 5.2f, 10.4f, 10.4f);
        g.setColour(OpenMultibandUI::Colors::ledPowerOn);
        g.fillEllipse(lx - 3.6f, ly - 3.6f, 7.2f, 7.2f);
        g.setColour(juce::Colours::white.withAlpha(0.65f));
        g.fillEllipse(lx - 1.8f, ly - 2.0f, 2.2f, 2.2f);
    }

    // 6. 4 Rack Screws in the corners
    const float screwMargin = 14.0f;
    OpenMultibandUI::drawRackScrew(g, plate.getX() + screwMargin,     plate.getY() + screwMargin);
    OpenMultibandUI::drawRackScrew(g, plate.getRight() - screwMargin, plate.getY() + screwMargin);
    OpenMultibandUI::drawRackScrew(g, plate.getX() + screwMargin,     plate.getBottom() - screwMargin);
    OpenMultibandUI::drawRackScrew(g, plate.getRight() - screwMargin, plate.getBottom() - screwMargin);
}

void OpenMultibandDynamicsEditor::resized()
{
    // Header inside rack chassis (leaving room for corner rack screws)
    auto header = getLocalBounds().removeFromTop(72).reduced(28, 10);
    const float s = juce::jmin(1.0f, static_cast<float>(header.getWidth()) / 1080.0f);
    auto sw = [s](int px) { return juce::roundToInt(static_cast<float>(px) * s); };

    // Left: Vector wings Logo + Recessed Nameplate + Pilot LED + Preset selector
    const int logoDim = sw(46);
    logoButton.setBounds(header.removeFromLeft(sw(48)).withSizeKeepingCentre(logoDim, logoDim));
    header.removeFromLeft(sw(8));

    const int plaqueW = sw(182);
    plaqueBounds = header.removeFromLeft(plaqueW).withSizeKeepingCentre(plaqueW, 46);
    auto plaqueInner = plaqueBounds.reduced(10, 5);
    titleLabel.setBounds(plaqueInner.removeFromTop(20));
    authorLabel.setBounds(plaqueInner);

    auto ledArea = header.removeFromLeft(sw(22));
    pilotLedPos = ledArea.getCentre().toFloat();

    header.removeFromLeft(sw(4));
    const int presetW = sw(164);
    presetBox.setBounds(header.removeFromLeft(presetW).withSizeKeepingCentre(presetW, 32));

    // Right: Proportional hardware switches, range selectors, Mix, Credits
    auto rightControls = header;
    const int creditsW = sw(82);
    creditsBtn.setBounds(rightControls.removeFromRight(creditsW).withSizeKeepingCentre(creditsW, 32));
    rightControls.removeFromRight(sw(6));
    mixSlider.setBounds(rightControls.removeFromRight(sw(90)));
    mixLabel.setBounds(rightControls.removeFromRight(sw(28)));
    rightControls.removeFromRight(sw(6));
    const int rhW = sw(70);
    rangeHighBox.setBounds(rightControls.removeFromRight(rhW).withSizeKeepingCentre(rhW, 32));
    rightControls.removeFromRight(sw(4));
    const int rlW = sw(76);
    rangeLowBox.setBounds(rightControls.removeFromRight(rlW).withSizeKeepingCentre(rlW, 32));
    rightControls.removeFromRight(sw(6));
    const int metW = sw(90);
    meteringBtn.setBounds(rightControls.removeFromRight(metW).withSizeKeepingCentre(metW, 32));
    rightControls.removeFromRight(sw(4));
    const int editW = sw(106);
    editAllRelBtn.setBounds(rightControls.removeFromRight(editW).withSizeKeepingCentre(editW, 32));
    rightControls.removeFromRight(sw(4));
    const int autoW = sw(98);
    autoSpeedBtn.setBounds(rightControls.removeFromRight(autoW).withSizeKeepingCentre(autoW, 32));

    // Main Body below header divider (keeping space for bottom rack screws)
    auto body = getLocalBounds().withTrimmedTop(76).reduced(22, 16);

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
