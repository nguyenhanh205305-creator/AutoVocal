#pragma once

#include <JuceHeader.h>

class AutoVocalAudioProcessor : public juce::AudioProcessor
{
public:
    AutoVocalAudioProcessor();
    ~AutoVocalAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "AutoVocal"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

    void startVoiceSample();
    bool isSampling() const { return sampling.load(); }
    float getInputLevel() const { return inputLevel.load(); }
    float getOutputLevel() const { return outputLevel.load(); }
    float getSampleProgress01() const;

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coeff = juce::dsp::IIR::Coefficients<float>;
    using ProcessorChain = juce::dsp::ProcessorChain<Filter, Filter, Filter>;

    juce::dsp::ProcessSpec spec{};
    ProcessorChain eqChain;
    juce::dsp::Compressor<float> compressor;
    juce::dsp::Reverb reverb;
    juce::dsp::Limiter<float> limiter;

    std::vector<float> delayBuffer;
    int delayWrite = 0;

    std::atomic<float> inputLevel { 0.0f }, outputLevel { 0.0f };
    std::atomic<bool> sampling { false };
    int sampleCountdown = 0;
    double currentSampleRate = 44100.0;

    float learnedRms = 0.08f;
    float learnedPeak = 0.25f;
    float gateEnv = 0.0f;
    float deEssEnv = 0.0f;

    void updateDSPParameters();
    float getParam (const juce::String& id) const;
    bool getBool (const juce::String& id) const;
    float processGate (float x, float threshold);
    void updateLevelMeters (const juce::AudioBuffer<float>& in, const juce::AudioBuffer<float>& out);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AutoVocalAudioProcessor)
};
