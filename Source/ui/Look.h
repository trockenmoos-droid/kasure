// KASURE — visual language: handmade paper, dry ink brush, moss
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace ks::ui
{
namespace col
{
    const juce::Colour moss     { 0xff182016 };   // around the paper
    const juce::Colour mossDeep { 0xff10160f };
    const juce::Colour paper    { 0xffe8e2d2 };
    const juce::Colour paperLt  { 0xfff1ece0 };
    const juce::Colour paperDk  { 0xffd8d0bc };
    const juce::Colour ink      { 0xff16140f };
    const juce::Colour inkSoft  { 0xff514c42 };
    const juce::Colour inkFaint { 0xff9a9382 };
    const juce::Colour green    { 0xff4a6629 };   // moss green accent
    const juce::Colour lichen   { 0xffa7c266 };   // lichen green highlight
    const juce::Colour wood     { 0xff2a2218 };   // scroll rods
}

inline juce::Font font (float h, bool bold = false, float tracking = 0.0f)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain).withKerningFactor (tracking));
}

inline float hash01 (int i, int seed)
{
    uint32_t h = (uint32_t) i * 2654435761u + (uint32_t) seed * 40503u + 0x9e37u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
    return (float) (h & 0xffff) / 65535.0f;
}

// smooth 1-D value noise, 0..1
inline float vnoise (float x, int seed)
{
    const int i = (int) std::floor (x);
    const float f = x - (float) i, u = f * f * (3.0f - 2.0f * f);
    return hash01 (i, seed) * (1.0f - u) + hash01 (i + 1, seed) * u;
}

