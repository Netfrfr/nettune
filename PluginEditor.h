#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace netui
{
// ============================================================================= Theme
struct Theme
{
    juce::Colour bg, panel, edge, accent, accent2, text, dim;
};

enum ThemeId { NeonGreen = 1, PurpleHaze, IceBlue, BloodRed, Rainbow, Custom };

Theme makeTheme (juce::Colour a, juce::Colour b);
Theme themeFor (int id, juce::Colour customA, juce::Colour customB, float rainbowPhase);

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void setTheme (const Theme& t, bool coloursChanged);
    Theme theme;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
};

const Theme& th (const juce::Component& c);

// ============================================================================= Matrix background
class MatrixBackground : public juce::Component
{
public:
    MatrixBackground();
    void step (bool animate);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct Col { float y, speed, phase; };
    std::vector<Col> cols;
    juce::Image img, scan;
    juce::Random rng;
    float time = 0;
    static constexpr int cell = 14;
};

// ============================================================================= Controls
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& s, const juce::String& paramId, const juce::String& title, bool big = false);
    void resized() override;
    juce::Slider slider;
private:
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    bool isBig;
};

class Module : public juce::Component
{
public:
    Module (juce::AudioProcessorValueTreeState& s, const juce::String& title, const juce::String& powerId);
    void paint (juce::Graphics&) override;
    void resized() override;
    void add (std::unique_ptr<Knob> k) { addAndMakeVisible (*k); knobs.push_back (std::move (k)); refreshEnabled(); }
    void addExtraToggle (const juce::String& id, const juce::String& txt);
private:
    void refreshEnabled();
    juce::String title;
    juce::ToggleButton power;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAtt;
    std::unique_ptr<juce::ToggleButton> extra;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> extraAtt;
    std::vector<std::unique_ptr<Knob>> knobs;
    juce::AudioProcessorValueTreeState& state;
};

void drawPanel (juce::Graphics&, juce::Rectangle<float> r, const Theme& t, bool active, float radius = 12.0f);

class PitchDisplay : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void update (float hz, float cents, int note, float shift);
private:
    float hz = 0, cents = 0, shift = 0; int note = -1;
};

// ============================================================================= Pro EQ
class EqGraph : public juce::Component
{
public:
    explicit EqGraph (NetTuneProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void updateAnalyzer();

    int selected = 3;
    std::function<void (int)> onSelect;

private:
    juce::Rectangle<float> plot() const;
    float freqToX (float f) const;
    float xToFreq (float x) const;
    float dbToY (float db) const;
    float yToDb (float y) const;
    juce::Point<float> nodePos (int band) const;
    float param (int band, const char* what) const;
    void setParam (int band, const char* what, float plain);
    void gesture (int band, bool begin);

    NetTuneProcessor& proc;
    int dragging = -1;
    static constexpr int fftOrder = 11, fftSize = 1 << fftOrder;
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, fftSize * 2> fftData {};
    std::array<float, fftSize / 2> spectrum {};
};

class BandEditor : public juce::Component
{
public:
    explicit BandEditor (NetTuneProcessor&);
    void setBand (int b);
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void (int)> onSelect;
    int band = 3;
private:
    NetTuneProcessor& proc;
    juce::OwnedArray<juce::TextButton> bandButtons;
    juce::ToggleButton bandOn { "BAND ON" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAtt;
    std::unique_ptr<Knob> freq, gain, q;
};

// ============================================================================= Overlays
class InfoPage : public juce::Component
{
public:
    InfoPage();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
private:
    juce::HyperlinkButton igLink { "@netbtw on Instagram", juce::URL ("https://www.instagram.com/netbtw/") };
};

class CustomColourPanel : public juce::Component, private juce::ChangeListener
{
public:
    CustomColourPanel (juce::Colour a, juce::Colour b, std::function<void (juce::Colour, juce::Colour)> onChange);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    juce::ColourSelector selA { juce::ColourSelector::showColourAtTop | juce::ColourSelector::showSliders | juce::ColourSelector::showColourspace };
    juce::ColourSelector selB { juce::ColourSelector::showColourAtTop | juce::ColourSelector::showSliders | juce::ColourSelector::showColourspace };
    std::function<void (juce::Colour, juce::Colour)> cb;
};
} // namespace netui

// ============================================================================= Editor
class NetTuneEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit NetTuneEditor (NetTuneProcessor&);
    ~NetTuneEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void layoutContent();
    void setProMode (bool pro, bool resizeWindow);
    void showThemeMenu();
    void applyTheme (bool coloursChanged);
    void loadThemeSettings();
    void saveThemeSettings();
    void paintContent (juce::Graphics&);

    struct Decor : public juce::Component   // panel frames / labels, drawn above the matrix
    {
        NetTuneEditor* owner = nullptr;
        void paint (juce::Graphics& g) override { owner->paintContent (g); }
    };

    NetTuneProcessor& proc;
    netui::LookAndFeel lnf;
    juce::Component content;
    netui::MatrixBackground matrix;
    Decor decor;

    juce::ComboBox presetBox, keyBox, scaleBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt, scaleAtt;
    juce::TextButton prevButton { "<" }, nextButton { ">" };
    juce::TextButton simpleButton { "SIMPLE" }, proButton { "PRO" };
    juce::TextButton themeButton { "THEME" }, infoButton { "i" };
    juce::ToggleButton tunePower;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> tunePowerAtt;

    netui::PitchDisplay pitch;
    std::unique_ptr<netui::Knob> retune, humanize, amount, voicePitch, outKnob;
    std::vector<std::unique_ptr<netui::Module>> modules;

    netui::EqGraph eqGraph;
    netui::BandEditor bandEditor;
    std::unique_ptr<netui::Knob> chorusRate, flangeRate, flangeFb, spaceSize;

    netui::InfoPage info;

    juce::Rectangle<int> tunePanel, meterArea, fxLabArea, proRow;
    bool proMode = false, ready = false;
    int themeId = netui::NeonGreen;
    juce::Colour customA { 0xff39ff14 }, customB { 0xff00e5ff };
    bool matrixOn = true;
    float rainbowPhase = 0.0f;
    float grDisplay = 0, outDisplay = 0;

    static constexpr int baseW = 1080, baseHSimple = 612, baseHPro = 902;
    int baseH = baseHSimple;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NetTuneEditor)
};
