#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace ks
{
Processor::Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "KASURE", createLayout())
{
    loadFactoryPreset (0);
}

bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void Processor::prepareToPlay (double sr, int block)
{
    sampleRate = sr;
    engine.prepare (sr);
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, block), 2 };
    filter.prepare (spec); filter.reset();
    reverb.setSampleRate (sr); reverb.reset();
    cutoffSm.reset (sr, 0.03); gainSm.reset (sr, 0.03);
    cutoffSm.setCurrentAndTargetValue (apvts.getRawParameterValue (pid::cutoff)->load());
    gainSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue (pid::gain)->load()));
    lastFilterType = -1;
}

void Processor::updateSettings()
{
    auto P = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    auto& s = settings;
    s.wet = P (pid::wet); s.bristles = (int) P (pid::bristles); s.press = P (pid::press);
    s.speed = P (pid::speed); s.fiber = P (pid::fiber);
    s.att = P (pid::att); s.accent = P (pid::accent); s.pull = P (pid::pull); s.rel = P (pid::rel);
    s.dryOn = P (pid::dryOn) > 0.5f; s.dryTime = P (pid::dryTime);
    s.model = P (pid::model); s.material = (int) P (pid::material); s.damp = P (pid::damp);
    s.inharm = P (pid::inharm); s.pos = P (pid::pos);
    s.velWet = P (pid::velWet); s.atWet = P (pid::atWet); s.mwWet = P (pid::mwWet); s.bendRange = P (pid::bend);
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buffer.clear();
    updateSettings();
    engine.render (buffer, midi, settings);

    const int ft = (int) apvts.getRawParameterValue (pid::ftype)->load();
    if (ft != lastFilterType)
    {
        using T = juce::dsp::StateVariableTPTFilterType;
        filter.setType (ft == 0 ? T::lowpass : ft == 1 ? T::bandpass : T::highpass);
        lastFilterType = ft;
    }
    filter.setResonance (0.5f + std::pow (apvts.getRawParameterValue (pid::reso)->load(), 1.6f) * 7.0f);
    cutoffSm.setTargetValue (apvts.getRawParameterValue (pid::cutoff)->load());

    const int n = buffer.getNumSamples(), ch = buffer.getNumChannels();
    // filter only when it actually changes the sound (open lowpass = bypass)
    const bool bypass = ft == 0 && cutoffSm.getTargetValue() > 19000.0f && ! cutoffSm.isSmoothing();
    if (! bypass)
        for (int i = 0; i < n; ++i)
        {
            if (i % 16 == 0) filter.setCutoffFrequency (juce::jmin ((float) sampleRate * 0.45f, cutoffSm.getNextValue()));
            else cutoffSm.getNextValue();
            for (int c = 0; c < ch; ++c)
                buffer.setSample (c, i, filter.processSample (c, buffer.getSample (c, i)));
        }
    else cutoffSm.skip (n);

    juce::Reverb::Parameters rp;
    const float mix = apvts.getRawParameterValue (pid::mix)->load();
    rp.roomSize = 0.3f + 0.68f * apvts.getRawParameterValue (pid::room)->load();
    rp.damping = 0.45f; rp.width = 1.0f;
    rp.wetLevel = mix * 0.75f; rp.dryLevel = 1.0f - mix * 0.55f;
    reverb.setParameters (rp);
    if (mix > 0.001f)
    {
        if (ch >= 2) reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), n);
        else reverb.processMono (buffer.getWritePointer (0), n);
    }

    gainSm.setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue (pid::gain)->load()));
    for (int i = 0; i < n; ++i)
    {
        const float g = gainSm.getNextValue();
        for (int c = 0; c < ch; ++c)
        {
            // gentle safety saturation, transparent below about -6 dBFS
            const float x = buffer.getSample (c, i) * g;
            buffer.setSample (c, i, std::abs (x) < 0.5f ? x : std::copysign (0.5f + 0.48f * std::tanh ((std::abs (x) - 0.5f) * 2.0f), x));
        }
    }
}

//==============================================================================
const juce::String Processor::getProgramName (int index)
{
    const auto& p = factoryPresets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? p[(size_t) index].name : juce::String();
}

void Processor::loadFactoryPreset (int index)
{
    const auto& all = factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) all.size())) return;
    const auto& pr = all[(size_t) index];
    // everything back to default first, then the preset's own values
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& [id, value] : pr.values)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
    presetName = pr.name;
    currentPreset = index;
    drawingChoice = -1;
    ++presetVersion;
}

void Processor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", presetName, nullptr);
    state.setProperty ("presetIndex", currentPreset, nullptr);
    state.setProperty ("version", JucePlugin_VersionString, nullptr);
    state.setProperty ("drawing", drawingChoice.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            presetName = vt.getProperty ("presetName", "Init").toString();
            currentPreset = (int) vt.getProperty ("presetIndex", 0);
            drawingChoice = (int) vt.getProperty ("drawing", -1);
            apvts.replaceState (vt);
            ++presetVersion;
        }
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ks::Processor(); }
