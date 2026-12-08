#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

PultecLilacProAudioProcessor::PultecLilacProAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "PARAMETERS", createParameterLayout())
{
    presets = getFactoryPresets();
    slotA = apvts.copyState();
    slotB = apvts.copyState();
    preSpectrumBins.fill (-80.0f);
    postSpectrumBins.fill (-80.0f);
}

PultecLilacProAudioProcessor::~PultecLilacProAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout PultecLilacProAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterBool> ("bypass", "Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("inputGain", "Input Gain",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("outputGain", "Output Gain",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f));

    juce::NormalisableRange<float> hpfRange (20.0f, 350.0f, 0.5f);
    hpfRange.setSkewForCentre (75.0f);
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("hpfFreqHz", "HPF Frequency", hpfRange, 20.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("hpfSlope", "HPF Slope",
        juce::StringArray { "6 dB/oct", "12 dB/oct", "18 dB/oct", "24 dB/oct" }, 1));

    juce::NormalisableRange<float> lpfRange (3000.0f, 20000.0f, 10.0f);
    lpfRange.setSkewForCentre (11000.0f);
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("lpfFreqHz", "LPF Frequency", lpfRange, 20000.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("lpfSlope", "LPF Slope",
        juce::StringArray { "6 dB/oct", "12 dB/oct", "18 dB/oct", "24 dB/oct" }, 1));

    params.push_back (std::make_unique<juce::AudioParameterBool> ("lowActive", "EQP Low Active", true));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("lowFreq", "Low Frequency",
        juce::StringArray { "20 Hz", "30 Hz", "60 Hz", "100 Hz" }, 2));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("lowBoost", "Low Boost",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("lowAtten", "Low Atten",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> ("highActive", "EQP High Active", true));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("highFreq", "High Boost Freq",
        juce::StringArray { "3 kHz", "4 kHz", "5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz" }, 4));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("highBoost", "High Boost",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("highBandwidth", "Bandwidth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("highAttenSel", "High Atten Freq",
        juce::StringArray { "5 kHz", "10 kHz", "20 kHz" }, 1));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("highAtten", "High Atten",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> ("meqActive", "MEQ-5 Mid Active", false));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("meqLowPeakFreq", "Low Mid Peak Freq",
        juce::StringArray { "200 Hz", "300 Hz", "500 Hz", "700 Hz", "1 kHz" }, 1));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("meqLowPeak", "Low Mid Peak",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("meqDipFreq", "Mid Dip Freq",
        juce::StringArray { "200 Hz", "300 Hz", "500 Hz", "700 Hz", "1 kHz", "1.5 kHz", "2 kHz", "3 kHz", "4 kHz", "5 kHz", "7 kHz" }, 2));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("meqDip", "Mid Dip",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("meqHighPeakFreq", "High Mid Peak Freq",
        juce::StringArray { "1.5 kHz", "2 kHz", "3 kHz", "4 kHz", "5 kHz" }, 2));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("meqHighPeak", "High Mid Peak",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> ("analogMode", "Analog Circuit",
        juce::StringArray { "Clean Master", "Vintage Tube", "Hot Iron" }, 1));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("tubeDrive", "Tube & Iron Drive",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 2.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("analogTolerance", "Analog L/R Tolerance",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.35f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> ("phaseMode", "Phase Mode",
        juce::StringArray { "Fase: Zero Latency", "Fase: Natural (HQ)", "Fase: Lineal (Master)" }, 1));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("stereoMode", "Stereo / M-S",
        juce::StringArray { "Estereo L/R", "Solo Mid (Centro)", "Solo Side (Lados)", "M/S Split (Graves M / Agudos S)" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("soloBand", "Band Audition",
        juce::StringArray { "Escucha: Normal", "Solo: Banda Graves", "Solo: Banda Medios", "Solo: Banda Agudos" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> ("oversampling", "Oversampling",
        juce::StringArray { "OS: Off (1x)", "OS: 2x HQ", "OS: 4x Ultra", "OS: 8x Master" }, 1));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("headroom", "Calibration Headroom",
        juce::StringArray { "Cal: -18 dBFS", "Cal: -14 dBFS", "Cal: -12 dBFS" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("gainMatch", "Auto Gain Match", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("mix", "Dry/Wet Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f));

    return { params.begin(), params.end() };
}

void PultecLilacProAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    lastSampleRate = (sampleRate > 1000.0) ? sampleRate : 44100.0;
    int safeBlock = juce::jmax (64, samplesPerBlock);

    dryBuffer.setSize (2, safeBlock * 4);
    dryBuffer.clear();

    for (int i = 0; i < 4; ++i)
    {
        oversamplers[i] = std::make_unique<juce::dsp::Oversampling<float>> (
            2, i, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
        oversamplers[i]->initProcessing (static_cast<size_t> (safeBlock));
    }

    juce::dsp::ProcessSpec maxSpec;
    maxSpec.sampleRate = lastSampleRate * 8.0;
    maxSpec.maximumBlockSize = static_cast<juce::uint32> (safeBlock * 8);
    maxSpec.numChannels = 2;

    for (int ch = 0; ch < 2; ++ch)
    {
        filters[ch].hpf1.prepare (maxSpec);
        filters[ch].hpf2.prepare (maxSpec);
        filters[ch].lpf1.prepare (maxSpec);
        filters[ch].lpf2.prepare (maxSpec);
        filters[ch].lowBoostShelf.prepare (maxSpec);
        filters[ch].lowAttenShelf.prepare (maxSpec);
        filters[ch].highBoostBell.prepare (maxSpec);
        filters[ch].highAttenShelf.prepare (maxSpec);
        filters[ch].meqLowPeak.prepare (maxSpec);
        filters[ch].meqMidDip.prepare (maxSpec);
        filters[ch].meqHighPeak.prepare (maxSpec);
        filters[ch].dcBlocker.prepare (maxSpec);
        filters[ch].ironLowPreEmph.prepare (maxSpec);
        filters[ch].ironLowDeEmph.prepare (maxSpec);
        filters[ch].kWeightInShelf.prepare (maxSpec);
        filters[ch].kWeightInHpf.prepare (maxSpec);
        filters[ch].kWeightOutShelf.prepare (maxSpec);
        filters[ch].kWeightOutHpf.prepare (maxSpec);

        *filters[ch].dcBlocker.coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighPass (lastSampleRate, 12.0f);
        *filters[ch].kWeightInShelf.coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (lastSampleRate, 1500.0f, 0.707f, juce::Decibels::decibelsToGain (4.0f));
        *filters[ch].kWeightInHpf.coefficients   = *juce::dsp::IIR::Coefficients<float>::makeHighPass (lastSampleRate, 38.0f, 0.5f);
        *filters[ch].kWeightOutShelf.coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (lastSampleRate, 1500.0f, 0.707f, juce::Decibels::decibelsToGain (4.0f));
        *filters[ch].kWeightOutHpf.coefficients   = *juce::dsp::IIR::Coefficients<float>::makeHighPass (lastSampleRate, 38.0f, 0.5f);
    }

    juce::dsp::ProcessSpec baseSpec { lastSampleRate, static_cast<juce::uint32> (safeBlock), 2 };
    linearPhaseConv.prepare (baseSpec);
    irBuffer.setSize (2, firOrder + 1);
    lastParamHash = 0;
    lastStereoMode = -1;
    rebuildLinearPhaseIR();

    anLowFilter.coefficients     = juce::dsp::IIR::Coefficients<float>::makeLowPass  (lastSampleRate, 160.0f);
    anLowMidFilter.coefficients  = juce::dsp::IIR::Coefficients<float>::makeBandPass (lastSampleRate, 350.0f, 1.1f);
    anHighMidFilter.coefficients = juce::dsp::IIR::Coefficients<float>::makeBandPass (lastSampleRate, 2200.0f, 0.9f);
    anHighFilter.coefficients    = juce::dsp::IIR::Coefficients<float>::makeHighPass (lastSampleRate, 5000.0f);
    anLowFilter.reset();
    anLowMidFilter.reset();
    anHighMidFilter.reset();
    anHighFilter.reset();

    smoothInputGain.reset (lastSampleRate, 0.02);
    smoothOutputGain.reset (lastSampleRate, 0.02);
    smoothMix.reset (lastSampleRate, 0.02);
    smoothGainMatch.reset (lastSampleRate, 0.15);

    updateFilters (lastSampleRate);
}

void PultecLilacProAudioProcessor::releaseResources()
{
    for (int i = 0; i < 4; ++i)
        if (oversamplers[i]) oversamplers[i]->reset();
    linearPhaseConv.reset();
}

bool PultecLilacProAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void PultecLilacProAudioProcessor::resetPeakHold()
{
    inputPeakHoldDb.store (-60.0f);
    outputPeakHoldDb.store (-60.0f);
    inputClipped.store (false);
    outputClipped.store (false);
}

void PultecLilacProAudioProcessor::resetAllParameters()
{
    undoManager.beginNewTransaction ("Resetear Todo");
    for (auto* param : getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            ranged->setValueNotifyingHost (ranged->getDefaultValue());
    }
}

void PultecLilacProAudioProcessor::updateFilters (double effectiveSampleRate)
{
    const float lowFreqs[] = { 20.0f, 30.0f, 60.0f, 100.0f };
    const float highBoostFreqs[] = { 3000.0f, 4000.0f, 5000.0f, 8000.0f, 10000.0f, 12000.0f, 16000.0f };
    const float highAttenFreqs[] = { 5000.0f, 10000.0f, 20000.0f };
    const float meqLowFreqs[] = { 200.0f, 300.0f, 500.0f, 700.0f, 1000.0f };
    const float meqDipFreqs[] = { 200.0f, 300.0f, 500.0f, 700.0f, 1000.0f, 1500.0f, 2000.0f, 3000.0f, 4000.0f, 5000.0f, 7000.0f };
    const float meqHighFreqs[] = { 1500.0f, 2000.0f, 3000.0f, 4000.0f, 5000.0f };

    float hpfHz = apvts.getRawParameterValue ("hpfFreqHz")->load();
    int hpfSlopeIdx = juce::jlimit (0, 3, static_cast<int> (apvts.getRawParameterValue ("hpfSlope")->load()));

    float lpfHz = apvts.getRawParameterValue ("lpfFreqHz")->load();
    int lpfSlopeIdx = juce::jlimit (0, 3, static_cast<int> (apvts.getRawParameterValue ("lpfSlope")->load()));

    bool lowOn = apvts.getRawParameterValue ("lowActive")->load() > 0.5f;
    int lowIdx = juce::jlimit (0, 3, static_cast<int> (apvts.getRawParameterValue ("lowFreq")->load()));
    float lowBoostVal = lowOn ? apvts.getRawParameterValue ("lowBoost")->load() : 0.0f;
    float lowAttenVal = lowOn ? apvts.getRawParameterValue ("lowAtten")->load() : 0.0f;

    bool highOn = apvts.getRawParameterValue ("highActive")->load() > 0.5f;
    int highIdx = juce::jlimit (0, 6, static_cast<int> (apvts.getRawParameterValue ("highFreq")->load()));
    float highBoostVal = highOn ? apvts.getRawParameterValue ("highBoost")->load() : 0.0f;
    float bwVal = apvts.getRawParameterValue ("highBandwidth")->load();
    int highAttenIdx = juce::jlimit (0, 2, static_cast<int> (apvts.getRawParameterValue ("highAttenSel")->load()));
    float highAttenVal = highOn ? apvts.getRawParameterValue ("highAtten")->load() : 0.0f;

    bool meqOn = apvts.getRawParameterValue ("meqActive")->load() > 0.5f;
    int mLowIdx = juce::jlimit (0, 4, static_cast<int> (apvts.getRawParameterValue ("meqLowPeakFreq")->load()));
    float mLowVal = apvts.getRawParameterValue ("meqLowPeak")->load();
    int mDipIdx = juce::jlimit (0, 10, static_cast<int> (apvts.getRawParameterValue ("meqDipFreq")->load()));
    float mDipVal = apvts.getRawParameterValue ("meqDip")->load();
    int mHighIdx = juce::jlimit (0, 4, static_cast<int> (apvts.getRawParameterValue ("meqHighPeakFreq")->load()));
    float mHighVal = apvts.getRawParameterValue ("meqHighPeak")->load();

    float tol = apvts.getRawParameterValue ("analogTolerance")->load();
    int stereoMode = juce::jlimit (0, 3, static_cast<int> (apvts.getRawParameterValue ("stereoMode")->load()));
    int analogMode = juce::jlimit (0, 2, static_cast<int> (apvts.getRawParameterValue ("analogMode")->load()));
    float drive = apvts.getRawParameterValue ("tubeDrive")->load();

    float baseLowF = lowFreqs[lowIdx];
    float boostLowF = baseLowF * 0.92f;
    float attenLowF = baseLowF * 1.85f;

    float boostLowDb = lowBoostVal * 1.35f;
    float attenLowDb = -lowAttenVal * 1.65f;

    float baseHighBoostF = highBoostFreqs[highIdx];
    float boostHighDb = highBoostVal * 1.6f;
    float highQ = juce::jmap (bwVal, 0.0f, 1.0f, 1.65f, 0.42f);

    float baseHighAttenF = highAttenFreqs[highAttenIdx];
    float attenHighDb = -highAttenVal * 1.5f;

    float nyquistSafe = static_cast<float> (effectiveSampleRate) * 0.46f;
    float ironBoostDb = (analogMode == 2) ? (drive * 0.45f) : (analogMode == 1 ? drive * 0.18f : 0.0f);

    for (int ch = 0; ch < 2; ++ch)
    {
        float effTol = (stereoMode == 0) ? tol : 0.0f;
        float chMultFreq = (ch == 0) ? (1.0f - 0.012f * effTol) : (1.0f + 0.014f * effTol);
        float chMultGain = (ch == 0) ? (1.0f + 0.015f * effTol) : (1.0f - 0.015f * effTol);

        *filters[ch].ironLowPreEmph.coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            effectiveSampleRate, 130.0f, 0.65f, juce::Decibels::decibelsToGain (ironBoostDb));
        *filters[ch].ironLowDeEmph.coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            effectiveSampleRate, 130.0f, 0.65f, juce::Decibels::decibelsToGain (-ironBoostDb));

        float hpF = juce::jmin (hpfHz * chMultFreq, nyquistSafe);
        if (hpfSlopeIdx == 0)
        {
            *filters[ch].hpf1.coefficients = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass (effectiveSampleRate, hpF);
            *filters[ch].hpf2.coefficients = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass (effectiveSampleRate, hpF);
        }
        else if (hpfSlopeIdx == 1)
        {
            *filters[ch].hpf1.coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighPass (effectiveSampleRate, hpF, 0.7071f);
            *filters[ch].hpf2.coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighPass (effectiveSampleRate, hpF, 0.7071f);
        }
        else if (hpfSlopeIdx == 2)
        {
            *filters[ch].hpf1.coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighPass (effectiveSampleRate, hpF, 1.0f);
            *filters[ch].hpf2.coefficients = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass (effectiveSampleRate, hpF);
        }
        else
        {
            *filters[ch].hpf1.coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighPass (effectiveSampleRate, hpF, 0.7071f);
            *filters[ch].hpf2.coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighPass (effectiveSampleRate, hpF, 0.7071f);
        }

        float lpF = juce::jmin (lpfHz * chMultFreq, nyquistSafe);
        if (lpfSlopeIdx == 0)
        {
            *filters[ch].lpf1.coefficients = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderLowPass (effectiveSampleRate, lpF);
            *filters[ch].lpf2.coefficients = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderLowPass (effectiveSampleRate, lpF);
        }
        else if (lpfSlopeIdx == 1)
        {
            *filters[ch].lpf1.coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowPass (effectiveSampleRate, lpF, 0.7071f);
            *filters[ch].lpf2.coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowPass (effectiveSampleRate, lpF, 0.7071f);
        }
        else if (lpfSlopeIdx == 2)
        {
            *filters[ch].lpf1.coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowPass (effectiveSampleRate, lpF, 1.0f);
            *filters[ch].lpf2.coefficients = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderLowPass (effectiveSampleRate, lpF);
        }
        else
        {
            *filters[ch].lpf1.coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowPass (effectiveSampleRate, lpF, 0.7071f);
            *filters[ch].lpf2.coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowPass (effectiveSampleRate, lpF, 0.7071f);
        }

        float lowGainScale = (stereoMode == 3 && ch == 1) ? 0.0f : 1.0f;
        float highGainScale = (stereoMode == 3 && ch == 0) ? 0.0f : 1.0f;

        *filters[ch].lowBoostShelf.coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            effectiveSampleRate, juce::jmin (boostLowF * chMultFreq, nyquistSafe), 0.65f,
            juce::Decibels::decibelsToGain (boostLowDb * chMultGain * lowGainScale));

        *filters[ch].lowAttenShelf.coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            effectiveSampleRate, juce::jmin (attenLowF * chMultFreq, nyquistSafe), 0.58f,
            juce::Decibels::decibelsToGain (attenLowDb * chMultGain * lowGainScale));

        *filters[ch].highBoostBell.coefficients = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            effectiveSampleRate, juce::jmin (baseHighBoostF * chMultFreq, nyquistSafe), highQ,
            juce::Decibels::decibelsToGain (boostHighDb * chMultGain * highGainScale));

        *filters[ch].highAttenShelf.coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            effectiveSampleRate, juce::jmin (baseHighAttenF * chMultFreq, nyquistSafe), 0.60f,
            juce::Decibels::decibelsToGain (attenHighDb * chMultGain * highGainScale));

        if (meqOn)
        {
            float f1 = juce::jmin (meqLowFreqs[mLowIdx] * chMultFreq, nyquistSafe);
            float f2 = juce::jmin (meqDipFreqs[mDipIdx] * chMultFreq, nyquistSafe);
            float f3 = juce::jmin (meqHighFreqs[mHighIdx] * chMultFreq, nyquistSafe);

            *filters[ch].meqLowPeak.coefficients = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
                effectiveSampleRate, f1, 1.1f, juce::Decibels::decibelsToGain (mLowVal * chMultGain));

            *filters[ch].meqMidDip.coefficients = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
                effectiveSampleRate, f2, 1.4f, juce::Decibels::decibelsToGain (-mDipVal * 1.1f * chMultGain));

            *filters[ch].meqHighPeak.coefficients = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
                effectiveSampleRate, f3, 1.1f, juce::Decibels::decibelsToGain (mHighVal * chMultGain));
        }
        else
        {
            *filters[ch].meqLowPeak.coefficients = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (effectiveSampleRate, 300.0f, 1.0f, 1.0f);
            *filters[ch].meqMidDip.coefficients = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (effectiveSampleRate, 500.0f, 1.0f, 1.0f);
            *filters[ch].meqHighPeak.coefficients = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (effectiveSampleRate, 3000.0f, 1.0f, 1.0f);
        }
    }
}

