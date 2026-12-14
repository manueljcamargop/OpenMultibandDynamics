#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace OpenMultibandUI
{

struct Colors
{
    static inline const juce::Colour bgMain       { 0xFF12141A }; // Carbón Estudio
    static inline const juce::Colour bgPanel      { 0xFF181B23 }; // Matte dark panel
    static inline const juce::Colour bgCard       { 0xFF1F232E }; // Subtle elevated surface
    static inline const juce::Colour border       { 0xFF2B303E }; // Thin 1px hairline border
    static inline const juce::Colour textPrimary  { 0xFFFFFFFF }; // Blanco Puro
    static inline const juce::Colour textMuted    { 0xFF94A3B8 };
    static inline const juce::Colour accentOrange { 0xFFF97316 }; // Naranja Señal (Primario)
    static inline const juce::Colour accentCyan   { 0xFF38BDF8 }; // Azul Eléctrico (Secundario)
    static inline const juce::Colour accentAmber  { 0xFFF97316 }; // Alias to Naranja Señal
    static inline const juce::Colour attenRed     { 0xFFF87171 };
    static inline const juce::Colour boostGreen   { 0xFF34D399 };
    static inline const juce::Colour soloYellow   { 0xFFFACC15 };
    static inline const juce::Colour muteRed      { 0xFFEF4444 };
};

class PedagogicalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PedagogicalLookAndFeel()
    {
        setDefaultSansSerifTypefaceName("Inter");
        setColour(juce::ResizableWindow::backgroundColourId, Colors::bgMain);
        setColour(juce::Label::textColourId, Colors::textPrimary);
        setColour(juce::ComboBox::backgroundColourId, Colors::bgCard);
        setColour(juce::ComboBox::textColourId, Colors::textPrimary);
        setColour(juce::ComboBox::outlineColourId, Colors::border);
        setColour(juce::PopupMenu::backgroundColourId, Colors::bgPanel);
        setColour(juce::PopupMenu::textColourId, Colors::textPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, Colors::accentOrange.withAlpha(0.25f));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const float radius = static_cast<float>(juce::jmin(width, height)) * 0.40f;
        const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Background track arc
        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(Colors::border);
        g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active value arc
        const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const auto activeCol = accent.isOpaque() ? accent : Colors::accentOrange;

        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(slider.isEnabled() ? activeCol : Colors::textMuted);
        g.strokePath(valArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Inner knob body
        const float innerR = radius * 0.72f;
        g.setColour(Colors::bgCard);
        g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);
        g.setColour(Colors::border.brighter(0.2f));
        g.drawEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

        // Pointer line
        juce::Path pointer;
        pointer.addRectangle(-1.25f, -innerR * 0.85f, 2.5f, innerR * 0.48f);
        g.setColour(Colors::textPrimary);
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool toggled = button.getToggleState();

        auto activeColor = button.findColour(juce::ToggleButton::tickColourId);
        if (!activeColor.isOpaque())
            activeColor = Colors::accentCyan;

        g.setColour(toggled ? activeColor.withAlpha(0.25f) : Colors::bgCard);
        g.fillRoundedRectangle(bounds, 4.0f);

        g.setColour(toggled ? activeColor : (shouldDrawButtonAsHighlighted ? Colors::textMuted : Colors::border));
        g.drawRoundedRectangle(bounds, 4.0f, 1.2f);

        g.setColour(toggled ? activeColor.brighter(0.3f) : Colors::textMuted);
        g.setFont(juce::FontOptions(12.0f, toggled ? juce::Font::bold : juce::Font::plain));
        g.drawFittedText(button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
    }
};

} // namespace OpenMultibandUI
