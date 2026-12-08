#include "PluginEditor.h"

namespace ks
{
using namespace ui;

static constexpr int W = 1160, H = 760;
static constexpr int cellW = 72, cellH = 96, comboW = 104;

Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p), field (p.engine)
{
    setLookAndFeel (&look);

    addAndMakeVisible (field);

    // ---- the big NAESSE knob -------------------------------------------------------
    wetKnob = &addKnob (pid::wet, U ("NÄSSE"),
                        U ("Wie viel Tusche im Pinsel ist. Nass: satt, tragend, gebunden. Trocken: brüchig, kratzig, zerfasernd, mit Aussetzern."));
    wetKnob->slider.getProperties().set ("wetKnob", true);

    // ---- Pinsel ------------------------------------------------------------------------
    addKnob (pid::bristles, "Borsten", U ("Anzahl der Borsten. Wenige: einzelne Kratzer. Viele: dichter, rauschender Strich."));
    addKnob (pid::press, "Druck", U ("Wie fest der Pinsel aufs Papier drückt (Aftertouch drückt zusätzlich)."));
    addKnob (pid::speed, "Tempo", U ("Strichgeschwindigkeit: langsam = dunkel und ruhig, schnell = hell und reibend."));
    addKnob (pid::fiber, "Faser", U ("Faserrauschen: die Papierfasern, an denen die Borsten hängen bleiben."));
    // ---- Strich ------------------------------------------------------------------------
    addKnob (pid::att, "Ansetzen", U ("Wie schnell der Pinsel aufgesetzt wird."));
    addKnob (pid::accent, "Aufdruck", U ("Kurzer Extra-Druck beim Aufsetzen (der Klecks am Anfang des Strichs)."));
    addKnob (pid::pull, "Ziehen", U ("Druckverlauf beim Ziehen: links nachlassend, rechts zunehmend."));
    addKnob (pid::rel, "Abheben", U ("Wie langsam der Pinsel abgehoben wird. Beim Abheben wird der Strich trockener."));
    addKnob (pid::dryTime, "Austrocknen", U ("Zeit, bis ein gehaltener Ton ausgetrocknet ist (wenn TUSCHE TROCKNET AUS an ist)."));
    // ---- Resonator ---------------------------------------------------------------------
    addKnob (pid::model, "Saite", U ("Resonator: links die Modal-Bank (Körper), rechts die gestrichene Saite (Waveguide), dazwischen beide."));
    addKnob (pid::damp, U ("Dämpfung"), U ("Wie schnell der Körper ausklingt."));
    addKnob (pid::inharm, "Inharm.", U ("Inharmonizität: Steifigkeit und Unregelmäßigkeit des Materials."));
    addKnob (pid::pos, "Position", U ("Wo der Pinsel den Körper berührt: am Rand dünn und obertonreich, in der Mitte voll."));
    // ---- Spiel -------------------------------------------------------------------------
    addKnob (pid::velWet, "Anschlag", U ("Anschlagstärke steuert die Nässe: fester anschlagen = nasser."));
    addKnob (pid::atWet, "Aftertouch", U ("Aftertouch (Kanal und polyphon) steuert die Nässe; links umgekehrt."));
    addKnob (pid::mwWet, "Modrad", U ("Modulationsrad steuert die Nässe; links umgekehrt."));
    addKnob (pid::bend, "Bend", U ("Pitch-Bend-Bereich in Halbtönen."));
    // ---- Klang -------------------------------------------------------------------------
    addKnob (pid::cutoff, "Cutoff", U ("Filterfrequenz."));
    addKnob (pid::reso, "Resonanz", U ("Filterresonanz."));
    addKnob (pid::mix, "Hall", U ("Hall-Anteil."));
    addKnob (pid::room, "Raum", U ("Größe des Raums."));
    addKnob (pid::gain, U ("Lautstärke"), U ("Ausgangspegel."));

    auto setupCombo = [this] (juce::ComboBox& c, const char* id, std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att,
                              const juce::String& tip)
    {
        if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
            c.addItemList (prm->choices, 1);
        c.setName (id);
        c.setTooltip (tip);
        addAndMakeVisible (c);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, c);
    };
    setupCombo (material, pid::material, materialAtt, U ("Material des Körpers: Holz, Papier, Metall, Glas."));
    setupCombo (ftype, pid::ftype, ftypeAtt, U ("Filtertyp."));

    dryButton.setButtonText ("TUSCHE TROCKNET AUS");
    dryButton.setClickingTogglesState (true);
    dryButton.setTooltip (U ("Ein gehaltener Ton wird langsam trockener, bis der Pinsel nur noch kratzt."));
    addAndMakeVisible (dryButton);
    dryAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid::dryOn, dryButton);

    buildPresetMenu();
    presets.setName ("presets");
    presets.onChange = [this]
    {
        const int idx = presets.getSelectedId() - 1;
        if (idx >= 0 && idx != proc.getCurrentPresetIndex()) proc.loadFactoryPreset (idx);
        else if (idx >= 0 && proc.getPresetName() != proc.getProgramName (idx)) proc.loadFactoryPreset (idx);
    };
    addAndMakeVisible (presets);
    for (auto* b : { &prevPreset, &nextPreset })
    {
        addAndMakeVisible (*b);
        b->onClick = [this, b]
        {
            const int n = proc.getNumPrograms();
            proc.loadFactoryPreset ((proc.getCurrentPresetIndex() + (b == &nextPreset ? 1 : n - 1)) % n);
        };
    }

    setSize (W, H);
    startTimerHz (30);
}

