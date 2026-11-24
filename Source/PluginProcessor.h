#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "VoxAPDSP.h"

#include <atomic>

class VoxAPProcessor : public juce::AudioProcessor,
                          private juce::Timer
{
public:
    enum Mode { Live = 0, Write = 1, Read = 2 };

    VoxAPProcessor();
    ~VoxAPProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;

    // Written on the audio thread, read by the editor and the automation timer.
    struct Meters
    {
        std::atomic<float> inDb     { voxap::kSilenceDb };
        std::atomic<float> outDb    { voxap::kSilenceDb };
        std::atomic<float> rideDb   { 0.0f };
        std::atomic<float> targetDb { -18.0f };
        std::atomic<bool>  gate     { false };
        std::atomic<bool>  music    { false };
        std::atomic<bool>  sidechainConnected { false };
    } meters;

    int getMode() const { return (int) mode->load(); }
    void setMode (int newMode);

    // Faceplate finish (look only). Saved with the session; the last one picked
    // becomes the default for new instances.
    static constexpr int kNumFinishes = 8;   // Silver … Polished Enamel Black (see PluginEditor.cpp)
    int getFinish() const { return finish.load(); }
    void setFinish (int index);

private:
    void timerCallback() override;   // writes the Ride parameter in Write mode

    static juce::PropertiesFile::Options settingsOptions();
    static int loadDefaultFinish();

    voxap::Rider rider;
    std::atomic<int> finish { 0 };

    std::atomic<float>* target    = nullptr;
    std::atomic<float>* rangeLow  = nullptr;
    std::atomic<float>* rangeHigh = nullptr;
    std::atomic<float>* vocalSens = nullptr;
    std::atomic<float>* musicSens = nullptr;
    std::atomic<float>* speed     = nullptr;
    std::atomic<float>* output    = nullptr;
    std::atomic<float>* lookahead = nullptr;
    std::atomic<float>* mode      = nullptr;
    std::atomic<float>* ride      = nullptr;

    juce::RangedAudioParameter* rideParam = nullptr;
    bool writingGesture = false;
    float lastWrittenRide = 1000.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxAPProcessor)
};
