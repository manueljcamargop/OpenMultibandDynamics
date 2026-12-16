#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include "PedagogicalLookAndFeel.h"

namespace OpenMultibandUI
{

/**
 * @brief Draws the vector Don - Key AUDIO vertical-bar wing mark in Classic Rack Hardware colors
 *        (#e07a3f left wing, #f2c572 center transition, #e8ecf0 right wing).
 */
inline void drawClassicDonKeyLogo(juce::Graphics& g, juce::Rectangle<float> bounds, bool withWordmark = true)
{
    const float size = juce::jmin(bounds.getWidth(), bounds.getHeight());
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();

    const float wingsH = withWordmark ? size * 0.64f : size * 0.86f;
    const float wingsW = size * 0.78f;
    const float wx = cx - wingsW * 0.5f;
    const float wy = withWordmark ? (cy - size * 0.46f) : (cy - wingsH * 0.5f);

    // 14 vertical equalizer bars forming the iconic Don - Key V-wings
    struct BarSpec { float topNorm; float botNorm; };
    static constexpr std::array<BarSpec, 14> kBars = {{
        { 0.10f, 0.44f },
        { 0.00f, 0.62f },
        { 0.06f, 0.80f },
        { 0.22f, 1.00f },
        { 0.42f, 1.00f },
        { 0.60f, 1.00f },
        { 0.74f, 1.00f },
        { 0.74f, 1.00f },
        { 0.60f, 1.00f },
        { 0.42f, 1.00f },
        { 0.22f, 1.00f },
        { 0.06f, 0.80f },
        { 0.00f, 0.62f },
        { 0.10f, 0.44f }
    }};

    const float step = wingsW / static_cast<float>(kBars.size());
    const float barW = juce::jmax(1.4f, step * 0.62f);

    for (size_t i = 0; i < kBars.size(); ++i)
    {
        const float x = wx + (static_cast<float>(i) + 0.19f) * step;
        const float y0 = wy + kBars[i].topNorm * wingsH;
        const float y1 = wy + kBars[i].botNorm * wingsH;

        // Color progression: #e07a3f -> #f2c572 -> #e8ecf0
        juce::Colour barCol;
        if (i <= 3)
            barCol = Colors::knobIndicatorAccent;
        else if (i <= 5)
            barCol = Colors::knobIndicatorAccent.interpolatedWith(Colors::vuBgLight, static_cast<float>(i - 3) / 3.0f);
        else if (i <= 7)
            barCol = Colors::vuBgLight;
        else if (i <= 9)
            barCol = Colors::vuBgLight.interpolatedWith(Colors::knobIndicatorMain, static_cast<float>(i - 7) / 3.0f);
        else
            barCol = Colors::knobIndicatorMain;

        g.setColour(barCol);
        g.fillRoundedRectangle(x, y0, barW, juce::jmax(2.0f, y1 - y0), barW * 0.35f);
    }

    if (withWordmark)
    {
        const float textTop = wy + wingsH + size * 0.04f;
        g.setColour(Colors::textPrimary);
        g.setFont(headingFont(juce::jmax(7.0f, size * 0.17f)));
        g.drawText("Don - Key",
                   juce::Rectangle<float>(bounds.getX(), textTop, bounds.getWidth(), size * 0.18f),
                   juce::Justification::centred, false);

        g.setColour(Colors::vuBgLight);
        g.setFont(technicalFont(juce::jmax(5.5f, size * 0.11f)));
        g.drawText("AUDIO",
                   juce::Rectangle<float>(bounds.getX(), textTop + size * 0.16f, bounds.getWidth(), size * 0.14f),
                   juce::Justification::centred, false);
    }
}

/**
 * @brief Clickable Classic Rack Hardware brand mark (wings in #e07a3f, #f2c572, #e8ecf0).
 */
class LogoButton : public juce::Button
{
public:
    LogoButton() : juce::Button("Logo")
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setTooltip("Don - Key Audio — Credits");
    }

    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted,
                     bool /*shouldDrawButtonAsDown*/) override
    {
        g.saveState();
        if (shouldDrawButtonAsHighlighted)
            g.setOpacity(1.0f);
        else
            g.setOpacity(0.95f);

        drawClassicDonKeyLogo(g, getLocalBounds().toFloat(), true);
        g.restoreState();
    }
};

/**
 * @brief Modal overlay displaying Don - Key Audio branding, credits, and license details
 *        in Classic Rack Hardware aesthetics.
 */
class CreditsOverlay : public juce::Component
{
public:
    CreditsOverlay()
    {
        setWantsKeyboardFocus(true);

        closeButton.setButtonText("CLOSE");
        closeButton.setColour(juce::TextButton::textColourOffId, Colors::textPrimary);
        closeButton.onClick = [this]() { dismiss(); };
        addAndMakeVisible(closeButton);
    }

    void show()
    {
        setVisible(true);
        toFront(true);
        grabKeyboardFocus();
        repaint();
    }

