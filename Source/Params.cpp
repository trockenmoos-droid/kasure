#include "Params.h"

namespace ks
{
const juce::StringArray& materialNames()
{
    static const juce::StringArray n { "Holz", "Papier", "Metall", "Glas" };
    return n;
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto pct = [] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + " %"; };
    auto bip = [] (float v, int) { const int i = juce::roundToInt (v * 100.0f); return (i > 0 ? "+" : "") + String (i) + " %"; };
    auto secs = [] (float v, int)
    {
        if (v < 1.0f) return String (juce::roundToInt (v * 1000.0f)) + " ms";
        return String (v, v < 10.0f ? 2 : 1) + " s";
    };
    auto hz = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String (juce::roundToInt (v)) + " Hz"; };

    auto add = [&p] (const char* id, const String& name, NormalisableRange<float> r, float def,
                     std::function<String (float, int)> fmt = nullptr)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                            AudioParameterFloatAttributes().withStringFromValueFunction (fmt)));
    };
    auto skewed = [] (float lo, float hi, float centre)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    };

    // Pinsel
    add (pid::wet,   U ("Nässe"), { 0.0f, 1.0f }, 0.55f, pct);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { pid::bristles, 1 }, "Borsten", 1, 24, 9));
    add (pid::press, "Druck",         { 0.0f, 1.0f }, 0.6f, pct);
    add (pid::speed, "Tempo",         { 0.0f, 1.0f }, 0.45f, pct);
    add (pid::fiber, "Faser",         { 0.0f, 1.0f }, 0.3f, pct);
    // Strich
    add (pid::att,    "Ansetzen", skewed (0.001f, 3.0f, 0.15f), 0.04f, secs);
    add (pid::accent, "Aufdruck", { 0.0f, 1.0f }, 0.35f, pct);
    add (pid::pull,   "Ziehen",   { -1.0f, 1.0f }, 0.0f, bip);
    add (pid::rel,    "Abheben",  skewed (0.005f, 6.0f, 0.4f), 0.35f, secs);
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { pid::dryOn, 1 }, "Trocknet aus", false));
    add (pid::dryTime, "Austrocknen", skewed (0.5f, 30.0f, 5.0f), 6.0f, secs);
    // Resonator
    add (pid::model,  "Modal-Saite", { 0.0f, 1.0f }, 0.0f,
         [] (float v, int) { return v < 0.02f ? String ("Modal") : v > 0.98f ? String ("Saite") : String (juce::roundToInt (v * 100.0f)) + " % Saite"; });
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { pid::material, 1 }, "Material", materialNames(), 2));
    add (pid::damp,   U ("Dämpfung"),  { 0.0f, 1.0f }, 0.5f, pct);
    add (pid::inharm, U ("Inharmonizität"), { 0.0f, 1.0f }, 0.2f, pct);
    add (pid::pos,    "Position",   { 0.0f, 1.0f }, 0.3f, pct);
    // Klang
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { pid::ftype, 1 }, "Filter",
                                                         StringArray { "Tiefpass", "Bandpass", "Hochpass" }, 0));
    add (pid::cutoff, "Cutoff", skewed (40.0f, 20000.0f, 1500.0f), 12000.0f, hz);
    add (pid::reso,   "Resonanz", { 0.0f, 1.0f }, 0.15f, pct);
    add (pid::room,   U ("Raumgröße"), { 0.0f, 1.0f }, 0.6f, pct);
    add (pid::mix,    "Hall", { 0.0f, 1.0f }, 0.25f, pct);
    add (pid::gain,   U ("Lautstärke"), { -30.0f, 6.0f, 0.1f }, -6.0f,
         [] (float v, int) { return String (v, 1) + " dB"; });
    // Spiel
    add (pid::velWet, U ("Anschlag→Nässe"), { 0.0f, 1.0f }, 0.6f, pct);
    add (pid::atWet,  U ("Druck→Nässe"),    { -1.0f, 1.0f }, 0.5f, bip);
    add (pid::mwWet,  U ("Rad→Nässe"),      { -1.0f, 1.0f }, 0.7f, bip);
    add (pid::bend,   "Bend", { 0.0f, 12.0f, 1.0f }, 2.0f, [] (float v, int) { return String (juce::roundToInt (v)) + " HT"; });

    return { p.begin(), p.end() };
}
}
