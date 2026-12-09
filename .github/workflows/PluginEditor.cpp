#include "PluginEditor.h"

using namespace netui;
using juce::Colour; using juce::Graphics; using juce::Rectangle;

static juce::Font font (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}
static juce::Font mono (float size)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, juce::Font::bold));
}

// =============================================================================
//  Themes
// =============================================================================
Theme netui::makeTheme (Colour a, Colour b)
{
    Theme t;
    t.accent  = a;
    t.accent2 = b;
    t.bg      = a.withSaturation (std::min (0.7f, a.getSaturation())).withBrightness (0.035f);
    t.panel   = a.withSaturation (std::min (0.45f, a.getSaturation())).withBrightness (0.075f).withAlpha (0.80f);
    t.edge    = a.withSaturation (std::min (0.55f, a.getSaturation())).withBrightness (0.26f);
    t.text    = Colour (0xfff2f4f2).interpolatedWith (a, 0.06f);
    t.dim     = a.withSaturation (std::min (0.25f, a.getSaturation())).withBrightness (0.66f);
    return t;
}

Theme netui::themeFor (int id, Colour customA, Colour customB, float phase)
{
    switch (id)
    {
        case PurpleHaze: return makeTheme (Colour (0xffb26bff), Colour (0xff3dffc0));
        case IceBlue:    return makeTheme (Colour (0xff38d9ff), Colour (0xffa78bff));
        case BloodRed:   return makeTheme (Colour (0xffff2a4d), Colour (0xffff9a3c));
        case Rainbow:
        {
            auto t = makeTheme (Colour::fromHSV (phase, 0.9f, 1.0f, 1.0f), Colour::fromHSV (std::fmod (phase + 0.33f, 1.0f), 0.9f, 1.0f, 1.0f));
            t.bg = Colour (0xff050507); t.panel = Colour (0xd80b0b10); t.text = Colour (0xfff4f4f8); t.dim = Colour (0xff9a9aae);
            return t;
        }
        case Custom:     return makeTheme (customA, customB);
        default:         return makeTheme (Colour (0xff39ff14), Colour (0xff00ffc8)); // Neon Green
    }
}

const Theme& netui::th (const juce::Component& c)
{
    if (auto* l = dynamic_cast<netui::LookAndFeel*> (&c.getLookAndFeel())) return l->theme;
    static const Theme fallback = themeFor (NeonGreen, {}, {}, 0);
    return fallback;
}

void netui::drawPanel (Graphics& g, Rectangle<float> r, const Theme& t, bool active, float radius)
{
    r = r.reduced (0.5f);
    g.setColour (t.panel);
    g.fillRoundedRectangle (r, radius);
    g.setColour (active ? t.accent.withAlpha (0.55f) : t.edge);
    g.drawRoundedRectangle (r, radius, 1.3f);
    if (active)
    {   // soft neon edge glow
        g.setColour (t.accent.withAlpha (0.09f));
        g.drawRoundedRectangle (r.expanded (1.5f), radius + 1.5f, 3.0f);
    }
}

// =============================================================================
//  LookAndFeel
// =============================================================================
netui::LookAndFeel::LookAndFeel() { setTheme (themeFor (NeonGreen, {}, {}, 0), true); }

void netui::LookAndFeel::setTheme (const Theme& t, bool coloursChanged)
{
    theme = t;
    if (! coloursChanged) return;
    setColour (juce::ComboBox::backgroundColourId, t.panel);
    setColour (juce::ComboBox::outlineColourId, t.edge);
    setColour (juce::ComboBox::textColourId, t.text);
    setColour (juce::ComboBox::arrowColourId, t.accent);
    setColour (juce::PopupMenu::backgroundColourId, t.bg.brighter (0.05f));
    setColour (juce::PopupMenu::textColourId, t.text);
    setColour (juce::PopupMenu::headerTextColourId, t.accent);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, t.accent.withAlpha (0.3f));
    setColour (juce::PopupMenu::highlightedTextColourId, t.text);
    setColour (juce::Label::textColourId, t.text);
    setColour (juce::Slider::textBoxTextColourId, t.text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, t.accent.withAlpha (0.4f));
    setColour (juce::TextEditor::highlightColourId, t.accent.withAlpha (0.4f));
    setColour (juce::TextButton::textColourOffId, t.text);
    setColour (juce::TextButton::textColourOnId, t.bg);
    setColour (juce::HyperlinkButton::textColourId, t.accent2);
    setColour (juce::BubbleComponent::backgroundColourId, t.panel);
    setColour (juce::TooltipWindow::backgroundColourId, t.bg);
    setColour (juce::TooltipWindow::textColourId, t.text);
}

juce::Font netui::LookAndFeel::getComboBoxFont (juce::ComboBox&)       { return font (15.0f, true); }
juce::Font netui::LookAndFeel::getPopupMenuFont()                      { return font (15.0f); }
juce::Font netui::LookAndFeel::getTextButtonFont (juce::TextButton& b, int h)
{
    return font (b.getButtonText().length() <= 1 ? (float) h * 0.6f : 12.5f, true);
}

void netui::LookAndFeel::drawPopupMenuBackground (Graphics& g, int w, int h)
{
    g.fillAll (theme.bg.brighter (0.04f));
    g.setColour (theme.accent.withAlpha (0.5f));
    g.drawRect (0, 0, w, h, 1);
}

