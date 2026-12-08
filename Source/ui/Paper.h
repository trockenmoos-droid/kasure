// KASURE — handmade paper (generated or scanned) and the ink drawings
#pragma once
#include "Look.h"
#include "BinaryData.h"

namespace ks::ui
{
// Washi-like paper: warm base, cloudy formation, long kozo fibres, a few inclusions
inline juce::Image makePaper (int w, int h, int seed)
{
    // a scanned sheet wins, if one was built in
    for (int i = 0; i < KasureAssets::namedResourceListSize; ++i)
    {
        const juce::String file (KasureAssets::originalFilenames[i]);
        if (file.startsWithIgnoreCase ("paper."))
        {
            int size = 0;
            if (auto* d = KasureAssets::getNamedResource (KasureAssets::namedResourceList[i], size))
            {
                auto img = juce::ImageCache::getFromMemory (d, size);
                if (img.isValid()) return img.rescaled (w, h, juce::Graphics::highResamplingQuality);
            }
        }
    }

    juce::Image img (juce::Image::RGB, w, h, false);
    {
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                // cloudy formation of the pulp: two octaves of value noise
                const float fx = (float) x, fy = (float) y;
                const float cloud = 0.6f * vnoise (fx * 0.018f + vnoise (fy * 0.02f, seed + 3) * 6.0f, seed + (int) (fy * 0.018f))
                                  + 0.4f * vnoise (fx * 0.07f + fy * 0.05f, seed + 11 + (int) (fy * 0.07f));
                const float grain = hash01 (x + y * 9187, seed) - 0.5f;
                const float v = (cloud - 0.5f) * 0.05f + grain * 0.025f;
                bd.setPixelColour (x, y, col::paper.withMultipliedBrightness (1.0f + v));
            }
    }
    juce::Graphics g (img);
    juce::Random rnd (seed);
    // long fibres, lighter and darker
    const int fibres = w * h / 260;
    for (int i = 0; i < fibres; ++i)
    {
        juce::Path p;
        float x = rnd.nextFloat() * (float) w, y = rnd.nextFloat() * (float) h;
        float a = rnd.nextFloat() * juce::MathConstants<float>::twoPi;
        const int steps = 4 + rnd.nextInt (14);
        p.startNewSubPath (x, y);
        for (int s = 0; s < steps; ++s)
        {
            a += (rnd.nextFloat() - 0.5f) * 0.7f;
            x += std::cos (a) * 3.5f; y += std::sin (a) * 3.5f;
            p.lineTo (x, y);
        }
        const bool light = rnd.nextFloat() < 0.6f;
        g.setColour ((light ? col::paperLt : col::inkFaint).withAlpha (light ? 0.35f + 0.3f * rnd.nextFloat() : 0.05f + 0.08f * rnd.nextFloat()));
        g.strokePath (p, juce::PathStrokeType (0.5f + rnd.nextFloat() * (light ? 1.2f : 0.6f), juce::PathStrokeType::curved));
    }
    // inclusions: tiny bark specks
    for (int i = 0; i < w * h / 9000; ++i)
    {
        g.setColour (col::inkSoft.withAlpha (0.12f + 0.25f * rnd.nextFloat()));
        const float r = 0.5f + rnd.nextFloat() * 1.3f;
        g.fillEllipse (rnd.nextFloat() * (float) w, rnd.nextFloat() * (float) h, r * (1.0f + rnd.nextFloat() * 2.0f), r);
    }
    return img;
}

// irregular, torn (deckle) edge around a rectangle
inline juce::Path deckle (juce::Rectangle<float> r, int seed, float depth = 3.0f)
{
    juce::Path p;
    auto edge = [&] (juce::Point<float> a, juce::Point<float> b, int s, bool first)
    {
        const float len = a.getDistanceFrom (b);
        const int n = juce::jmax (2, (int) (len / 3.0f));
        const auto d = (b - a) / len;
        const juce::Point<float> nrm (d.y, -d.x);
        for (int i = 0; i <= n; ++i)
        {
            const float t = (float) i / (float) n;
            const float o = (vnoise ((float) i * 0.35f, s) - 0.5f) * depth * 2.0f + (hash01 (i, s) - 0.5f) * depth * 0.6f;
            const auto q = a + (b - a) * t + nrm * o;
            if (first && i == 0) p.startNewSubPath (q); else p.lineTo (q);
        }
    };
    edge (r.getTopLeft(), r.getTopRight(), seed, true);
    edge (r.getTopRight(), r.getBottomRight(), seed + 1, false);
    edge (r.getBottomRight(), r.getBottomLeft(), seed + 2, false);
    edge (r.getBottomLeft(), r.getTopLeft(), seed + 3, false);
    p.closeSubPath();
    return p;
}

//==============================================================================
// Christoph's ink drawings, built in from assets/scans (grey scans: white paper, dark ink).
// Turned into ink with alpha so they sit on any paper.
struct Drawing { juce::String name; juce::Image ink; };

inline const std::vector<Drawing>& drawings()
{
    static const std::vector<Drawing> list = []
    {
        std::vector<Drawing> out;
        juce::StringArray files;
        for (int i = 0; i < KasureAssets::namedResourceListSize; ++i)
        {
            const juce::String f (KasureAssets::originalFilenames[i]);
            const bool img = f.endsWithIgnoreCase (".jpg") || f.endsWithIgnoreCase (".jpeg") || f.endsWithIgnoreCase (".png");
            if (img && ! f.startsWithIgnoreCase ("paper.")) files.add (f + "|" + juce::String (i));
        }
        files.sort (true);
        for (const auto& e : files)
        {
            const int idx = e.fromLastOccurrenceOf ("|", false, false).getIntValue();
            int size = 0;
            auto* d = KasureAssets::getNamedResource (KasureAssets::namedResourceList[idx], size);
            auto src = juce::ImageFileFormat::loadFrom (d, (size_t) size);
            if (! src.isValid()) continue;
            juce::Image ink (juce::Image::ARGB, src.getWidth(), src.getHeight(), true);
            {
                juce::Image::BitmapData in (src, juce::Image::BitmapData::readOnly);
                juce::Image::BitmapData outBd (ink, juce::Image::BitmapData::writeOnly);
                for (int y = 0; y < src.getHeight(); ++y)
                    for (int x = 0; x < src.getWidth(); ++x)
                    {
                        const float lum = in.getPixelColour (x, y).getPerceivedBrightness();
                        const float a = juce::jlimit (0.0f, 1.0f, (1.0f - lum) * 1.05f);
                        outBd.setPixelColour (x, y, col::ink.withAlpha (a));
                    }
            }
            // "03_Herzen.jpg" -> "Herzen"
            auto name = e.upToFirstOccurrenceOf ("|", false, false).upToLastOccurrenceOf (".", false, false);
            if (name.length() > 3 && juce::CharacterFunctions::isDigit (name[0]) && name.containsChar ('_'))
                name = name.fromFirstOccurrenceOf ("_", false, false);
            out.push_back ({ name.replaceCharacter ('_', ' '), ink });
        }
        return out;
    }();
    return list;
}
}
