#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include "PedagogicalLookAndFeel.h"
#include <array>
#include <functional>

namespace OpenMultibandUI
{

/**
 * @brief Interactive 5-Band Global Multiband Display.
 *
 * Shows:
 *  - Logarithmic frequency axis (20 Hz - 20 kHz) divided into L, LM, M, HM, H
 *  - Draggable crossover lines (enforcing 1-octave minimum bandwidth)
 *  - Real-time input/output meters per band & color-coded Gain Reduction / Amplification
 *  - Low/High Threshold horizontal markers per band
 *  - Per-band Mute (M), Solo (S), and Bypass (B) toggle buttons
 */
class MultibandDisplay : public juce::Component
{
public:
    std::function<void(int)> onBandSelected;

    explicit MultibandDisplay(OpenMultibandDynamicsProcessor& p)
        : processor(p)
    {
        auto& apvts = processor.getAPVTS();

        for (int b = 0; b < OpenMultibandDynamicsProcessor::kNumBands; ++b)
        {
            auto& ctrl = bandButtons[static_cast<size_t>(b)];
            ctrl.mute.setButtonText("M");
            ctrl.solo.setButtonText("S");
            ctrl.bypass.setButtonText("B");

            ctrl.mute.setColour(juce::ToggleButton::tickColourId, Colors::vuDanger);
            ctrl.solo.setColour(juce::ToggleButton::tickColourId, Colors::vuBgLight);
            ctrl.bypass.setColour(juce::ToggleButton::tickColourId, Colors::knobIndicatorAccent);

            addAndMakeVisible(ctrl.mute);
            addAndMakeVisible(ctrl.solo);
            addAndMakeVisible(ctrl.bypass);

            ctrl.muteAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
                apvts, OpenMultibandDynamicsProcessor::bandParamId(b, "mute"), ctrl.mute);
            ctrl.soloAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
                apvts, OpenMultibandDynamicsProcessor::bandParamId(b, "solo"), ctrl.solo);
            ctrl.bypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
                apvts, OpenMultibandDynamicsProcessor::bandParamId(b, "bypass"), ctrl.bypass);
        }
    }

    void setSelectedBand(int band)
    {
        selectedBand = juce::jlimit(0, 4, band);
        repaint();
    }

    int getSelectedBand() const noexcept { return selectedBand; }

    void resized() override
    {
        layoutBandButtons();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // Recessed hardware frame (#16202a) with --border-divider
        g.setColour(Colors::panelInset);
        g.fillRoundedRectangle(bounds, 6.0f);
        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

        const auto plot = getPlotArea();

        // Matte slate-graphite LCD display background (#1a2430 -> #111821)
        {
            juce::ColourGradient lcdGrad(juce::Colour(0xFF1A2430), plot.getX(), plot.getY(),
                                         juce::Colour(0xFF111821), plot.getX(), plot.getBottom(), false);
            g.setGradientFill(lcdGrad);
            g.fillRoundedRectangle(plot, 4.0f);
        }

        const float lowDb  = processor.getMeterRangeLowDb();
        const float highDb = processor.getMeterRangeHighDb();
        const bool metering = processor.isMeteringEnabled();

        // Draw subtle dB grid lines on matte LCD background
        g.setFont(uiFont(10.0f, true));
        for (float db = -120.0f; db <= 12.0f; db += 12.0f)
        {
            if (db < lowDb || db > highDb)
                continue;
            const float y = dbToY(db, plot, lowDb, highDb);
            g.setColour(Colors::borderDivider.withAlpha(db == 0.0f ? 0.65f : 0.32f));
            g.drawHorizontalLine(static_cast<int>(y), plot.getX(), plot.getRight());
            g.setColour(Colors::textSecondary.withAlpha(0.82f));
            const int labelY = std::max(static_cast<int>(plot.getY()) + 2, static_cast<int>(y) - 12);
            g.drawText(juce::String(static_cast<int>(db)) + " dB",
                       static_cast<int>(plot.getX()) + 5, labelY, 44, 12,
                       juce::Justification::left);
        }

        // Compute band X boundaries
        const auto xovers = getCrossoverFreqs();
        std::array<float, 6> edgesX {};
        edgesX[0] = plot.getX();
        for (int i = 0; i < 4; ++i)
            edgesX[static_cast<size_t>(i + 1)] = freqToX(xovers[static_cast<size_t>(i)], plot);
        edgesX[5] = plot.getRight();

        auto& apvts = processor.getAPVTS();

        for (int b = 0; b < 5; ++b)
        {
            const float x0 = edgesX[static_cast<size_t>(b)];
            const float x1 = edgesX[static_cast<size_t>(b + 1)];
            const juce::Rectangle<float> bandRect(x0, plot.getY(), x1 - x0, plot.getHeight());

            // Highlight selected band subtly on LCD
            if (b == selectedBand)
            {
                g.setColour(Colors::chassisPrimary.withAlpha(0.18f));
                g.fillRect(bandRect);
                g.setColour(Colors::knobIndicatorAccent.withAlpha(0.85f));
                g.fillRect(x0, plot.getY(), x1 - x0, 2.5f);
            }

            // Metering bars
            if (metering)
            {
                const auto& comp = processor.getEngine().getBandCompressor(b);
                const float inDb  = comp.getMeterInputDb();
                const float outDb = comp.getMeterOutputDb();
                const float grDb  = comp.getMeterGainReductionDb();

                const float inY  = dbToY(inDb, plot, lowDb, highDb);
                const float outY = dbToY(outDb, plot, lowDb, highDb);

                // Input meter (subtle slate)
                g.setColour(Colors::textSecondary.withAlpha(0.20f));
                g.fillRect(x0 + 4.0f, inY, (x1 - x0) * 0.42f, plot.getBottom() - inY);

                // Output / GR meter (#d93829 danger on attenuation, #f2c572 amber on boost, #4d7496 neutral)
                const auto outCol = (grDb < -0.2f) ? Colors::vuDanger.withAlpha(0.68f)
                                  : (grDb > 0.2f)  ? Colors::vuBgLight.withAlpha(0.58f)
                                                   : Colors::chassisHighlight.withAlpha(0.55f);
                g.setColour(outCol);
                g.fillRect(x0 + (x1 - x0) * 0.5f, outY, (x1 - x0) * 0.42f, plot.getBottom() - outY);
            }

            // Threshold lines (High = #e07a3f warm copper, Low = #b0beca cool steel)
            const float lowT  = *apvts.getRawParameterValue(OpenMultibandDynamicsProcessor::bandParamId(b, "low_thresh"));
            const float highT = *apvts.getRawParameterValue(OpenMultibandDynamicsProcessor::bandParamId(b, "high_thresh"));

            const float lowTY  = dbToY(lowT, plot, lowDb, highDb);
            const float highTY = dbToY(highT, plot, lowDb, highDb);

            g.setColour(Colors::knobIndicatorAccent.withAlpha(b == selectedBand ? 0.90f : 0.38f));
            g.drawHorizontalLine(static_cast<int>(highTY), x0 + 2.0f, x1 - 2.0f);
            g.setColour(Colors::textSecondary.withAlpha(b == selectedBand ? 0.80f : 0.34f));
            g.drawHorizontalLine(static_cast<int>(lowTY), x0 + 2.0f, x1 - 2.0f);

            // Band label at top
            g.setColour(b == selectedBand ? Colors::vuBgLight : Colors::textPrimary);
            g.setFont(technicalFont(12.0f));
            g.drawText(OpenMultibandDynamicsProcessor::kBandShortNames[static_cast<size_t>(b)],
                       static_cast<int>(x0), static_cast<int>(plot.getY()) + 5,
                       static_cast<int>(x1 - x0), 18, juce::Justification::centred);
        }

        // Draw Crossover divider lines & frequency labels
        for (int i = 0; i < 4; ++i)
        {
            const float cx = edgesX[static_cast<size_t>(i + 1)];
            const bool active = (draggedXover == i);
            g.setColour(active ? Colors::knobIndicatorAccent : Colors::borderDivider.withAlpha(0.80f));
            g.drawVerticalLine(static_cast<int>(cx), plot.getY(), plot.getBottom());

            const float f = xovers[static_cast<size_t>(i)];
            const juce::String fStr = (f >= 1000.0f) ? juce::String(f / 1000.0f, 2) + "k"
                                                     : juce::String(static_cast<int>(f)) + " Hz";
            g.setColour(Colors::textSecondary);
            g.setFont(uiFont(10.5f, true));
            g.drawText(fStr, static_cast<int>(cx) - 26, static_cast<int>(plot.getBottom()) + 3,
                       52, 14, juce::Justification::centred);
        }

        // Subtle glass highlight across upper half + recessed border
        {
            juce::ColourGradient glass(juce::Colours::white.withAlpha(0.06f), plot.getX(), plot.getY(),
                                       juce::Colours::white.withAlpha(0.0f),  plot.getX(), plot.getCentreY(), false);
            g.setGradientFill(glass);
            g.fillRoundedRectangle(plot.getX(), plot.getY(), plot.getWidth(), plot.getHeight() * 0.5f, 4.0f);
        }
        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(plot, 4.0f, 1.0f);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto plot = getPlotArea();
        const auto xovers = getCrossoverFreqs();

        draggedXover = -1;
        for (int i = 0; i < 4; ++i)
        {
            const float cx = freqToX(xovers[static_cast<size_t>(i)], plot);
            if (std::abs(e.position.x - cx) < 7.0f)
            {
                draggedXover = i;
                return;
            }
        }

        // Otherwise select band
        for (int b = 0; b < 5; ++b)
        {
            const float x0 = (b == 0) ? plot.getX() : freqToX(xovers[static_cast<size_t>(b - 1)], plot);
            const float x1 = (b == 4) ? plot.getRight() : freqToX(xovers[static_cast<size_t>(b)], plot);
            if (e.position.x >= x0 && e.position.x <= x1)
            {
                setSelectedBand(b);
                if (onBandSelected)
                    onBandSelected(b);
                break;
            }
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (draggedXover < 0)
            return;

        const auto plot = getPlotArea();
        float newFreq = xToFreq(e.position.x, plot);

        // Enforce 1-octave minimum bandwidth between adjacent crossovers
        const auto xovers = getCrossoverFreqs();
        const float minF = (draggedXover > 0) ? xovers[static_cast<size_t>(draggedXover - 1)] * 2.0f : 20.0f;
        const float maxF = (draggedXover < 3) ? xovers[static_cast<size_t>(draggedXover + 1)] * 0.5f : 20000.0f;
        newFreq = juce::jlimit(minF, std::max(minF, maxF), newFreq);

        if (auto* param = processor.getAPVTS().getParameter(OpenMultibandDynamicsProcessor::xoverParamId(draggedXover)))
            param->setValueNotifyingHost(param->convertTo0to1(newFreq));

        layoutBandButtons();
        repaint();
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        draggedXover = -1;
        repaint();
    }

private:
    juce::Rectangle<float> getPlotArea() const noexcept
    {
        return getLocalBounds().toFloat().reduced(8.0f, 8.0f).withTrimmedBottom(46.0f);
    }

    std::array<float, 4> getCrossoverFreqs() const noexcept
    {
        auto& apvts = processor.getAPVTS();
        return {
            *apvts.getRawParameterValue(OpenMultibandDynamicsProcessor::xoverParamId(0)),
            *apvts.getRawParameterValue(OpenMultibandDynamicsProcessor::xoverParamId(1)),
            *apvts.getRawParameterValue(OpenMultibandDynamicsProcessor::xoverParamId(2)),
            *apvts.getRawParameterValue(OpenMultibandDynamicsProcessor::xoverParamId(3))
        };
    }

    static float freqToX(float freq, const juce::Rectangle<float>& plot) noexcept
    {
        const float norm = (std::log10(std::clamp(freq, 20.0f, 20000.0f)) - std::log10(20.0f))
                         / (std::log10(20000.0f) - std::log10(20.0f));
        return plot.getX() + norm * plot.getWidth();
    }

    static float xToFreq(float x, const juce::Rectangle<float>& plot) noexcept
    {
        const float norm = juce::jlimit(0.0f, 1.0f, (x - plot.getX()) / plot.getWidth());
        return std::pow(10.0f, std::log10(20.0f) + norm * (std::log10(20000.0f) - std::log10(20.0f)));
    }

    static float dbToY(float db, const juce::Rectangle<float>& plot, float lowDb, float highDb) noexcept
    {
        const float span = std::max(1.0f, highDb - lowDb);
        const float norm = juce::jlimit(0.0f, 1.0f, (db - lowDb) / span);
        return plot.getBottom() - norm * plot.getHeight();
    }

    void layoutBandButtons()
    {
        const auto plot = getPlotArea();
        const auto xovers = getCrossoverFreqs();
        std::array<float, 6> edgesX {};
        edgesX[0] = plot.getX();
        for (int i = 0; i < 4; ++i)
            edgesX[static_cast<size_t>(i + 1)] = freqToX(xovers[static_cast<size_t>(i)], plot);
        edgesX[5] = plot.getRight();

        const int btnY = static_cast<int>(plot.getBottom()) + 19;
        for (int b = 0; b < 5; ++b)
        {
            const float x0 = edgesX[static_cast<size_t>(b)];
            const float x1 = edgesX[static_cast<size_t>(b + 1)];
            const int cx = static_cast<int>((x0 + x1) * 0.5f);
            const int bw = 24;
            const int gap = 4;
            const int totalW = bw * 3 + gap * 2;
            const int startX = cx - totalW / 2;

            auto& ctrl = bandButtons[static_cast<size_t>(b)];
            ctrl.mute.setBounds(startX, btnY, bw, 22);
            ctrl.solo.setBounds(startX + bw + gap, btnY, bw, 22);
            ctrl.bypass.setBounds(startX + (bw + gap) * 2, btnY, bw, 22);
        }
    }

    OpenMultibandDynamicsProcessor& processor;
    int selectedBand = 0;
    int draggedXover = -1;

    struct BandButtons
    {
        juce::ToggleButton mute, solo, bypass;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteAtt, soloAtt, bypassAtt;
    };
    std::array<BandButtons, 5> bandButtons;
};

} // namespace OpenMultibandUI