void PultecLilacProAudioProcessor::rebuildLinearPhaseIR()
{
    juce::uint32 h = 2166136261u;
    auto hashFloat = [&h] (float v)
    {
        uint32_t bits;
        std::memcpy (&bits, &v, sizeof (float));
        h ^= bits;
        h *= 16777619u;
    };

    const char* eqIds[] = {
        "hpfFreqHz", "hpfSlope", "lpfFreqHz", "lpfSlope",
        "lowActive", "lowFreq", "lowBoost", "lowAtten",
        "highActive", "highFreq", "highBoost", "highBandwidth", "highAttenSel", "highAtten",
        "meqActive", "meqLowPeakFreq", "meqLowPeak", "meqDipFreq", "meqDip",
        "meqHighPeakFreq", "meqHighPeak", "analogTolerance", "stereoMode"
    };
    for (auto* id : eqIds)
        hashFloat (apvts.getRawParameterValue (id)->load());

    if (h == lastParamHash) return;
    lastParamHash = h;

    constexpr int N = 1024;
    constexpr int halfN = N / 2;
    juce::dsp::FFT ifft (10);

    updateFilters (lastSampleRate);

    float hpfHz = apvts.getRawParameterValue ("hpfFreqHz")->load();
    int hpfSlopeIdx = static_cast<int> (apvts.getRawParameterValue ("hpfSlope")->load());
    float lpfHz = apvts.getRawParameterValue ("lpfFreqHz")->load();
    int lpfSlopeIdx = static_cast<int> (apvts.getRawParameterValue ("lpfSlope")->load());
    bool hpfOn = hpfHz > 20.5f;
    bool lpfOn = lpfHz < 19950.0f;

    for (int ch = 0; ch < 2; ++ch)
    {
        std::vector<float> freqDomain (N * 2, 0.0f);

        for (int k = 0; k <= halfN; ++k)
        {
            double freq = (lastSampleRate * (double) k) / (double) N;
            if (freq < 5.0) freq = 5.0;
            if (freq > lastSampleRate * 0.495) freq = lastSampleRate * 0.495;

            double mag = 1.0;
            if (hpfOn)
            {
                mag *= filters[ch].hpf1.coefficients->getMagnitudeForFrequency (freq, lastSampleRate);
                if (hpfSlopeIdx >= 2)
                    mag *= filters[ch].hpf2.coefficients->getMagnitudeForFrequency (freq, lastSampleRate);
            }
            if (lpfOn)
            {
                mag *= filters[ch].lpf1.coefficients->getMagnitudeForFrequency (freq, lastSampleRate);
                if (lpfSlopeIdx >= 2)
                    mag *= filters[ch].lpf2.coefficients->getMagnitudeForFrequency (freq, lastSampleRate);
            }

            mag *= filters[ch].lowBoostShelf.coefficients->getMagnitudeForFrequency (freq, lastSampleRate);
            mag *= filters[ch].lowAttenShelf.coefficients->getMagnitudeForFrequency (freq, lastSampleRate);
            mag *= filters[ch].highBoostBell.coefficients->getMagnitudeForFrequency (freq, lastSampleRate);
            mag *= filters[ch].highAttenShelf.coefficients->getMagnitudeForFrequency (freq, lastSampleRate);
            mag *= filters[ch].meqLowPeak.coefficients->getMagnitudeForFrequency (freq, lastSampleRate);
            mag *= filters[ch].meqMidDip.coefficients->getMagnitudeForFrequency (freq, lastSampleRate);
            mag *= filters[ch].meqHighPeak.coefficients->getMagnitudeForFrequency (freq, lastSampleRate);

            freqDomain[k * 2] = static_cast<float> (mag);
            freqDomain[k * 2 + 1] = 0.0f;

            if (k > 0 && k < halfN)
            {
                freqDomain[(N - k) * 2] = static_cast<float> (mag);
                freqDomain[(N - k) * 2 + 1] = 0.0f;
            }
        }

        ifft.performRealOnlyInverseTransform (freqDomain.data());

        float* irDest = irBuffer.getWritePointer (ch);
        int halfOrder = firOrder / 2;
        for (int n = 0; n <= firOrder; ++n)
        {
            int idx = (n - halfOrder + N) % N;
            float w = 0.5f * (1.0f - std::cos (2.0f * juce::MathConstants<float>::pi * (float) n / (float) firOrder));
            irDest[n] = freqDomain[idx] * w;
        }
    }

    linearPhaseConv.loadImpulseResponse (juce::AudioBuffer<float> (irBuffer), lastSampleRate,
                                         juce::dsp::Convolution::Stereo::yes,
                                         juce::dsp::Convolution::Trim::no,
                                         juce::dsp::Convolution::Normalise::no);
}

void PultecLilacProAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int totalNumInputChannels = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    const int numCh = juce::jmin (2, buffer.getNumChannels(), totalNumInputChannels);

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    if (numSamples <= 0 || numCh <= 0) return;

    int phaseMode = juce::jlimit (0, 2, static_cast<int> (apvts.getRawParameterValue ("phaseMode")->load()));
    if (phaseMode != lastPhaseMode)
    {
        lastPhaseMode = phaseMode;
        setLatencySamples (phaseMode == 2 ? (firOrder / 2) : 0);
    }

    int stereoMode = juce::jlimit (0, 3, static_cast<int> (apvts.getRawParameterValue ("stereoMode")->load()));
    if (numCh < 2) stereoMode = 0;

    if (stereoMode != lastStereoMode)
    {
        lastStereoMode = stereoMode;
        for (int ch = 0; ch < 2; ++ch)
        {
            filters[ch].hpf1.reset();
            filters[ch].hpf2.reset();
            filters[ch].lpf1.reset();
            filters[ch].lpf2.reset();
            filters[ch].lowBoostShelf.reset();
            filters[ch].lowAttenShelf.reset();
            filters[ch].highBoostBell.reset();
            filters[ch].highAttenShelf.reset();
            filters[ch].meqLowPeak.reset();
            filters[ch].meqMidDip.reset();
            filters[ch].meqHighPeak.reset();
            filters[ch].dcBlocker.reset();
        }
    }

    float inRms = 0.0f;
    float inPeak = 0.0f;
    double inKWeightedSq = 0.0;
    for (int ch = 0; ch < numCh; ++ch)
    {
        inRms = juce::jmax (inRms, buffer.getRMSLevel (ch, 0, numSamples));
        inPeak = juce::jmax (inPeak, buffer.getMagnitude (ch, 0, numSamples));
        const float* rPtr = buffer.getReadPointer (ch);
        for (int s = 0; s < numSamples; ++s)
        {
            float kw = filters[ch].kWeightInShelf.processSample (rPtr[s]);
            kw = filters[ch].kWeightInHpf.processSample (kw);
            inKWeightedSq += (double) (kw * kw);
        }
    }
    float inDbCur = juce::Decibels::gainToDecibels (inRms + 1e-7f);
    float inPeakDbCur = juce::Decibels::gainToDecibels (inPeak + 1e-7f);
    inputLevelDb.store (inDbCur);
    if (inPeakDbCur > inputPeakHoldDb.load()) inputPeakHoldDb.store (inPeakDbCur);
    if (inPeak >= 0.999f) inputClipped.store (true);

    float lufsAlpha = 0.04f;
    float meanInKSq = (float) (inKWeightedSq / (double) juce::jmax (1, numSamples * numCh));
    lufsInSq = (1.0f - lufsAlpha) * lufsInSq + lufsAlpha * (meanInKSq + 1e-9f);
    inputLoudnessLufs.store (-0.691f + 10.0f * std::log10 (lufsInSq));

    if (analyzing.load())
    {
        for (int s = 0; s < numSamples; ++s)
        {
            float mono = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
                mono += buffer.getSample (ch, s);
            mono /= (float) numCh;

            float bLow  = anLowFilter.processSample (mono);
            float bLMid = anLowMidFilter.processSample (mono);
            float bHMid = anHighMidFilter.processSample (mono);
            float bHigh = anHighFilter.processSample (mono);

            sumLowEnergy     += (double) (bLow * bLow);
            sumLowMidEnergy  += (double) (bLMid * bLMid);
            sumHighMidEnergy += (double) (bHMid * bHMid);
            sumHighEnergy    += (double) (bHigh * bHigh);
            sumTotalEnergy   += (double) (mono * mono);
            analysisSamplesCount++;
        }

        analysisProgress.store (juce::jlimit (0.0f, 1.0f, (float) analysisSamplesCount / (float) analysisSamplesTarget));
        if (analysisSamplesCount >= analysisSamplesTarget)
        {
            analyzing.store (false);
            applySmartAssistResults();
        }
    }

    bool bypassed = apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    if (bypassed)
    {
        outputLevelDb.store (inDbCur);
        outputLoudnessLufs.store (inputLoudnessLufs.load());
        currentGainMatchDb.store (0.0f);
        return;
    }

    if (dryBuffer.getNumSamples() < numSamples || dryBuffer.getNumChannels() < 2)
        dryBuffer.setSize (2, numSamples, false, false, true);

    for (int ch = 0; ch < numCh; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);
    if (numCh == 1)
        dryBuffer.copyFrom (1, 0, buffer, 0, 0, numSamples);

    float inDb = apvts.getRawParameterValue ("inputGain")->load();
    float outDb = apvts.getRawParameterValue ("outputGain")->load();
    float drive = apvts.getRawParameterValue ("tubeDrive")->load();
    int analogMode = juce::jlimit (0, 2, static_cast<int> (apvts.getRawParameterValue ("analogMode")->load()));
    int soloBand = juce::jlimit (0, 3, static_cast<int> (apvts.getRawParameterValue ("soloBand")->load()));
    float mixPct = apvts.getRawParameterValue ("mix")->load() * 0.01f;
    bool gainMatchOn = apvts.getRawParameterValue ("gainMatch")->load() > 0.5f;
    int osIdx = juce::jlimit (0, 3, static_cast<int> (apvts.getRawParameterValue ("oversampling")->load()));
    int hrIdx = juce::jlimit (0, 2, static_cast<int> (apvts.getRawParameterValue ("headroom")->load()));

    int effectiveOsIdx = (phaseMode == 1) ? juce::jmax (2, osIdx) : osIdx;
    const double osMultipliers[] = { 1.0, 2.0, 4.0, 8.0 };

    const float headroomScale[] = { 1.0f, 0.631f, 0.501f };
    float calScale = headroomScale[hrIdx];

    smoothInputGain.setTargetValue (juce::Decibels::decibelsToGain (inDb));
    smoothOutputGain.setTargetValue (juce::Decibels::decibelsToGain (outDb));
    smoothMix.setTargetValue (mixPct);

    for (int s = 0; s < numSamples; ++s)
    {
        float gIn = smoothInputGain.getNextValue();
        for (int ch = 0; ch < numCh; ++ch)
            buffer.setSample (ch, s, buffer.getSample (ch, s) * gIn);
    }

    if (stereoMode > 0 && numCh >= 2)
    {
        float* L = buffer.getWritePointer (0);
        float* R = buffer.getWritePointer (1);
        for (int s = 0; s < numSamples; ++s)
        {
            float mid  = (L[s] + R[s]) * 0.70710678f;
            float side = (L[s] - R[s]) * 0.70710678f;
            L[s] = mid;
            R[s] = side;
        }
    }

    float hpfHz = apvts.getRawParameterValue ("hpfFreqHz")->load();
    int hpfSlopeIdx = static_cast<int> (apvts.getRawParameterValue ("hpfSlope")->load());
    float lpfHz = apvts.getRawParameterValue ("lpfFreqHz")->load();
    int lpfSlopeIdx = static_cast<int> (apvts.getRawParameterValue ("lpfSlope")->load());
    bool hpfOn = hpfHz > 20.5f;
    bool lpfOn = lpfHz < 19950.0f;

    auto runEQOnChannel = [&] (int ch, float* data, int count)
    {
        if (ch >= 2) return;
        if (stereoMode == 1 && ch == 1) return;
        if (stereoMode == 2 && ch == 0) return;

        for (int s = 0; s < count; ++s)
        {
            float x = data[s];
            if (! std::isfinite (x)) x = 0.0f;

            if (soloBand == 0)
            {
                if (hpfOn)
                {
                    x = filters[ch].hpf1.processSample (x);
                    if (hpfSlopeIdx >= 2)
                        x = filters[ch].hpf2.processSample (x);
                }
                if (lpfOn)
                {
                    x = filters[ch].lpf1.processSample (x);
                    if (lpfSlopeIdx >= 2)
                        x = filters[ch].lpf2.processSample (x);
                }
                x = filters[ch].lowBoostShelf.processSample (x);
                x = filters[ch].lowAttenShelf.processSample (x);
                x = filters[ch].highBoostBell.processSample (x);
                x = filters[ch].highAttenShelf.processSample (x);
                x = filters[ch].meqLowPeak.processSample (x);
                x = filters[ch].meqMidDip.processSample (x);
                x = filters[ch].meqHighPeak.processSample (x);
            }
            else if (soloBand == 1)
            {
                float y = filters[ch].lowBoostShelf.processSample (x);
                y = filters[ch].lowAttenShelf.processSample (y);
                x = (y - x) * 1.4f;
            }
            else if (soloBand == 2)
            {
                float y = filters[ch].meqLowPeak.processSample (x);
                y = filters[ch].meqMidDip.processSample (y);
                y = filters[ch].meqHighPeak.processSample (y);
                x = (y - x) * 1.4f;
            }
            else if (soloBand == 3)
            {
                float y = filters[ch].highBoostBell.processSample (x);
                y = filters[ch].highAttenShelf.processSample (y);
                x = (y - x) * 1.4f;
            }
            data[s] = std::isfinite (x) ? x : 0.0f;
        }
    };

    if (phaseMode == 2 && soloBand == 0)
    {
        rebuildLinearPhaseIR();
        juce::dsp::AudioBlock<float> fullBlock (buffer);
        auto activeBlock = fullBlock.getSubsetChannelBlock (0, (size_t) numCh);
        juce::dsp::ProcessContextReplacing<float> ctx (activeBlock);
        linearPhaseConv.process (ctx);
    }
    else if (phaseMode == 0)
    {
        updateFilters (lastSampleRate);
        for (int ch = 0; ch < numCh; ++ch)
            runEQOnChannel (ch, buffer.getWritePointer (ch), numSamples);
    }

    bool needsOversampling = (phaseMode == 1) || (drive > 0.01f);
    if (needsOversampling && oversamplers[0] != nullptr)
    {
        int activeOs = (drive > 0.01f) ? effectiveOsIdx : (phaseMode == 1 ? 2 : 0);
        updateFilters (lastSampleRate * osMultipliers[activeOs]);

        juce::dsp::AudioBlock<float> fullBlock (buffer);
        auto subBlock = fullBlock.getSubsetChannelBlock (0, (size_t) numCh);
        auto osBlock = oversamplers[activeOs]->processSamplesUp (subBlock);

        if (phaseMode == 1)
        {
            for (size_t ch = 0; ch < juce::jmin ((size_t) 2, osBlock.getNumChannels()); ++ch)
                runEQOnChannel ((int) ch, osBlock.getChannelPointer (ch), (int) osBlock.getNumSamples());
        }

        if (drive > 0.01f)
        {
            float driveNorm = drive * 0.1f;
            float satAmount = 1.0f + driveNorm * (analogMode == 0 ? 0.6f : (analogMode == 1 ? 2.2f : 3.2f));
            float evenHarm  = driveNorm * (analogMode == 0 ? 0.015f : (analogMode == 1 ? 0.075f : 0.035f));

            for (size_t ch = 0; ch < juce::jmin ((size_t) 2, osBlock.getNumChannels()); ++ch)
            {
                float* osData = osBlock.getChannelPointer (ch);
                for (size_t s = 0; s < osBlock.getNumSamples(); ++s)
                {
                    float shaped = (analogMode > 0) ? filters[ch].ironLowPreEmph.processSample (osData[s]) : osData[s];
                    float x = shaped * calScale * satAmount;
                    float out;
                    if (analogMode == 0)
                        out = x / std::sqrt (1.0f + 0.35f * x * x);
                    else if (analogMode == 1)
                        out = std::tanh (x + evenHarm * (x * x)) - evenHarm * 0.15f * std::tanh (x * x);
                    else
                        out = std::tanh (x * 1.18f) + 0.09f * std::sin (x * 1.55f) * std::exp (-x * x);

                    float post = (out / satAmount) / calScale;
                    osData[s] = (analogMode > 0) ? filters[ch].ironLowDeEmph.processSample (post) : post;
                }
            }
        }

        oversamplers[activeOs]->processSamplesDown (subBlock);

        if (drive > 0.01f)
        {
            for (int ch = 0; ch < numCh; ++ch)
            {
                float* data = buffer.getWritePointer (ch);
                for (int s = 0; s < numSamples; ++s)
                    data[s] = filters[ch].dcBlocker.processSample (data[s]);
            }
        }
    }

    if (stereoMode > 0 && numCh >= 2)
    {
        float* M = buffer.getWritePointer (0);
        float* S = buffer.getWritePointer (1);
        for (int s = 0; s < numSamples; ++s)
        {
            float l = (M[s] + S[s]) * 0.70710678f;
            float r = (M[s] - S[s]) * 0.70710678f;
            M[s] = l;
            S[s] = r;
        }
    }

    float dryEnergy = 0.0f;
    float wetEnergy = 0.0f;
    for (int ch = 0; ch < numCh; ++ch)
    {
        const float* dPtr = dryBuffer.getReadPointer (ch);
        const float* wPtr = buffer.getReadPointer (ch);
        for (int s = 0; s < numSamples; ++s)
        {
            dryEnergy += dPtr[s] * dPtr[s];
            wetEnergy += wPtr[s] * wPtr[s];
        }
    }
    float alpha = 0.05f;
    envInSq = (1.0f - alpha) * envInSq + alpha * (dryEnergy / (float) numSamples + 1e-8f);
    envOutSq = (1.0f - alpha) * envOutSq + alpha * (wetEnergy / (float) numSamples + 1e-8f);

    float targetGmGain = 1.0f;
    if (gainMatchOn && envInSq > 1e-7f && envOutSq > 1e-7f)
        targetGmGain = juce::jlimit (0.25f, 4.0f, std::sqrt (envInSq / envOutSq));

    smoothGainMatch.setTargetValue (targetGmGain);
    currentGainMatchDb.store (juce::Decibels::gainToDecibels (targetGmGain));

    for (int s = 0; s < numSamples; ++s)
    {
        float gm   = smoothGainMatch.getNextValue();
        float gOut = smoothOutputGain.getNextValue();
        float m    = smoothMix.getNextValue();

        for (int ch = 0; ch < numCh; ++ch)
        {
            float dry = dryBuffer.getSample (ch, s);
            float wet = buffer.getSample (ch, s) * gm * gOut;
            float res = dry * (1.0f - m) + wet * m;
            buffer.setSample (ch, s, std::isfinite (res) ? res : 0.0f);
        }
    }

    float outRms = 0.0f;
    float outPeak = 0.0f;
    double outKWeightedSq = 0.0;
    for (int ch = 0; ch < numCh; ++ch)
    {
        outRms = juce::jmax (outRms, buffer.getRMSLevel (ch, 0, numSamples));
        outPeak = juce::jmax (outPeak, buffer.getMagnitude (ch, 0, numSamples));
        const float* rPtr = buffer.getReadPointer (ch);
        for (int s = 0; s < numSamples; ++s)
        {
            float kw = filters[ch].kWeightOutShelf.processSample (rPtr[s]);
            kw = filters[ch].kWeightOutHpf.processSample (kw);
            outKWeightedSq += (double) (kw * kw);
        }
    }
    float outDbCur = juce::Decibels::gainToDecibels (outRms + 1e-7f);
    float outPeakDbCur = juce::Decibels::gainToDecibels (outPeak + 1e-7f);
    outputLevelDb.store (outDbCur);
    if (outPeakDbCur > outputPeakHoldDb.load()) outputPeakHoldDb.store (outPeakDbCur);
    if (outPeak >= 0.999f) outputClipped.store (true);

    float meanOutKSq = (float) (outKWeightedSq / (double) juce::jmax (1, numSamples * numCh));
    lufsOutSq = (1.0f - lufsAlpha) * lufsOutSq + lufsAlpha * (meanOutKSq + 1e-9f);
    outputLoudnessLufs.store (-0.691f + 10.0f * std::log10 (lufsOutSq));

    for (int s = 0; s < numSamples; ++s)
    {
        float preMono = dryBuffer.getSample (0, s);
        float postMono = buffer.getSample (0, s);
        if (numCh > 1)
        {
            preMono = 0.5f * (preMono + dryBuffer.getSample (1, s));
            postMono = 0.5f * (postMono + buffer.getSample (1, s));
        }

        preFifo[fifoIndex] = preMono;
        postFifo[fifoIndex] = postMono;
        fifoIndex++;

        if (fifoIndex >= fftSize)
        {
            fifoIndex = 0;

            std::fill (fftData.begin(), fftData.end(), 0.0f);
            std::copy (preFifo.begin(), preFifo.end(), fftData.begin());
            window.multiplyWithWindowingTable (fftData.data(), fftSize);
            forwardFFT.performFrequencyOnlyForwardTransform (fftData.data());

            std::array<float, 64> tmpPre {};
            for (int b = 0; b < 64; ++b)
            {
                float norm = (float) b / 63.0f;
                float freq = 20.0f * std::pow (1000.0f, norm);
                int bin = juce::jlimit (1, fftSize / 2 - 1, (int) (freq * fftSize / lastSampleRate));
                tmpPre[b] = juce::Decibels::gainToDecibels (fftData[bin] / (float) fftSize + 1e-6f);
            }

            std::fill (fftData.begin(), fftData.end(), 0.0f);
            std::copy (postFifo.begin(), postFifo.end(), fftData.begin());
            window.multiplyWithWindowingTable (fftData.data(), fftSize);
            forwardFFT.performFrequencyOnlyForwardTransform (fftData.data());

            juce::SpinLock::ScopedLockType sl (spectrumLock);
            for (int b = 0; b < 64; ++b)
            {
                float norm = (float) b / 63.0f;
                float freq = 20.0f * std::pow (1000.0f, norm);
                int bin = juce::jlimit (1, fftSize / 2 - 1, (int) (freq * fftSize / lastSampleRate));
                float postDb = juce::Decibels::gainToDecibels (fftData[bin] / (float) fftSize + 1e-6f);

                preSpectrumBins[b] = preSpectrumBins[b] * 0.72f + tmpPre[b] * 0.28f;
                postSpectrumBins[b] = postSpectrumBins[b] * 0.72f + postDb * 0.28f;
            }
        }
    }
}