void netui::LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    const auto& t = theme;
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float size = std::min (b.getWidth(), b.getHeight());
    b = b.withSizeKeepingCentre (size, size);
    const float r = size * 0.5f, cx = b.getCentreX(), cy = b.getCentreY();
    const float thick = std::max (3.0f, size * 0.075f);
    const float angle = start + pos * (end - start);
    const bool on = s.isEnabled();
    // bipolar knobs (gain/pitch) draw from the centre
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float from = bipolar ? (start + end) * 0.5f : start;

    juce::Path track;
    track.addCentredArc (cx, cy, r - thick, r - thick, 0, start, end, true);
    g.setColour (t.edge.withAlpha (0.9f));
    g.strokePath (track, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (cx, cy, r - thick, r - thick, 0, std::min (from, angle), std::max (from, angle), true);
    g.setGradientFill (juce::ColourGradient (t.accent, cx - r, cy, t.accent2, cx + r, cy, false));
    g.setOpacity (on ? 0.22f : 0.06f);
    g.strokePath (val, juce::PathStrokeType (thick * 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setOpacity (on ? 1.0f : 0.3f);
    g.strokePath (val, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float br = r - thick * 2.4f;
    g.setGradientFill (juce::ColourGradient (t.edge.brighter (0.15f), cx, cy - br, t.bg, cx, cy + br, false));
    g.setOpacity (1.0f);
    g.fillEllipse (cx - br, cy - br, br * 2, br * 2);
    g.setColour (t.edge.brighter (0.3f));
    g.drawEllipse (cx - br, cy - br, br * 2, br * 2, 1.0f);

    juce::Path ptr;
    ptr.addRoundedRectangle (-thick * 0.35f, -br + 3.0f, thick * 0.7f, br * 0.45f, thick * 0.35f);
    g.setColour (on ? t.accent : t.dim);
    g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

void netui::LookAndFeel::drawToggleButton (Graphics& g, juce::ToggleButton& b, bool hi, bool)
{
    const auto& t = theme;
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();

    if (b.getButtonText().isEmpty()) // power button
    {
        const float s = std::min (r.getWidth(), r.getHeight());
        auto c = r.withSizeKeepingCentre (s, s).reduced (2.0f);
        g.setColour (on ? t.accent.withAlpha (0.22f) : t.edge.withAlpha (0.4f));
        g.fillEllipse (c);
        g.setColour (on ? t.accent : t.dim.withAlpha (hi ? 1.0f : 0.7f));
        juce::Path p;
        const float cr = c.getWidth() * 0.28f;
        p.addCentredArc (c.getCentreX(), c.getCentreY(), cr, cr, 0, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.drawLine (c.getCentreX(), c.getCentreY() - cr - 1.5f, c.getCentreX(), c.getCentreY() - cr * 0.2f, 1.8f);
        return;
    }
    g.setColour (on ? t.accent.withAlpha (0.25f) : t.edge.withAlpha (0.45f));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (on ? t.accent : t.edge.brighter (0.3f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
    g.setColour (on ? t.text : t.dim);
    g.setFont (font (12.0f, true));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, 1);
}

void netui::LookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (theme.panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (theme.edge.brighter (0.25f));
    g.drawRoundedRectangle (r, 8.0f, 1.2f);
    juce::Path arrow;
    const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 5, ay - 2.5f, ax + 5, ay - 2.5f, ax, ay + 3.5f);
    g.setColour (theme.accent);
    g.fillPath (arrow);
}

void netui::LookAndFeel::drawButtonBackground (Graphics& g, juce::Button& b, const Colour&, bool hi, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    const bool round = b.getButtonText().length() <= 1;
    const float rad = round ? r.getHeight() * 0.5f : 8.0f;
    g.setColour (on ? theme.accent : down ? theme.accent.withAlpha (0.45f) : hi ? theme.accent.withAlpha (0.22f) : theme.panel);
    g.fillRoundedRectangle (r, rad);
    g.setColour (on ? theme.accent : theme.edge.brighter (0.3f));
    g.drawRoundedRectangle (r, rad, 1.2f);
}

// =============================================================================
//  Matrix background
// =============================================================================
MatrixBackground::MatrixBackground() { setInterceptsMouseClicks (false, false); setOpaque (true); }

void MatrixBackground::resized()
{
    const int w = std::max (1, getWidth()), h = std::max (1, getHeight());
    img = juce::Image (juce::Image::ARGB, w, h, true);
    scan = juce::Image (juce::Image::ARGB, w, h, true);
    {
        Graphics g (scan);
        for (int y = 0; y < h; y += 3) { g.setColour (juce::Colours::black.withAlpha (0.22f)); g.fillRect (0, y, w, 1); }
        // vignette
        g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, (float) w * 0.5f, (float) h * 0.45f,
                                                 juce::Colours::black.withAlpha (0.65f), 0.0f, 0.0f, true));
        g.fillAll();
    }
    cols.clear();
    for (int i = 0; i < w / cell + 1; ++i)
        cols.push_back ({ -rng.nextFloat() * 60.0f, 0.18f + rng.nextFloat() * 0.55f, rng.nextFloat() * 6.28f });
}

void MatrixBackground::step (bool animate)
{
    if (! animate || img.isNull()) return;
    const auto& t = th (*this);
    time += 0.033f;
    Graphics g (img);
    // fade previous frame towards transparent (trails)
    g.setColour (t.bg.withAlpha (0.11f));
    g.fillAll();

    static const char glyphs[] = "0123456789ABCDEFNETUN$#%&@*+=<>/|\\:;{}[]?!";
    const int nGlyphs = (int) sizeof (glyphs) - 1;
    g.setFont (mono ((float) cell));
    const int h = getHeight();
    for (size_t i = 0; i < cols.size(); ++i)
    {
        auto& c = cols[i];
        const float wobble = std::sin (time * 0.9f + c.phase + (float) i * 0.31f) * 3.5f;   // the "weird" wave
        const float x = (float) i * cell + wobble;
        const float y = c.y * cell;
        const char ch = glyphs[rng.nextInt (nGlyphs)];
        const juce::String s = juce::String::charToString ((juce::juce_wchar) ch);
        // trail glyph + bright head
        g.setColour (t.accent.withAlpha (0.55f));
        g.drawSingleLineText (s, (int) x, (int) y - cell);
        g.setColour (t.text.interpolatedWith (t.accent2, 0.35f).withAlpha (0.95f));
        g.drawSingleLineText (s, (int) x, (int) y);
        c.y += c.speed;
        if (y > (float) h + cell * 2 && rng.nextFloat() < 0.05f)
        {
            c.y = -rng.nextFloat() * 25.0f;
            c.speed = 0.18f + rng.nextFloat() * 0.55f;
        }
    }
    // occasional glitch tear
    if (rng.nextFloat() < 0.035f)
    {
        const int gy = rng.nextInt (std::max (1, h - 40)), gh = 6 + rng.nextInt (34);
        const int dx = rng.nextInt (61) - 30;
        auto strip = img.getClippedImage ({ 0, gy, img.getWidth(), gh }).createCopy();
        g.drawImageAt (strip, dx, gy);
        g.setColour (t.accent2.withAlpha (0.12f));
        g.fillRect (0, gy, img.getWidth(), gh);
    }
    repaint();
}

void MatrixBackground::paint (Graphics& g)
{
    const auto& t = th (*this);
    g.fillAll (t.bg);
    g.setGradientFill (juce::ColourGradient (t.accent.withAlpha (0.10f), (float) getWidth() * 0.5f, 0.0f,
                                             t.bg.withAlpha (0.0f), (float) getWidth() * 0.5f, (float) getHeight() * 0.6f, true));
    g.fillAll();
    if (img.isValid())
    {
        g.setOpacity (0.8f);
        g.drawImageAt (img, 0, 0);
        g.setOpacity (1.0f);
    }
    g.drawImageAt (scan, 0, 0);
}

// =============================================================================
//  Knob / Module
// =============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& title, bool big) : isBig (big)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 18);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    if (auto* prm = s.getParameter (id))
        slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);

    label.setText (title.toUpperCase(), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (font (big ? 13.5f : 11.0f, true));
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (isBig ? 20 : 16));
    slider.setBounds (r);
    label.setColour (juce::Label::textColourId, th (*this).dim);
}

Module::Module (juce::AudioProcessorValueTreeState& s, const juce::String& t, const juce::String& powerId) : title (t), state (s)
{
    addAndMakeVisible (power);
    power.setTooltip ("Turn " + t + " on / off");
    powerAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, powerId, power);
    power.onStateChange = [this] { refreshEnabled(); repaint(); };
}

