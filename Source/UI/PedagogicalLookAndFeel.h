#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace OpenMultibandUI
{

/**
 * @brief Paleta oficial Don - Key Audio (Slate Navy Studio).
 */
struct Colors
{
    static inline const juce::Colour bgHeader      { 0xFF0D1017 }; // Cabecera superior e insets profundos
    static inline const juce::Colour bgInset       { 0xFF0D1017 }; // Medidores, espectro, ranuras
    static inline const juce::Colour bgMain        { 0xFF151A24 }; // Fondo del cuerpo principal
    static inline const juce::Colour bgPanel       { 0xFF151A24 }; // Paneles del cuerpo
    static inline const juce::Colour bgCard        { 0xFF1D2432 }; // Botones, selectores, cajas de valor y dials
    static inline const juce::Colour border        { 0xFF2B3548 }; // Bordes y separadores finos (1 px)
    static inline const juce::Colour gridPrimary   { 0xFF1F2737 }; // Cuadrícula / referencia primaria
    static inline const juce::Colour gridSecondary { 0xFF374357 }; // Cuadrícula / referencia secundaria
    static inline const juce::Colour textPrimary   { 0xFFF1F5F9 }; // Texto principal
    static inline const juce::Colour textMuted     { 0xFF94A3B8 }; // Texto secundario / etiquetas atenuadas
    static inline const juce::Colour accentOrange  { 0xFFF97316 }; // Naranja Señal (Autor, arcos, aguja, activo)
    static inline const juce::Colour accentCyan    { 0xFF38BDF8 }; // Azul Eléctrico / Cian (Detalles técnicos, créditos)
    static inline const juce::Colour accentAmber   { 0xFFFBBF24 }; // Ámbar (Referencias cálidas / curvas secundarias)
    static inline const juce::Colour boostGreen    { 0xFF34D399 }; // Esmeralda (Estados listos / ganancia positiva)
    static inline const juce::Colour attenRed      { 0xFFFB7185 }; // Rosa / Coral (Zona pico / alertas / atenuación)
    static inline const juce::Colour soloYellow    { 0xFFFBBF24 }; // Ámbar
    static inline const juce::Colour muteRed       { 0xFFFB7185 }; // Rosa / Coral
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
        setColour(juce::ComboBox::arrowColourId, Colors::textMuted);
        setColour(juce::PopupMenu::backgroundColourId, Colors::bgCard);
        setColour(juce::PopupMenu::textColourId, Colors::textPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, Colors::accentOrange.withAlpha(0.22f));
        setColour(juce::PopupMenu::highlightedTextColourId, Colors::textPrimary);
        setColour(juce::Slider::rotarySliderFillColourId, Colors::accentOrange);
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
        g.setColour(Colors::gridSecondary);
        g.strokePath(bgArc, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active value arc (Naranja Señal #F97316)
        const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const auto activeCol = accent.isOpaque() ? accent : Colors::accentOrange;

        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(slider.isEnabled() ? activeCol : Colors::textMuted);
        g.strokePath(valArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Flat 2D inner knob body (#1D2432 + 1px #2B3548)
        const float innerR = radius * 0.72f;
        g.setColour(Colors::bgCard);
        g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);
        g.setColour(Colors::border);
        g.drawEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

        // Pointer needle (crisp #F1F5F9 like Opto Comp knob pointer)
        juce::Path pointer;
        pointer.addRoundedRectangle(-1.25f, -innerR * 0.84f, 2.5f, innerR * 0.48f, 1.0f);
        g.setColour(slider.isEnabled() ? Colors::textPrimary : Colors::textMuted);
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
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
        auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
        const bool toggled = button.getToggleState();

        auto activeColor = button.findColour(juce::ToggleButton::tickColourId);
        if (!activeColor.isOpaque())
            activeColor = Colors::accentOrange;

        // Compact M/S/B band buttons vs full header buttons (Opto Comp style)
        const bool isHeaderStyle = (button.getWidth() > 44);

        if (isHeaderStyle)
        {
            const auto fillCol = toggled
                ? Colors::bgCard.interpolatedWith(activeColor, 0.08f)
                : (shouldDrawButtonAsHighlighted ? Colors::gridPrimary.brighter(0.08f) : Colors::bgCard);
            g.setColour(fillCol);
            g.fillRoundedRectangle(bounds, 5.0f);

            const auto borderCol = toggled
                ? activeColor.withAlpha(0.72f)
                : (shouldDrawButtonAsHighlighted ? Colors::gridSecondary : Colors::border);
            g.setColour(borderCol);
            g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

            // Status LED dot on left (matching Opto Comp POWER button)
            const float dotR = 3.2f;
            const float dotX = bounds.getX() + 12.0f;
            const float dotY = bounds.getCentreY();
            g.setColour(toggled ? activeColor : Colors::gridSecondary);
            g.fillEllipse(dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f);

            auto textBounds = button.getLocalBounds().withTrimmedLeft(18).reduced(4, 0);
            g.setColour(toggled ? Colors::textPrimary : (shouldDrawButtonAsHighlighted ? Colors::textPrimary : Colors::textMuted));
            g.setFont(technicalFont(10.0f));
            g.drawFittedText(button.getButtonText(), textBounds, juce::Justification::centred, 1);
        }
        else
        {
            const auto fillCol = toggled
                ? Colors::bgCard.interpolatedWith(activeColor, 0.16f)
                : (shouldDrawButtonAsHighlighted ? Colors::gridPrimary.brighter(0.08f) : Colors::bgCard);
            g.setColour(fillCol);
            g.fillRoundedRectangle(bounds, 4.0f);

            const auto borderCol = toggled
                ? activeColor.withAlpha(0.85f)
                : (shouldDrawButtonAsHighlighted ? Colors::gridSecondary : Colors::border);
            g.setColour(borderCol);
            g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

            g.setColour(toggled ? activeColor.brighter(0.25f) : Colors::textMuted);
            g.setFont(uiFont(11.0f, true));
            g.drawFittedText(button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
        }
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
        auto baseCol = backgroundColour.isOpaque() ? backgroundColour : Colors::bgCard;

        auto accent = button.findColour(juce::TextButton::buttonOnColourId);
        if (!accent.isOpaque())
            accent = Colors::accentCyan;

        if (shouldDrawButtonAsDown)
            baseCol = baseCol.interpolatedWith(accent, 0.18f);
        else if (shouldDrawButtonAsHighlighted)
            baseCol = Colors::gridPrimary.brighter(0.08f);

        g.setColour(baseCol);
        g.fillRoundedRectangle(bounds, 5.0f);

        g.setColour(shouldDrawButtonAsHighlighted ? accent.withAlpha(0.75f) : Colors::border);
        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
    }

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool /*shouldDrawButtonAsDown*/) override
    {
        auto textCol = button.findColour(juce::TextButton::textColourOffId);
        if (!textCol.isOpaque())
            textCol = Colors::textMuted;

        g.setColour(shouldDrawButtonAsHighlighted ? Colors::textPrimary : textCol);
        g.setFont(technicalFont(10.0f));
        g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(6, 0),
                         juce::Justification::centred, 1);
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override
    {
        const auto bounds = juce::Rectangle<float>(0.5f, 0.5f,
                                                   static_cast<float>(width) - 1.0f,
                                                   static_cast<float>(height) - 1.0f);
        g.setColour(Colors::bgCard);
        g.fillRoundedRectangle(bounds, 5.0f);

        g.setColour(box.hasKeyboardFocus(false) ? Colors::accentCyan : Colors::border);
        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

        // Minimal flat chevron arrow
        const float cx = static_cast<float>(buttonX) + static_cast<float>(buttonW) * 0.55f;
        const float cy = static_cast<float>(buttonY) + static_cast<float>(buttonH) * 0.5f;
        juce::Path arrow;
        arrow.startNewSubPath(cx - 3.5f, cy - 1.5f);
        arrow.lineTo(cx, cy + 2.0f);
        arrow.lineTo(cx + 3.5f, cy - 1.5f);
        g.setColour(Colors::textMuted);
        g.strokePath(arrow, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override
    {
        return uiFont(11.5f, true);
    }
};

} // namespace OpenMultibandUI
