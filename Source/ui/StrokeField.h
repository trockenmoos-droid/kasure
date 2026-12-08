// KASURE — the stroke field: every sounding voice paints its brush stroke, live.
// Wet strokes are saturated and bound; dry strokes split into single bristles with gaps.
#pragma once
#include "Look.h"
#include "Synth.h"

namespace ks::ui
{
class StrokeField : public juce::Component
{
public:
    explicit StrokeField (Engine& e) : engine (e) {}

    void resized() override
    {
        const int w = juce::jmax (1, getWidth()), h = juce::jmax (1, getHeight());
        juce::Image fresh (juce::Image::ARGB, w, h, true);
        if (inkLayer.isValid())
        {
            juce::Graphics g (fresh);
            g.drawImageAt (inkLayer, 0, 0);
        }
        inkLayer = fresh;
    }

    void setPaper (const juce::Image& p) { paper = p; repaint(); }

    // called by the editor's timer (~30 Hz)
    void tick (float dt)
    {
        if (! inkLayer.isValid()) return;
        fade (dt);
        juce::Graphics g (inkLayer);
        anyActive = false;
        for (int v = 0; v < maxVoices; ++v)
        {
            auto& view = engine.views[(size_t) v];
            auto& pen = pens[(size_t) v];
            const int note = view.note.load();
            if (note < 0) { pen.alive = false; continue; }
            anyActive = true;
            const int serial = view.serial.load();
            const float press = view.press.load(), wet = view.wet.load(), speed = view.speed.load();
            const uint32_t contact = view.contact.load();
            const int bristles = juce::jlimit (1, maxBristles, view.bristles.load());

            if (! pen.alive || serial != pen.serial)
            {
                // a new stroke: start at the left, height by pitch, a little to the side of the last one
                pen = {};
                pen.alive = true; pen.serial = serial;
                pen.x = 14.0f + juce::Random::getSystemRandom().nextFloat() * (float) getWidth() * 0.18f;
                pen.baseY = noteY (note);
                pen.seed = serial * 31 + v * 7;
                pen.y = pen.baseY;
            }
            if (press < 0.004f && contact == 0) continue;   // lifted: only the resonator still rings

            // move the brush: speed sets the pace, a slow natural wave in the line
            const float dx = (18.0f + 150.0f * speed) * dt;
            const float nx = pen.x + dx;
            pen.t += dt;
            const float ny = pen.baseY + std::sin (pen.t * 1.3f + (float) pen.seed) * 6.0f
                           + (vnoise (pen.t * 2.0f, pen.seed) - 0.5f) * 8.0f;
            paintSegment (g, { pen.x, pen.y }, { nx, ny }, press, wet, contact, bristles, pen.seed + pen.steps);
            pen.x = nx; pen.y = ny; ++pen.steps;
            pen.lastWet = wet; pen.lastPress = press;
            if (pen.x > (float) getWidth() - 10.0f)   // end of the line: continue on a new one
            {
                pen.x = 14.0f;
                pen.baseY = std::fmod (pen.baseY + 31.0f, (float) getHeight() - 30.0f) + 15.0f;
                pen.y = pen.baseY;
            }
        }
        repaint();
    }

    bool isPainting() const { return anyActive; }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setOpacity (1.0f);
        if (paper.isValid()) g.drawImageAt (paper, 0, 0);
        else g.fillAll (col::paperLt);
        // faint guide lines like a writing sheet, drawn with a dry brush
        for (int i = 1; i < 4; ++i)
            kasureStroke (g, linePoints (10, r.getWidth() - 10, r.getHeight() * (float) i / 4.0f, 900 + i, 0.8f),
                          2.0f, 0.05f, col::inkFaint.withAlpha (0.22f), 900 + i, 3, 0.0f);
        g.setOpacity (1.0f);
        g.drawImageAt (inkLayer, 0, 0);
        if (! anyActive && idleHint)
        {
            g.setColour (col::inkFaint);
            g.setFont (font (13.0f, false, 0.08f));
            g.drawText (juce::String::fromUTF8 ("spiel eine Taste  ·  Anschlag, Aftertouch und Modrad steuern die Nässe"),
                        getLocalBounds().removeFromBottom (24), juce::Justification::centred);
        }
        // pressed-in frame
        g.setColour (col::inkSoft.withAlpha (0.35f));
        g.drawRect (r, 1.0f);
    }

