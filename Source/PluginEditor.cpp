#include "PluginEditor.h"

static juce::Colour bg1() { return juce::Colour::fromRGB (10, 10, 20); }
static juce::Colour panel1() { return juce::Colour::fromRGB (30, 30, 50); }
static juce::Colour panel2() { return juce::Colour::fromRGB (18, 18, 31); }
static juce::Colour green() { return juce::Colour::fromRGB (0, 255, 136); }

void LedToggle::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto b = getLocalBounds().toFloat();
    auto sw = b.removeFromTop (74).withSizeKeepingCentre (42, 68);
    const bool on = getToggleState();

    juce::ColourGradient grad (juce::Colour::fromRGB (42,42,62), sw.getCentreX(), sw.getY(), juce::Colour::fromRGB (18,18,30), sw.getCentreX(), sw.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (sw, 21.0f);
    g.setColour (on ? green() : juce::Colour::fromRGB (58,58,90));
    g.drawRoundedRectangle (sw.reduced (1), 21.0f, 2.0f);

    auto knob = juce::Rectangle<float> (30, 30).withCentre ({ sw.getCentreX(), on ? sw.getY() + 19.0f : sw.getBottom() - 19.0f });
    juce::Colour knobCol = on ? green().brighter (0.15f) : juce::Colour::fromRGB (120,120,125);
    if (over) knobCol = knobCol.brighter (0.2f);
    g.setColour (knobCol);
    if (down) knob = knob.reduced (2.0f);
    g.fillEllipse (knob);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawEllipse (knob, 1.0f);

    g.setColour (juce::Colour::fromRGB (170,170,204));
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawFittedText (getButtonText(), b.toNearestInt().withTop (76), juce::Justification::centredTop, 1);
}

void MainLiveButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (10);
    const auto c = r.getCentre();
    const float radius = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;

    if (getToggleState() || sampling)
    {
        for (int i = 0; i < 40; ++i)
        {
            const float a1 = juce::MathConstants<float>::twoPi * (i / 40.0f + progress);
            const float a2 = juce::MathConstants<float>::twoPi * ((i + 0.55f) / 40.0f + progress);
            juce::Path p; p.addCentredArc (c.x, c.y, radius + 8, radius + 8, 0, a1, a2, true);
            g.setColour (juce::Colour::fromHSV (i / 40.0f, 0.95f, 1.0f, 0.9f));
            g.strokePath (p, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    juce::ColourGradient body (juce::Colour::fromRGB (58,58,92), r.getX()+40, r.getY()+35,
                               getToggleState() ? juce::Colour::fromRGB (10,42,26) : juce::Colour::fromRGB (26,26,46),
                               r.getRight(), r.getBottom(), true);
    g.setGradientFill (body);
    auto btn = r.reduced (sampling ? 3.0f : 0.0f);
    if (down) btn = btn.reduced (5.0f);
    g.fillEllipse (btn);
    g.setColour (getToggleState() ? green() : juce::Colour::fromRGB (42,42,74));
    g.drawEllipse (btn, 3.0f);

    g.setColour (getToggleState() ? green() : juce::Colours::white);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawFittedText (getToggleState() ? "ON AIR" : "LIVE", getLocalBounds().reduced (20, 36), juce::Justification::centred, 1);
    if (sampling)
    {
        const int remain = juce::jlimit (0, 20, 20 - (int) std::floor (progress * 20.0f));
        g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
        g.drawFittedText (juce::String (remain), getLocalBounds().translated (0, 42), juce::Justification::centred, 1);
    }
}

void VUMeter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour::fromRGB (8,8,12));
    g.fillRoundedRectangle (b, 8.0f);
    g.setColour (juce::Colour::fromRGB (40,40,55));
    g.drawRoundedRectangle (b.reduced (1), 8.0f, 1.5f);

    const float level = getLevel ? getLevel() : 0.0f;
    const float h = b.getHeight() * juce::jlimit (0.0f, 1.0f, level * 1.25f);
    auto fill = b.removeFromBottom (h).reduced (3.0f);
    juce::ColourGradient grad (green(), fill.getCentreX(), fill.getBottom(), juce::Colour::fromRGB (255, 170, 0), fill.getCentreX(), fill.getY() + fill.getHeight()*0.4f, false);
    grad.addColour (1.0, juce::Colour::fromRGB (255, 0, 68));
    g.setGradientFill (grad);
    g.fillRoundedRectangle (fill, 5.0f);
}

