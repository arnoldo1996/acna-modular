#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "AcnaBrandTheme.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace acna::modular::theme
{

// Paper / ink instrument panel. No gradients, no glow, no rounded cards.
inline  juce::Colour bg        { 0xffe9e4d8 };
inline  juce::Colour paper     { 0xfff8f5ec };
inline  juce::Colour canvas    { 0xfff1ede2 };
inline  juce::Colour ink       { 0xff171614 };
inline  juce::Colour muted     { 0xff6f6a5e };
inline  juce::Colour faint     { 0xffa9a294 };
inline  juce::Colour line      { 0xffc7c0b0 };
inline const juce::Colour audio     { 0xffc7462d };
inline const juce::Colour cv        { 0xff2b4fbf };
inline const juce::Colour gate      { 0xff2c7a4b };
inline const juce::Colour selected  { 0xffd8a400 };
inline const juce::Colour ok        { 0xff2c7a4b };
inline const juce::Colour danger    { 0xffc7462d };

inline juce::Font font (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions ("Consolas", size,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font titleFont (float size)
{
    auto f = font (size, true);
    f.setExtraKerningFactor (0.06f);
    return f;
}

void drawJack (juce::Graphics&, juce::Point<float>, float radius, juce::Colour, bool filled);
void drawPanel (juce::Graphics&, juce::Rectangle<float>, juce::Colour fill = paper);
juce::Colour clusterColour (int cluster);   // 0 source, 1 shape, 2 mod, 3 fx, 4 util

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
class PaperLnf : public juce::LookAndFeel_V4
{
public:
    PaperLnf();

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool,
                       int, int, int, int, juce::ComboBox&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
};


inline void refreshBrandPalette()
{
    const auto& p = acna::brandtheme::palette();
    bg = p.background;
    paper = p.surface;
    canvas = p.surfaceAlt;
    ink = p.text;
    muted = p.textMuted;
    faint = p.textFaint;
    line = p.border;
}

inline struct BrandThemeInit
{
    BrandThemeInit()
    {
        acna::brandtheme::currentMode = acna::brandtheme::Mode::Light;
        acna::brandtheme::paletteDirty = true;
        acna::brandtheme::initProduct (acna::brandtheme::Product::Modular);
        refreshBrandPalette();
        acna::brandtheme::addListener ([] { refreshBrandPalette(); });
    }
} brandThemeInit;
} // namespace acna::modular::theme

