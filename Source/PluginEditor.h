// KASURE — editor: a hanging scroll with one of Christoph's ink drawings on the left,
// a sheet of handmade paper on the right with the live stroke field and the controls.
#pragma once
#include "PluginProcessor.h"
#include "ui/Look.h"
#include "ui/Paper.h"
#include "ui/StrokeField.h"

namespace ks
{
class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

    void tickForTest() { lastTick = juce::Time::getMillisecondCounterHiRes() - 1000.0 / 30.0; timerCallback(); }

private:
    struct Knob
    {
        juce::Slider slider;
        juce::String caption;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    struct Group { juce::String title; juce::Rectangle<int> area; };

    void timerCallback() override;
    Knob& addKnob (const char* paramId, const juce::String& caption, const juce::String& tip);
    void buildPresetMenu();
    void paintScroll (juce::Graphics&);
    int currentDrawing() const;
    float liveWetness() const;

    Processor& proc;
    ui::Look look;
    juce::TooltipWindow tooltips { this, 600 };

    ui::StrokeField field;
    std::vector<std::unique_ptr<Knob>> knobs;
    Knob* wetKnob = nullptr;
    juce::ComboBox material, ftype, presets;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> materialAtt, ftypeAtt;
    juce::TextButton dryButton, prevPreset { "<" }, nextPreset { ">" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dryAtt;

    std::vector<Group> groups;
    juce::Image sheetPaper, scrollPaper;
    juce::Rectangle<int> sheetArea, scrollArea, drawingArea, fieldArea, meterArea;
    int lastPresetVersion = -1;
    float shownWet = 0.0f;
    bool scrollHover = false;
    double lastTick = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};
}
