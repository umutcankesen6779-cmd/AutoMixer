#pragma once
#include "PluginProcessor.h"

class AutoMixerEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AutoMixerEditor (AutoMixerProcessor&);
    ~AutoMixerEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    void addKnob (const juce::String& id, const juce::String& text, int row, int col);

    AutoMixerProcessor& proc;
    juce::ComboBox roleBox;
    juce::TextButton learnBtn;
    juce::ToggleButton limiterBtn { "Limiter" };
    juce::Label status, roleLabel;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::pair<int, int>> cells;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> roleAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> limAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AutoMixerEditor)
};