Editor::~Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

Editor::Knob& Editor::addKnob (const char* paramId, const juce::String& caption, const juce::String& tip)
{
    auto k = std::make_unique<Knob>();
    k->caption = caption;
    k->slider.setName (paramId);
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k->slider.setPopupDisplayEnabled (true, true, this);
    k->slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    k->slider.setTooltip (tip);
    addAndMakeVisible (k->slider);
    k->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, k->slider);
    knobs.push_back (std::move (k));
    return *knobs.back();
}

void Editor::buildPresetMenu()
{
    presets.clear (juce::dontSendNotification);
    const auto& all = factoryPresets();
    juce::String group;
    for (size_t i = 0; i < all.size(); ++i)
    {
        if (all[i].group != group) { group = all[i].group; presets.addSectionHeading (group); }
        presets.addItem (all[i].name, (int) i + 1);
    }
}

//==============================================================================
void Editor::resized()
{
    scrollArea = { 0, 0, 290, H };
    sheetArea = { 296, 14, W - 296 - 16, H - 28 };
    const int sx = sheetArea.getX();

    if (sheetPaper.getWidth() != sheetArea.getWidth())
    {
        sheetPaper = makePaper (sheetArea.getWidth(), sheetArea.getHeight(), 4711);
        scrollPaper = makePaper (210, 330, 815);
    }

    // header
    presets.setBounds (sx + 560, 34, 210, 28);
    prevPreset.setBounds (sx + 522, 34, 32, 28);
    nextPreset.setBounds (sx + 776, 34, 32, 28);

    // stroke field + the big wetness knob
    fieldArea = { sx + 24, 100, 584, 240 };
    field.setBounds (fieldArea);
    field.setPaper (sheetPaper.getClippedImage (fieldArea.translated (-sheetArea.getX(), -sheetArea.getY())));
    wetKnob->slider.setBounds (sx + 638, 118, 168, 168);
    meterArea = { sx + 640, 300, 164, 30 };

    groups.clear();
    auto knob = [this] (const char* id) -> juce::Slider&
    {
        for (auto& k : knobs) if (k->slider.getName() == id) return k->slider;
        jassertfalse; return knobs.front()->slider;
    };
    auto row = [&] (const juce::String& title, int x, int y, std::initializer_list<const char*> ids, juce::Component* lead = nullptr)
    {
        int cx = x;
        if (lead != nullptr) { lead->setBounds (cx + 4, y + 22 + 34, comboW - 14, 26); cx += comboW; }
        for (auto* id : ids) { knob (id).setBounds (cx + 7, y + 22, cellW - 14, cellW - 14); cx += cellW; }
        groups.push_back ({ title, { x, y, cx - x, cellH + 22 } });
    };
    const int x0 = sx + 24;
    row ("PINSEL", x0, 352, { pid::bristles, pid::press, pid::speed, pid::fiber });
    row ("STRICH", x0 + 4 * cellW + 34, 352, { pid::att, pid::accent, pid::pull, pid::rel, pid::dryTime });
    row ("RESONATOR", x0, 480, { pid::model, pid::damp, pid::inharm, pid::pos }, &material);
    row ("SPIEL", x0 + comboW + 4 * cellW + 34, 480, { pid::velWet, pid::atWet, pid::mwWet, pid::bend });
    row ("KLANG", x0, 608, { pid::cutoff, pid::reso, pid::mix, pid::room, pid::gain }, &ftype);
    const auto& strich = groups[1].area;
    dryButton.setBounds (strich.getRight() - 150, strich.getY() - 2, 150, 20);
}