AutoVocalAudioProcessorEditor::AutoVocalAudioProcessorEditor (AutoVocalAudioProcessor& p)
: AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (1000, 600);
    setResizable (false, false);

    title.setText ("VOCAL LIVE FX", juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centred);
    title.setColour (juce::Label::textColourId, juce::Colour::fromRGB (224,224,255));
    title.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    addAndMakeVisible (title);

    subtitle.setText ("Nhut Truong Studio", juce::dontSendNotification);
    subtitle.setJustificationType (juce::Justification::centred);
    subtitle.setColour (juce::Label::textColourId, juce::Colour::fromRGB (136,136,170));
    subtitle.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    addAndMakeVisible (subtitle);

    footer.setText ("v1.0 - Designed for Live Performance - Real JUCE DSP", juce::dontSendNotification);
    footer.setJustificationType (juce::Justification::centred);
    footer.setColour (juce::Label::textColourId, juce::Colour::fromRGB (85,85,102));
    addAndMakeVisible (footer);

    preampButton.setClickingTogglesState (true);
    preampButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (38,38,54));
    preampButton.setColour (juce::TextButton::buttonOnColourId, green().darker (0.45f));
    preampButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    addAndMakeVisible (preampButton);

    reverbBox.addItem ("Small Room", 1);
    reverbBox.addItem ("Medium Hall", 2);
    reverbBox.addItem ("Large Cathedral", 3);
    reverbBox.addItem ("Plate Reverb", 4);
    reverbBox.addItem ("Spring Reverb", 5);
    reverbBox.setTextWhenNothingSelected ("REVERB VOCAL");
    reverbBox.setColour (juce::ComboBox::backgroundColourId, juce::Colour::fromRGB (34,34,50));
    reverbBox.setColour (juce::ComboBox::outlineColourId, juce::Colour::fromRGB (70,70,95));
    reverbBox.setColour (juce::ComboBox::textColourId, juce::Colours::white);
    addAndMakeVisible (reverbBox);

    liveButton.setClickingTogglesState (true);
    liveButton.onClick = [this]
    {
        if (liveButton.getToggleState()) audioProcessor.startVoiceSample();
    };
    addAndMakeVisible (liveButton);

    for (auto* t : { &reverbToggle, &delayToggle, &compToggle, &eqToggle, &deessToggle, &gateToggle }) addAndMakeVisible (*t);

    inputMeter.getLevel = [this] { return audioProcessor.getInputLevel(); };
    outputMeter.getLevel = [this] { return audioProcessor.getOutputLevel(); };
    addAndMakeVisible (inputMeter);
    addAndMakeVisible (outputMeter);

    liveAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "live", liveButton);
    preampAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "preamp", preampButton);
    reverbAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "reverbOn", reverbToggle);
    delayAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "delayOn", delayToggle);
    compAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "compOn", compToggle);
    eqAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "eqOn", eqToggle);
    deessAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "deessOn", deessToggle);
    gateAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "gateOn", gateToggle);
    reverbBoxAtt = std::make_unique<ComboAttachment> (audioProcessor.apvts, "reverbType", reverbBox);

    startTimerHz (30);
}

void AutoVocalAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg1());
    auto panel = getLocalBounds().reduced (42).toFloat();
    juce::ColourGradient grad (panel1(), panel.getX(), panel.getY(), panel2(), panel.getRight(), panel.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (panel, 24.0f);
    g.setColour (juce::Colour::fromRGB (42,42,68));
    g.drawRoundedRectangle (panel, 24.0f, 2.0f);

    g.setColour (green().withAlpha (0.10f));
    g.drawEllipse (juce::Rectangle<float> (70, 180, 160, 160), 5.0f);
    g.drawEllipse (juce::Rectangle<float> (770, 180, 160, 160), 5.0f);

    g.setColour (juce::Colour::fromRGB (136,136,170));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("INPUT", 190, 220, 80, 24, juce::Justification::centred);
    g.drawText ("OUTPUT", 730, 220, 90, 24, juce::Justification::centred);
}

void AutoVocalAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (60, 36);
    title.setBounds (r.getX(), 28, r.getWidth(), 36);
    subtitle.setBounds (r.getX(), 62, r.getWidth(), 24);
    preampButton.setBounds (720, 50, 190, 34);
    reverbBox.setBounds (350, 108, 300, 42);

    inputMeter.setBounds (265, 190, 34, 180);
    liveButton.setBounds (400, 180, 200, 200);
    outputMeter.setBounds (700, 190, 34, 180);

    const int y = 420, w = 95, h = 116, gap = 26;
    int x = 188;
    for (auto* t : { &reverbToggle, &delayToggle, &compToggle, &eqToggle, &deessToggle, &gateToggle })
    {
        t->setBounds (x, y, w, h);
        x += w + gap;
    }
    footer.setBounds (0, 552, getWidth(), 24);
}

void AutoVocalAudioProcessorEditor::timerCallback()
{
    liveButton.sampling = audioProcessor.isSampling();
    liveButton.progress = audioProcessor.isSampling() ? audioProcessor.getSampleProgress01() : std::fmod ((float) juce::Time::getMillisecondCounterHiRes() * 0.00012f, 1.0f);
    liveButton.repaint();
    inputMeter.repaint();
    outputMeter.repaint();
}
