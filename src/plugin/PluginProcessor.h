#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/FullChainControls.h"
#include "PresetManager.h"
#include "WaveformHistory.h"
#include <atomic>
#include <array>

namespace disdorktion
{
struct PluginMeters
{
    float inputPeak = 0, outputPeak = 0;
    bool inputOverload = false, outputOverload = false;
};
class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();
    void prepareToPlay(double sampleRate, int maximumBlockSize) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout& layout) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    void processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DisDorktion"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return tailSeconds.load(std::memory_order_relaxed); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& destination) override;
    void setStateInformation(const void* data, int sizeInBytes) override;
    juce::AudioProcessorValueTreeState& parameterState() noexcept { return parameters; }
    // File/menu operations run off the audio thread. Optional tokens reject stale dialogs.
    bool loadFactoryPreset(int index, std::uint64_t expectedGeneration = 0);
    int matchingFactoryPreset() const;
    PresetInfo getPresetInfo() const;
    std::uint64_t beginPresetOperation();
    static juce::File defaultUserPresetDirectory();
    juce::Array<juce::File> listUserPresets(const juce::File& folder = defaultUserPresetDirectory()) const;
    juce::Result savePreset(const juce::File& folder = defaultUserPresetDirectory(), std::uint64_t expectedGeneration = 0);
    juce::Result savePresetAs(const juce::File&, std::uint64_t expectedGeneration = 0);
    juce::Result loadUserPreset(const juce::File&, std::uint64_t expectedGeneration = 0);
    juce::Result deleteUserPreset(std::uint64_t expectedGeneration = 0);
    juce::Result resetToDefaults(std::uint64_t expectedGeneration = 0);
    bool isParameterLocked(std::string_view id) const;
    void setParameterLocked(std::string_view id, bool locked);
    void setAllParametersLocked(bool locked);
    float getRandomizationAmount() const;
    void setRandomizationAmount(float amount);
    void randomizePreset(juce::Random&);
    PluginMeters readMeters() noexcept;
    WaveformHistory& getInputWaveformHistory() noexcept { return inputWaveform; }
    WaveformHistory& getOutputWaveformHistory() noexcept { return outputWaveform; }
    enum class MeterOverload : unsigned { input = 1, output = 2, both = 3 };
    void clearMeterOverloads(MeterOverload meter = MeterOverload::both) noexcept
    {
        clearOverloads.fetch_or(static_cast<unsigned>(meter), std::memory_order_relaxed);
    }
private:
    PresetValues capturePresetValues() const;
    void publishPresetValues(const PresetValues&, bool gestures, bool respectLocks = false);
    void associatePreset(PresetType, const juce::String&, const juce::File&, int factoryIndex);
    bool isPresetOperationCurrent(std::uint64_t) const;
    void writePresetIdentity(juce::XmlElement&) const;
    void restorePresetIdentity(const juce::XmlElement&);
    // Identity/baseline ownership is independent of the DSP callback lock. No audio
    // callback or parameter listener acquires this lock or accesses strings/files.
    mutable juce::CriticalSection presetIdentityLock;
    PresetInfo presetIdentity;
    PresetValues presetBaseline {};
    std::array<bool, fullChainControls.size()> parameterLocks {};
    float randomizationAmount = 0.5f;
    std::uint64_t presetGeneration = 1;
    static juce::AudioProcessorValueTreeState::ParameterLayout makeParameters();
    bool applyControls() noexcept;
    void render(juce::AudioBuffer<float>&, bool hostBypassed) noexcept;
    void publishControl(const char*, float);
    void resetMeters() noexcept;
    void accumulateMeters(float input, float output) noexcept;
    juce::AudioProcessorValueTreeState parameters;
    std::array<std::atomic<float>*, fullChainControls.size()> chainControls {};
    FullChain chain;
    WaveformHistory inputWaveform, outputWaveform;
    juce::AudioBuffer<float> bypassDelay, bypassScratch;
    std::size_t bypassPosition = 0;
    std::size_t chunkCapacity = 0;
    std::atomic<double> fullTailSeconds {20.0};
    std::atomic<float> inputMeter {0}, outputMeter {0};
    std::atomic<bool> inputClip {false}, outputClip {false};
    static_assert(std::atomic<unsigned>::is_always_lock_free);
    std::atomic<unsigned> clearOverloads {0};
    // Publish host metadata independently: hosts may query tails concurrently.
    std::atomic<double> tailSeconds {20.0};
    // JUCE calls prepare before playback and release after playback stops.
    // Lifecycle/reset/restore and processing must be serialized. JUCE wrappers
    // hold getCallbackLock() around callbacks; restore takes that same lock.
    // Direct callers must provide equivalent exclusive ownership.
    bool hostReady = false;
};
}
