#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class LedToggle : public juce::Button
{
public:
    LedToggle (const juce::String& text) : juce::Button (text) { setClickingTogglesState (true); }
    void paintButton (juce::Graphics& g, bool over, bool down) override;
};

class MainLiveButton : public juce::Button
{
public:
    MainLiveButton() : juce::Button ("LIVE") {}
    float progress = 0.0f;
    bool sampling = false;
    void paintButton (juce::Graphics& g, bool over, bool down) override;
};

class VUMeter : public juce::Component
{
public:
    std::function<float()> getLevel;
    void paint (juce::Graphics& g) override;
};

class AutoVocalAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AutoVocalAudioProcessorEditor (AutoVocalAudioProcessor&);
    ~AutoVocalAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    AutoVocalAudioProcessor& audioProcessor;

    MainLiveButton liveButton;
    juce::TextButton preampButton { "TIEN KHECH DAI" };
    juce::ComboBox reverbBox;
    LedToggle reverbToggle { "Reverb" }, delayToggle { "Delay" }, compToggle { "Comp" }, eqToggle { "EQ" }, deessToggle { "De-Ess" }, gateToggle { "Gate" };
    VUMeter inputMeter, outputMeter;
    juce::Label title, subtitle, footer;

    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<ButtonAttachment> liveAtt, preampAtt, reverbAtt, delayAtt, compAtt, eqAtt, deessAtt, gateAtt;
    std::unique_ptr<ComboAttachment> reverbBoxAtt;

    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AutoVocalAudioProcessorEditor)
};