void PultecLilacProAudioProcessor::getMagnitudeResponseCurve (std::vector<float>& frequencies, std::vector<float>& magnitudesDb) const
{
    const double sr = (lastSampleRate > 1000.0) ? lastSampleRate : 44100.0;
    const float nyquistSafe = static_cast<float> (sr) * 0.48f;

    const float lowFreqs[] = { 20.0f, 30.0f, 60.0f, 100.0f };
    const float highBoostFreqs[] = { 3000.0f, 4000.0f, 5000.0f, 8000.0f, 10000.0f, 12000.0f, 16000.0f };
    const float highAttenFreqs[] = { 5000.0f, 10000.0f, 20000.0f };
    const float meqLowFreqs[] = { 200.0f, 300.0f, 500.0f, 700.0f, 1000.0f };
    const float meqDipFreqs[] = { 200.0f, 300.0f, 500.0f, 700.0f, 1000.0f, 1500.0f, 2000.0f, 3000.0f, 4000.0f, 5000.0f, 7000.0f };
    const float meqHighFreqs[] = { 1500.0f, 2000.0f, 3000.0f, 4000.0f, 5000.0f };

    float hpfHz = apvts.getRawParameterValue ("hpfFreqHz")->load();
    int hpfSlopeIdx = juce::jlimit (0, 3, static_cast<int> (apvts.getRawParameterValue ("hpfSlope")->load()));
    float lpfHz = apvts.getRawParameterValue ("lpfFreqHz")->load();
    int lpfSlopeIdx = juce::jlimit (0, 3, static_cast<int> (apvts.getRawParameterValue ("lpfSlope")->load()));
    bool hpfOn = hpfHz > 20.5f;
    bool lpfOn = lpfHz < 19950.0f;

    bool lowOn = apvts.getRawParameterValue ("lowActive")->load() > 0.5f;
    int lowIdx = juce::jlimit (0, 3, static_cast<int> (apvts.getRawParameterValue ("lowFreq")->load()));
    float lowBoostVal = lowOn ? apvts.getRawParameterValue ("lowBoost")->load() : 0.0f;
    float lowAttenVal = lowOn ? apvts.getRawParameterValue ("lowAtten")->load() : 0.0f;

    bool highOn = apvts.getRawParameterValue ("highActive")->load() > 0.5f;
    int highIdx = juce::jlimit (0, 6, static_cast<int> (apvts.getRawParameterValue ("highFreq")->load()));
    float highBoostVal = highOn ? apvts.getRawParameterValue ("highBoost")->load() : 0.0f;
    float bwVal = apvts.getRawParameterValue ("highBandwidth")->load();
    int highAttenIdx = juce::jlimit (0, 2, static_cast<int> (apvts.getRawParameterValue ("highAttenSel")->load()));
    float highAttenVal = highOn ? apvts.getRawParameterValue ("highAtten")->load() : 0.0f;

    bool meqOn = apvts.getRawParameterValue ("meqActive")->load() > 0.5f;
    int mLowIdx = juce::jlimit (0, 4, static_cast<int> (apvts.getRawParameterValue ("meqLowPeakFreq")->load()));
    float mLowVal = apvts.getRawParameterValue ("meqLowPeak")->load();
    int mDipIdx = juce::jlimit (0, 10, static_cast<int> (apvts.getRawParameterValue ("meqDipFreq")->load()));
    float mDipVal = apvts.getRawParameterValue ("meqDip")->load();
    int mHighIdx = juce::jlimit (0, 4, static_cast<int> (apvts.getRawParameterValue ("meqHighPeakFreq")->load()));
    float mHighVal = apvts.getRawParameterValue ("meqHighPeak")->load();

    juce::dsp::IIR::Coefficients<float>::Ptr cHpf1, cHpf2, cLpf1, cLpf2;
    float hpF = juce::jmin (hpfHz, nyquistSafe);
    if (hpfSlopeIdx == 0)      cHpf1 = juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass (sr, hpF);
    else if (hpfSlopeIdx == 1) cHpf1 = juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, hpF, 0.7071f);
    else if (hpfSlopeIdx == 2) { cHpf1 = juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, hpF, 1.0f); cHpf2 = juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass (sr, hpF); }
    else                       { cHpf1 = juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, hpF, 0.7071f); cHpf2 = juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, hpF, 0.7071f); }

    float lpF = juce::jmin (lpfHz, nyquistSafe);
    if (lpfSlopeIdx == 0)      cLpf1 = juce::dsp::IIR::Coefficients<float>::makeFirstOrderLowPass (sr, lpF);
    else if (lpfSlopeIdx == 1) cLpf1 = juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, lpF, 0.7071f);
    else if (lpfSlopeIdx == 2) { cLpf1 = juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, lpF, 1.0f); cLpf2 = juce::dsp::IIR::Coefficients<float>::makeFirstOrderLowPass (sr, lpF); }
    else                       { cLpf1 = juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, lpF, 0.7071f); cLpf2 = juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, lpF, 0.7071f); }

    float baseLowF = lowFreqs[lowIdx];
    auto cLowBoost = juce::dsp::IIR::Coefficients<float>::makeLowShelf (sr, juce::jmin (baseLowF * 0.92f, nyquistSafe), 0.65f, juce::Decibels::decibelsToGain (lowBoostVal * 1.35f));
    auto cLowAtten = juce::dsp::IIR::Coefficients<float>::makeLowShelf (sr, juce::jmin (baseLowF * 1.85f, nyquistSafe), 0.58f, juce::Decibels::decibelsToGain (-lowAttenVal * 1.65f));

    float highQ = juce::jmap (bwVal, 0.0f, 1.0f, 1.65f, 0.42f);
    auto cHighBoost = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, juce::jmin (highBoostFreqs[highIdx], nyquistSafe), highQ, juce::Decibels::decibelsToGain (highBoostVal * 1.6f));
    auto cHighAtten = juce::dsp::IIR::Coefficients<float>::makeHighShelf (sr, juce::jmin (highAttenFreqs[highAttenIdx], nyquistSafe), 0.60f, juce::Decibels::decibelsToGain (-highAttenVal * 1.5f));

    juce::dsp::IIR::Coefficients<float>::Ptr cMeqLow, cMeqDip, cMeqHigh;
    if (meqOn)
    {
        cMeqLow  = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, juce::jmin (meqLowFreqs[mLowIdx], nyquistSafe), 1.1f, juce::Decibels::decibelsToGain (mLowVal));
        cMeqDip  = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, juce::jmin (meqDipFreqs[mDipIdx], nyquistSafe), 1.4f, juce::Decibels::decibelsToGain (-mDipVal * 1.1f));
        cMeqHigh = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, juce::jmin (meqHighFreqs[mHighIdx], nyquistSafe), 1.1f, juce::Decibels::decibelsToGain (mHighVal));
    }

    const int numPoints = 180;
    frequencies.resize (numPoints);
    magnitudesDb.resize (numPoints);

    for (int i = 0; i < numPoints; ++i)
    {
        float t = (float) i / (float) (numPoints - 1);
        float freq = 20.0f * std::pow (1000.0f, t);
        frequencies[i] = freq;

        double evalFreq = juce::jmin ((double) freq, sr * 0.49);
        double mag = 1.0;

        if (hpfOn && cHpf1 != nullptr)
        {
            mag *= cHpf1->getMagnitudeForFrequency (evalFreq, sr);
            if (hpfSlopeIdx >= 2 && cHpf2 != nullptr)
                mag *= cHpf2->getMagnitudeForFrequency (evalFreq, sr);
        }
        if (lpfOn && cLpf1 != nullptr)
        {
            mag *= cLpf1->getMagnitudeForFrequency (evalFreq, sr);
            if (lpfSlopeIdx >= 2 && cLpf2 != nullptr)
                mag *= cLpf2->getMagnitudeForFrequency (evalFreq, sr);
        }

        mag *= cLowBoost->getMagnitudeForFrequency (evalFreq, sr);
        mag *= cLowAtten->getMagnitudeForFrequency (evalFreq, sr);
        mag *= cHighBoost->getMagnitudeForFrequency (evalFreq, sr);
        mag *= cHighAtten->getMagnitudeForFrequency (evalFreq, sr);

        if (meqOn)
        {
            mag *= cMeqLow->getMagnitudeForFrequency (evalFreq, sr);
            mag *= cMeqDip->getMagnitudeForFrequency (evalFreq, sr);
            mag *= cMeqHigh->getMagnitudeForFrequency (evalFreq, sr);
        }

        magnitudesDb[i] = static_cast<float> (juce::Decibels::gainToDecibels (mag + 1e-9));
    }
}

