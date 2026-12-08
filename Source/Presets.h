#pragma once
#include <JuceHeader.h>
#include <vector>

struct PresetItem
{
    juce::String category;
    juce::String name;
    juce::String description;
    float inputGain = 0.0f;
    float outputGain = 0.0f;
    int lowFreqIdx = 2;
    float lowBoost = 0.0f;
    float lowAtten = 0.0f;
    int highFreqIdx = 4;
    float highBoost = 0.0f;
    float highBandwidth = 0.5f;
    int highAttenSelIdx = 1;
    float highAtten = 0.0f;
    bool meqActive = false;
    int meqLowPeakFreq = 1;
    float meqLowPeak = 0.0f;
    int meqDipFreq = 2;
    float meqDip = 0.0f;
    int meqHighPeakFreq = 2;
    float meqHighPeak = 0.0f;
    int hpfIdx = 0;
    int lpfIdx = 0;
    int analogMode = 1;
    float tubeDrive = 2.0f;
    float analogTolerance = 0.35f;
    int stereoMode = 0;
    int phaseMode = 1;
    float mix = 100.0f;
};

inline std::vector<PresetItem> getFactoryPresets()
{
    return {
        { "Init", "Default / Plano Natural", "Ajuste plano en modo Natural Phase con sutil calidez de valvula.",
          0.0f, 0.0f, 2, 0.0f, 0.0f, 4, 0.0f, 0.5f, 1, 0.0f, false, 1, 0.0f, 2, 0.0f, 2, 0.0f, 0, 0, 1, 1.5f, 0.35f, 0, 1, 100.0f },
        { "Voces", "Voz Principal Brillante", "Aire sedoso en 12 kHz, presencia en 3 kHz y limpieza de subgraves.",
          1.0f, -0.5f, 3, 1.5f, 2.5f, 5, 4.5f, 0.65f, 2, 0.5f, true, 1, 0.0f, 1, 2.0f, 2, 2.0f, 5, 0, 1, 3.0f, 0.30f, 0, 1, 100.0f },
        { "Voces", "Voz Intima y Calida", "Calidez cercana en 100 Hz y brillo suave de valvula.",
          1.5f, -1.0f, 3, 3.0f, 1.5f, 4, 3.5f, 0.70f, 1, 1.5f, false, 1, 0.0f, 2, 0.0f, 2, 0.0f, 4, 1, 1, 3.8f, 0.25f, 0, 1, 100.0f },
        { "Guitarras", "Acustica Aire Cristalino", "Aire sedoso en 16 kHz y control del cuerpo en 100 Hz.",
          0.5f, -0.5f, 3, 2.0f, 3.5f, 6, 5.5f, 0.65f, 2, 0.0f, true, 1, 0.0f, 1, 2.5f, 3, 1.5f, 4, 0, 1, 2.2f, 0.40f, 0, 1, 100.0f },
        { "Guitarras", "Electrica Ritmica Crunch", "Empuje de transformador Hot Iron y mordida en 4 kHz.",
          1.5f, -1.0f, 3, 3.0f, 2.5f, 1, 3.5f, 0.45f, 0, 2.0f, true, 1, 2.5f, 2, 1.5f, 2, 2.0f, 4, 2, 2, 4.8f, 0.40f, 0, 0, 100.0f },
        { "Bateria", "Bombo Sub y Pegada", "Truco Pultec en 60 Hz con transformador Hot Iron y fase cero.",
          1.5f, -1.5f, 2, 6.5f, 4.5f, 1, 3.5f, 0.40f, 1, 2.0f, true, 0, 0.0f, 2, 3.5f, 3, 3.0f, 1, 2, 2, 4.5f, 0.25f, 0, 0, 100.0f },
        { "Bateria", "Caja Cuerpo Gordo", "Engorda cajas finas con realce en 100 Hz y saturacion Hot Iron.",
          2.0f, -1.5f, 3, 5.5f, 2.0f, 3, 3.0f, 0.55f, 1, 0.0f, true, 0, 3.0f, 3, 2.5f, 4, 2.0f, 3, 0, 2, 5.2f, 0.30f, 0, 0, 100.0f },
        { "Bajos y Sintes", "Bajo Sub Redondo", "Graves profundos en 30 Hz que llenan la mezcla sin emborronar.",
          1.5f, -1.0f, 1, 5.5f, 3.0f, 0, 2.0f, 0.50f, 0, 3.0f, true, 1, 0.0f, 1, 2.0f, 0, 2.0f, 1, 3, 2, 4.5f, 0.20f, 0, 0, 100.0f },
        { "Buses y Master", "Mix Bus Ancho y Pegada M/S", "Subgrave centrado (Mid) en 30 Hz y aire abierto (Side) en 12 kHz.",
          0.5f, -0.5f, 1, 2.8f, 2.0f, 5, 3.0f, 0.75f, 2, 0.5f, false, 1, 0.0f, 2, 0.0f, 2, 0.0f, 1, 0, 0, 2.0f, 0.35f, 3, 2, 100.0f },
        { "Buses y Master", "Mastering Aire Lineal", "Toque final de mastering en Fase Lineal: aire en 16 kHz y firmeza en 30 Hz.",
          0.0f, 0.0f, 1, 1.5f, 1.2f, 6, 2.0f, 0.80f, 2, 0.5f, false, 1, 0.0f, 2, 0.0f, 2, 0.0f, 1, 0, 0, 1.2f, 0.25f, 0, 2, 100.0f }
    };
}