//==============================================================================
// The kasure brush: a stroke built from separate bristle lines. With little ink (dry) the
// bristles split apart and leave gaps; with much ink (wet) they merge into one body.
//   pts   : the path of the brush centre
//   width : brush width in px     wet : 0 dry .. 1 wet
inline void kasureStroke (juce::Graphics& g, const juce::Array<juce::Point<float>>& pts, float width, float wet,
                          juce::Colour c, int seed, int bristles = 9, float taper = 0.25f)
{
    if (pts.size() < 2) return;
    wet = juce::jlimit (0.0f, 1.0f, wet);
    const float dry = 1.0f - wet;
    float total = 0;
    for (int i = 1; i < pts.size(); ++i) total += pts[i].getDistanceFrom (pts[i - 1]);
    if (total <= 0) return;

    // wet: a soft body underneath that binds the bristles
    if (wet > 0.15f)
    {
        juce::Path body;
        body.startNewSubPath (pts[0]);
        for (int i = 1; i < pts.size(); ++i) body.lineTo (pts[i]);
        g.setColour (c.withMultipliedAlpha (0.55f * wet));
        g.strokePath (body, juce::PathStrokeType (width * (0.55f + 0.4f * wet), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const float thin = width / (float) bristles;
    for (int b = 0; b < bristles; ++b)
    {
        const float off = ((float) b + 0.5f) / (float) bristles - 0.5f;
        const float gapThresh = 0.12f + 0.62f * dry * (0.6f + 0.8f * std::abs (off));   // outer bristles run dry first
        const float bw = thin * (0.6f + 1.4f * wet) * (0.7f + 0.6f * hash01 (b, seed));
        juce::Path p;
        bool open = false;
        float s = 0;
        for (int i = 0; i < pts.size(); ++i)
        {
            if (i > 0) s += pts[i].getDistanceFrom (pts[i - 1]);
            const float t = s / total;
            const auto dir = (i < pts.size() - 1 ? pts[i + 1] - pts[i] : pts[i] - pts[i - 1]);
            const float len = juce::jmax (0.001f, dir.getDistanceFromOrigin());
            const juce::Point<float> nrm (-dir.y / len, dir.x / len);
            const float tap = 1.0f - taper * std::pow (t, 3.0f);   // the brush lifts towards the end
            const float wobble = (vnoise (s * 0.08f, seed + b * 7) - 0.5f) * dry * 2.5f;
            const auto q = pts[i] + nrm * (off * width * tap + wobble);
            const bool ink = vnoise (s * (0.05f + 0.1f * dry) + (float) b * 3.1f, seed + b) > gapThresh * (0.5f + t);
            if (ink) { if (! open) { p.startNewSubPath (q); open = true; } else p.lineTo (q); }
            else open = false;
        }
        g.setColour (c.withMultipliedAlpha (0.55f + 0.4f * hash01 (b + 40, seed)));
        g.strokePath (p, juce::PathStrokeType (bw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

inline juce::Array<juce::Point<float>> arcPoints (juce::Point<float> c, float r, float a0, float a1, int seed, float wobble = 0.6f)
{
    juce::Array<juce::Point<float>> pts;
    const int n = juce::jmax (6, (int) (std::abs (a1 - a0) * r / 2.5f));
    for (int i = 0; i <= n; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / (float) n;
        const float rr = r + (vnoise ((float) i * 0.4f, seed) - 0.5f) * wobble * 2.0f;
        pts.add (c + juce::Point<float> (std::sin (a) * rr, -std::cos (a) * rr));
    }
    return pts;
}

inline juce::Array<juce::Point<float>> linePoints (float x0, float x1, float y, int seed, float wobble = 1.2f)
{
    juce::Array<juce::Point<float>> pts;
    const int n = juce::jmax (4, (int) ((x1 - x0) / 4.0f));
    for (int i = 0; i <= n; ++i)
        pts.add ({ x0 + (x1 - x0) * (float) i / (float) n, y + (vnoise ((float) i * 0.3f, seed) - 0.5f) * wobble * 2.0f });
    return pts;
}

//==============================================================================
class Look : public juce::LookAndFeel_V4
{
public:
    Look()
    {
        setColour (juce::PopupMenu::backgroundColourId, col::paperLt);
        setColour (juce::PopupMenu::textColourId, col::ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::green);
        setColour (juce::PopupMenu::highlightedTextColourId, col::paperLt);
        setColour (juce::PopupMenu::headerTextColourId, col::green);
        setColour (juce::ComboBox::textColourId, col::ink);
        setColour (juce::ComboBox::backgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::ComboBox::outlineColourId, col::inkFaint);
        setColour (juce::ComboBox::arrowColourId, col::inkSoft);
        setColour (juce::TextButton::textColourOffId, col::ink);
        setColour (juce::TextButton::textColourOnId, col::paperLt);
        setColour (juce::Label::textColourId, col::ink);
        setColour (juce::TooltipWindow::backgroundColourId, col::ink);
        setColour (juce::TooltipWindow::textColourId, col::paperLt);
        setColour (juce::BubbleComponent::backgroundColourId, col::ink);
        setColour (juce::BubbleComponent::outlineColourId, col::ink);
        setColour (juce::Slider::textBoxTextColourId, col::paperLt);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        const auto b = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3);
        const bool isWet = s.getProperties().contains ("wetKnob");
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * (isWet ? 0.41f : 0.5f) - 4.0f;
        const auto c = b.getCentre();
        const int seed = (int) (s.getName().hashCode() & 0x7fff);
        const bool hot = s.isMouseOverOrDragging();
        const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;

        // the track: a faint, very dry brush ring
        kasureStroke (g, arcPoints (c, r, a0, a1, seed), r * 0.2f, 0.08f, col::inkFaint.withAlpha (0.55f), seed, 6, 0.0f);

        // the value: moss green ink; the NAESSE knob paints with its own wetness
        const float av = a0 + pos * (a1 - a0);
        const float from = bipolar ? (a0 + a1) * 0.5f : a0;
        if (std::abs (av - from) > 0.01f)
        {
            const float wet = isWet ? pos : 0.7f;
            const auto colour = isWet ? col::ink.interpolatedWith (col::green, 0.25f) : col::green;
            kasureStroke (g, arcPoints (c, r, juce::jmin (from, av), juce::jmax (from, av), seed + 1),
                          r * (isWet ? 0.34f : 0.26f) * (hot ? 1.12f : 1.0f), wet, colour, seed + 1, isWet ? 11 : 7, 0.3f);
        }
        // pointer: a short ink stroke towards the centre
        const juce::Point<float> dir (std::sin (av), -std::cos (av));
        juce::Path pt;
        pt.startNewSubPath (c + dir * (r * 0.18f));
        pt.lineTo (c + dir * (r * 0.72f));
        g.setColour (col::ink);
        g.strokePath (pt, juce::PathStrokeType (juce::jmax (2.0f, r * 0.09f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.fillEllipse (juce::Rectangle<float> (r * 0.2f, r * 0.2f).withCentre (c));
    }

    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (font (12.0f));
        return l;
    }

    void drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>& body) override
    {
        g.setColour (col::ink.withAlpha (0.92f));
        g.fillRoundedRectangle (body, 3.0f);
    }
    juce::Font getSliderPopupFont (juce::Slider&) override { return font (13.0f, true); }
    int getSliderPopupPlacement (juce::Slider&) override { return juce::BubbleComponent::above; }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const auto b = juce::Rectangle<int> (0, 0, w, h).toFloat();
        g.setColour (col::paperDk.withAlpha (box.isMouseOver() ? 0.85f : 0.45f));
        g.fillRoundedRectangle (b.reduced (0.5f), 2.0f);
        kasureStroke (g, linePoints (3, (float) w - 3, (float) h - 2.5f, (int) (box.getName().hashCode() & 0xff), 0.6f),
                      3.0f, 0.3f, col::inkSoft, 3, 4, 0.0f);
        juce::Path tri;
        const float ax = (float) w - 11, ay = (float) h * 0.5f;
        tri.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
        g.setColour (col::inkSoft); g.fillPath (tri);
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (13.5f); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& l) override
    {
        l.setBounds (4, 0, box.getWidth() - 20, box.getHeight() - 2);
        l.setFont (getComboBoxFont (box));
        l.setJustificationType (juce::Justification::centredLeft);
    }
    juce::Font getPopupMenuFont() override { return font (14.0f); }
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.fillAll (col::paperLt);
        g.setColour (col::inkFaint); g.drawRect (0, 0, w, h);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        if (b.getToggleState())
        {
            g.setColour (col::green.withAlpha (down ? 1.0f : 0.93f));
            g.fillRoundedRectangle (r, 3.0f);
        }
        else
        {
            g.setColour (col::paperDk.withAlpha (over ? 0.9f : 0.5f));
            g.fillRoundedRectangle (r, 3.0f);
            g.setColour (col::inkSoft.withAlpha (0.6f));
            g.drawRoundedRectangle (r, 3.0f, 1.0f);
        }
    }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return font (juce::jmin (12.5f, (float) h * 0.55f), true, 0.08f); }
};
}