void PultecLilacProAudioProcessor::getSpectrumData (std::array<float, 64>& outPreBins, std::array<float, 64>& outPostBins) const
{
    juce::SpinLock::ScopedLockType sl (spectrumLock);
    outPreBins = preSpectrumBins;
    outPostBins = postSpectrumBins;
}

juce::File PultecLilacProAudioProcessor::getUserPresetsFolder() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("Lilac Audio")
                   .getChildFile ("Pultec-1A Lilac Pro")
                   .getChildFile ("User Presets");
    if (! dir.exists())
        dir.createDirectory();
    return dir;
}

bool PultecLilacProAudioProcessor::saveUserPreset (const juce::String& presetName)
{
    auto cleanName = juce::File::createLegalFileName (presetName.trim());
    if (cleanName.isEmpty()) return false;

    auto file = getUserPresetsFolder().getChildFile (cleanName + ".xml");
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    return xml->writeTo (file);
}

bool PultecLilacProAudioProcessor::loadUserPreset (const juce::File& file, const std::vector<juce::String>& lockedParamIDs)
{
    if (! file.existsAsFile()) return false;
    std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (file));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;

    auto loadedTree = juce::ValueTree::fromXml (*xml);
    for (int i = 0; i < loadedTree.getNumChildren(); ++i)
    {
        auto child = loadedTree.getChild (i);
        juce::String id = child.getProperty ("id").toString();
        if (std::find (lockedParamIDs.begin(), lockedParamIDs.end(), id) == lockedParamIDs.end())
        {
            if (auto* param = apvts.getParameter (id))
            {
                float val = (float) child.getProperty ("value");
                param->setValueNotifyingHost (param->convertTo0to1 (val));
            }
        }
    }
    return true;
}

