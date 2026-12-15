#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <array>
#include "BinaryData.h"
#include "PedagogicalLookAndFeel.h"

namespace OpenMultibandUI
{

/**
 * @brief Loads `assets/don-key-audio-logo.png` and keys out its dark backdrop
 *        into smooth alpha transparency so the flat 2D mark integrates seamlessly
 *        without boxes, borders, or recoloring of the equalizer bars.
 */
inline juce::Image loadIntegratedBrandLogo()
{
    auto raw = juce::ImageCache::getFromMemory(BinaryData::donkeyaudiologo_png,
                                               BinaryData::donkeyaudiologo_pngSize);
    if (!raw.isValid())
        return {};

    auto img = raw.convertedToFormat(juce::Image::ARGB);
    img.duplicateIfShared();

    juce::Image::BitmapData data(img, juce::Image::BitmapData::readWrite);
    for (int y = 0; y < img.getHeight(); ++y)
    {
        for (int x = 0; x < img.getWidth(); ++x)
        {
            auto px = data.getPixelColour(x, y);
            const uint8_t peak = std::max({ px.getRed(), px.getGreen(), px.getBlue() });

            if (peak <= 24)
            {
                data.setPixelColour(x, y, juce::Colours::transparentBlack);
            }
            else if (peak < 48)
            {
                const float alpha = static_cast<float>(peak - 24) / 24.0f;
                data.setPixelColour(x, y, px.withAlpha(alpha));
            }
        }
    }

    return img;
}

/**
 * @brief Flat 2D clickable brand mark with integrated background and no borders/boxes.
 */
class LogoButton : public juce::Button
{
public:
    LogoButton()
        : juce::Button("Logo"),
          logo(loadIntegratedBrandLogo())
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setTooltip("Don - Key Audio — Credits");
    }

    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted,
                     bool /*shouldDrawButtonAsDown*/) override
    {
        if (!logo.isValid())
            return;

        auto bounds = getLocalBounds().toFloat();
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.setOpacity(shouldDrawButtonAsHighlighted ? 1.0f : 0.94f);
        g.drawImage(logo, bounds, juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    }

private:
    juce::Image logo;
};

/**
 * @brief Modal overlay displaying Don - Key Audio branding, credits, and license details.
 */
class CreditsOverlay : public juce::Component
{
public:
    CreditsOverlay()
        : logo(loadIntegratedBrandLogo())
    {
        setWantsKeyboardFocus(true);

        closeButton.setButtonText("CLOSE");
        closeButton.setColour(juce::TextButton::buttonColourId, Colors::bgCard);
        closeButton.setColour(juce::TextButton::buttonOnColourId, Colors::accentCyan);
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
        // Dimmed backdrop
        g.fillAll(juce::Colour(0xD407090E));

        const auto card = cardBounds.toFloat();
        g.setColour(Colors::bgMain);
        g.fillRoundedRectangle(card, 8.0f);

        // Deep #0D1017 header strip inside modal
        {
            juce::Path headerClip;
            headerClip.addRoundedRectangle(card.getX(), card.getY(), card.getWidth(), 184.0f, 8.0f);
            g.saveState();
            g.reduceClipRegion(headerClip);
            g.setColour(Colors::bgHeader);
            g.fillRect(card.getX(), card.getY(), card.getWidth(), 184.0f);
            g.restoreState();
        }

        // 1px border around card and header divider (#2B3548)
        g.setColour(Colors::border);
        g.drawRoundedRectangle(card, 8.0f, 1.0f);
        g.drawHorizontalLine(cardBounds.getY() + 184, card.getX(), card.getRight());

        auto content = cardBounds.reduced(24, 18);

        // Flat 2D logo (no box or border around it)
        const int logoSize = 112;
        auto logoArea = content.removeFromTop(logoSize);
        if (logo.isValid())
        {
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(logo, logoArea.toFloat(),
                        juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
        }

        content.removeFromTop(6);

        // Product Title (Montserrat Bold #F1F5F9)
        g.setColour(Colors::textPrimary);
        g.setFont(headingFont(18.0f));
        g.drawText("Don - Key Multi Comp", content.removeFromTop(24), juce::Justification::centred);

        // Author line (Inter SemiBold #F97316)
        g.setColour(Colors::accentOrange);
        g.setFont(uiFont(12.5f, true));
        g.drawText("By Manuel Camargo", content.removeFromTop(18), juce::Justification::centred);

        content.removeFromTop(16);

        // Technical subtitle (#38BDF8)
        g.setColour(Colors::accentCyan);
        g.setFont(technicalFont(10.5f));
        g.drawText("DON - KEY AUDIO  |  SUITE VST / AU  |  V1.0.0",
                   content.removeFromTop(18), juce::Justification::centred);

        content.removeFromTop(12);

        // Credit rows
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
            auto rowArea = content.removeFromTop(23);
            auto roleArea = rowArea.removeFromLeft(128);

            g.setColour(Colors::accentCyan);
            g.setFont(technicalFont(10.0f));
            g.drawText(r.role, roleArea, juce::Justification::centredRight);

            rowArea.removeFromLeft(14);
            g.setColour(Colors::textPrimary);
            g.setFont(uiFont(12.0f));
            g.drawText(r.detail, rowArea, juce::Justification::centredLeft);
        }
    }

    void resized() override
    {
        cardBounds = getLocalBounds().withSizeKeepingCentre(530, 420);
        auto btnArea = cardBounds.reduced(24, 18).removeFromBottom(28);
        closeButton.setBounds(btnArea.withSizeKeepingCentre(108, 28));
    }

private:
    juce::Image logo;
    juce::Rectangle<int> cardBounds;
    juce::TextButton closeButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CreditsOverlay)
};

} // namespace OpenMultibandUI
