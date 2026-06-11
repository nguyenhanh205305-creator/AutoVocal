#include "PluginProcessor.h"
#include "PluginEditor.h"

AutoVocalAudioProcessor::AutoVocalAudioProcessor()
: AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                              .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
  apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AutoVocalAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("live", "Live", false));
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("preamp", "Tien Khech Dai", false));
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("reverbOn", "Reverb", true));
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("delayOn", "Delay", true));
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("compOn", "Comp", true));
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("eqOn", "EQ", true));
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("deessOn", "De-Ess", true));
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("gateOn", "Gate", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("reverbType", "Reverb Vocal", juce::StringArray {"Small Room", "Medium Hall", "Large Cathedral", "Plate Reverb", "Spring Reverb"}, 1));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("inputGain", "Input Gain", juce::NormalisableRange<float> (-12.f, 18.f, 0.1f), 0.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("outputGain", "Output Gain", juce::NormalisableRange<float> (-18.f, 6.f, 0.1f), 0.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("autoAmount", "Auto Amount", juce::NormalisableRange<float> (0.f, 1.f, 0.01f), 0.85f));
    return { p.begin(), p.end() };
}

void AutoVocalAudioProcessor::prepareToPlay (double sr, int block)
{
    currentSampleRate = sr;
    spec.sampleRate = sr;
    spec.maximumBlockSize = (juce::uint32) block;
    spec.numChannels = (juce::uint32) getTotalNumOutputChannels();

    eqChain.prepare (spec);
    compressor.prepare (spec);
    reverb.prepare (spec);
    limiter.prepare (spec);
    limiter.setThreshold (-0.4f);
    limiter.setRelease (45.0f);

    delayBuffer.assign ((size_t) (sr * 2.0), 0.0f);
    delayWrite = 0;
    updateDSPParameters();
}

void AutoVocalAudioProcessor::releaseResources() {}

bool AutoVocalAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

float AutoVocalAudioProcessor::getParam (const juce::String& id) const
{
    return apvts.getRawParameterValue (id)->load();
}

bool AutoVocalAudioProcessor::getBool (const juce::String& id) const
{
    return getParam (id) > 0.5f;
}

void AutoVocalAudioProcessor::startVoiceSample()
{
    sampling.store (true);
    sampleCountdown = (int) (20.0 * currentSampleRate);
    learnedRms = 0.03f;
    learnedPeak = 0.08f;
    if (auto* p = apvts.getParameter ("live")) p->setValueNotifyingHost (1.0f);
}

float AutoVocalAudioProcessor::getSampleProgress01() const
{
    if (! sampling.load()) return 0.0f;
    const auto total = (float) (20.0 * currentSampleRate);
    return juce::jlimit (0.0f, 1.0f, 1.0f - (float) sampleCountdown / total);
}

float AutoVocalAudioProcessor::processGate (float x, float threshold)
{
    const float level = std::abs (x);
    const float target = level > threshold ? 1.0f : 0.10f;
    const float coeff = target > gateEnv ? 0.015f : 0.0015f;
    gateEnv += coeff * (target - gateEnv);
    return x * gateEnv;
}

void AutoVocalAudioProcessor::updateDSPParameters()
{
    const float amount = getParam ("autoAmount");
    const float gateThresh = juce::jlimit (0.003f, 0.08f, learnedRms * (0.35f + 0.25f * amount));
    juce::ignoreUnused (gateThresh);

    *eqChain.get<0>().coefficients = *Coeff::makePeakFilter (currentSampleRate, 300.0f, 1.0f, juce::Decibels::decibelsToGain (-3.5f * amount));
    *eqChain.get<1>().coefficients = *Coeff::makePeakFilter (currentSampleRate, 4200.0f, 0.8f, juce::Decibels::decibelsToGain (2.8f * amount));
    *eqChain.get<2>().coefficients = *Coeff::makeHighPass (currentSampleRate, 75.0f);

    compressor.setThreshold (juce::Decibels::gainToDecibels (juce::jmax (0.01f, learnedRms * 1.55f)));
    compressor.setRatio (2.7f + amount * 1.8f);
    compressor.setAttack (8.0f);
    compressor.setRelease (85.0f);

    juce::Reverb::Parameters rp;
    const int type = (int) getParam ("reverbType");
    rp.roomSize = type == 0 ? 0.22f : type == 1 ? 0.42f : type == 2 ? 0.86f : type == 3 ? 0.62f : 0.34f;
    rp.damping = type == 4 ? 0.25f : 0.48f;
    rp.wetLevel = 0.10f + amount * (type == 2 ? 0.18f : 0.12f);
    rp.dryLevel = 0.92f;
    rp.width = 0.82f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
}

void AutoVocalAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    juce::ScopedNoDenormals noDenormals;
    auto inputCopy = buffer;

    const int channels = getTotalNumInputChannels();
    const int samples = buffer.getNumSamples();
    for (int ch = channels; ch < getTotalNumOutputChannels(); ++ch) buffer.clear (ch, 0, samples);

    buffer.applyGain (juce::Decibels::decibelsToGain (getParam ("inputGain") + (getBool ("preamp") ? 6.0f : 0.0f)));

    float sumSq = 0.0f, peak = 0.0f;
    for (int ch = 0; ch < channels; ++ch)
        for (int i = 0; i < samples; ++i) { const float v = buffer.getSample (ch, i); sumSq += v*v; peak = juce::jmax (peak, std::abs (v)); }
    const float rms = std::sqrt (sumSq / juce::jmax (1, samples * channels));

    if (sampling.load())
    {
        learnedRms = 0.995f * learnedRms + 0.005f * rms;
        learnedPeak = 0.995f * learnedPeak + 0.005f * peak;
        sampleCountdown -= samples;
        if (sampleCountdown <= 0) { sampling.store (false); sampleCountdown = 0; updateDSPParameters(); }
    }

    const float gateThreshold = juce::jlimit (0.003f, 0.08f, learnedRms * 0.55f);
    if (getBool ("gateOn"))
        for (int ch = 0; ch < channels; ++ch)
            for (int i = 0; i < samples; ++i)
                buffer.setSample (ch, i, processGate (buffer.getSample (ch, i), gateThreshold));

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    if (getBool ("eqOn")) eqChain.process (ctx);
    if (getBool ("compOn")) compressor.process (ctx);

    if (getBool ("deessOn"))
    {
        for (int ch = 0; ch < channels; ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            float prev = 0.0f;
            for (int i = 0; i < samples; ++i)
            {
                const float high = d[i] - prev; prev = d[i];
                deEssEnv += 0.02f * (std::abs (high) - deEssEnv);
                const float reduce = juce::jlimit (0.0f, 0.35f, (deEssEnv - learnedRms * 0.75f) * 1.8f);
                d[i] *= (1.0f - reduce);
            }
        }
    }

    if (getBool ("delayOn") && ! delayBuffer.empty())
    {
        const int delaySamples = (int) (currentSampleRate * 0.375); // musical 1/4-ish live delay
        for (int i = 0; i < samples; ++i)
        {
            const int read = (delayWrite + (int) delayBuffer.size() - delaySamples) % (int) delayBuffer.size();
            float mono = 0.0f;
            for (int ch = 0; ch < channels; ++ch) mono += buffer.getSample (ch, i);
            mono /= (float) channels;
            const float delayed = delayBuffer[(size_t) read];
            delayBuffer[(size_t) delayWrite] = mono + delayed * 0.28f;
            delayWrite = (delayWrite + 1) % (int) delayBuffer.size();
            for (int ch = 0; ch < channels; ++ch) buffer.addSample (ch, i, delayed * 0.16f);
        }
    }

    if (getBool ("reverbOn")) reverb.process (ctx);
    limiter.process (ctx);
    buffer.applyGain (juce::Decibels::decibelsToGain (getParam ("outputGain")));

    updateLevelMeters (inputCopy, buffer);
}

void AutoVocalAudioProcessor::updateLevelMeters (const juce::AudioBuffer<float>& in, const juce::AudioBuffer<float>& out)
{
    auto calc = [] (const juce::AudioBuffer<float>& b)
    {
        float pk = 0.0f;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int i = 0; i < b.getNumSamples(); ++i)
                pk = juce::jmax (pk, std::abs (b.getSample (ch, i)));
        return juce::jlimit (0.0f, 1.0f, pk);
    };
    inputLevel.store (0.82f * inputLevel.load() + 0.18f * calc (in));
    outputLevel.store (0.82f * outputLevel.load() + 0.18f * calc (out));
}

void AutoVocalAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AutoVocalAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml && xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* AutoVocalAudioProcessor::createEditor()
{
    return new AutoVocalAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AutoVocalAudioProcessor();
}
