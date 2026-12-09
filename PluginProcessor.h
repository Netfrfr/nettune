#pragma once

#include <JuceHeader.h>
#include "NetDSP.h"
#include "Presets.h"

class NetTuneProcessor : public juce::AudioProcessor
{
public:
    NetTuneProcessor();
    ~NetTuneProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Net Tune"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; } // Space reverb tail

    int getNumPrograms() override                         { return (int) netPresets().size(); }
    int getCurrentProgram() override                      { return currentPreset; }
    void setCurrentProgram (int index) override           { applyPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void applyPreset (int index);
    double getSampleRateSafe() const { return sampleRateUsed; }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::String eqId (int band, const char* what) { return "eq" + juce::String (band) + what; }

    // meters read by the UI
    std::atomic<float> meterHz { 0.0f }, meterCents { 0.0f }, meterShift { 0.0f }, meterGr { 0.0f };
    std::atomic<int>   meterNote { -1 };
    std::atomic<float> meterOut { 0.0f };

    // analyzer feed (UI reads the most recent samples)
    static constexpr int anaSize = 8192;
    std::array<float, anaSize> anaBuf {};
    std::atomic<int> anaWrite { 0 };

private:
    nets::Params readParams() const;
    float get (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }

    nets::Engine engine;
    int currentPreset = 0;
    double sampleRateUsed = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NetTuneProcessor)
};
