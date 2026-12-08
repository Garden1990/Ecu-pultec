#pragma once
#include <JuceHeader.h>
#include "Presets.h"
#include <array>
#include <atomic>
#include <vector>

class PultecLilacProAudioProcessor : public juce::AudioProcessor
{
public:
    PultecLilacProAudioProcessor();
    ~PultecLilacProAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void copyActiveToSlot (int slotIndex);
    void switchToSlot (int slotIndex);
    int getActiveSlot() const { return activeSlot; }
    void resetAllParameters();

    void loadFactoryPreset (int index, const std::vector<juce::String>& lockedParamIDs);
    const std::vector<PresetItem>& getPresets() const { return presets; }
    juce::File getUserPresetsFolder() const;
    bool saveUserPreset (const juce::String& presetName);
    bool loadUserPreset (const juce::File& file, const std::vector<juce::String>& lockedParamIDs);
    juce::Array<juce::File> getUserPresetFiles() const;

    void startSmartAnalysis (int targetInstrumentType, int durationSeconds = 3);
    bool isAnalyzing() const { return analyzing.load(); }
    float getAnalysisProgress() const { return analysisProgress.load(); }

    float getInputLevelDb() const { return inputLevelDb.load(); }
    float getOutputLevelDb() const { return outputLevelDb.load(); }
    float getInputPeakHoldDb() const { return inputPeakHoldDb.load(); }
    float getOutputPeakHoldDb() const { return outputPeakHoldDb.load(); }
    float getInputLoudnessLufs() const { return inputLoudnessLufs.load(); }
    float getOutputLoudnessLufs() const { return outputLoudnessLufs.load(); }
    bool hasInputClipped() const { return inputClipped.load(); }
    bool hasOutputClipped() const { return outputClipped.load(); }
    void resetPeakHold();
    float getGainMatchCompensationDb() const { return currentGainMatchDb.load(); }

    void getMagnitudeResponseCurve (std::vector<float>& frequencies, std::vector<float>& magnitudesDb) const;
    void getSpectrumData (std::array<float, 64>& outPreBins, std::array<float, 64>& outPostBins) const;

    int savedEditorWidth = 1140;
    int savedEditorHeight = 760;
    int savedThemeIndex = 0;

    juce::AudioProcessorValueTreeState apvts;
    juce::UndoManager undoManager;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateFilters (double effectiveSampleRate);
    void rebuildLinearPhaseIR();

    struct ChannelFilters
    {
        juce::dsp::IIR::Filter<float> hpf1;
        juce::dsp::IIR::Filter<float> hpf2;
        juce::dsp::IIR::Filter<float> lpf1;
        juce::dsp::IIR::Filter<float> lpf2;
        juce::dsp::IIR::Filter<float> lowBoostShelf;
        juce::dsp::IIR::Filter<float> lowAttenShelf;
        juce::dsp::IIR::Filter<float> highBoostBell;
        juce::dsp::IIR::Filter<float> highAttenShelf;
        juce::dsp::IIR::Filter<float> meqLowPeak;
        juce::dsp::IIR::Filter<float> meqMidDip;
        juce::dsp::IIR::Filter<float> meqHighPeak;
        juce::dsp::IIR::Filter<float> dcBlocker;
        juce::dsp::IIR::Filter<float> ironLowPreEmph;
        juce::dsp::IIR::Filter<float> ironLowDeEmph;
        juce::dsp::IIR::Filter<float> kWeightInShelf;
        juce::dsp::IIR::Filter<float> kWeightInHpf;
        juce::dsp::IIR::Filter<float> kWeightOutShelf;
        juce::dsp::IIR::Filter<float> kWeightOutHpf;
    };

    std::array<ChannelFilters, 2> filters;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversamplers[4];
    juce::AudioBuffer<float> dryBuffer;

    static constexpr int firOrder = 512;
    juce::dsp::Convolution linearPhaseConv;
    juce::AudioBuffer<float> irBuffer;
    juce::uint32 lastParamHash = 0;
    int lastPhaseMode = -1;
    int lastStereoMode = -1;

    static constexpr int fftOrder = 10;
    static constexpr int fftSize = 1 << fftOrder;
    juce::dsp::FFT forwardFFT { fftOrder };
    juce::dsp::WindowingFunction<float> window { fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, fftSize> preFifo {};
    std::array<float, fftSize> postFifo {};
    std::array<float, fftSize * 2> fftData {};
    int fifoIndex = 0;
    mutable juce::SpinLock spectrumLock;
    std::array<float, 64> preSpectrumBins {};
    std::array<float, 64> postSpectrumBins {};

    juce::SmoothedValue<float> smoothInputGain;
    juce::SmoothedValue<float> smoothOutputGain;
    juce::SmoothedValue<float> smoothMix;
    juce::SmoothedValue<float> smoothGainMatch;

    float envInSq = 0.0001f;
    float envOutSq = 0.0001f;
    float lufsInSq = 0.000001f;
    float lufsOutSq = 0.000001f;
    std::atomic<float> currentGainMatchDb { 0.0f };
    std::atomic<float> inputLevelDb { -60.0f };
    std::atomic<float> outputLevelDb { -60.0f };
    std::atomic<float> inputPeakHoldDb { -60.0f };
    std::atomic<float> outputPeakHoldDb { -60.0f };
    std::atomic<float> inputLoudnessLufs { -60.0f };
    std::atomic<float> outputLoudnessLufs { -60.0f };
    std::atomic<bool> inputClipped { false };
    std::atomic<bool> outputClipped { false };

    juce::ValueTree slotA, slotB;
    int activeSlot = 0;

    std::atomic<bool> analyzing { false };
    std::atomic<float> analysisProgress { 0.0f };
    int analysisTarget = 0;
    int analysisSamplesCount = 0;
    int analysisSamplesTarget = 48000;
    double sumLowEnergy = 0.0, sumLowMidEnergy = 0.0, sumHighMidEnergy = 0.0, sumHighEnergy = 0.0, sumTotalEnergy = 0.0;
    juce::dsp::IIR::Filter<float> anLowFilter, anLowMidFilter, anHighMidFilter, anHighFilter;
    void applySmartAssistResults();

    std::vector<PresetItem> presets;
    int currentPresetIdx = 0;
    double lastSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PultecLilacProAudioProcessor)
};
