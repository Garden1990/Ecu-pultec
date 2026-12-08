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
    bool lowActive = true;
    int lowFreqIdx = 2;
    float lowBoost = 0.0f;
    float lowAtten = 0.0f;
    bool highActive = true;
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
    float hpfFreqHz = 20.0f;
    int hpfSlopeIdx = 1;
    float lpfFreqHz = 20000.0f;
    int lpfSlopeIdx = 1;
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
        // --- INIT ---
        { "Init", "Default / Plano Natural", "Ajuste plano en modo Natural Phase con sutil calidez de valvula.",
          0.0f, 0.0f, true, 2, 0.0f, 0.0f, true, 4, 0.0f, 0.5f, 1, 0.0f, false, 1, 0.0f, 2, 0.0f, 2, 0.0f, 20.0f, 1, 20000.0f, 1, 1, 1.5f, 0.35f, 0, 1, 100.0f },
        { "Init", "Zero Latency Limpio", "Respuesta inmediata sin latencia ni saturacion para grabacion o monitorizacion.",
          0.0f, 0.0f, true, 2, 0.0f, 0.0f, true, 4, 0.0f, 0.5f, 1, 0.0f, false, 1, 0.0f, 2, 0.0f, 2, 0.0f, 20.0f, 1, 20000.0f, 1, 0, 0.0f, 0.0f, 0, 0, 100.0f },

        // --- VOCES ---
        { "Voces", "Voz Principal Brillante", "Aire sedoso en 12 kHz, presencia en 3 kHz y limpieza de subgraves a 85 Hz (18 dB/oct).",
          1.0f, -0.5f, true, 3, 1.5f, 2.5f, true, 5, 4.5f, 0.65f, 2, 0.5f, true, 1, 0.0f, 1, 2.0f, 2, 2.0f, 85.0f, 2, 20000.0f, 1, 1, 3.0f, 0.30f, 0, 1, 100.0f },
        { "Voces", "Voz Intima y Calida", "Calidez cercana en 100 Hz, filtro suave a 65 Hz y brillo dulce de valvula.",
          1.5f, -1.0f, true, 3, 3.0f, 1.5f, true, 4, 3.5f, 0.70f, 1, 1.5f, false, 1, 0.0f, 2, 0.0f, 2, 0.0f, 65.0f, 1, 17500.0f, 0, 1, 3.8f, 0.25f, 0, 1, 100.0f },
        { "Voces", "Voz Pop Moderna con Aire", "Brillo abierto en 16 kHz, recorte de dureza en 500 Hz y corte limpio a 95 Hz (24 dB/oct).",
          1.2f, -0.8f, true, 3, 1.2f, 2.0f, true, 6, 5.2f, 0.72f, 2, 0.0f, true, 1, 0.0f, 2, 2.5f, 3, 2.2f, 95.0f, 3, 20000.0f, 1, 1, 2.6f, 0.25f, 0, 1, 100.0f },
        { "Voces", "Coros y Armonias Espaciosas", "Limpia graves hasta 120 Hz y abre agudos con ligera tolerancia L/R.",
          0.5f, -0.5f, true, 3, 1.0f, 2.2f, true, 5, 4.0f, 0.78f, 1, 1.0f, true, 2, 0.0f, 3, 2.2f, 2, 1.5f, 120.0f, 2, 18000.0f, 1, 1, 2.2f, 0.50f, 0, 1, 100.0f },
        { "Voces", "Locucion / Podcast Pro", "Cuerpo controlado en 100 Hz, limpieza en 300 Hz y diccion clara en 3 kHz.",
          1.0f, -0.5f, true, 3, 2.2f, 2.5f, true, 4, 2.8f, 0.55f, 1, 1.2f, true, 1, 0.0f, 1, 2.8f, 2, 2.5f, 80.0f, 2, 16500.0f, 1, 0, 2.0f, 0.15f, 0, 1, 100.0f },

        // --- GUITARRAS ---
        { "Guitarras", "Acustica Aire Cristalino", "Aire sedoso en 16 kHz y control del cuerpo en 100 Hz con HPF a 75 Hz.",
          0.5f, -0.5f, true, 3, 2.0f, 3.5f, true, 6, 5.5f, 0.65f, 2, 0.0f, true, 1, 0.0f, 1, 2.5f, 3, 1.5f, 75.0f, 1, 20000.0f, 1, 1, 2.2f, 0.40f, 0, 1, 100.0f },
        { "Guitarras", "Electrica Ritmica Crunch", "Empuje Hot Iron, mordida en 4 kHz y recorte de chicharra arriba en 11 kHz.",
          1.5f, -1.0f, true, 3, 3.0f, 2.5f, true, 1, 3.5f, 0.45f, 0, 2.0f, true, 1, 2.5f, 2, 1.5f, 2, 2.0f, 80.0f, 2, 11000.0f, 1, 2, 4.8f, 0.40f, 0, 0, 100.0f },
        { "Guitarras", "Clean Funky con Pegada", "Ataque limpio y crujiente con HPF a 90 Hz y brillo en 8 kHz.",
          0.8f, -0.5f, true, 3, 1.8f, 2.8f, true, 3, 3.8f, 0.55f, 1, 0.5f, true, 1, 0.0f, 2, 2.2f, 3, 2.5f, 90.0f, 2, 16000.0f, 0, 1, 2.4f, 0.35f, 0, 1, 100.0f },
        { "Guitarras", "Solista / Lead Cantante", "Cuerpo medio-grave en 300 Hz, presencia en 3 kHz y LPF suave a 13 kHz.",
          1.8f, -1.2f, true, 3, 2.0f, 2.0f, true, 1, 4.2f, 0.50f, 0, 1.5f, true, 1, 2.0f, 3, 1.5f, 2, 3.2f, 85.0f, 1, 13000.0f, 1, 1, 4.5f, 0.35f, 0, 1, 100.0f },

        // --- BATERIA ---
        { "Bateria", "Bombo Sub y Pegada", "Truco Pultec en 60 Hz con transformador Hot Iron y limpieza subsonica a 28 Hz.",
          1.5f, -1.5f, true, 2, 6.5f, 4.5f, true, 1, 3.5f, 0.40f, 1, 2.0f, true, 0, 0.0f, 2, 3.5f, 3, 3.0f, 28.0f, 2, 14000.0f, 1, 2, 4.5f, 0.25f, 0, 0, 100.0f },
        { "Bateria", "Caja Cuerpo Gordo", "Engorda cajas finas con realce en 100 Hz y corte limpio bajo 65 Hz.",
          2.0f, -1.5f, true, 3, 5.5f, 2.0f, true, 3, 3.0f, 0.55f, 1, 0.0f, true, 0, 3.0f, 3, 2.5f, 4, 2.0f, 65.0f, 2, 18000.0f, 0, 2, 5.2f, 0.30f, 0, 0, 100.0f },
        { "Bateria", "Overheads / Platos Sedosos", "Brillo abierto en 12 kHz limpiando graves de caja/bombo con HPF a 180 Hz.",
          0.5f, -0.5f, true, 3, 0.5f, 3.0f, true, 5, 4.8f, 0.75f, 0, 1.8f, true, 2, 0.0f, 4, 2.0f, 3, 1.5f, 180.0f, 2, 20000.0f, 1, 1, 2.0f, 0.45f, 0, 1, 100.0f },
        { "Bateria", "Drum Bus Pegada Analogica", "Une todo el kit con truco en 60 Hz, saturacion de hierro y mezcla paralela.",
          1.2f, -1.0f, true, 2, 3.2f, 2.5f, true, 4, 2.8f, 0.60f, 1, 1.0f, true, 1, 1.2f, 2, 2.0f, 2, 1.8f, 26.0f, 1, 18500.0f, 0, 2, 3.6f, 0.35f, 0, 1, 90.0f },

        // --- BAJOS Y SINTES ---
        { "Bajos y Sintes", "Bajo Sub Redondo", "Graves profundos en 30 Hz, HPF a 26 Hz y LPF calido en 8.5 kHz.",
          1.5f, -1.0f, true, 1, 5.5f, 3.0f, true, 0, 2.0f, 0.50f, 0, 3.0f, true, 1, 0.0f, 1, 2.0f, 0, 2.0f, 26.0f, 2, 8500.0f, 1, 2, 4.5f, 0.20f, 0, 0, 100.0f },
        { "Bajos y Sintes", "Bajo Rock con Grunido", "Definicion en 100 Hz, empuje de hierro y ataque en medios-altos.",
          1.8f, -1.2f, true, 3, 3.8f, 2.2f, true, 0, 3.2f, 0.45f, 1, 2.0f, true, 2, 1.5f, 2, 1.8f, 2, 2.5f, 34.0f, 2, 10500.0f, 1, 2, 5.0f, 0.25f, 0, 0, 100.0f },
        { "Bajos y Sintes", "Sinte / Pad Envolvente", "Graves suaves y aire sedoso con apertura estereo en agudos.",
          0.5f, -0.5f, true, 2, 2.5f, 2.0f, true, 5, 4.2f, 0.75f, 1, 0.8f, true, 2, 0.0f, 3, 1.5f, 3, 1.5f, 45.0f, 1, 18000.0f, 0, 1, 2.8f, 0.55f, 3, 1, 100.0f },
        { "Bajos y Sintes", "Sinte Lead / Arpegio Brillante", "Corta en la mezcla con brillo en 10 kHz y corte suave en 500 Hz.",
          1.0f, -0.8f, true, 3, 1.5f, 2.0f, true, 4, 4.5f, 0.60f, 2, 0.0f, false, 1, 0.0f, 2, 2.0f, 3, 2.0f, 65.0f, 1, 20000.0f, 1, 1, 3.2f, 0.30f, 0, 1, 100.0f },

        // --- DIRECTO Y VERBENA ---
        { "Directo y Verbena", "Voz Directo Sin Acople", "HPF firme a 110 Hz (24 dB/oct), recorte de medios duros y presencia limpia.",
          1.0f, -0.5f, true, 3, 1.5f, 2.5f, true, 3, 3.5f, 0.55f, 0, 1.5f, true, 1, 0.0f, 3, 3.0f, 2, 2.5f, 110.0f, 3, 16500.0f, 1, 0, 1.8f, 0.10f, 0, 0, 100.0f },
        { "Directo y Verbena", "Guitarra Directo con Cuerpo", "Evita el sonido fino de linea con calidez en 100 Hz y LPF a 11.5 kHz.",
          1.2f, -0.8f, true, 3, 3.2f, 2.0f, true, 2, 3.0f, 0.50f, 0, 2.2f, true, 1, 2.2f, 2, 1.5f, 2, 1.8f, 85.0f, 2, 11500.0f, 1, 0, 2.8f, 0.20f, 0, 0, 100.0f },
        { "Directo y Verbena", "Pista / Backing Track Impacto", "Subgrave firme y brillo moderno para bases de directo y orquesta.",
          0.8f, -0.8f, true, 2, 3.5f, 2.2f, true, 5, 3.8f, 0.70f, 2, 0.5f, true, 1, 0.0f, 2, 1.8f, 3, 1.5f, 28.0f, 1, 19000.0f, 0, 0, 2.4f, 0.25f, 0, 0, 100.0f },

        // --- BUSES Y MASTER ---
        { "Buses y Master", "Mix Bus Ancho y Pegada M/S", "Subgrave centrado (Mid) en 30 Hz y aire abierto (Side) en 12 kHz.",
          0.5f, -0.5f, true, 1, 2.8f, 2.0f, true, 5, 3.0f, 0.75f, 2, 0.5f, false, 1, 0.0f, 2, 0.0f, 2, 0.0f, 24.0f, 1, 20000.0f, 1, 0, 2.0f, 0.35f, 3, 2, 100.0f },
        { "Buses y Master", "Mastering Aire Lineal", "Toque final de mastering en Fase Lineal: aire en 16 kHz y firmeza en 30 Hz.",
          0.0f, 0.0f, true, 1, 1.5f, 1.2f, true, 6, 2.0f, 0.80f, 2, 0.5f, false, 1, 0.0f, 2, 0.0f, 2, 0.0f, 22.0f, 0, 20000.0f, 1, 0, 1.2f, 0.25f, 0, 2, 100.0f },
        { "Buses y Master", "Mastering Calido Vintage", "Suaviza agudos digitales y suma cohesion analogica en fase lineal.",
          0.4f, -0.4f, true, 2, 2.0f, 1.5f, true, 4, 2.2f, 0.75f, 1, 1.2f, false, 1, 0.0f, 2, 0.0f, 2, 0.0f, 24.0f, 1, 18500.0f, 0, 1, 2.2f, 0.30f, 0, 2, 100.0f },
        { "Buses y Master", "Mastering Rock / Indie Punch", "Fuerza en 60 Hz, claridad en 10 kHz y pegada frontal en fase lineal.",
          0.6f, -0.6f, true, 2, 2.6f, 2.0f, true, 4, 3.2f, 0.65f, 2, 0.5f, true, 1, 1.0f, 2, 1.5f, 2, 1.2f, 25.0f, 1, 19500.0f, 0, 1, 2.5f, 0.30f, 0, 2, 100.0f },
        { "Buses y Master", "Paralelo Sutil (New York Style)", "Pensado para mezclar al 35-50% Wet dando peso y brillo extra.",
          1.5f, -1.5f, true, 2, 4.5f, 2.5f, true, 5, 4.5f, 0.70f, 2, 0.0f, true, 1, 1.5f, 2, 2.0f, 3, 2.0f, 30.0f, 1, 20000.0f, 1, 2, 4.0f, 0.35f, 0, 1, 45.0f }
    };
}