void Module::refreshEnabled()
{
    const bool on = power.getToggleState();
    for (auto& k : knobs) k->slider.setEnabled (on);
}

void Module::addExtraToggle (const juce::String& id, const juce::String& txt)
{
    extra = std::make_unique<juce::ToggleButton> (txt);
    addAndMakeVisible (*extra);
    extraAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, id, *extra);
}

void Module::paint (Graphics& g)
{
    const auto& t = th (*this);
    drawPanel (g, getLocalBounds().toFloat(), t, power.getToggleState());
    g.setColour (power.getToggleState() ? t.text : t.dim);
    g.setFont (font (13.0f, true));
    g.drawText (title, getLocalBounds().reduced (12, 8).removeFromTop (20), juce::Justification::centredLeft);
}

void Module::resized()
{
    auto r = getLocalBounds().reduced (8);
    auto top = r.removeFromTop (22);
    power.setBounds (top.removeFromRight (24));
    if (extra != nullptr) extra->setBounds (r.removeFromBottom (24).reduced (6, 0));
    if (knobs.empty()) return;
    const int w = r.getWidth() / (int) knobs.size();
    for (auto& k : knobs) k->setBounds (r.removeFromLeft (w));
}

// =============================================================================
//  Pitch display
// =============================================================================
void PitchDisplay::update (float h, float c, int n, float s)
{
    if (h != hz || c != cents || n != note || s != shift) { hz = h; cents = c; note = n; shift = s; repaint(); }
}

void PitchDisplay::paint (Graphics& g)
{
    const auto& t = th (*this);
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    drawPanel (g, getLocalBounds().toFloat(), t, false, 14.0f);

    auto area = getLocalBounds().reduced (16, 12);
    auto noteArea = area.removeFromTop (area.getHeight() * 52 / 100);
    const bool live = hz > 0.0f && note >= 0;
    const juce::String noteName = live ? juce::String (names[note % 12]) + juce::String (note / 12 - 1) : "--";
    // glow + note
    g.setFont (font ((float) noteArea.getHeight() * 0.8f, true));
    if (live)
    {
        g.setColour (t.accent.withAlpha (0.25f));
        for (int d = -2; d <= 2; d += 4) g.drawText (noteName, noteArea.translated (d, 0), juce::Justification::centred);
    }
    g.setColour (live ? t.text : t.dim);
    g.drawText (noteName, noteArea, juce::Justification::centred);

    auto info = area.removeFromTop (20);
    g.setFont (font (12.0f));
    g.setColour (t.dim);
    g.drawText (live ? juce::String (hz, 1) + " Hz" : "sing into it...", info.removeFromLeft (info.getWidth() / 2), juce::Justification::centredLeft);
    g.drawText (live ? "shift " + juce::String (shift >= 0 ? "+" : "") + juce::String (juce::roundToInt (shift * 100.0f)) + " ct" : "", info, juce::Justification::centredRight);

    area.removeFromTop (6);
    auto bar = area.removeFromTop (14).toFloat();
    g.setColour (t.edge);
    g.fillRoundedRectangle (bar, 7.0f);
    g.setColour (t.dim.withAlpha (0.6f));
    g.fillRect (bar.getCentreX() - 1.0f, bar.getY(), 2.0f, bar.getHeight());
    if (live)
    {
        const float c = juce::jlimit (-50.0f, 50.0f, -cents);
        const float x = bar.getCentreX() + c / 50.0f * (bar.getWidth() * 0.5f - 7.0f);
        g.setColour ((std::abs (c) < 10.0f ? t.accent : t.accent2).withAlpha (0.3f));
        g.fillEllipse (x - 11.0f, bar.getY() - 4.0f, 22.0f, 22.0f);
        g.setColour (std::abs (c) < 10.0f ? t.accent : t.accent2);
        g.fillEllipse (x - 7.0f, bar.getY(), 14.0f, 14.0f);
    }
    auto lbl = area.removeFromTop (16);
    g.setFont (font (10.5f, true));
    g.setColour (t.dim);
    g.drawText ("FLAT", lbl, juce::Justification::centredLeft);
    g.drawText ("IN TUNE", lbl, juce::Justification::centred);
    g.drawText ("SHARP", lbl, juce::Justification::centredRight);
    area.removeFromTop (8);
    g.setFont (font (11.5f));
    g.setColour (t.dim.withAlpha (0.85f));
    g.drawFittedText ("Big note = the note you're tuned to.\nDot = how far off you sang.", area, juce::Justification::centredTop, 2);
}

// =============================================================================
//  EQ graph
// =============================================================================
static const char* kBandShort[nets::kNumEqBands] = { "CUT", "LOW", "LO-MID", "MID", "HI-MID", "HIGH" };

EqGraph::EqGraph (NetTuneProcessor& p) : proc (p) { spectrum.fill (-100.0f); }

Rectangle<float> EqGraph::plot() const { return getLocalBounds().toFloat().reduced (14.0f, 12.0f).withTrimmedTop (22.0f).withTrimmedBottom (14.0f); }
float EqGraph::freqToX (float f) const { auto p = plot(); return p.getX() + p.getWidth() * std::log (f / 20.0f) / std::log (1000.0f); }
float EqGraph::xToFreq (float x) const { auto p = plot(); return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, (x - p.getX()) / p.getWidth())); }
float EqGraph::dbToY (float db) const  { auto p = plot(); return p.getCentreY() - db / 18.0f * p.getHeight() * 0.5f; }
float EqGraph::yToDb (float y) const   { auto p = plot(); return juce::jlimit (-18.0f, 18.0f, (p.getCentreY() - y) / (p.getHeight() * 0.5f) * 18.0f); }

float EqGraph::param (int b, const char* what) const { return proc.apvts.getRawParameterValue (NetTuneProcessor::eqId (b, what))->load(); }

void EqGraph::setParam (int b, const char* what, float plain)
{
    if (auto* prm = proc.apvts.getParameter (NetTuneProcessor::eqId (b, what)))
        prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
}

void EqGraph::gesture (int b, bool begin)
{
    for (auto* w : { "Freq", "Gain", "Q", "On" })
        if (auto* prm = proc.apvts.getParameter (NetTuneProcessor::eqId (b, w)))
            begin ? prm->beginChangeGesture() : prm->endChangeGesture();
}

juce::Point<float> EqGraph::nodePos (int b) const
{
    const float f = param (b, "Freq");
    return { freqToX (f), b == 0 ? dbToY (0.0f) : dbToY (param (b, "Gain")) };
}

