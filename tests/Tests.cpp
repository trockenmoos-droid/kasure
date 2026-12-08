// KASURE offline tests: every preset rendered to WAV, torture tests, GUI snapshots.
//   KasureTests <output-folder>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>
#include <random>

using namespace ks;

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::cout << (ok ? "  ok    " : "  FAIL  ") << what << "\n";
    if (! ok) ++failures;
}

static void writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
    if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), sr, (unsigned) b.getNumChannels(), 24, {}, 0)))
    {
        os.release();
        w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    }
}

struct Note { double on, off; int note; float vel; };
using Automation = std::function<void (Processor&, double seconds)>;

static juce::AudioBuffer<float> render (Processor& p, double sr, double seconds, const std::vector<Note>& notes,
                                        int block = 256, Automation automate = nullptr,
                                        std::function<void (juce::MidiBuffer&, double, int)> extraMidi = nullptr)
{
    p.setRateAndBufferSizeDetails (sr, block);
    p.prepareToPlay (sr, block);
    const int total = (int) (seconds * sr);
    juce::AudioBuffer<float> out (2, total), buf (2, block);
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        buf.setSize (2, n, false, false, true);
        juce::MidiBuffer m;
        for (const auto& nt : notes)
        {
            const int on = (int) (nt.on * sr), off = (int) (nt.off * sr);
            if (on >= pos && on < pos + n) m.addEvent (juce::MidiMessage::noteOn (1, nt.note, nt.vel), on - pos);
            if (off >= pos && off < pos + n) m.addEvent (juce::MidiMessage::noteOff (1, nt.note), off - pos);
        }
        if (extraMidi) extraMidi (m, pos / sr, n);
        if (automate) automate (p, pos / sr);
        p.processBlock (buf, m);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, buf, c, 0, n);
    }
    return out;
}

struct Stats { float peak = 0, rms = 0, crest = 0; bool finite = true; };
static Stats stats (const juce::AudioBuffer<float>& b, double sr, double t0, double t1)
{
    Stats s;
    const int a = juce::jlimit (0, b.getNumSamples(), (int) (t0 * sr)), e = juce::jlimit (0, b.getNumSamples(), (int) (t1 * sr));
    double sum = 0;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = a; i < e; ++i)
        {
            const float x = b.getSample (c, i);
            if (! std::isfinite (x)) s.finite = false;
            s.peak = juce::jmax (s.peak, std::abs (x));
            sum += (double) x * x;
        }
    s.rms = (float) std::sqrt (sum / juce::jmax (1, (e - a) * b.getNumChannels()));
    s.crest = s.rms > 1.0e-6f ? s.peak / s.rms : 0.0f;
    return s;
}

// high-frequency share: how scratchy the sound is (energy above ~3 kHz via first difference)
static float roughness (const juce::AudioBuffer<float>& b, double sr, double t0, double t1)
{
    const int a = (int) (t0 * sr), e = juce::jmin (b.getNumSamples(), (int) (t1 * sr));
    double d = 0, x2 = 0;
    for (int i = a + 1; i < e; ++i)
    {
        const float x = b.getSample (0, i), y = x - b.getSample (0, i - 1);
        d += (double) y * y; x2 += (double) x * x;
    }
    return (float) (x2 > 0 ? d / x2 : 0);
}

static void setParam (Processor& p, const char* id, float realValue)
{
    if (auto* rp = p.apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (realValue));
}