juce::Array<juce::File> PultecLilacProAudioProcessor::getUserPresetFiles() const
{
    return getUserPresetsFolder().findChildFiles (juce::File::findFiles, false, "*.xml");
}

void PultecLilacProAudioProcessor::startSmartAnalysis (int targetInstrumentType, int durationSeconds)
{
    int clampedSec = juce::jlimit (1, 15, durationSeconds);
    analysisTarget = targetInstrumentType;
    analysisSamplesCount = 0;
    analysisSamplesTarget = juce::jmax (1, static_cast<int> (lastSampleRate * (double) clampedSec));
    sumLowEnergy = sumLowMidEnergy = sumHighMidEnergy = sumHighEnergy = sumTotalEnergy = 0.0;
    anLowFilter.reset();
    anLowMidFilter.reset();
    anHighMidFilter.reset();
    anHighFilter.reset();
    analysisProgress.store (0.0f);
    analyzing.store (true);
}

void PultecLilacProAudioProcessor::applySmartAssistResults()
{
    if (sumTotalEnergy < 1e-10) return;

    double totDb  = 10.0 * std::log10 (sumTotalEnergy   / (double) analysisSamplesCount + 1e-12);
    double lowDb  = 10.0 * std::log10 (sumLowEnergy     / (double) analysisSamplesCount + 1e-12) - totDb;
    double lMidDb = 10.0 * std::log10 (sumLowMidEnergy  / (double) analysisSamplesCount + 1e-12) - totDb;
    double hMidDb = 10.0 * std::log10 (sumHighMidEnergy / (double) analysisSamplesCount + 1e-12) - totDb;
    double highDb = 10.0 * std::log10 (sumHighEnergy    / (double) analysisSamplesCount + 1e-12) - totDb;

    double refLow  = -8.0, refLMid = -10.0, refHMid = -12.0, refHigh = -18.0;
    float targetHpf = 20.0f;
    int targetLowFreq = 2;
    int targetHighFreq = 4;
    int targetDipFreq = 2;
    int targetHMidFreq = 2;
    int targetAnalog = 1;

    if (analysisTarget == 0) // Voz
    {
        refLow = -16.0; refLMid = -11.0; refHMid = -9.0; refHigh = -16.0;
        targetHpf = (lowDb > -12.0) ? 95.0f : 75.0f;
        targetLowFreq = 3;
        targetHighFreq = 5;
        targetDipFreq = 1;
        targetHMidFreq = 2;
        targetAnalog = 1;
    }
    else if (analysisTarget == 1) // Bombo / Bajo
    {
        refLow = -3.5; refLMid = -11.5; refHMid = -16.0; refHigh = -24.0;
        targetHpf = (lowDb > -2.0) ? 30.0f : 24.0f;
        targetLowFreq = (lowDb < -5.0) ? 1 : 2;
        targetHighFreq = 1;
        targetDipFreq = 2;
        targetHMidFreq = 0;
        targetAnalog = 2;
    }
    else if (analysisTarget == 2) // Guitarras
    {
        refLow = -14.0; refLMid = -8.5; refHMid = -9.5; refHigh = -17.0;
        targetHpf = (lowDb > -10.0) ? 90.0f : 70.0f;
        targetLowFreq = 3;
        targetHighFreq = (highDb < -20.0) ? 5 : 2;
        targetDipFreq = 2;
        targetHMidFreq = 3;
        targetAnalog = 1;
    }
    else // Mix Bus / Master
    {
        refLow = -5.5; refLMid = -10.5; refHMid = -12.5; refHigh = -18.5;
        targetHpf = 24.0f;
        targetLowFreq = 1;
        targetHighFreq = 5;
        targetDipFreq = 1;
        targetHMidFreq = 2;
        targetAnalog = 0;
    }

    float lowDiff  = static_cast<float> (refLow  - lowDb);
    float lMidDiff = static_cast<float> (lMidDb  - refLMid);
    float hMidDiff = static_cast<float> (refHMid - hMidDb);
    float highDiff = static_cast<float> (refHigh - highDb);

    float lowBoostVal  = juce::jlimit (0.0f, 7.0f, 1.8f + lowDiff * 0.45f);
    float lowAttenVal  = juce::jlimit (0.0f, 6.0f, 1.2f + lMidDiff * 0.40f);
    float midDipVal    = juce::jlimit (0.0f, 6.0f, lMidDiff * 0.55f);
    float midHighVal   = juce::jlimit (0.0f, 5.0f, hMidDiff * 0.45f);
    float highBoostVal = juce::jlimit (0.0f, 7.0f, 1.5f + highDiff * 0.42f);
    float highAttenVal = (highDiff < -2.5f) ? juce::jlimit (0.0f, 4.5f, -highDiff * 0.45f) : 0.0f;

    auto setParam = [this] (const juce::String& id, float rawVal, float minV, float maxV)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (minV, maxV, rawVal)));
    };

    undoManager.beginNewTransaction ("Smart Assist");
    setParam ("hpfFreqHz", targetHpf, 20.0f, 350.0f);
    setParam ("hpfSlope", 1.0f, 0.0f, 3.0f);
    setParam ("lowActive", 1.0f, 0.0f, 1.0f);
    setParam ("lowFreq", (float) targetLowFreq, 0.0f, 3.0f);
    setParam ("lowBoost", lowBoostVal, 0.0f, 10.0f);
    setParam ("lowAtten", lowAttenVal, 0.0f, 10.0f);
    setParam ("highActive", 1.0f, 0.0f, 1.0f);
    setParam ("highFreq", (float) targetHighFreq, 0.0f, 6.0f);
    setParam ("highBoost", highBoostVal, 0.0f, 10.0f);
    setParam ("highAtten", highAttenVal, 0.0f, 10.0f);

    bool useMeq = (midDipVal > 0.6f || midHighVal > 0.6f);
    setParam ("meqActive", useMeq ? 1.0f : 0.0f, 0.0f, 1.0f);
    setParam ("meqDipFreq", (float) targetDipFreq, 0.0f, 10.0f);
    setParam ("meqDip", midDipVal, 0.0f, 10.0f);
    setParam ("meqHighPeakFreq", (float) targetHMidFreq, 0.0f, 4.0f);
    setParam ("meqHighPeak", midHighVal, 0.0f, 10.0f);

    setParam ("analogMode", (float) targetAnalog, 0.0f, 2.0f);
    setParam ("gainMatch", 1.0f, 0.0f, 1.0f);
}