void EqGraph::updateAnalyzer()
{
    const int w = proc.anaWrite.load (std::memory_order_acquire);
    for (int i = 0; i < fftSize; ++i)
        fftData[(size_t) i] = proc.anaBuf[(size_t) ((w - fftSize + i) & (NetTuneProcessor::anaSize - 1))];
    window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
    fft.performFrequencyOnlyForwardTransform (fftData.data());
    for (size_t i = 0; i < spectrum.size(); ++i)
    {
        const float db = juce::Decibels::gainToDecibels (fftData[i] / (fftSize * 0.25f), -100.0f);
        spectrum[i] = std::max (db, spectrum[i] - 2.0f);
    }
    repaint();
}

void EqGraph::paint (Graphics& g)
{
    const auto& t = th (*this);
    drawPanel (g, getLocalBounds().toFloat(), t, true, 14.0f);
    g.setColour (t.text);
    g.setFont (font (13.0f, true));
    g.drawText ("PRO EQ", getLocalBounds().reduced (14, 8).removeFromTop (20), juce::Justification::centredLeft);
    g.setColour (t.dim);
    g.setFont (font (11.0f));
    g.drawText ("drag dots: freq + gain   |   wheel: width (Q)   |   double-click: reset",
                getLocalBounds().reduced (14, 8).removeFromTop (20), juce::Justification::centredRight);

    const auto p = plot();
    // grid
    g.setFont (font (10.0f));
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        const float x = freqToX (f);
        g.setColour (t.edge.withAlpha (0.6f));
        g.drawVerticalLine ((int) x, p.getY(), p.getBottom());
        g.setColour (t.dim.withAlpha (0.8f));
        g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), (int) x - 20, (int) p.getBottom() + 1, 40, 12, juce::Justification::centred);
    }
    for (float db : { -12.0f, -6.0f, 0.0f, 6.0f, 12.0f })
    {
        const float y = dbToY (db);
        g.setColour (db == 0.0f ? t.dim.withAlpha (0.5f) : t.edge.withAlpha (0.6f));
        g.drawHorizontalLine ((int) y, p.getX(), p.getRight());
        g.setColour (t.dim.withAlpha (0.7f));
        g.drawText ((db > 0 ? "+" : "") + juce::String ((int) db), (int) p.getX() + 2, (int) y - 12, 30, 12, juce::Justification::left);
    }

    // analyzer
    const double sr = proc.getSampleRateSafe();
    juce::Path spec;
    bool started = false;
    for (float x = p.getX(); x <= p.getRight(); x += 2.0f)
    {
        const float f = xToFreq (x);
        const float bin = f * (float) fftSize / (float) sr;
        const int i0 = juce::jlimit (1, (int) spectrum.size() - 2, (int) bin);
        const float fr = juce::jlimit (0.0f, 1.0f, bin - (float) i0);
        const float db = spectrum[(size_t) i0] * (1 - fr) + spectrum[(size_t) i0 + 1] * fr + 4.5f * std::log2 (f / 1000.0f); // +4.5 dB/oct tilt
        const float y = juce::jmap (juce::jlimit (-90.0f, 0.0f, db), -90.0f, 0.0f, p.getBottom(), p.getY() + p.getHeight() * 0.1f);
        if (! started) { spec.startNewSubPath (x, p.getBottom()); started = true; }
        spec.lineTo (x, y);
    }
    spec.lineTo (p.getRight(), p.getBottom());
    spec.closeSubPath();
    g.setGradientFill (juce::ColourGradient (t.accent2.withAlpha (0.22f), 0, p.getY(), t.accent2.withAlpha (0.02f), 0, p.getBottom(), false));
    g.fillPath (spec);

    // response curve
    std::array<nets::Biquad, nets::kNumEqBands> f;
    std::array<bool, nets::kNumEqBands> on {};
    for (int b = 0; b < nets::kNumEqBands; ++b)
    {
        on[(size_t) b] = param (b, "On") > 0.5f;
        nets::Engine::designBand (f[(size_t) b], b, sr, param (b, "Freq"), param (b, "Gain"), param (b, "Q"));
    }
    juce::Path curve;
    for (float x = p.getX(); x <= p.getRight(); x += 1.5f)
    {
        const double fr = xToFreq (x);
        double db = 0;
        for (size_t b = 0; b < f.size(); ++b) if (on[b]) db += f[b].magnitudeDb (fr, sr);
        const float y = dbToY (juce::jlimit (-19.0f, 19.0f, (float) db));
        if (x == p.getX()) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
    }
    juce::Path fill (curve);
    fill.lineTo (p.getRight(), dbToY (0)); fill.lineTo (p.getX(), dbToY (0)); fill.closeSubPath();
    g.setColour (t.accent.withAlpha (0.10f));
    g.fillPath (fill);
    g.setColour (t.accent.withAlpha (0.25f));
    g.strokePath (curve, juce::PathStrokeType (6.0f));
    g.setColour (t.accent);
    g.strokePath (curve, juce::PathStrokeType (2.2f));

    // nodes
    for (int b = 0; b < nets::kNumEqBands; ++b)
    {
        const auto pt = nodePos (b);
        const Colour c = t.accent.interpolatedWith (t.accent2, (float) b / (nets::kNumEqBands - 1));
        const bool sel = b == selected, isOn = on[(size_t) b];
        const float r = sel ? 9.0f : 7.0f;
        if (sel) { g.setColour (c.withAlpha (0.25f)); g.fillEllipse (pt.x - 15, pt.y - 15, 30, 30); }
        g.setColour (isOn ? c : t.panel);
        g.fillEllipse (pt.x - r, pt.y - r, r * 2, r * 2);
        g.setColour (isOn ? t.bg : c);
        g.drawEllipse (pt.x - r, pt.y - r, r * 2, r * 2, 1.5f);
        g.setColour (isOn ? t.bg : c);
        g.setFont (font (10.0f, true));
        g.drawText (juce::String (b + 1), (int) (pt.x - r), (int) (pt.y - r), (int) (r * 2), (int) (r * 2), juce::Justification::centred);
    }
}

void EqGraph::mouseDown (const juce::MouseEvent& e)
{
    dragging = -1;
    float best = 18.0f;
    for (int b = 0; b < nets::kNumEqBands; ++b)
    {
        const float d = nodePos (b).getDistanceFrom (e.position);
        if (d < best) { best = d; dragging = b; }
    }
    if (dragging >= 0)
    {
        selected = dragging;
        gesture (dragging, true);
        if (param (dragging, "On") < 0.5f) setParam (dragging, "On", 1.0f);
        if (onSelect) onSelect (selected);
        repaint();
    }
}

void EqGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    setParam (dragging, "Freq", xToFreq (e.position.x));
    if (dragging != 0) setParam (dragging, "Gain", yToDb (e.position.y));
    repaint();
}

void EqGraph::mouseUp (const juce::MouseEvent&)
{
    if (dragging >= 0) gesture (dragging, false);
    dragging = -1;
}

void EqGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    for (int b = 0; b < nets::kNumEqBands; ++b)
        if (nodePos (b).getDistanceFrom (e.position) < 18.0f)
        {
            gesture (b, true);
            if (b == 0) setParam (b, "On", param (b, "On") > 0.5f ? 0.0f : 1.0f);
            else setParam (b, "Gain", 0.0f);
            gesture (b, false);
            repaint();
            return;
        }
}

void EqGraph::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (selected <= 0) return;
    gesture (selected, true);
    setParam (selected, "Q", juce::jlimit (0.2f, 10.0f, param (selected, "Q") * std::pow (1.25f, w.deltaY * 4.0f)));
    gesture (selected, false);
    repaint();
}

// =============================================================================
//  Band editor
// =============================================================================
BandEditor::BandEditor (NetTuneProcessor& p) : proc (p)
{
    for (int b = 0; b < nets::kNumEqBands; ++b)
    {
        auto* btn = bandButtons.add (new juce::TextButton (juce::String (b + 1)));
        btn->setClickingTogglesState (true);
        btn->setRadioGroupId (4711);
        btn->setTooltip (kBandShort[b]);
        btn->onClick = [this, b] { setBand (b); if (onSelect) onSelect (b); };
        addAndMakeVisible (btn);
    }
    addAndMakeVisible (bandOn);
    setBand (3);
}

void BandEditor::setBand (int b)
{
    band = b;
    bandButtons[b]->setToggleState (true, juce::dontSendNotification);
    onAtt.reset();
    onAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, NetTuneProcessor::eqId (b, "On"), bandOn);
    freq = std::make_unique<Knob> (proc.apvts, NetTuneProcessor::eqId (b, "Freq"), "Freq");
    gain = std::make_unique<Knob> (proc.apvts, NetTuneProcessor::eqId (b, "Gain"), "Gain");
    q    = std::make_unique<Knob> (proc.apvts, NetTuneProcessor::eqId (b, "Q"), b == 1 || b == 5 ? "Slope" : "Width (Q)");
    for (auto* k : { freq.get(), gain.get(), q.get() }) addAndMakeVisible (*k);
    gain->setEnabled (b != 0);
    q->setEnabled (b != 0);
    gain->setAlpha (b != 0 ? 1.0f : 0.35f);
    q->setAlpha (b != 0 ? 1.0f : 0.35f);
    resized();
    repaint();
}

void BandEditor::paint (Graphics& g)
{
    const auto& t = th (*this);
    drawPanel (g, getLocalBounds().toFloat(), t, true, 14.0f);
    auto r = getLocalBounds().reduced (14, 8);
    g.setColour (t.text);
    g.setFont (font (13.0f, true));
    g.drawText ("BAND " + juce::String (band + 1) + "  " + kBandShort[band], r.removeFromTop (20), juce::Justification::centredLeft);
}

void BandEditor::resized()
{
    auto r = getLocalBounds().reduced (12, 8);
    r.removeFromTop (26);
    auto row = r.removeFromTop (28);
    const int bw = row.getWidth() / nets::kNumEqBands;
    for (auto* b : bandButtons) b->setBounds (row.removeFromLeft (bw).reduced (2, 0));
    r.removeFromTop (8);
    bandOn.setBounds (r.removeFromBottom (24).withSizeKeepingCentre (110, 24));
    if (freq == nullptr) return;
    const int kw = r.getWidth() / 3;
    freq->setBounds (r.removeFromLeft (kw));
    gain->setBounds (r.removeFromLeft (kw));
    q->setBounds (r);
}

// =============================================================================
//  Info page
// =============================================================================
InfoPage::InfoPage()
{
    igLink.setFont (font (18.0f, true), false);
    addAndMakeVisible (igLink);
}

void InfoPage::paint (Graphics& g)
{
    const auto& t = th (*this);
    g.fillAll (t.bg.withAlpha (0.93f));
    auto r = getLocalBounds().withSizeKeepingCentre (860, 470);
    g.setColour (t.bg);
    g.fillRoundedRectangle (r.toFloat(), 18.0f);
    drawPanel (g, r.toFloat(), t, true, 18.0f);

    auto tx = r.reduced (30, 24);
    g.setGradientFill (juce::ColourGradient (t.accent, (float) tx.getX() + 200, 0, t.accent2, (float) tx.getRight() - 200, 0, false));
    g.setFont (font (46.0f, true));
    g.drawText ("NET TUNE", tx.removeFromTop (54), juce::Justification::centred);
    g.setColour (t.dim);
    g.setFont (font (13.0f));
    g.drawText ("version 2.0  |  zero-latency vocal tuner + full vocal chain", tx.removeFromTop (20), juce::Justification::centred);
    tx.removeFromTop (14);
    g.setColour (t.text);
    g.setFont (font (22.0f, true));
    g.drawText ("brought to you by netbtw on IG", tx.removeFromTop (30), juce::Justification::centred);
    tx.removeFromTop (40);

    g.setFont (font (14.5f));
    g.setColour (t.text.withAlpha (0.8f));
    const juce::String help =
        "HOW TO USE\n\n"
        "1. Set KEY + SCALE to your beat.  2. Pick a mode from PRESET.  3. Rap / sing.\n"
        "SIMPLE = quick knobs.  PRO = hands-on EQ (drag the dots) + FX lab.\n"
        "RETUNE: lower = harder (0 = robot).  HUMANIZE keeps slides & vibrato.  PITCH moves your voice (stays in key).\n"
        "CLEAN cuts room noise.  NT1 FIX tightens boom + harsh edge.  COMP evens you out.\n"
        "ENHANCE = presence + air, GRIT = distortion.  SOOTHE smooths harshness, DE-ESS calms S's.\n"
        "FX: CHORUS = subtle presence/width, FLANGE = texture, SPACE = reverb.\n"
        "THEME: neon green, rainbow, your own colours, matrix background on/off.\n\n"
        "Artist modes are inspired by each artist's sound - not official or endorsed.\n"
        "Click anywhere to close.";
    g.drawFittedText (help, tx, juce::Justification::centredTop, 16, 1.0f);
}

void InfoPage::resized()
{
    const auto card = getLocalBounds().withSizeKeepingCentre (860, 470);
    igLink.setBounds (card.getCentreX() - 140, card.getY() + 24 + 54 + 20 + 14 + 30 + 4, 280, 30);
}

// =============================================================================
//  Custom colour panel
// =============================================================================
CustomColourPanel::CustomColourPanel (Colour a, Colour b, std::function<void (Colour, Colour)> onChange) : cb (std::move (onChange))
{
    selA.setCurrentColour (a); selB.setCurrentColour (b);
    for (auto* s : { &selA, &selB })
    {
        s->setColour (juce::ColourSelector::backgroundColourId, juce::Colours::transparentBlack);
        s->addChangeListener (this);
        addAndMakeVisible (*s);
    }
    setSize (560, 330);
}

