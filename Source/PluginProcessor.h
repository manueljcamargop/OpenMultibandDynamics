#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/MultibandEngine.h"
#include <array>
#include <atomic>

class OpenMultibandDynamicsProcessor : public juce::AudioProcessor
{
public:
    static constexpr int kNumBands = 5;
    static constexpr int kNumCrossovers = 4;

    static const std::array<juce::String, kNumBands> kBandNames;
    static const std::array<juce::String, kNumBands> kBandShortNames;

    OpenMultibandDynamicsProcessor();
    ~OpenMultibandDynamicsProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const OpenMultiband::MultibandEngine& getEngine() const noexcept { return engine; }

    // Parameter ID helpers
    static juce::String xoverParamId(int index) { return "xover_" + juce::String(index + 1); }
    static juce::String bandParamId(int band, const juce::String& suffix)
    {
        return "b" + juce::String(band) + "_" + suffix;
    }

    // Applies a delta to all bands when "Edit All Relative" is active
    void applyRelativeDeltaIfEnabled(int sourceBand, const juce::String& suffix, float delta);

    // Helper for UI to get current meter range in dB
    float getMeterRangeLowDb() const noexcept;
    float getMeterRangeHighDb() const noexcept;
    bool isMeteringEnabled() const noexcept;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    OpenMultiband::MultibandParameters readParametersFromAPVTS() const noexcept;

    juce::AudioProcessorValueTreeState apvts;
    OpenMultiband::MultibandEngine engine;

    // Cached atomic parameter pointers for lock-free audio-thread reads
    std::array<std::atomic<float>*, kNumCrossovers> xoverParams {};
    struct BandParamPtrs
    {
        std::atomic<float>* lowThresh  = nullptr;
        std::atomic<float>* highThresh = nullptr;
        std::atomic<float>* ratio      = nullptr;
        std::atomic<float>* gain       = nullptr;
        std::atomic<float>* attack     = nullptr;
        std::atomic<float>* release    = nullptr;
        std::atomic<float>* mute       = nullptr;
        std::atomic<float>* solo       = nullptr;
        std::atomic<float>* bypass     = nullptr;
    };
    std::array<BandParamPtrs, kNumBands> bandParams {};

    std::atomic<float>* mixParam             = nullptr;
    std::atomic<float>* autoSpeedParam       = nullptr;
    std::atomic<float>* editAllRelativeParam = nullptr;
    std::atomic<float>* meteringOnParam      = nullptr;
    std::atomic<float>* meterRangeLowParam   = nullptr;
    std::atomic<float>* meterRangeHighParam  = nullptr;

    int currentProgramIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenMultibandDynamicsProcessor)
};
