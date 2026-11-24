#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::String dbText (float v, int)  { return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB"; }
    juce::String pctText (float v, int) { return juce::String (juce::roundToInt (v)) + " %"; }
    juce::String speedText (float v, int)
    {
        const auto ms = voxap::speedToSeconds (v) * 1000.0;
        return ms < 1000.0 ? juce::String (juce::roundToInt (ms)) + " ms"
                           : juce::String (ms / 1000.0, 2) + " s";
    }
    float parseNumber (const juce::String& t) { return t.retainCharacters ("-+.0123456789").getFloatValue(); }
}

juce::AudioProcessorValueTreeState::ParameterLayout VoxAPProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto dbAttr  = AudioParameterFloatAttributes().withLabel ("dB")
                     .withStringFromValueFunction (dbText).withValueFromStringFunction (parseNumber);
    auto pctAttr = AudioParameterFloatAttributes().withLabel ("%")
                     .withStringFromValueFunction (pctText).withValueFromStringFunction (parseNumber);

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "target", 1 }, "Target",
                     NormalisableRange<float> (-40.0f, 0.0f, 0.1f), -18.0f, dbAttr));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "rangeLow", 1 }, "Range Low",
                     NormalisableRange<float> (-24.0f, 0.0f, 0.1f), -9.0f, dbAttr));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "rangeHigh", 1 }, "Range High",
                     NormalisableRange<float> (0.0f, 24.0f, 0.1f), 9.0f, dbAttr));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "vocalSens", 1 }, "Vocal Sensitivity",
                     NormalisableRange<float> (0.0f, 100.0f, 1.0f), 50.0f, pctAttr));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "musicSens", 1 }, "Music Sensitivity",
                     NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f, pctAttr));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "speed", 1 }, "Speed",
                     NormalisableRange<float> (0.0f, 100.0f, 1.0f), 50.0f,
                     AudioParameterFloatAttributes().withStringFromValueFunction (speedText)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output",
                     NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, dbAttr));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "lookahead", 1 }, "Lookahead", false));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode",
                     StringArray { "Live", "Write", "Read" }, 0));
    // The "fader". Written to the host in Write mode, played back in Read mode.
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "ride", 1 }, "Ride",
                     NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f, dbAttr));

    return { p.begin(), p.end() };
}

VoxAPProcessor::VoxAPProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
                        .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "VoxAP", createLayout())
{
    target    = apvts.getRawParameterValue ("target");
    rangeLow  = apvts.getRawParameterValue ("rangeLow");
    rangeHigh = apvts.getRawParameterValue ("rangeHigh");
    vocalSens = apvts.getRawParameterValue ("vocalSens");
    musicSens = apvts.getRawParameterValue ("musicSens");
    speed     = apvts.getRawParameterValue ("speed");
    output    = apvts.getRawParameterValue ("output");
    lookahead = apvts.getRawParameterValue ("lookahead");
    mode      = apvts.getRawParameterValue ("mode");
    ride      = apvts.getRawParameterValue ("ride");
    rideParam = apvts.getParameter ("ride");

    finish = loadDefaultFinish();
    apvts.state.setProperty ("finish", finish.load(), nullptr);

    startTimerHz (30);
}

VoxAPProcessor::~VoxAPProcessor()
{
    stopTimer();
    if (writingGesture)
        rideParam->endChangeGesture();
}

bool VoxAPProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    const auto out = layouts.getMainOutputChannelSet();

    if (out != mono && out != stereo)                  return false;
    if (layouts.getMainInputChannelSet() != out)       return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != mono && sc != stereo) return false;
    }
    return true;
}

void VoxAPProcessor::prepareToPlay (double sampleRate, int)
{
    rider.prepare (sampleRate, 2);
    voxap::Settings s;
    s.lookahead = lookahead->load() > 0.5f;
    s.outputDb  = output->load();
    rider.setSettings (s);
    rider.reset();
    setLatencySamples (rider.latencySamples());
}

void VoxAPProcessor::setMode (int newMode)
{
    if (auto* p = apvts.getParameter ("mode"))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) newMode));
        p->endChangeGesture();
    }
}