void PultecLilacProAudioProcessor::copyActiveToSlot (int slotIndex)
{
    if (slotIndex == 0) slotA = apvts.copyState();
    else slotB = apvts.copyState();
}

void PultecLilacProAudioProcessor::switchToSlot (int slotIndex)
{
    if (slotIndex == activeSlot) return;
    copyActiveToSlot (activeSlot);
    activeSlot = slotIndex;
    apvts.replaceState (activeSlot == 0 ? slotA.createCopy() : slotB.createCopy());
}

void PultecLilacProAudioProcessor::loadFactoryPreset (int index, const std::vector<juce::String>& lockedParamIDs)
{
    if (index < 0 || index >= (int) presets.size()) return;
    currentPresetIdx = index;
    const auto& p = presets[index];

    auto isLocked = [&lockedParamIDs] (const juce::String& id)
    {
        return std::find (lockedParamIDs.begin(), lockedParamIDs.end(), id) != lockedParamIDs.end();
    };

    auto apply = [&] (const juce::String& id, float val)
    {
        if (! isLocked (id))
            if (auto* param = apvts.getParameter (id))
                param->setValueNotifyingHost (param->convertTo0to1 (val));
    };

    apply ("inputGain", p.inputGain);
    apply ("outputGain", p.outputGain);
    apply ("hpfFreqHz", p.hpfFreqHz);
    apply ("hpfSlope", (float) p.hpfSlopeIdx);
    apply ("lpfFreqHz", p.lpfFreqHz);
    apply ("lpfSlope", (float) p.lpfSlopeIdx);
    apply ("lowActive", p.lowActive ? 1.0f : 0.0f);
    apply ("lowFreq", (float) p.lowFreqIdx);
    apply ("lowBoost", p.lowBoost);
    apply ("lowAtten", p.lowAtten);
    apply ("highActive", p.highActive ? 1.0f : 0.0f);
    apply ("highFreq", (float) p.highFreqIdx);
    apply ("highBoost", p.highBoost);
    apply ("highBandwidth", p.highBandwidth);
    apply ("highAttenSel", (float) p.highAttenSelIdx);
    apply ("highAtten", p.highAtten);
    apply ("meqActive", p.meqActive ? 1.0f : 0.0f);
    apply ("meqLowPeakFreq", (float) p.meqLowPeakFreq);
    apply ("meqLowPeak", p.meqLowPeak);
    apply ("meqDipFreq", (float) p.meqDipFreq);
    apply ("meqDip", p.meqDip);
    apply ("meqHighPeakFreq", (float) p.meqHighPeakFreq);
    apply ("meqHighPeak", p.meqHighPeak);
    apply ("analogMode", (float) p.analogMode);
    apply ("tubeDrive", p.tubeDrive);
    apply ("analogTolerance", p.analogTolerance);
    apply ("stereoMode", (float) p.stereoMode);
    apply ("phaseMode", (float) p.phaseMode);
    apply ("mix", p.mix);
}