void CustomColourPanel::paint (Graphics& g)
{
    g.setColour (juce::Colours::white);
    g.setFont (font (13.0f, true));
    g.drawText ("MAIN COLOUR", 0, 0, getWidth() / 2, 22, juce::Justification::centred);
    g.drawText ("SECOND COLOUR", getWidth() / 2, 0, getWidth() / 2, 22, juce::Justification::centred);
}

void CustomColourPanel::resized()
{
    auto r = getLocalBounds().withTrimmedTop (24);
    selA.setBounds (r.removeFromLeft (getWidth() / 2).reduced (4));
    selB.setBounds (r.reduced (4));
}

void CustomColourPanel::changeListenerCallback (juce::ChangeBroadcaster*)
{
    if (cb) cb (selA.getCurrentColour().withAlpha (1.0f), selB.getCurrentColour().withAlpha (1.0f));
}

// =============================================================================
//  Editor
// =============================================================================
static juce::PropertiesFile::Options settingsOptions()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "NetTune";
    o.folderName = "NetTune";
    o.filenameSuffix = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    return o;
}

NetTuneEditor::NetTuneEditor (NetTuneProcessor& p)
    : AudioProcessorEditor (&p), proc (p), eqGraph (p), bandEditor (p)
{
    setLookAndFeel (&lnf);
    auto& s = proc.apvts;
    const double savedScale = juce::jlimit (0.6, 1.5, (double) proc.apvts.state.getProperty ("uiScale", 1.0));

    addAndMakeVisible (content);
    content.addAndMakeVisible (matrix);
    decor.owner = this;
    decor.setInterceptsMouseClicks (false, false);
    content.addAndMakeVisible (decor);

    // ---- top bar
    const auto& list = netPresets();
    int lastGroup = -1;
    for (size_t i = 0; i < list.size(); ++i)
    {
        if (list[i].group != lastGroup)
        {
            lastGroup = list[i].group;
            presetBox.addSectionHeading (lastGroup == 0 ? "V2 MODES" : "V1 CLASSICS");
        }
        presetBox.addItem (list[i].name, (int) i + 1);
    }
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) proc.applyPreset (presetBox.getSelectedId() - 1); };
    content.addAndMakeVisible (presetBox);

    auto step = [this] (int d)
    {
        const int n = (int) netPresets().size();
        proc.applyPreset ((proc.getCurrentProgram() + d + n) % n);
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    };
    prevButton.onClick = [step] { step (-1); };
    nextButton.onClick = [step] { step (1); };
    content.addAndMakeVisible (prevButton);
    content.addAndMakeVisible (nextButton);

    keyBox.addItemList (s.getParameter ("key")->getAllValueStrings(), 1);
    scaleBox.addItemList (s.getParameter ("scale")->getAllValueStrings(), 1);
    keyAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, "key", keyBox);
    scaleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, "scale", scaleBox);
    content.addAndMakeVisible (keyBox);
    content.addAndMakeVisible (scaleBox);

    for (auto* b : { &simpleButton, &proButton })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (99);
        content.addAndMakeVisible (*b);
    }
    simpleButton.onClick = [this] { setProMode (false, true); };
    proButton.onClick = [this] { setProMode (true, true); };
    simpleButton.setTooltip ("Simple: quick knobs");
    proButton.setTooltip ("Pro: hands-on EQ + FX lab");

    themeButton.onClick = [this] { showThemeMenu(); };
    content.addAndMakeVisible (themeButton);
    infoButton.onClick = [this] { info.setVisible (true); info.toFront (false); };
    content.addAndMakeVisible (infoButton);

    // ---- hero row
    tunePowerAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, "tuneOn", tunePower);
    content.addAndMakeVisible (tunePower);
    content.addAndMakeVisible (pitch);
    retune     = std::make_unique<netui::Knob> (s, "retune", "Retune Speed", true);
    humanize   = std::make_unique<netui::Knob> (s, "humanize", "Humanize", true);
    amount     = std::make_unique<netui::Knob> (s, "amount", "Amount", true);
    voicePitch = std::make_unique<netui::Knob> (s, "pitch", "Pitch", true);
    for (auto* k : { retune.get(), humanize.get(), amount.get(), voicePitch.get() }) content.addAndMakeVisible (*k);
    tunePower.onStateChange = [this]
    {
        const bool on = tunePower.getToggleState();
        for (auto* k : { retune.get(), humanize.get(), amount.get(), voicePitch.get() }) k->slider.setEnabled (on);
        decor.repaint();
    };
    outKnob = std::make_unique<netui::Knob> (s, "output", "Output");
    content.addAndMakeVisible (*outKnob);

    // ---- modules
    auto mod = [&] (const char* title, const char* powerId) { modules.push_back (std::make_unique<netui::Module> (s, title, powerId)); return modules.back().get(); };
    using K = netui::Knob;
    auto* clean = mod ("CLEAN", "cleanOn");     clean->add (std::make_unique<K> (s, "isolate", "Isolate"));
    auto* eq    = mod ("EQ", "eqOn");           eq->add (std::make_unique<K> (s, "body", "Body"));  eq->add (std::make_unique<K> (s, "air", "Air"));
                                                eq->addExtraToggle ("nt1Fix", "NT1 FIX");
    auto* comp  = mod ("COMP", "compOn");       comp->add (std::make_unique<K> (s, "comp", "Compress"));
    auto* enh   = mod ("ENHANCE", "enhanceOn"); enh->add (std::make_unique<K> (s, "enhance", "Enhance")); enh->add (std::make_unique<K> (s, "grit", "Grit"));
    auto* soo   = mod ("SOOTHE", "sootheOn");   soo->add (std::make_unique<K> (s, "soothe", "Soothe"));  soo->add (std::make_unique<K> (s, "deess", "De-Ess"));
    auto* fx    = mod ("FX", "fxOn");           fx->add (std::make_unique<K> (s, "chorus", "Chorus")); fx->add (std::make_unique<K> (s, "flange", "Flange")); fx->add (std::make_unique<K> (s, "space", "Space"));
    auto* wid   = mod ("WIDTH", "widthOn");     wid->add (std::make_unique<K> (s, "width", "Width"));
    for (auto& m : modules) content.addAndMakeVisible (*m);

    // ---- pro row
    eqGraph.onSelect = [this] (int b) { bandEditor.setBand (b); };
    bandEditor.onSelect = [this] (int b) { eqGraph.selected = b; eqGraph.repaint(); };
    content.addChildComponent (eqGraph);
    content.addChildComponent (bandEditor);
    chorusRate = std::make_unique<K> (s, "chorusRate", "Chorus Rate");
    flangeRate = std::make_unique<K> (s, "flangeRate", "Flange Rate");
    flangeFb   = std::make_unique<K> (s, "flangeFb", "Feedback");
    spaceSize  = std::make_unique<K> (s, "spaceSize", "Space Size");
    for (auto* k : { chorusRate.get(), flangeRate.get(), flangeFb.get(), spaceSize.get() }) content.addChildComponent (*k);

    content.addChildComponent (info);

    // ---- theme + mode from saved state (falls back to your global default)
    loadThemeSettings();
    applyTheme (true);
    proMode = (bool) proc.apvts.state.getProperty ("proMode", false);
    (proMode ? proButton : simpleButton).setToggleState (true, juce::dontSendNotification);

    baseH = proMode ? baseHPro : baseHSimple;
    setResizable (true, true);
    setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 3 / 2, baseH * 3 / 2);
    getConstrainer()->setFixedAspectRatio ((double) baseW / (double) baseH);
    setProMode (proMode, false);
    setSize (juce::roundToInt (baseW * savedScale), juce::roundToInt (baseH * savedScale));
    ready = true;
    startTimerHz (30);
}