    void mouseDown (const juce::MouseEvent&) override { clear(); }   // a click wipes the sheet

    void clear()
    {
        inkLayer.clear (inkLayer.getBounds());
        idleHint = true;
        repaint();
    }

private:
    struct Pen
    {
        bool alive = false; int serial = -1, seed = 0, steps = 0;
        float x = 0, y = 0, baseY = 0, t = 0, lastWet = 0, lastPress = 0;
    };

    float noteY (int note) const
    {
        const float h = (float) getHeight();
        const float t = juce::jlimit (0.0f, 1.0f, ((float) note - 28.0f) / 72.0f);
        return h - 20.0f - t * (h - 40.0f);
    }

    void paintSegment (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b, float press, float wet,
                       uint32_t contact, int bristles, int seed)
    {
        idleHint = false;
        const float width = juce::jlimit (2.0f, 40.0f, (5.0f + 26.0f * juce::jmin (1.4f, press)) * (0.65f + 0.45f * wet));
        const auto d = b - a;
        const float len = juce::jmax (0.001f, d.getDistanceFromOrigin());
        const juce::Point<float> n (-d.y / len, d.x / len);
        const float dry = 1.0f - wet;

        // wet: the bristles are bound in one dark body of ink
        if (wet > 0.2f)
        {
            juce::Path body;
            body.startNewSubPath (a); body.lineTo (b);
            g.setColour (col::ink.withAlpha (0.25f + 0.65f * wet * wet));
            g.strokePath (body, juce::PathStrokeType (width * (0.5f + 0.45f * wet), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        // the bristles themselves; dry ones run apart and leave the paper showing (kasure)
        for (int i = 0; i < bristles; ++i)
        {
            if (((contact >> i) & 1u) == 0) continue;
            const float off = (bristles == 1 ? 0.0f : ((float) i / (float) (bristles - 1) - 0.5f)) * width;
            const float jit = (hash01 (i, seed) - 0.5f) * dry * 3.0f;
            const auto pa = a + n * (off + jit), pb = b + n * (off + (hash01 (i, seed + 1) - 0.5f) * dry * 3.0f);
            juce::Path p; p.startNewSubPath (pa); p.lineTo (pb);
            const float bw = juce::jmax (0.9f, width / (float) bristles * (0.55f + 1.5f * wet));
            g.setColour (col::ink.withAlpha (0.6f + 0.3f * wet + 0.1f * hash01 (i + 50, seed)));
            g.strokePath (p, juce::PathStrokeType (bw, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
        }
        // very dry: fibres catch tiny specks of ink beside the stroke
        if (dry > 0.5f)
        {
            juce::Random r (seed);
            const int specks = (int) ((dry - 0.5f) * 14.0f);
            g.setColour (col::ink.withAlpha (0.45f));
            for (int k = 0; k < specks; ++k)
            {
                const auto q = a + d * r.nextFloat() + n * ((r.nextFloat() - 0.5f) * width * 1.5f);
                g.fillEllipse (q.x, q.y, 0.8f + r.nextFloat(), 0.8f + r.nextFloat());
            }
        }
    }

    // old ink sinks slowly into the paper
    void fade (float dt)
    {
        // applied in steps of a quarter second so 8-bit alpha doesn't round the slow fade away
        fadeClock += dt;
        if (fadeClock < 0.25f) return;
        const float k = std::exp (-fadeClock / 10.0f);
        fadeClock = 0.0f;
        const auto scale = (uint8_t) juce::jlimit (0, 255, (int) std::floor (k * 256.0f));
        juce::Image::BitmapData bd (inkLayer, juce::Image::BitmapData::readWrite);
        for (int y = 0; y < bd.height; ++y)
        {
            auto* px = (juce::PixelARGB*) bd.getLinePointer (y);
            for (int x = 0; x < bd.width; ++x)
                if (px[x].getAlpha() != 0) px[x].multiplyAlpha (scale);
        }
    }

    Engine& engine;
    juce::Image inkLayer, paper;
    std::array<Pen, maxVoices> pens;
    bool anyActive = false, idleHint = true;
    float fadeClock = 0.0f;
};
}
