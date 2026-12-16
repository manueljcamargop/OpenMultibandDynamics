#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include "../DSP/BandCompressor.h"
#include "PedagogicalLookAndFeel.h"

namespace OpenMultibandUI
{

/**
 * @brief Real-time Pedagogical Transfer Curve Display (Input dB vs Output dB).
 *
 * Uses the exact `BandCompressor::computeTransferDb()` math from the DSP engine
 * to visualize the [Low Threshold, High Threshold] window, Ratio slope, Gain offset,
 * and live signal operating point for the currently selected band.
 */
class TransferCurveDisplay : public juce::Component
{
public:
    explicit TransferCurveDisplay(OpenMultibandDynamicsProcessor& p)
        : processor(p)
    {}

    void setSelectedBand(int band)
    {
        selectedBand = juce::jlimit(0, 4, band);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // Recessed hardware frame (#16202a)
        g.setColour(Colors::panelInset);
        g.fillRoundedRectangle(bounds, 6.0f);
        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

        const auto plot = bounds.reduced(12.0f).withTrimmedBottom(22.0f).withTrimmedTop(24.0f);

        // Matte slate-graphite LCD background (#1a2430 -> #111821)
        {
            juce::ColourGradient lcdGrad(juce::Colour(0xFF1A2430), plot.getX(), plot.getY(),
                                         juce::Colour(0xFF111821), plot.getX(), plot.getBottom(), false);
            g.setGradientFill(lcdGrad);
            g.fillRoundedRectangle(plot, 4.0f);
        }

        // Title (Montserrat Bold #e8ecf0)
        g.setColour(Colors::textPrimary);
        g.setFont(headingFont(12.0f));
        g.drawText("TRANSFER CURVE  -  " + OpenMultibandDynamicsProcessor::kBandNames[static_cast<size_t>(selectedBand)].toUpperCase(),
                   static_cast<int>(bounds.getX()) + 12, static_cast<int>(bounds.getY()) + 6,
                   static_cast<int>(bounds.getWidth()) - 24, 16, juce::Justification::left);

        // Read selected band parameters
        auto& apvts = processor.getAPVTS();
        OpenMultiband::BandParameters bp;
        const float lt = *apvts.getRawParameterValue(OpenMultibandDynamicsProcessor::bandParamId(selectedBand, "low_thresh"));
        const float ht = *apvts.getRawParameterValue(OpenMultibandDynamicsProcessor::bandParamId(selectedBand, "high_thresh"));
        bp.lowThresholdDb  = std::min(lt, ht);
        bp.highThresholdDb = std::max(lt, ht);
        bp.ratio           = *apvts.getRawParameterValue(OpenMultibandDynamicsProcessor::bandParamId(selectedBand, "ratio"));
        bp.gainDb          = *apvts.getRawParameterValue(OpenMultibandDynamicsProcessor::bandParamId(selectedBand, "gain"));

        // Grid (-60 to 0 dB) in subtle slate steel
        for (float db = -60.0f; db <= 0.0f; db += 15.0f)
        {
            const float x = dbToX(db, plot);
            const float y = dbToY(db, plot);
            g.setColour(Colors::borderDivider.withAlpha(0.32f));
            g.drawVerticalLine(static_cast<int>(x), plot.getY(), plot.getBottom());
            g.drawHorizontalLine(static_cast<int>(y), plot.getX(), plot.getRight());
        }

        // Highlight [Low Threshold, High Threshold] active window
        const float xLow  = dbToX(static_cast<float>(bp.lowThresholdDb), plot);
        const float xHigh = dbToX(static_cast<float>(bp.highThresholdDb), plot);
        g.setColour(Colors::chassisPrimary.withAlpha(0.18f));
        g.fillRect(xLow, plot.getY(), std::max(1.0f, xHigh - xLow), plot.getHeight());

        // 1:1 Reference Diagonal
        g.setColour(Colors::textSecondary.withAlpha(0.32f));
        g.drawLine(plot.getX(), plot.getBottom(), plot.getRight(), plot.getY(), 1.0f);

        // Transfer Curve Path (#f2c572 amber on compression, #b0beca on expansion, #e8ecf0 on 1:1)
        juce::Path curve;
        constexpr int kSteps = 120;
        for (int i = 0; i <= kSteps; ++i)
        {
            const double inDb  = -60.0 + (60.0 * i) / kSteps;
            const double outDb = OpenMultiband::BandCompressor::computeTransferDb(inDb, bp);
            const float px = dbToX(static_cast<float>(inDb), plot);
            const float py = juce::jlimit(plot.getY(), plot.getBottom(), dbToY(static_cast<float>(outDb), plot));
            if (i == 0)
                curve.startNewSubPath(px, py);
            else
                curve.lineTo(px, py);
        }

        const auto curveCol = (bp.ratio > 1.01) ? Colors::vuBgLight
                            : (bp.ratio < 0.99) ? Colors::chassisHighlight.brighter(0.25f)
                                                : Colors::textPrimary;
        g.setColour(curveCol);
        g.strokePath(curve, juce::PathStrokeType(2.2f));

        // Live Operating Point Dot (#ff4d36 pilot LED)
        if (processor.isMeteringEnabled())
        {
            const float inDb = processor.getEngine().getBandCompressor(selectedBand).getMeterInputDb();
            if (inDb > -60.0f)
            {
                const double outDb = OpenMultiband::BandCompressor::computeTransferDb(inDb, bp);
                const float dotX = dbToX(inDb, plot);
                const float dotY = juce::jlimit(plot.getY(), plot.getBottom(), dbToY(static_cast<float>(outDb), plot));
                g.setColour(Colors::ledPowerOn);
                g.fillEllipse(dotX - 4.5f, dotY - 4.5f, 9.0f, 9.0f);
            }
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

        // Pedagogical Mode Description (#b0beca)
        juce::String desc;
        if (bp.ratio > 1.02)
            desc = "Compression (" + juce::String(bp.ratio, 1) + ":1) active in ["
                 + juce::String(bp.lowThresholdDb, 0) + " dB .. " + juce::String(bp.highThresholdDb, 0) + " dB]";
        else if (bp.ratio < 0.98)
            desc = "Expansion/Gating (1:" + juce::String(1.0 / bp.ratio, 1) + ") active in ["
                 + juce::String(bp.lowThresholdDb, 0) + " dB .. " + juce::String(bp.highThresholdDb, 0) + " dB]";
        else
            desc = "Linear 1:1 (No dynamic processing, linear Gain = " + juce::String(bp.gainDb, 1) + " dB)";

        g.setColour(Colors::textSecondary);
        g.setFont(uiFont(11.0f));
        g.drawFittedText(desc,
                         static_cast<int>(bounds.getX()) + 10, static_cast<int>(bounds.getBottom()) - 20,
                         static_cast<int>(bounds.getWidth()) - 20, 16, juce::Justification::centred, 1);
    }

private:
    static float dbToX(float db, const juce::Rectangle<float>& plot) noexcept
    {
        const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
        return plot.getX() + norm * plot.getWidth();
    }

    static float dbToY(float db, const juce::Rectangle<float>& plot) noexcept
    {
        const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
        return plot.getBottom() - norm * plot.getHeight();
    }

    OpenMultibandDynamicsProcessor& processor;
    int selectedBand = 0;
};

} // namespace OpenMultibandUI