NetTuneEditor::~NetTuneEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void NetTuneEditor::loadThemeSettings()
{
    auto& st = proc.apvts.state;
    if (st.hasProperty ("theme"))
    {
        themeId  = (int) st.getProperty ("theme");
        customA  = Colour::fromString (st.getProperty ("colA", customA.toString()).toString());
        customB  = Colour::fromString (st.getProperty ("colB", customB.toString()).toString());
        matrixOn = (bool) st.getProperty ("matrix", true);
        return;
    }
    juce::PropertiesFile pf (settingsOptions());
    themeId  = pf.getIntValue ("theme", netui::NeonGreen);
    customA  = Colour::fromString (pf.getValue ("colA", customA.toString()));
    customB  = Colour::fromString (pf.getValue ("colB", customB.toString()));
    matrixOn = pf.getBoolValue ("matrix", true);
}

void NetTuneEditor::saveThemeSettings()
{
    auto& st = proc.apvts.state;
    st.setProperty ("theme", themeId, nullptr);
    st.setProperty ("colA", customA.toString(), nullptr);
    st.setProperty ("colB", customB.toString(), nullptr);
    st.setProperty ("matrix", matrixOn, nullptr);
    juce::PropertiesFile pf (settingsOptions());   // also becomes the default for new Net Tune instances
    pf.setValue ("theme", themeId);
    pf.setValue ("colA", customA.toString());
    pf.setValue ("colB", customB.toString());
    pf.setValue ("matrix", matrixOn);
    pf.saveIfNeeded();
}

void NetTuneEditor::applyTheme (bool coloursChanged)
{
    lnf.setTheme (netui::themeFor (themeId, customA, customB, rainbowPhase), coloursChanged);
    if (coloursChanged) sendLookAndFeelChange();
    content.repaint();
}

void NetTuneEditor::showThemeMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("THEME");
    m.addItem (netui::NeonGreen,  "Neon Green (default)", true, themeId == netui::NeonGreen);
    m.addItem (netui::PurpleHaze, "Purple Haze (v1)",     true, themeId == netui::PurpleHaze);
    m.addItem (netui::IceBlue,    "Ice Blue",             true, themeId == netui::IceBlue);
    m.addItem (netui::BloodRed,   "Blood Red",            true, themeId == netui::BloodRed);
    m.addItem (netui::Rainbow,    "Rainbow (animated)",   true, themeId == netui::Rainbow);
    m.addItem (netui::Custom,     "Custom colours...",    true, themeId == netui::Custom);
    m.addSeparator();
    m.addItem (100, "Matrix background", true, matrixOn);
    m.addItem (101, "Reset window size");

    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&themeButton), [this] (int r)
    {
        if (r <= 0) return;
        if (r == 100) { matrixOn = ! matrixOn; saveThemeSettings(); content.repaint(); return; }
        if (r == 101) { setSize (baseW, baseH); return; }
        themeId = r;
        saveThemeSettings();
        applyTheme (true);
        if (r == netui::Custom)
        {
            auto panel = std::make_unique<netui::CustomColourPanel> (customA, customB, [safe = juce::Component::SafePointer<NetTuneEditor> (this)] (Colour a, Colour b)
            {
                if (safe == nullptr) return;
                safe->customA = a; safe->customB = b; safe->themeId = netui::Custom;
                safe->saveThemeSettings();
                safe->applyTheme (true);
            });
            juce::CallOutBox::launchAsynchronously (std::move (panel), getLocalArea (&content, themeButton.getBounds()), this);
        }
    });
}

void NetTuneEditor::setProMode (bool pro, bool resizeWindow)
{
    proMode = pro;
    proc.apvts.state.setProperty ("proMode", pro, nullptr);
    eqGraph.setVisible (pro);
    bandEditor.setVisible (pro);
    for (auto* k : { chorusRate.get(), flangeRate.get(), flangeFb.get(), spaceSize.get() }) k->setVisible (pro);
    const int newH = pro ? baseHPro : baseHSimple;
    if (newH != baseH || ! resizeWindow)
    {
        const double scale = getWidth() > 0 ? (double) getWidth() / baseW : 1.0;
        baseH = newH;
        if (auto* c = getConstrainer())
        {
            c->setFixedAspectRatio ((double) baseW / (double) baseH);
            setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 3 / 2, baseH * 3 / 2);
        }
        if (resizeWindow) setSize (juce::roundToInt (baseW * scale), juce::roundToInt (baseH * scale));
    }
    layoutContent();
}

void NetTuneEditor::timerCallback()
{
    if (themeId == netui::Rainbow)
    {
        rainbowPhase = std::fmod (rainbowPhase + 0.004f, 1.0f);
        applyTheme (false);
    }
    matrix.step (matrixOn);
    if (proMode) eqGraph.updateAnalyzer();

    pitch.update (proc.meterHz.load(), proc.meterCents.load(), proc.meterNote.load(), proc.meterShift.load());
    grDisplay  = grDisplay * 0.7f + proc.meterGr.load() * 0.3f;
    outDisplay = std::max (outDisplay * 0.85f, proc.meterOut.load());
    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    if (! matrixOn) decor.repaint (meterArea);
}

void NetTuneEditor::paint (Graphics& g) { g.fillAll (lnf.theme.bg); }

void NetTuneEditor::resized()
{
    const float scale = (float) getWidth() / (float) baseW;
    content.setTransform (juce::AffineTransform::scale (scale));
    content.setBounds (0, 0, baseW, baseH);
    if (ready) proc.apvts.state.setProperty ("uiScale", scale, nullptr);
    layoutContent();
}