juce::PropertiesFile::Options VoxAPProcessor::settingsOptions()
{
    // macOS: ~/Library/Application Support/Humble Bexar Audio/VoxAP.settings
    // Windows: %APPDATA%\Humble Bexar Audio\VoxAP.settings
    juce::PropertiesFile::Options o;
    o.applicationName     = "VoxAP";
    o.folderName          = "Humble Bexar Audio";
    o.filenameSuffix      = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    return o;
}

int VoxAPProcessor::loadDefaultFinish()
{
    juce::PropertiesFile props (settingsOptions());
    return juce::jlimit (0, kNumFinishes - 1, props.getIntValue ("finish", 0));
}

void VoxAPProcessor::setFinish (int index)
{
    index = juce::jlimit (0, kNumFinishes - 1, index);
    finish = index;
    apvts.state.setProperty ("finish", index, nullptr);

    juce::PropertiesFile props (settingsOptions());
    props.setValue ("finish", index);
    props.saveIfNeeded();
}

void VoxAPProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    auto mainBus = getBusBuffer (buffer, false, 0);   // main in/out share these channels
    const int numCh = juce::jmin (2, mainBus.getNumChannels());

    // Clear any output channels the main bus doesn't use.
    for (int c = getMainBusNumOutputChannels(); c < getTotalNumOutputChannels(); ++c)
        if (c < buffer.getNumChannels())
            buffer.clear (c, 0, n);

    // Sidechain (music bus), if the host has one connected.
    const float* sc[2] = { nullptr, nullptr };
    int numSc = 0;
    if (getBusCount (true) > 1)
    {
        if (auto* bus = getBus (true, 1); bus != nullptr && bus->isEnabled())
        {
            auto scBuf = getBusBuffer (buffer, true, 1);
            numSc = juce::jmin (2, scBuf.getNumChannels());
            for (int c = 0; c < numSc; ++c)
                sc[c] = scBuf.getReadPointer (c);
        }
    }
    meters.sidechainConnected.store (numSc > 0);

    voxap::Settings s;
    s.targetDb       = target->load();
    s.rangeLowDb     = rangeLow->load();
    s.rangeHighDb    = rangeHigh->load();
    s.vocalSens      = vocalSens->load();
    s.musicSens      = musicSens->load();
    s.speed          = speed->load();
    s.outputDb       = output->load();
    s.lookahead      = lookahead->load() > 0.5f;
    s.readMode       = (int) mode->load() == Read;
    s.externalRideDb = ride->load();
    rider.setSettings (s);

    if (rider.latencySamples() != getLatencySamples())
        setLatencySamples (rider.latencySamples());

    if (numCh > 0)
    {
        float* ch[2] = { mainBus.getWritePointer (0), numCh > 1 ? mainBus.getWritePointer (1) : nullptr };
        rider.process (ch, numCh, n, numSc > 0 ? sc : nullptr, numSc);
    }

    meters.inDb.store     (rider.getLevelDb());
    meters.outDb.store    (rider.getOutputLevelDb());
    meters.rideDb.store   (rider.getRideDb());
    meters.targetDb.store (rider.getTargetDb());
    meters.gate.store     (rider.isGateOpen());
    meters.music.store    (rider.isMusicActive());
}

// Write mode: copy the live fader position into the Ride parameter so the host
// records it as automation (Logic: set the track's automation to Touch or Latch).
void VoxAPProcessor::timerCallback()
{
    if (rideParam == nullptr)
        return;

    if (getMode() == Write)
    {
        if (! writingGesture)
        {
            rideParam->beginChangeGesture();
            writingGesture = true;
            lastWrittenRide = 1000.0f;
        }
        const float v = meters.rideDb.load();
        if (std::abs (v - lastWrittenRide) >= 0.05f)
        {
            rideParam->setValueNotifyingHost (rideParam->convertTo0to1 (v));
            lastWrittenRide = v;
        }
    }
    else if (writingGesture)
    {
        rideParam->endChangeGesture();
        writingGesture = false;
    }
}

void VoxAPProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VoxAPProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            if (apvts.state.hasProperty ("finish"))
                finish = juce::jlimit (0, kNumFinishes - 1, (int) apvts.state.getProperty ("finish"));
            else
                apvts.state.setProperty ("finish", finish.load(), nullptr);
        }
}

juce::AudioProcessorEditor* VoxAPProcessor::createEditor()
{
    return new VoxAPEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoxAPProcessor();
}
