// KASURE — parameter IDs and layout
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace ks
{
// string literals with umlauts are UTF-8 in the source files
inline juce::String U (const char* utf8) { return juce::String::fromUTF8 (utf8); }

namespace pid
{
    // Pinsel (brush)
    inline constexpr auto wet      = "wet";       // Naesse 0 trocken .. 1 nass
    inline constexpr auto bristles = "bristles";  // Borsten 1..24
    inline constexpr auto press    = "press";     // Druck
    inline constexpr auto speed    = "speed";     // Strichgeschwindigkeit
    inline constexpr auto fiber    = "fiber";     // Faserrauschen
    // Strich (stroke envelope)
    inline constexpr auto att      = "att";       // Ansetzen (s)
    inline constexpr auto accent   = "accent";    // Aufdruck
    inline constexpr auto pull     = "pull";      // Ziehen -1 .. +1
    inline constexpr auto rel      = "rel";       // Abheben (s)
    inline constexpr auto dryOn    = "dryon";     // Tusche trocknet aus
    inline constexpr auto dryTime  = "drytime";   // seconds until dry
    // Resonator
    inline constexpr auto model    = "model";     // 0 Modal .. 1 Saite (waveguide)
    inline constexpr auto material = "material";  // Holz, Papier, Metall, Glas
    inline constexpr auto damp     = "damp";      // Daempfung
    inline constexpr auto inharm   = "inharm";    // Inharmonizitaet
    inline constexpr auto pos      = "pos";       // Strichposition auf dem Koerper
    // Klang
    inline constexpr auto ftype    = "ftype";
    inline constexpr auto cutoff   = "cutoff";
    inline constexpr auto reso     = "reso";
    inline constexpr auto room     = "room";
    inline constexpr auto mix      = "mix";
    inline constexpr auto gain     = "gain";
    // Spiel (MIDI)
    inline constexpr auto velWet   = "velwet";    // Anschlag -> Naesse
    inline constexpr auto atWet    = "atwet";     // Aftertouch -> Naesse
    inline constexpr auto mwWet    = "mwwet";     // Modwheel -> Naesse
    inline constexpr auto bend     = "bend";      // pitch bend range (semitones)
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
const juce::StringArray& materialNames();
}