void NetTuneEditor::layoutContent()
{
    content.setSize (baseW, baseH);
    matrix.setBounds (content.getLocalBounds());
    decor.setBounds (content.getLocalBounds());
    info.setBounds (content.getLocalBounds());

    auto r = content.getLocalBounds().reduced (20, 14);
    auto top = r.removeFromTop (46);
    top.removeFromLeft (230);
    infoButton.setBounds (top.removeFromRight (34).withSizeKeepingCentre (32, 32));
    top.removeFromRight (8);
    themeButton.setBounds (top.removeFromRight (74).withTrimmedTop (14));
    top.removeFromRight (10);
    auto modeArea = top.removeFromRight (128).withTrimmedTop (14);
    simpleButton.setBounds (modeArea.removeFromLeft (66));
    proButton.setBounds (modeArea);
    top.removeFromRight (12);
    scaleBox.setBounds (top.removeFromRight (156).withTrimmedTop (14));
    top.removeFromRight (8);
    keyBox.setBounds (top.removeFromRight (72).withTrimmedTop (14));
    top.removeFromRight (12);
    auto pre = top.withTrimmedTop (14);
    nextButton.setBounds (pre.removeFromRight (30));
    pre.removeFromRight (4);
    presetBox.setBounds (pre.removeFromRight (pre.getWidth() - 34));
    pre.removeFromRight (4);
    prevButton.setBounds (pre);

    r.removeFromTop (12);
    auto hero = r.removeFromTop (272);
    pitch.setBounds (hero.removeFromLeft (310));
    hero.removeFromLeft (12);
    meterArea = hero.removeFromRight (140);
    outKnob->setBounds (meterArea.reduced (6).withTrimmedTop (26).withTrimmedRight (54).withSizeKeepingCentre (78, 120));
    hero.removeFromRight (12);
    tunePanel = hero;
    auto tp = hero.reduced (14, 10);
    tunePower.setBounds (tp.removeFromTop (22).removeFromRight (24));
    tp.removeFromTop (8);
    const int kw = tp.getWidth() / 4;
    for (auto* k : { retune.get(), humanize.get(), amount.get() }) k->setBounds (tp.removeFromLeft (kw).reduced (4));
    voicePitch->setBounds (tp.reduced (4));

    if (proMode)
    {
        r.removeFromTop (12);
        proRow = r.removeFromTop (278);
        auto pr = proRow;
        fxLabArea = pr.removeFromRight (210);
        pr.removeFromRight (12);
        bandEditor.setBounds (pr.removeFromRight (280));
        pr.removeFromRight (12);
        eqGraph.setBounds (pr);
        auto fl = fxLabArea.reduced (10, 8).withTrimmedTop (26);
        auto row1 = fl.removeFromTop (fl.getHeight() / 2);
        chorusRate->setBounds (row1.removeFromLeft (row1.getWidth() / 2));
        flangeRate->setBounds (row1);
        flangeFb->setBounds (fl.removeFromLeft (fl.getWidth() / 2));
        spaceSize->setBounds (fl);
    }

    r.removeFromTop (12);
    const int units[] = { 1, 2, 1, 2, 2, 3, 1 };
    const int totalUnits = 12, gap = 9;
    const int unitW = (r.getWidth() - gap * ((int) modules.size() - 1)) / totalUnits;
    for (size_t i = 0; i < modules.size(); ++i)
    {
        modules[i]->setBounds (i + 1 == modules.size() ? r : r.removeFromLeft (unitW * units[i]));
        r.removeFromLeft (gap);
    }
    content.repaint();
}

void NetTuneEditor::paintContent (Graphics& g)
{
    const auto& t = lnf.theme;
    // logo
    auto top = content.getLocalBounds().reduced (20, 14).removeFromTop (46);
    auto logo = top.removeFromLeft (230);
    g.setFont (font (36.0f, true));
    g.setColour (t.accent.withAlpha (0.28f));
    for (int d : { -2, 2 }) g.drawText ("NET TUNE", logo.translated (d, 0).withTrimmedRight (40), juce::Justification::centredLeft);
    g.setGradientFill (juce::ColourGradient (t.accent, (float) logo.getX(), 0, t.accent2, (float) logo.getX() + 180.0f, 0, false));
    g.drawText ("NET TUNE", logo.withTrimmedRight (40), juce::Justification::centredLeft);
    auto badge = Rectangle<float> ((float) logo.getRight() - 40.0f, (float) logo.getCentreY() - 10.0f, 30.0f, 20.0f);
    g.setColour (t.accent);
    g.fillRoundedRectangle (badge, 6.0f);
    g.setColour (t.bg);
    g.setFont (font (12.0f, true));
    g.drawText ("v2", badge, juce::Justification::centred);

    g.setColour (t.dim);
    g.setFont (font (10.5f, true));
    g.drawText ("PRESET", presetBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("KEY", keyBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("SCALE", scaleBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("MODE", simpleButton.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);

    // tune panel
    drawPanel (g, tunePanel.toFloat(), t, tunePower.getToggleState(), 14.0f);
    g.setColour (tunePower.getToggleState() ? t.text : t.dim);
    g.setFont (font (13.0f, true));
    g.drawText ("TUNE", tunePanel.reduced (14, 10).removeFromTop (20), juce::Justification::centredLeft);
    g.setColour (t.dim);
    g.setFont (font (11.0f));
    g.drawText ("0 ms latency", tunePanel.reduced (44, 10).removeFromTop (20), juce::Justification::centredRight);

    // FX lab
    if (proMode)
    {
        drawPanel (g, fxLabArea.toFloat(), t, true, 14.0f);
        g.setColour (t.text);
        g.setFont (font (13.0f, true));
        g.drawText ("FX LAB", fxLabArea.reduced (14, 8).removeFromTop (20), juce::Justification::centredLeft);
    }

    // output meter
    drawPanel (g, meterArea.toFloat(), t, false);
    auto mm = meterArea.reduced (12, 10);
    g.setColour (t.text);
    g.setFont (font (13.0f, true));
    g.drawText ("OUT", mm.removeFromTop (20), juce::Justification::centredLeft);
    auto bars = mm.removeFromRight (46);
    auto outBar = bars.removeFromLeft (18).toFloat(); bars.removeFromLeft (10);
    auto grBar  = bars.removeFromLeft (18).toFloat();
    auto drawBar = [&] (Rectangle<float> b, float frac, Colour c, bool fromTop)
    {
        g.setColour (t.edge); g.fillRoundedRectangle (b, 4.0f);
        frac = juce::jlimit (0.0f, 1.0f, frac);
        auto f = fromTop ? b.withHeight (b.getHeight() * frac) : b.withTrimmedTop (b.getHeight() * (1.0f - frac));
        g.setColour (c); g.fillRoundedRectangle (f, 4.0f);
    };
    const float outDb = juce::Decibels::gainToDecibels (outDisplay, -60.0f);
    drawBar (outBar.withTrimmedBottom (14), (outDb + 60.0f) / 60.0f, outDb > -1.0f ? Colour (0xffff3b5c) : t.accent, false);
    drawBar (grBar.withTrimmedBottom (14),  grDisplay / 15.0f, t.accent2, true);
    g.setColour (t.dim); g.setFont (font (9.5f, true));
    g.drawText ("LVL", outBar.removeFromBottom (12), juce::Justification::centred);
    g.drawText ("GR",  grBar.removeFromBottom (12), juce::Justification::centred);
}
