#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace OpenMultibandUI
{

/**
 * @brief Paleta oficial Don - Key Audio (Classic Rack Hardware).
 */
struct Colors
{
    // Fondos y Chasis
    static inline const juce::Colour bgCanvas         { 0xFF121212 }; // --bg-canvas
    static inline const juce::Colour chassisPrimary   { 0xFF3B5D7A }; // --chassis-primary (Azul Pultec)
    static inline const juce::Colour chassisHighlight { 0xFF4D7496 }; // --chassis-highlight
    static inline const juce::Colour chassisDarkEdge  { 0xFF1E3244 }; // --chassis-dark-edge
    static inline const juce::Colour panelInset       { 0xFF16202A }; // --panel-inset

    // Controles y Perillas
    static inline const juce::Colour knobBody            { 0xFF1A1A1A }; // --knob-body
    static inline const juce::Colour knobCap             { 0xFF262626 }; // --knob-cap
    static inline const juce::Colour knobIndicatorMain   { 0xFFE8ECF0 }; // --knob-indicator-main
    static inline const juce::Colour knobIndicatorAccent { 0xFFE07A3F }; // --knob-indicator-accent
    static inline const juce::Colour buttonSurface       { 0xFF23272E }; // --button-surface
    static inline const juce::Colour readoutBg           { 0xFF11161D }; // --readout-bg

    // Medición y Estados
    static inline const juce::Colour vuBgLight  { 0xFFF2C572 }; // --vu-bg-light
    static inline const juce::Colour vuBgShadow { 0xFFC9963E }; // --vu-bg-shadow
    static inline const juce::Colour vuNeedle   { 0xFF1C1C1C }; // --vu-needle
    static inline const juce::Colour vuDanger   { 0xFFD93829 }; // --vu-danger
    static inline const juce::Colour ledPowerOn { 0xFFFF4D36 }; // --led-power-on

    // Tipografía y Líneas
    static inline const juce::Colour textPrimary   { 0xFFE8ECF0 }; // --text-primary
    static inline const juce::Colour textSecondary { 0xFFB0BECA }; // --text-secondary
    static inline const juce::Colour borderDivider { juce::Colour::fromRGBA(92, 125, 153, 115) }; // rgba(92,125,153,0.45)

    // Semantic aliases preserved for callers
    static inline const juce::Colour bgMain       = chassisPrimary;
    static inline const juce::Colour bgPanel      = panelInset;
    static inline const juce::Colour bgCard       = buttonSurface;
    static inline const juce::Colour border       = borderDivider;
    static inline const juce::Colour textMuted    = textSecondary;
    static inline const juce::Colour accentOrange = knobIndicatorAccent;
    static inline const juce::Colour accentAmber  = vuBgLight;
    static inline const juce::Colour accentCyan   = textSecondary;
    static inline const juce::Colour attenRed     = vuDanger;
    static inline const juce::Colour boostGreen   = vuBgLight;
    static inline const juce::Colour soloYellow   = vuBgLight;
    static inline const juce::Colour muteRed      = ledPowerOn;
};

inline juce::Font headingFont(float size)
{
    return juce::Font(juce::FontOptions("Montserrat", size, juce::Font::bold));
}

inline juce::Font uiFont(float size, bool semiBold = false)
{
    return juce::Font(juce::FontOptions("Inter", size, semiBold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font technicalFont(float size)
{
    return juce::Font(juce::FontOptions("Inter", size, juce::Font::bold)).withExtraKerningFactor(0.10f);
}

/**
 * @brief Draws a realistic machined rack screw in the given center position.
 */
inline void drawRackScrew(juce::Graphics& g, float cx, float cy, float radius = 6.5f)
{
    // Subtle recessed shadow on chassis
    g.setColour(juce::Colours::black.withAlpha(0.50f));
    g.fillEllipse(cx - radius + 0.5f, cy - radius + 1.2f, radius * 2.0f, radius * 2.0f);

    // Metallic rim gradient
    juce::ColourGradient rimGrad(juce::Colour(0xFF7B8C9C), cx - radius, cy - radius,
                                 juce::Colour(0xFF1A222A), cx + radius, cy + radius, false);
    g.setGradientFill(rimGrad);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    // Inner screw head
    const float innerR = radius * 0.78f;
    juce::ColourGradient headGrad(juce::Colour(0xFF4A5560), cx, cy - innerR,
                                  juce::Colour(0xFF1C2026), cx, cy + innerR, false);
    g.setGradientFill(headGrad);
    g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

    // Cross/Phillips slot rotated slightly for authentic hardware look
    g.setColour(juce::Colour(0xFF0D1014));
    const float slotLen = innerR * 1.15f;
    const float angle = 0.45f;
    const float dx = std::cos(angle) * slotLen * 0.5f;
    const float dy = std::sin(angle) * slotLen * 0.5f;
    g.drawLine(cx - dx, cy - dy, cx + dx, cy + dy, 1.5f);
    g.drawLine(cx + dy * 0.7f, cy - dx * 0.7f, cx - dy * 0.7f, cy + dx * 0.7f, 1.3f);
}

/**
 * @brief Classic Rack Hardware LookAndFeel for Don - Key Audio.
 */
class PedagogicalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PedagogicalLookAndFeel()
    {
        setDefaultSansSerifTypefaceName("Inter");
        setColour(juce::ResizableWindow::backgroundColourId, Colors::bgCanvas);
        setColour(juce::Label::textColourId, Colors::textPrimary);
        setColour(juce::ComboBox::backgroundColourId, Colors::buttonSurface);
        setColour(juce::ComboBox::textColourId, Colors::textPrimary);
        setColour(juce::ComboBox::outlineColourId, Colors::borderDivider);
        setColour(juce::ComboBox::arrowColourId, Colors::textSecondary);
        setColour(juce::PopupMenu::backgroundColourId, Colors::panelInset);
        setColour(juce::PopupMenu::textColourId, Colors::textPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, Colors::knobIndicatorAccent.withAlpha(0.28f));
        setColour(juce::PopupMenu::highlightedTextColourId, Colors::textPrimary);
        setColour(juce::Slider::rotarySliderFillColourId, Colors::knobIndicatorAccent);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const float minDim = static_cast<float>(juce::jmin(width, height));
        const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const float outerR = minDim * 0.36f;
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const bool isLargeKnob = (outerR >= 18.0f);

        // 1. Scale tick marks on chassis (endpoints #e07a3f, 12 o'clock #f2c572, rest #e8ecf0)
        const int numTicks = isLargeKnob ? 11 : 7;
        const float tickInner = outerR + (isLargeKnob ? 4.0f : 2.5f);
        const float tickOuter = outerR + (isLargeKnob ? 8.5f : 5.0f);
        const int centerIdx = numTicks / 2;

        for (int i = 0; i < numTicks; ++i)
        {
            const float norm = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float a = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
            const float sinA = std::sin(a);
            const float cosA = -std::cos(a);

            const bool isEndpoint = (i == 0 || i == numTicks - 1);
            const bool isCenter   = (i == centerIdx);

            const juce::Colour tickCol = isEndpoint ? Colors::knobIndicatorAccent
                                       : isCenter   ? Colors::vuBgLight
                                                    : Colors::knobIndicatorMain.withAlpha(0.70f);
            const float thick = (isEndpoint || isCenter) ? 1.8f : 1.1f;

            g.setColour(tickCol);
            g.drawLine(cx + sinA * tickInner, cy + cosA * tickInner,
                       cx + sinA * tickOuter, cy + cosA * tickOuter, thick);
        }

        // 2. Soft drop shadow onto the metal chassis
        g.setColour(juce::Colours::black.withAlpha(0.48f));
        g.fillEllipse(cx - outerR + 1.5f, cy - outerR + 3.0f, outerR * 2.0f, outerR * 2.0f);

        // 3. Fluted / knurled black skirt (--knob-body #1a1a1a)
        g.setColour(Colors::knobBody);
        g.fillEllipse(cx - outerR, cy - outerR, outerR * 2.0f, outerR * 2.0f);

        // Subtle knurling / ribs around skirt
        const int numFlutes = isLargeKnob ? 24 : 16;
        for (int f = 0; f < numFlutes; ++f)
        {
            const float fa = (static_cast<float>(f) / static_cast<float>(numFlutes)) * juce::MathConstants<float>::twoPi;
            const float r0 = outerR * 0.78f;
            const float r1 = outerR * 0.98f;
            g.setColour((f % 2 == 0) ? juce::Colours::white.withAlpha(0.06f)
                                     : juce::Colours::black.withAlpha(0.35f));
            g.drawLine(cx + std::cos(fa) * r0, cy + std::sin(fa) * r0,
                       cx + std::cos(fa) * r1, cy + std::sin(fa) * r1, 1.3f);
        }

        // Skirt outer bevel
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.drawEllipse(cx - outerR, cy - outerR, outerR * 2.0f, outerR * 2.0f, 1.0f);

        // 4. Satin dome (--knob-cap #262626)
        const float capR = outerR * 0.74f;
        juce::ColourGradient domeGrad(Colors::knobCap.brighter(0.18f), cx, cy - capR,
                                      Colors::knobBody, cx, cy + capR, false);
        g.setGradientFill(domeGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        g.setColour(juce::Colours::white.withAlpha(0.12f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // 5. Machined dark center insert on large knobs
        if (isLargeKnob)
        {
            const float insertR = capR * 0.42f;
            juce::ColourGradient insGrad(juce::Colour(0xFF16181C), cx, cy - insertR,
                                         juce::Colour(0xFF2B2F36), cx, cy + insertR, false);
            g.setGradientFill(insGrad);
            g.fillEllipse(cx - insertR, cy - insertR, insertR * 2.0f, insertR * 2.0f);
            g.setColour(juce::Colours::black.withAlpha(0.65f));
            g.drawEllipse(cx - insertR, cy - insertR, insertR * 2.0f, insertR * 2.0f, 0.9f);
        }

        // 6. Pointer (#e8ecf0) with accent tip (#e07a3f) & engraved shadow
        const float pWidth = isLargeKnob ? 2.6f : 2.0f;
        const float pStart = isLargeKnob ? -capR * 0.34f : -capR * 0.28f;
        const float pEnd   = -outerR * 0.90f;

        // Engraved dark shadow beside pointer
        juce::Path shadowPtr;
        shadowPtr.addRoundedRectangle(-pWidth * 0.5f + 0.9f, pEnd + 0.9f, pWidth, pStart - pEnd, 1.0f);
        g.setColour(juce::Colours::black.withAlpha(0.70f));
        g.fillPath(shadowPtr, juce::AffineTransform::rotation(angle).translated(cx, cy));

        // Main pointer shaft (#e8ecf0)
        const float tipLen = (pStart - pEnd) * 0.34f;
        juce::Path mainPtr;
        mainPtr.addRoundedRectangle(-pWidth * 0.5f, pEnd + tipLen * 0.7f,
                                    pWidth, (pStart - pEnd) - tipLen * 0.7f, 1.0f);
        g.setColour(slider.isEnabled() ? Colors::knobIndicatorMain : Colors::textSecondary);
        g.fillPath(mainPtr, juce::AffineTransform::rotation(angle).translated(cx, cy));

        // Accent tip (#e07a3f)
        juce::Path tipPtr;
        tipPtr.addRoundedRectangle(-pWidth * 0.5f, pEnd, pWidth, tipLen, 1.0f);
        g.setColour(slider.isEnabled() ? Colors::knobIndicatorAccent : Colors::textSecondary);
        g.fillPath(tipPtr, juce::AffineTransform::rotation(angle).translated(cx, cy));
    }

    void drawLabel(juce::Graphics& g, juce::Label& label) override
    {
        const auto bg = label.findColour(juce::Label::backgroundColourId);
        const auto outline = label.findColour(juce::Label::outlineColourId);
        const auto bounds = label.getLocalBounds().toFloat().reduced(0.5f);

        if (bg.isOpaque() || outline.isOpaque())
        {
            if (bg.isOpaque())
            {
                g.setColour(bg);
                g.fillRoundedRectangle(bounds, 4.0f);

                // Subtle recessed top inner shadow for readout window
                g.setColour(juce::Colours::black.withAlpha(0.45f));
                g.drawHorizontalLine(static_cast<int>(bounds.getY()) + 1,
                                     bounds.getX() + 2.0f, bounds.getRight() - 2.0f);
            }
            if (outline.isOpaque())
            {
                g.setColour(outline);
                g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
            }
        }

        if (!label.isBeingEdited())
        {
            const auto alpha = label.isEnabled() ? 1.0f : 0.5f;
            const auto font = getLabelFont(label);
            g.setColour(label.findColour(juce::Label::textColourId).withMultipliedAlpha(alpha));
            g.setFont(font);

            auto textArea = getLabelBorderSize(label).subtractedFrom(label.getLocalBounds());
            g.drawFittedText(label.getText(), textArea, label.getJustificationType(),
                             juce::jmax(1, static_cast<int>(static_cast<float>(textArea.getHeight()) / font.getHeight())),
                             label.getMinimumHorizontalScale());
        }
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/) override
    {
        const auto outer = button.getLocalBounds().toFloat().reduced(0.5f);
        const bool toggled = button.getToggleState();

        auto activeColor = button.findColour(juce::ToggleButton::tickColourId);
        if (!activeColor.isOpaque())
            activeColor = Colors::ledPowerOn;

        // Recessed housing (#16202a)
        g.setColour(Colors::panelInset);
        g.fillRoundedRectangle(outer, 5.0f);
        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(outer, 5.0f, 1.0f);

        // Button body (#23272e) inset inside housing
        const auto body = outer.reduced(2.0f);
        juce::ColourGradient bodyGrad(shouldDrawButtonAsHighlighted ? Colors::buttonSurface.brighter(0.14f)
                                                                    : Colors::buttonSurface.brighter(0.06f),
                                      body.getX(), body.getY(),
                                      Colors::buttonSurface.darker(0.15f),
                                      body.getX(), body.getBottom(), false);
        g.setGradientFill(bodyGrad);
        g.fillRoundedRectangle(body, 3.5f);

        // Subtle top metallic bevel highlight
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.drawHorizontalLine(static_cast<int>(body.getY()) + 1, body.getX() + 3.0f, body.getRight() - 3.0f);

        const bool isHeaderStyle = (button.getWidth() > 44);
        if (isHeaderStyle)
        {
            // Integrated LED / indicator dot
            const float dotR = 3.2f;
            const float dotX = body.getX() + 10.0f;
            const float dotY = body.getCentreY();

            if (toggled)
            {
                g.setColour(activeColor.withAlpha(0.32f));
                g.fillEllipse(dotX - dotR * 1.9f, dotY - dotR * 1.9f, dotR * 3.8f, dotR * 3.8f);
                g.setColour(activeColor);
                g.fillEllipse(dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f);
            }
            else
            {
                g.setColour(Colors::readoutBg);
                g.fillEllipse(dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f);
                g.setColour(Colors::borderDivider);
                g.drawEllipse(dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f, 0.8f);
            }

            // Subtle integrated bottom LED bar when active
            if (toggled)
            {
                g.setColour(activeColor.withAlpha(0.85f));
                g.fillRoundedRectangle(body.getX() + 8.0f, body.getBottom() - 2.4f,
                                       body.getWidth() - 16.0f, 1.8f, 1.0f);
            }

            auto textBounds = button.getLocalBounds().withTrimmedLeft(18).reduced(4, 0);
            g.setColour(toggled ? Colors::textPrimary : Colors::textSecondary);
            g.setFont(technicalFont(9.8f));
            g.drawFittedText(button.getButtonText(), textBounds, juce::Justification::centred, 1);
        }
        else
        {
            // Compact M/S/B hardware pushbuttons
            if (toggled)
            {
                g.setColour(activeColor.withAlpha(0.90f));
                g.fillRoundedRectangle(body.getX() + 4.0f, body.getBottom() - 2.6f,
                                       body.getWidth() - 8.0f, 2.0f, 1.0f);
            }

            g.setColour(toggled ? activeColor : Colors::textSecondary);
            g.setFont(uiFont(10.8f, true));
            g.drawFittedText(button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
        }
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& /*backgroundColour*/,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        const auto outer = button.getLocalBounds().toFloat().reduced(0.5f);

        // Recessed housing (#16202a)
        g.setColour(Colors::panelInset);
        g.fillRoundedRectangle(outer, 5.0f);
        g.setColour(shouldDrawButtonAsHighlighted ? Colors::knobIndicatorAccent.withAlpha(0.75f)
                                                  : Colors::borderDivider);
        g.drawRoundedRectangle(outer, 5.0f, 1.0f);

        // Dark hardware body (#23272e)
        const auto body = outer.reduced(2.0f);
        auto topCol = shouldDrawButtonAsDown ? Colors::buttonSurface.darker(0.15f)
                    : shouldDrawButtonAsHighlighted ? Colors::buttonSurface.brighter(0.14f)
                                                    : Colors::buttonSurface.brighter(0.06f);
        juce::ColourGradient bodyGrad(topCol, body.getX(), body.getY(),
                                      Colors::buttonSurface.darker(0.16f), body.getX(), body.getBottom(), false);
        g.setGradientFill(bodyGrad);
        g.fillRoundedRectangle(body, 3.5f);

        // Subtle top bevel highlight
        g.setColour(juce::Colours::white.withAlpha(0.09f));
        g.drawHorizontalLine(static_cast<int>(body.getY()) + 1, body.getX() + 3.0f, body.getRight() - 3.0f);
    }

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool /*shouldDrawButtonAsDown*/) override
    {
        auto textCol = button.findColour(juce::TextButton::textColourOffId);
        if (!textCol.isOpaque())
            textCol = Colors::textPrimary;

        g.setColour(shouldDrawButtonAsHighlighted ? Colors::vuBgLight : textCol);
        g.setFont(technicalFont(9.8f));
        g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(6, 0),
                         juce::Justification::centred, 1);
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override
    {
        const auto outer = juce::Rectangle<float>(0.5f, 0.5f,
                                                  static_cast<float>(width) - 1.0f,
                                                  static_cast<float>(height) - 1.0f);

        // Recessed housing (#16202a)
        g.setColour(Colors::panelInset);
        g.fillRoundedRectangle(outer, 5.0f);
        g.setColour(box.hasKeyboardFocus(false) ? Colors::knobIndicatorAccent : Colors::borderDivider);
        g.drawRoundedRectangle(outer, 5.0f, 1.0f);

        // Surface (#23272e)
        const auto body = outer.reduced(2.0f);
        juce::ColourGradient bodyGrad(Colors::buttonSurface.brighter(0.06f), body.getX(), body.getY(),
                                      Colors::buttonSurface.darker(0.16f), body.getX(), body.getBottom(), false);
        g.setGradientFill(bodyGrad);
        g.fillRoundedRectangle(body, 3.5f);

        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.drawHorizontalLine(static_cast<int>(body.getY()) + 1, body.getX() + 3.0f, body.getRight() - 3.0f);

        // Minimal flat chevron arrow
        const float cx = static_cast<float>(buttonX) + static_cast<float>(buttonW) * 0.55f;
        const float cy = static_cast<float>(buttonY) + static_cast<float>(buttonH) * 0.5f;
        juce::Path arrow;
        arrow.startNewSubPath(cx - 3.5f, cy - 1.5f);
        arrow.lineTo(cx, cy + 2.0f);
        arrow.lineTo(cx + 3.5f, cy - 1.5f);
        g.setColour(Colors::textSecondary);
        g.strokePath(arrow, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override
    {
        return uiFont(11.5f, true);
    }
};

} // namespace OpenMultibandUI
