#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include "PedagogicalLookAndFeel.h"
#include <array>

namespace OpenMultibandUI
{

/**
 * @brief Per-band rotary controls: Low Thresh, High Thresh, Ratio, Gain, Attack, Release.
 * Supports switching between bands (L, LM, M, HM, H) and "Edit All Relative" delta propagation.
 */
class BandControlPanel : public juce::Component
{
public:
    explicit BandControlPanel(OpenMultibandDynamicsProcessor& p)
        : processor(p)
    {
        const std::array<juce::String, 6> titles = {
            "LOW THRESH", "HIGH THRESH", "RATIO", "GAIN", "ATTACK", "RELEASE"
        };
        const std::array<juce::String, 6> suffixes = {
            "low_thresh", "high_thresh", "ratio", "gain", "attack", "release"
        };

        for (size_t i = 0; i < 6; ++i)
        {
            auto& k = knobs[i];
            k.suffix = suffixes[i];

            k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            k.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 22);
            k.slider.setColour(juce::Slider::textBoxTextColourId, Colors::textPrimary);
            k.slider.setColour(juce::Slider::textBoxBackgroundColourId, Colors::readoutBg);
            k.slider.setColour(juce::Slider::textBoxOutlineColourId, Colors::borderDivider);

            k.slider.onDragStart = [this, i]()
            {
                knobs[i].lastValue = static_cast<float>(knobs[i].slider.getValue());
            };
            k.slider.onValueChange = [this, i]()
            {
                const float cur = static_cast<float>(knobs[i].slider.getValue());
                if (knobs[i].slider.isMouseButtonDown())
                {
                    const float delta = cur - knobs[i].lastValue;
                    knobs[i].lastValue = cur;
                    processor.applyRelativeDeltaIfEnabled(selectedBand, knobs[i].suffix, delta);
                }
            };

            k.label.setText(titles[i], juce::dontSendNotification);
            k.label.setJustificationType(juce::Justification::centred);
            k.label.setFont(technicalFont(10.5f));
            k.label.setColour(juce::Label::textColourId, Colors::textPrimary);

            addAndMakeVisible(k.slider);
            addAndMakeVisible(k.label);
        }

        setSelectedBand(0);
    }

    void setSelectedBand(int band)
    {
        selectedBand = juce::jlimit(0, 4, band);
        auto& apvts = processor.getAPVTS();

        for (auto& k : knobs)
        {
            k.attachment.reset();
            k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, OpenMultibandDynamicsProcessor::bandParamId(selectedBand, k.suffix), k.slider);
            k.lastValue = static_cast<float>(k.slider.getValue());
        }
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        // Subtle recessed hardware bay on the brushed Pultec chassis
        g.setColour(Colors::chassisDarkEdge.withAlpha(0.32f));
        g.fillRoundedRectangle(bounds, 6.0f);
        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.06f));
        g.drawHorizontalLine(static_cast<int>(bounds.getY()) + 1,
                             bounds.getX() + 6.0f, bounds.getRight() - 6.0f);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(10, 8);
        const int colW = area.getWidth() / 3;
        const int rowH = area.getHeight() / 2;

        for (int i = 0; i < 6; ++i)
        {
            const int col = i % 3;
            const int row = i / 3;
            auto cell = juce::Rectangle<int>(area.getX() + col * colW,
                                             area.getY() + row * rowH,
                                             colW, rowH).reduced(4);
            knobs[static_cast<size_t>(i)].label.setBounds(cell.removeFromTop(18));
            knobs[static_cast<size_t>(i)].slider.setBounds(cell);
        }
    }

private:
    struct KnobItem
    {
        juce::String suffix;
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        float lastValue = 0.0f;
    };

    OpenMultibandDynamicsProcessor& processor;
    int selectedBand = 0;
    std::array<KnobItem, 6> knobs;
};

} // namespace OpenMultibandUI