// raw engine level, before filter/reverb/gain: used to calibrate the materials
static void calibrate (double sr)
{
    std::cout << "\n[calibrate: raw voice rms / peak, one note held 1.5 s]\n";
    for (int m = 0; m < 4; ++m)
        for (float model : { 0.0f, 1.0f })
        {
            juce::String line = juce::String::formatted ("        %-7s %s ", materialNames()[m].toRawUTF8(), model < 0.5f ? "modal" : "saite");
            for (float wet : { 0.0f, 0.5f, 1.0f })
                for (int note : { 36, 60, 84 })
                {
                    Engine e; e.prepare (sr);
                    Settings s; s.material = m; s.model = model; s.wet = wet; s.velWet = 0;
                    juce::AudioBuffer<float> b (2, 256);
                    double sum = 0; float pk = 0; int cnt = 0;
                    for (int blk = 0; blk < (int) (1.5 * sr / 256); ++blk)
                    {
                        b.clear();
                        juce::MidiBuffer mid;
                        if (blk == 0) mid.addEvent (juce::MidiMessage::noteOn (1, note, 0.8f), 0);
                        e.render (b, mid, s);
                        if (blk * 256 > sr * 0.3)
                            for (int i = 0; i < 256; ++i) { const float x = b.getSample (0, i); sum += x * x; pk = juce::jmax (pk, std::abs (x)); ++cnt; }
                    }
                    line << juce::String::formatted (" %5.3f/%4.2f", std::sqrt (sum / cnt), pk);
                }
            std::cout << line << "\n";
        }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "test-out");
    outDir.createDirectory();
    const double sr = 48000.0;
    calibrate (sr);
    if (argc > 2 && juce::String (argv[2]) == "cal") return 0;

    // ---- 1. every preset: chord, held, released ------------------------------------
    std::cout << "\n[presets]\n";
    {
        Processor p;
        const std::vector<Note> chord { { 0.0, 3.0, 48, 0.8f }, { 0.25, 3.0, 55, 0.6f }, { 0.5, 3.0, 62, 0.95f }, { 3.5, 4.5, 67, 0.5f } };
        for (int i = 0; i < p.getNumPrograms(); ++i)
        {
            p.setCurrentProgram (i);
            auto b = render (p, sr, 7.0, chord);
            const auto held = stats (b, sr, 0.0, 3.0), all = stats (b, sr, 0.0, 7.0), tail = stats (b, sr, 6.6, 7.0);
            const auto name = p.getProgramName (i);
            std::cout << juce::String::formatted ("        %-22s peak %.3f  rms %.4f  crest %5.1f  tail %.5f\n",
                                                  name.toRawUTF8(), all.peak, held.rms, held.crest, tail.rms);
            check (all.finite, name + ": finite");
            check (held.rms > 0.004f, name + ": audible");
            check (all.peak < 0.99f, name + ": no clipping");
            writeWav (outDir.getChildFile (juce::String (i + 1).paddedLeft ('0', 2) + "_" + name.replace (" ", "_") + ".wav"), b, sr);
        }
    }

    // ---- 2. wetness: wet should be smoother, dry rougher and more broken ----------------
    std::cout << "\n[wetness]\n";
    {
        Processor p;
        p.setCurrentProgram (0);
        setParam (p, pid::velWet, 0.0f);
        std::vector<float> rough, crest;
        for (float w : { 1.0f, 0.5f, 0.0f })
        {
            setParam (p, pid::wet, w);
            auto b = render (p, sr, 3.0, { { 0.0, 2.5, 52, 0.8f } });
            rough.push_back (roughness (b, sr, 0.5, 2.4));
            crest.push_back (stats (b, sr, 0.5, 2.4).crest);
            writeWav (outDir.getChildFile ("wet_" + juce::String (juce::roundToInt (w * 100)) + ".wav"), b, sr);
            std::cout << "        wet " << w << "  roughness " << rough.back() << "  crest " << crest.back() << "\n";
        }
        check (rough[2] > rough[0] * 1.5f, "dry is rougher than wet");
        check (crest[2] > crest[0], "dry is more broken (higher crest) than wet");

        // sweep wet -> dry within one held stroke, via the mod wheel
        setParam (p, pid::wet, 0.0f); setParam (p, pid::mwWet, 1.0f);
        auto sweep = render (p, sr, 6.0, { { 0.0, 5.5, 50, 0.7f } }, 256, nullptr,
                             [&] (juce::MidiBuffer& m, double t, int) { m.addEvent (juce::MidiMessage::controllerEvent (1, 1, juce::jlimit (0, 127, (int) (127 * (1.0 - t / 5.0)))), 0); });
        writeWav (outDir.getChildFile ("wheel_wet_to_dry.wav"), sweep, sr);
        check (stats (sweep, sr, 0, 6).finite, "mod wheel sweep finite");
    }

    // ---- 3. "Tusche trocknet aus" -------------------------------------------------------
    std::cout << "\n[drying]\n";
    {
        Processor p;
        p.setCurrentProgram (0);
        setParam (p, pid::wet, 1.0f); setParam (p, pid::velWet, 0.0f);
        setParam (p, pid::dryOn, 1.0f); setParam (p, pid::dryTime, 4.0f);
        auto b = render (p, sr, 6.0, { { 0.0, 5.8, 57, 0.8f } });
        const float early = roughness (b, sr, 0.3, 1.0), late = roughness (b, sr, 4.5, 5.6);
        std::cout << "        roughness early " << early << "  late " << late << "\n";
        check (late > early * 1.3f, "held note gets drier");
        writeWav (outDir.getChildFile ("drying.wav"), b, sr);
    }

    // ---- 4. materials and resonator models -------------------------------------------
    std::cout << "\n[materials]\n";
    {
        Processor p;
        for (int m = 0; m < 4; ++m)
            for (float model : { 0.0f, 0.5f, 1.0f })
            {
                p.setCurrentProgram (0);
                setParam (p, pid::material, (float) m); setParam (p, pid::model, model);
                auto b = render (p, sr, 4.0, { { 0.0, 2.0, 45, 0.8f }, { 0.0, 2.0, 69, 0.8f }, { 2.2, 3.0, 93, 1.0f } });
                const auto s = stats (b, sr, 0, 4);
                const auto name = materialNames()[m] + " model " + juce::String (model, 1);
                std::cout << juce::String::formatted ("        %-20s peak %.3f rms %.4f\n", name.toRawUTF8(), s.peak, s.rms);
                check (s.finite && s.peak < 0.99f && s.rms > 0.003f, name);
                writeWav (outDir.getChildFile ("mat_" + materialNames()[m] + "_" + juce::String (juce::roundToInt (model * 100)) + ".wav"), b, sr);
            }
    }

    // ---- 5. torture: odd sample rates, odd blocks, all notes, parameter storms ------------
    std::cout << "\n[torture]\n";
    {
        std::mt19937 rng (7);
        for (double rate : { 44100.0, 96000.0, 192000.0 })
        {
            Processor p;
            p.setCurrentProgram (2);
            std::vector<Note> notes;
            for (int k = 0; k < 40; ++k)
            {
                const double on = (rng() % 3000) / 1000.0;
                notes.push_back ({ on, on + (rng() % 1500) / 1000.0, (int) (rng() % 128), 0.05f + (rng() % 95) / 100.0f });
            }
            auto params = p.getParameters();
            auto b = render (p, rate, 4.0, notes, 1 + (int) (rng() % 700), [&] (Processor&, double)
            {
                auto* prm = params[(int) (rng() % (unsigned) params.size())];
                prm->setValueNotifyingHost ((rng() % 1000) / 1000.0f);
            },
            [&] (juce::MidiBuffer& m, double, int n)
            {
                m.addEvent (juce::MidiMessage::pitchWheel (1, (int) (rng() % 16384)), (int) (rng() % (unsigned) n));
                m.addEvent (juce::MidiMessage::channelPressureChange (1, (int) (rng() % 128)), 0);
                m.addEvent (juce::MidiMessage::aftertouchChange (1, (int) (rng() % 128), (int) (rng() % 128)), 0);
            });
            const auto s = stats (b, rate, 0, 4);
            std::cout << "        " << rate << " Hz  peak " << s.peak << "\n";
            check (s.finite && s.peak < 1.0f, "torture at " + juce::String (rate));
        }
        // extremes for every parameter
        Processor p;
        for (auto* prm : p.getParameters())
            for (float v : { 0.0f, 1.0f })
            {
                p.setCurrentProgram (0);
                prm->setValueNotifyingHost (v);
                auto b = render (p, sr, 1.5, { { 0.0, 1.0, 36, 1.0f }, { 0.0, 1.0, 96, 1.0f } }, 128);
                const auto s = stats (b, sr, 0, 1.5);
                if (! (s.finite && s.peak < 1.0f)) check (false, prm->getName (40) + " = " + juce::String (v));
            }
        check (true, "parameter extremes");
    }

    // ---- 6. CPU ----------------------------------------------------------------------------------
    std::cout << "\n[cpu]\n";
    {
        Processor p;
        p.setCurrentProgram (0);
        setParam (p, pid::bristles, 24.0f); setParam (p, pid::model, 0.5f);
        std::vector<Note> twelve;
        for (int k = 0; k < 12; ++k) twelve.push_back ({ 0.0, 9.0, 40 + k * 3, 0.8f });
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        render (p, sr, 10.0, twelve, 256);
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::cout << "        12 voices, 24 bristles, modal+string: " << juce::String (ms / 100.0, 1) << " % of one core (Debug/Release as built)\n";
    }

    // ---- 7. state round trip -----------------------------------------------------------------
    std::cout << "\n[state]\n";
    {
        Processor a, b;
        a.setCurrentProgram (5);
        setParam (a, pid::wet, 0.123f);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        check (std::abs (b.apvts.getRawParameterValue (pid::wet)->load() - 0.123f) < 0.001f, "state restores parameters");
        check (b.getPresetName() == a.getPresetName(), "state restores preset name");
    }

    // ---- 8. GUI snapshots while playing ------------------------------------------------------------
    std::cout << "\n[gui]\n";
    {
        Processor p;
        for (int shot = 0; shot < 3; ++shot)
        {
            const int preset[] = { 2, 1, 19 };
            p.setCurrentProgram (preset[shot]);
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            ed->setVisible (true);
            p.prepareToPlay (sr, 512);
            juce::AudioBuffer<float> buf (2, 512);
            const int notes[] = { 45, 52, 57, 64, 69 };
            for (int blk = 0; blk < 280; ++blk)
            {
                juce::MidiBuffer m;
                for (int k = 0; k < 5; ++k)
                {
                    if (blk == k * 18) m.addEvent (juce::MidiMessage::noteOn (1, notes[k], 0.3f + 0.15f * (float) k), 0);
                    if (blk == 262 + k * 3) m.addEvent (juce::MidiMessage::noteOff (1, notes[k]), 0);
                }
                p.processBlock (buf, m);
                if (blk % 3 == 0) if (auto* e = dynamic_cast<Editor*> (ed.get())) e->tickForTest();
            }
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::PNGImageFormat png;
            auto f = outDir.getChildFile ("gui_" + juce::String (shot + 1) + ".png");
            f.deleteFile();
            if (auto os = f.createOutputStream()) png.writeImageToStream (img, *os);
            check (img.getWidth() > 400, "gui snapshot " + juce::String (shot + 1) + " " + juce::String (img.getWidth()) + "x" + juce::String (img.getHeight()));
        }
    }

    std::cout << "\n" << (failures == 0 ? "ALL TESTS PASSED" : juce::String (failures) + " FAILURE(S)") << "\n";
    return failures == 0 ? 0 : 1;
}
