#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace acna::modular::theme
{

inline const juce::Colour bg         { 0xff070b14 };
inline const juce::Colour panel      { 0xff0e1626 };
inline const juce::Colour panelAlt   { 0xff152034 };
inline const juce::Colour inset      { 0xff04070f };
inline const juce::Colour line       { 0xff22304a };
inline const juce::Colour lineStrong { 0xff34486b };
inline const juce::Colour text       { 0xffe8f1ff };
inline const juce::Colour textDim    { 0xff93a7c4 };
inline const juce::Colour textOff    { 0xff556a89 };
inline const juce::Colour ink        { 0xff050810 };

inline const juce::Colour ice        { 0xff6fe3ff };
inline const juce::Colour coral      { 0xffff7a90 };
inline const juce::Colour lime       { 0xffb6f26a };
inline const juce::Colour violet     { 0xffb08cff };
inline const juce::Colour sand       { 0xfff2d06b };

inline const juce::Colour ok         { 0xff5ce38a };
inline const juce::Colour warn       { 0xfff2c14e };
inline const juce::Colour danger     { 0xffff5c6c };

inline juce::Font font (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions ("Bahnschrift", size,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font titleFont (float size)
{
    auto f = font (size, true);
    f.setExtraKerningFactor (0.10f);
    return f;
}

inline juce::Font mono (float size)
{
    return juce::Font (juce::FontOptions ("Consolas", size, juce::Font::plain));
}

void drawCard (juce::Graphics&, juce::Rectangle<float> bounds, juce::Colour accent,
               const juce::String& title, const juce::String& subtitle);

void drawJack (juce::Graphics&, juce::Point<float> centre, float radius,
               juce::Colour ring, bool filled);

//==============================================================================
class Knob : public juce::Slider
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId,
          juce::String labelText, juce::Colour accentColour, float diameter = 48.0f);

    void paint (juce::Graphics&) override;
    void setLabel (juce::String newLabel) { label = std::move (newLabel); repaint(); }
    void setAccent (juce::Colour c) { accent = c; repaint(); }

    juce::String label;
    bool showValue = true;

private:
    juce::AudioProcessorValueTreeState& state;
    juce::String id;
    juce::Colour accent;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Knob)
};

//==============================================================================
class Meter : public juce::Component
{
public:
    void setLevels (float l, float r) { left = l; right = r; repaint(); }
    void paint (juce::Graphics&) override;

private:
    float left = 0.0f, right = 0.0f;
};

//==============================================================================
class ModularLnf : public juce::LookAndFeel_V4
{
public:
    ModularLnf();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool,
                       int, int, int, int, juce::ComboBox&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
};

} // namespace acna::modular::theme