    void dismiss()
    {
        setVisible(false);
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey)
        {
            dismiss();
            return true;
        }
        return false;
    }

    void mouseUp(const juce::MouseEvent& event) override
    {
        if (!cardBounds.contains(event.getPosition()))
            dismiss();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(Colors::bgCanvas.withAlpha(0.84f));

        const auto card = cardBounds.toFloat();

        // Outer brushed Pultec steel card
        juce::ColourGradient chassisGrad(Colors::chassisHighlight, card.getX(), card.getY(),
                                         Colors::chassisDarkEdge,  card.getX(), card.getBottom(), false);
        chassisGrad.addColour(0.45, Colors::chassisPrimary);
        g.setGradientFill(chassisGrad);
        g.fillRoundedRectangle(card, 8.0f);

        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(card, 8.0f, 1.2f);

        // 4 corner rack screws on credits card
        const float screwOff = 14.0f;
        drawRackScrew(g, card.getX() + screwOff,     card.getY() + screwOff, 5.2f);
        drawRackScrew(g, card.getRight() - screwOff, card.getY() + screwOff, 5.2f);
        drawRackScrew(g, card.getX() + screwOff,     card.getBottom() - screwOff, 5.2f);
        drawRackScrew(g, card.getRight() - screwOff, card.getBottom() - screwOff, 5.2f);

        // Recessed plaque inside modal (#16202a -> #11161d)
        const auto plaque = cardBounds.reduced(26, 22).withTrimmedBottom(42).toFloat();
        juce::ColourGradient plaqueGrad(Colors::panelInset, plaque.getX(), plaque.getY(),
                                        Colors::readoutBg,  plaque.getX(), plaque.getBottom(), false);
        g.setGradientFill(plaqueGrad);
        g.fillRoundedRectangle(plaque, 6.0f);

        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(plaque, 6.0f, 1.0f);

        // Gradient trim fillet (#e07a3f -> #f2c572) along top of plaque
        {
            juce::ColourGradient trimGrad(Colors::knobIndicatorAccent, plaque.getX() + 8.0f, plaque.getY(),
                                          Colors::vuBgLight,           plaque.getRight() - 8.0f, plaque.getY(), false);
            g.setGradientFill(trimGrad);
            g.fillRoundedRectangle(plaque.getX() + 1.0f, plaque.getY() + 1.0f,
                                   plaque.getWidth() - 2.0f, 3.0f, 1.5f);
        }

        auto content = plaque.reduced(20.0f, 16.0f).toNearestInt();

        // Classic wing logo
        auto logoArea = content.removeFromTop(98);
        drawClassicDonKeyLogo(g, logoArea.toFloat(), true);

        content.removeFromTop(8);

        // Plugin name (#e8ecf0) & Author (#b0beca)
        g.setColour(Colors::textPrimary);
        g.setFont(headingFont(18.0f));
        g.drawText("Don - Key Multi Comp", content.removeFromTop(24), juce::Justification::centred);

        g.setColour(Colors::textSecondary);
        g.setFont(uiFont(12.5f, true));
        g.drawText("By Manuel Camargo", content.removeFromTop(18), juce::Justification::centred);

        content.removeFromTop(10);

        g.setColour(Colors::vuBgLight);
        g.setFont(technicalFont(10.0f));
        g.drawText("DON - KEY AUDIO  |  CLASSIC RACK HARDWARE  |  V1.0.0",
                   content.removeFromTop(18), juce::Justification::centred);

        content.removeFromTop(10);

        struct CreditRow
        {
            const char* role;
            const char* detail;
        };

        const std::array<CreditRow, 5> rows = {{
            { "AUTHOR & DSP",   "Manuel J. Camargo P. (manueljcamargop)" },
            { "BRAND",          "Don - Key Audio  |  OpenAudioEducation" },
            { "DSP ENGINE",     "5-Band LR4 Phase-Coherent + Windowed Dynamics" },
            { "FRAMEWORK",      "JUCE 8 & Steinberg VST3 SDK (C++17)" },
            { "LICENSE",        "GNU General Public License v3.0 (GPLv3)" }
        }};

        for (const auto& r : rows)
        {
            auto rowArea = content.removeFromTop(22);
            auto roleArea = rowArea.removeFromLeft(128);

            g.setColour(Colors::knobIndicatorAccent);
            g.setFont(technicalFont(9.8f));
            g.drawText(r.role, roleArea, juce::Justification::centredRight);

            rowArea.removeFromLeft(14);
            g.setColour(Colors::textPrimary);
            g.setFont(uiFont(11.8f));
            g.drawText(r.detail, rowArea, juce::Justification::centredLeft);
        }
    }

    void resized() override
    {
        const int w = juce::jmin(560, getWidth() - 40);
        const int h = juce::jmin(430, getHeight() - 40);
        cardBounds = getLocalBounds().withSizeKeepingCentre(w, h);
        auto btnArea = cardBounds.reduced(26, 18).removeFromBottom(30);
        closeButton.setBounds(btnArea.withSizeKeepingCentre(114, 30));
    }

private:
    juce::Rectangle<int> cardBounds;
    juce::TextButton closeButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CreditsOverlay)
};

} // namespace OpenMultibandUI
