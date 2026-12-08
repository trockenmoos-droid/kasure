// KASURE — physical modelling synth by trockenmoos
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Params.h"
#include "Synth.h"

namespace ks
{
struct FactoryPreset
{
    juce::String name, group;
    std::vector<std::pair<juce::String, float>> values;   // real (unnormalised) values; choices/bools as index
};
const std::vector<FactoryPreset>& factoryPresets();

class Processor : public juce::AudioProcessor
{
public:
    Processor();
    ~Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "KASURE"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return (int) factoryPresets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override { loadFactoryPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadFactoryPreset (int index);
    juce::String getPresetName() const { return presetName; }
    std::atomic<int> presetVersion { 0 };
    int getCurrentPresetIndex() const { return currentPreset; }

    // which ink drawing hangs in the scroll: -1 follows the preset, otherwise chosen by click
    std::atomic<int> drawingChoice { -1 };

    juce::AudioProcessorValueTreeState apvts;
    Engine engine;

private:
    void updateSettings();

    Settings settings;
    double sampleRate = 48000.0;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::Reverb reverb;
    juce::SmoothedValue<float> cutoffSm, gainSm;
    int lastFilterType = -1;
    juce::String presetName { "Init" };
    int currentPreset = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
}