//==============================================================================
void Editor::paint (juce::Graphics& g)
{
    g.fillAll (col::moss);
    // a soft darker vignette in the moss
    g.setGradientFill (juce::ColourGradient (col::moss.brighter (0.06f), (float) W * 0.55f, (float) H * 0.4f,
                                             col::mossDeep, 0.0f, (float) H, true));
    g.fillRect (getLocalBounds());

    paintScroll (g);

    // ---- the paper sheet ---------------------------------------------------------
    const auto sheet = deckle (sheetArea.toFloat(), 77, 2.4f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillPath (sheet, juce::AffineTransform::translation (3, 5));
    {
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (sheet);
        g.setOpacity (1.0f);
        g.drawImageAt (sheetPaper, sheetArea.getX(), sheetArea.getY());
    }
    const int sx = sheetArea.getX();

    // title with a dry kasure stroke beneath it
    g.setColour (col::ink);
    g.setFont (font (40.0f, true, 0.32f));
    g.drawText ("KASURE", sx + 24, 22, 300, 46, juce::Justification::centredLeft);
    kasureStroke (g, linePoints ((float) sx + 22, (float) sx + 248, 72.0f, 31, 1.6f), 9.0f, 0.18f, col::ink, 31, 12, 0.6f);
    g.setColour (col::inkSoft);
    g.setFont (font (12.5f, false, 0.12f));
    g.drawText ("physical modeling synth", sx + 268, 40, 240, 20, juce::Justification::centredLeft);

    // ---- big wetness knob: caption, scale and live meter -------------------------------
    g.setColour (col::ink);
    g.setFont (font (14.0f, true, 0.25f));
    g.drawText (U ("NÄSSE"), sx + 638, 98, 168, 18, juce::Justification::centred);
    g.setColour (col::inkSoft);
    g.setFont (font (11.5f, false, 0.06f));
    const auto wk = wetKnob->slider.getBounds();
    g.drawText ("trocken", wk.getX() - 6, wk.getBottom() - 22, 60, 16, juce::Justification::centredLeft);
    g.drawText ("nass", wk.getRight() - 50, wk.getBottom() - 22, 56, 16, juce::Justification::centredRight);
    // live: the wetness the brush really has right now, painted with that wetness
    {
        const auto m = meterArea.toFloat();
        kasureStroke (g, linePoints (m.getX(), m.getRight(), m.getCentreY(), 5, 0.6f), 10.0f, 0.05f, col::inkFaint.withAlpha (0.4f), 5, 6, 0.0f);
        if (shownWet > 0.01f)
            kasureStroke (g, linePoints (m.getX(), m.getX() + m.getWidth() * shownWet, m.getCentreY(), 6, 0.8f),
                          12.0f, shownWet, col::ink, 6, 11, 0.3f);
        g.setColour (col::inkSoft);
        g.setFont (font (11.0f));
        g.drawText ("jetzt " + juce::String (juce::roundToInt (shownWet * 100.0f)) + " %", meterArea.translated (0, 16), juce::Justification::centred);
    }

    // ---- groups ---------------------------------------------------------------------------
    for (const auto& gr : groups)
    {
        g.setColour (col::ink);
        g.setFont (font (12.5f, true, 0.3f));
        g.drawText (gr.title, gr.area.getX() + 4, gr.area.getY() - 2, 140, 16, juce::Justification::centredLeft);
        const float tw = (float) gr.title.length() * 9.6f + 10.0f;
        kasureStroke (g, linePoints ((float) gr.area.getX() + 3, (float) gr.area.getX() + tw, (float) gr.area.getY() + 15.0f, gr.title.hashCode() & 0xff, 0.7f),
                      3.4f, 0.35f, col::green, gr.title.hashCode() & 0xff, 5, 0.5f);
    }
    g.setFont (font (11.5f, false, 0.04f));
    for (auto& k : knobs)
    {
        if (k.get() == wetKnob) continue;
        const auto b = k->slider.getBounds();
        g.setColour (col::ink);
        g.drawText (k->caption, b.getX() - 8, b.getBottom() + 2, b.getWidth() + 16, 15, juce::Justification::centred);
    }
    g.setColour (col::inkSoft);
    g.drawText ("Material", material.getX(), material.getY() - 26, material.getWidth(), 15, juce::Justification::centredLeft);
    g.drawText ("Filter", ftype.getX(), ftype.getY() - 26, ftype.getWidth(), 15, juce::Justification::centredLeft);

    // ---- footer: seal, credit, version -------------------------------------------------------
    {
        const juce::Rectangle<float> seal ((float) sheetArea.getRight() - 84, (float) sheetArea.getBottom() - 92, 56, 66);
        const auto sp = deckle (seal, 3, 1.3f);
        g.setColour (col::green.withAlpha (0.88f));
        g.fillPath (sp);
        // the stamp is never perfectly inked: a few paper flecks inside
        juce::Random r (12);
        g.setColour (col::paper.withAlpha (0.35f));
        for (int i = 0; i < 40; ++i) g.fillEllipse (seal.getX() + r.nextFloat() * seal.getWidth(), seal.getY() + r.nextFloat() * seal.getHeight(), 1.4f, 1.0f);
        g.setColour (col::paperLt);
        g.setFont (font (14.0f, true, 0.1f));
        auto t = seal.reduced (2, 6);
        const float rh = t.getHeight() / 3.0f;
        for (auto syl : { "KA", "SU", "RE" }) g.drawText (syl, t.removeFromTop (rh).toNearestInt(), juce::Justification::centred);
    }
    g.setColour (col::inkSoft);
    g.setFont (font (12.0f, false, 0.08f));
    const int fx = sheetArea.getRight() - 330;
    g.drawText ("by trockenmoos  -  trockenmoos.com", fx, sheetArea.getBottom() - 60, 230, 16, juce::Justification::centredRight);
    g.setFont (font (12.0f, true, 0.1f));
    g.drawText (juce::String ("v") + JucePlugin_VersionString, fx, sheetArea.getBottom() - 42, 230, 16, juce::Justification::centredRight);
}

int Editor::currentDrawing() const
{
    const int n = (int) drawings().size();
    if (n == 0) return -1;
    const int choice = proc.drawingChoice.load();
    return ((choice >= 0 ? choice : proc.getCurrentPresetIndex()) % n + n) % n;
}

void Editor::paintScroll (juce::Graphics& g)
{
    const float cx = 145.0f;
    const float lift = scrollHover ? -1.5f : 0.0f;
    // cord
    g.setColour (col::inkFaint.withAlpha (0.8f));
    g.drawLine (cx, 0, 62, 22 + lift, 1.3f);
    g.drawLine (cx, 0, 228, 22 + lift, 1.3f);
    const juce::Rectangle<float> mount (36, 28 + lift, 218, 640);
    // shadow on the moss
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRect (mount.translated (4, 6));
    // mount: moss green silk with a fine weave
    g.setColour (col::green.darker (0.55f));
    g.fillRect (mount);
    g.setColour (col::green.darker (0.25f).withAlpha (0.35f));
    for (float y = mount.getY(); y < mount.getBottom(); y += 2.0f) g.drawHorizontalLine ((int) y, mount.getX(), mount.getRight());
    // futai: two strips hanging from the top
    g.setColour (col::green.darker (0.15f));
    g.fillRect (juce::Rectangle<float> (mount.getX() + 68, mount.getY(), 7, 92));
    g.fillRect (juce::Rectangle<float> (mount.getRight() - 75, mount.getY(), 7, 92));
    // the drawing on its paper
    drawingArea = juce::Rectangle<int> (50, 112, 190, 330).translated (0, (int) lift);
    auto paperR = drawingArea.toFloat();
    const int di = currentDrawing();
    juce::String name;
    if (di >= 0)
    {
        const auto& d = drawings()[(size_t) di];
        name = d.name;
        const float ar = (float) d.ink.getWidth() / (float) d.ink.getHeight();
        paperR = juce::Rectangle<float> (190.0f, 190.0f / ar).withCentre (drawingArea.toFloat().getCentre());
        if (paperR.getHeight() > 330.0f) paperR = juce::Rectangle<float> (330.0f * ar, 330.0f).withCentre (drawingArea.toFloat().getCentre());
    }
    g.setColour (col::mossDeep.withAlpha (0.5f));
    g.fillRect (paperR.expanded (3));
    g.setOpacity (1.0f);
    g.drawImage (scrollPaper, paperR, juce::RectanglePlacement::stretchToFit);
    if (di >= 0)
    {
        // the drawing soaks up ink while you play wet
        g.setOpacity (0.78f + 0.22f * shownWet);
        g.drawImage (drawings()[(size_t) di].ink, paperR, juce::RectanglePlacement::stretchToFit);
        g.setOpacity (1.0f);
    }
    // name and hint in the lower mount
    g.setColour (col::paperLt.withAlpha (0.85f));
    g.setFont (font (13.0f, true, 0.2f));
    g.drawText (name.toUpperCase(), (int) mount.getX(), (int) paperR.getBottom() + 18, (int) mount.getWidth(), 18, juce::Justification::centred);
    g.setColour (col::lichen.withAlpha (scrollHover ? 0.9f : 0.5f));
    g.setFont (font (11.0f, false, 0.05f));
    if (di >= 0)
        g.drawText (juce::String (di + 1) + " / " + juce::String ((int) drawings().size()) + "   -   Klick: weiter",
                    (int) mount.getX(), (int) paperR.getBottom() + 38, (int) mount.getWidth(), 16, juce::Justification::centred);
    else
        g.drawText ("Scans in assets/scans", (int) mount.getX(), (int) paperR.getBottom() + 38, (int) mount.getWidth(), 16, juce::Justification::centred);
    g.setColour (col::paperLt.withAlpha (0.4f));
    g.setFont (font (10.5f, false, 0.1f));
    g.drawText (U ("Tuschezeichnung: Christoph Campregher"), (int) mount.getX(), (int) mount.getBottom() - 30, (int) mount.getWidth(), 14, juce::Justification::centred);
    // rods
    auto rod = [&g] (float y, float x0, float x1)
    {
        g.setColour (col::wood);
        g.fillRoundedRectangle (x0, y, x1 - x0, 12, 4);
        g.setColour (col::wood.brighter (0.4f));
        g.drawHorizontalLine ((int) y + 3, x0 + 4, x1 - 4);
    };
    rod (mount.getY() - 8, 40, 250);
    rod (mount.getBottom() - 2, 26, 264);
    g.setColour (col::mossDeep);
    g.fillEllipse (18, mount.getBottom() - 4, 14, 16);
    g.fillEllipse (258, mount.getBottom() - 4, 14, 16);
}

//==============================================================================
float Editor::liveWetness() const
{
    float best = -1.0f, lvl = -1.0f;
    for (const auto& v : proc.engine.views)
        if (v.note.load() >= 0 && ! v.lifting.load() && v.level.load() > lvl) { lvl = v.level.load(); best = v.wet.load(); }
    return best;
}

void Editor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = lastTick > 0 ? (float) juce::jlimit (0.005, 0.1, (now - lastTick) * 0.001) : 1.0f / 30.0f;
    lastTick = now;
    field.tick (dt);

    const float live = liveWetness();
    const float target = live >= 0.0f ? live : proc.apvts.getRawParameterValue (pid::wet)->load();
    if (std::abs (target - shownWet) > 0.003f)
    {
        shownWet += (target - shownWet) * 0.35f;
        repaint (meterArea.expanded (4, 20));
        repaint (drawingArea.expanded (4));
    }

    if (proc.presetVersion.load() != lastPresetVersion)
    {
        lastPresetVersion = proc.presetVersion.load();
        presets.setSelectedId (proc.getCurrentPresetIndex() + 1, juce::dontSendNotification);
        presets.setText (proc.getPresetName(), juce::dontSendNotification);
        repaint (scrollArea);
    }
}

void Editor::mouseDown (const juce::MouseEvent& e)
{
    if (scrollArea.contains (e.getPosition()) && ! drawings().empty())
    {
        proc.drawingChoice = (currentDrawing() + 1) % (int) drawings().size();
        repaint (scrollArea);
    }
}

void Editor::mouseMove (const juce::MouseEvent& e)
{
    const bool h = scrollArea.contains (e.getPosition());
    if (h != scrollHover) { scrollHover = h; repaint (scrollArea); }
}
}
