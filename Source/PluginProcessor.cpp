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
    }