int PultecLilacProAudioProcessor::getNumPrograms() { return (int) presets.size(); }
int PultecLilacProAudioProcessor::getCurrentProgram() { return currentPresetIdx; }
void PultecLilacProAudioProcessor::setCurrentProgram (int index) { loadFactoryPreset (index, {}); }
const juce::String PultecLilacProAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < (int) presets.size())
        return presets[index].category + " - " + presets[index].name;
    return {};
}
void PultecLilacProAudioProcessor::changeProgramName (int, const juce::String&) {}

void PultecLilacProAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorW", savedEditorWidth, nullptr);
    state.setProperty ("editorH", savedEditorHeight, nullptr);
    state.setProperty ("themeIdx", savedThemeIndex, nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void PultecLilacProAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xmlState);
        if (tree.hasProperty ("editorW")) savedEditorWidth = (int) tree.getProperty ("editorW");
        if (tree.hasProperty ("editorH")) savedEditorHeight = (int) tree.getProperty ("editorH");
        if (tree.hasProperty ("themeIdx")) savedThemeIndex = (int) tree.getProperty ("themeIdx");
        apvts.replaceState (tree);
    }
}

juce::AudioProcessorEditor* PultecLilacProAudioProcessor::createEditor()
{
    return new PultecLilacProAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PultecLilacProAudioProcessor();
}
