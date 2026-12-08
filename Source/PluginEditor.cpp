#include "PluginProcessor.h"
#include "PluginEditor.h"

void VintageKnobLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                               float sliderPos, const float rotaryStartAngle,
                                               const float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (5.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    auto rx = bounds.getCentreX() - radius;
    auto ry = bounds.getCentreY() - radius;
    auto rw = radius * 2.0f;

    auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

    juce::Path bgArc;
    bgArc.addCentredArc (bounds.getCentreX(), bounds.getCentreY(), radius + 2.0f, radius + 2.0f,
                         0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff232734));
    g.strokePath (bgArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valArc;
    valArc.addCentredArc (bounds.getCentreX(), bounds.getCentreY(), radius + 2.0f, radius + 2.0f,
                          0.0f, rotaryStartAngle, toAngle, true);
    g.setColour (accent);
    g.strokePath (valArc, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::ColourGradient knobGrad (juce::Colour (0xff2c3140), bounds.getCentreX(), ry,
                                   juce::Colour (0xff12151c), bounds.getCentreX(), ry + rw, false);
    g.setGradientFill (knobGrad);
    g.fillEllipse (rx, ry, rw, rw);

    g.setColour (juce::Colour (0xff565e75));
    g.drawEllipse (rx, ry, rw, rw, 1.5f);

    float innerR = radius * 0.68f;
    g.setColour (juce::Colour (0xff1b1f29));
    g.fillEllipse (bounds.getCentreX() - innerR, bounds.getCentreY() - innerR, innerR * 2.0f, innerR * 2.0f);

    juce::Path p;
    auto pointerLength = radius * 0.85f;
    auto pointerThickness = 3.0f;
    p.addRoundedRectangle (-pointerThickness * 0.5f, -radius + 2.0f, pointerThickness, pointerLength * 0.55f, 1.5f);
    p.applyTransform (juce::AffineTransform::rotation (toAngle).translated (bounds.getCentreX(), bounds.getCentreY()));

    g.setColour (juce::Colours::white);
    g.fillPath (p);
}

PultecLilacProAudioProcessorEditor::PultecLilacProAudioProcessorEditor (PultecLilacProAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    boundsConstrainer.setSizeLimits (896, 592, 1680, 1110);
    boundsConstrainer.setFixedAspectRatio (1120.0 / 740.0);
    setResizable (true, true);
    setSize (audioProcessor.savedEditorWidth, audioProcessor.savedEditorHeight);

    resizerCorner = std::make_unique<juce::ResizableCornerComponent> (this, &boundsConstrainer);
    addAndMakeVisible (resizerCorner.get());
    resizerCorner->setAlwaysOnTop (true);

    setWantsKeyboardFocus (true);
    setLookAndFeel (&vintageLNF);

    auto lilacAccent = juce::Colour (0xffb48ead);
    auto blueAccent  = juce::Colour (0xff5e81ac);
    auto goldAccent  = juce::Colour (0xffebcb8b);
    auto cyanAccent  = juce::Colour (0xff88c0d0);

    addAndMakeVisible (bypassBtn);
    bypassAtt = std::make_unique<ButtonAtt> (audioProcessor.apvts, "bypass", bypassBtn);
    registerHelp (&bypassBtn, "BYPASS: Desactiva todo el procesamiento del ecualizador para comparar directamente con la senal original.");

    addAndMakeVisible (presetCategoryBox);
    addAndMakeVisible (presetItemBox);
    addAndMakeVisible (savePresetBtn);
    savePresetBtn.onClick = [this] { promptSaveUserPreset(); };
    populatePresetsMenu();
    registerHelp (&presetCategoryBox, "CATEGORIA DE PRESETS: Filtra ajustes por instrumento (usa la rueda del raton para cambiar rapido).");
    registerHelp (&presetItemBox, "SELECTOR DE PRESET: Carga un ajuste calibrado (puedes recorrerlos con la rueda del raton).");
    registerHelp (&savePresetBtn, "GUARDAR PRESET: Guarda tu configuracion actual como un preset propio en Documentos/Lilac Audio.");

    addAndMakeVisible (resetAllBtn);
    resetAllBtn.onClick = [this]
    {
        audioProcessor.resetAllParameters();
        helpBarLabel.setText ("  RESET: Todos los controles han vuelto a cero (puedes recuperarlo con Ctrl+Z).", juce::dontSendNotification);
    };
    registerHelp (&resetAllBtn, "RESET: Devuelve todas las perillas y selectores a cero de un golpe (se guarda en el historial de Ctrl+Z).");

    addAndMakeVisible (slotABtn);
    addAndMakeVisible (slotBBtn);
    addAndMakeVisible (copyABBtn);
    slotABtn.onClick = [this] { audioProcessor.switchToSlot (0); repaint(); };
    slotBBtn.onClick = [this] { audioProcessor.switchToSlot (1); repaint(); };
    copyABBtn.onClick = [this] { audioProcessor.copyActiveToSlot (1 - audioProcessor.getActiveSlot()); };
    registerHelp (&slotABtn, "MEMORIA A: Activa la configuracion A para comparar dos ecualizaciones distintas al instante.");
    registerHelp (&slotBBtn, "MEMORIA B: Activa la configuracion B para comparar alternativas sin perder tus ajustes.");
    registerHelp (&copyABBtn, "COPIAR A > B: Copia los ajustes actuales a la otra memoria para hacer variaciones rapidas.");

    addAndMakeVisible (undoBtn);
    addAndMakeVisible (redoBtn);
    undoBtn.onClick = [this] { audioProcessor.undoManager.undo(); };
    redoBtn.onClick = [this] { audioProcessor.undoManager.redo(); };
    registerHelp (&undoBtn, "DESHACER (Ctrl+Z): Revierte el ultimo cambio realizado en cualquier perilla o selector.");
    registerHelp (&redoBtn, "REHACER (Ctrl+Y): Vuelve a aplicar un ajuste que acabas de deshacer.");

    addAndMakeVisible (smartTargetBox);
    smartTargetBox.addItemList ({ "Voz", "Bombo / Bajo", "Guitarras", "Mix Bus / Master" }, 1);
    smartTargetBox.setSelectedId (1);
    addAndMakeVisible (smartAssistBtn);
    smartAssistBtn.setColour (juce::TextButton::buttonColourId, lilacAccent.darker (0.2f));
    smartAssistBtn.onClick = [this] { audioProcessor.startSmartAnalysis (smartTargetBox.getSelectedId() - 1); };
    registerHelp (&smartTargetBox, "TIPO DE PISTA (Smart Assist): Indica que instrumento suena para calibrar el analisis espectral.");
    registerHelp (&smartAssistBtn, "SMART ASSIST: Escucha 2,5 segundos de audio, analiza el espectro y ajusta filtros, fase y tono automaticamente.");

    setupCombo (phaseModeBox, { "Fase: Zero Latency", "Fase: Natural (HQ)", "Fase: Lineal (Master)" },
                "MODO DE FASE: Zero Latency (inmediato), Natural Phase (sin deformacion en agudos) o Fase Lineal (cero desfase para buses/master).");
    phaseAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "phaseMode", phaseModeBox);

    setupCombo (stereoModeBox, { "Estereo L/R", "Solo Mid (Centro)", "Solo Side (Lados)", "M/S Split (Graves M / Agudos S)" },
                "ESTEREO / MID-SIDE: Procesa estereo normal, solo centro (Mid), solo lados (Side) o graves en Mid y agudos en Side.");
    stereoAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "stereoMode", stereoModeBox);

    setupCombo (hpfBox, { "HPF: Desactivado", "HPF: 20 Hz", "HPF: 30 Hz", "HPF: 40 Hz", "HPF: 50 Hz", "HPF: 70 Hz", "HPF: 100 Hz" },
                "FILTRO PASO-ALTO (HLF-3C): Corte musical de 12 dB/oct para limpiar subgraves innecesarios antes de entrar a las valvulas.");
    hpfAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "hpfFreq", hpfBox);

    setupCombo (lpfBox, { "LPF: Desactivado", "LPF: 18 kHz", "LPF: 15 kHz", "LPF: 12 kHz", "LPF: 10 kHz", "LPF: 8 kHz" },
                "FILTRO PASO-BAJO (HLF-3C): Corte suave de 12 dB/oct para domar asperezas digitales en los extremos agudos.");
    lpfAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "lpfFreq", lpfBox);

    setupCombo (soloBandBox, { "Escucha: Normal", "Solo: Graves", "Solo: Medios", "Solo: Agudos" },
                "ESCUCHA AISLADA DE BANDA: Permite oir unicamente el efecto aplicado en Graves, Medios o Agudos.");
    soloAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "soloBand", soloBandBox);

    addAndMakeVisible (showPreSpectrumBtn);
    showPreSpectrumBtn.setToggleState (true, juce::dontSendNotification);
    registerHelp (&showPreSpectrumBtn, "ESPECTRO PRE / POST EQ: Muestra la senal original (gris tenue) superpuesta a la senal procesada (cian).");

    setupKnob (inputSlider, inputLabel, "ENTRADA", "GANANCIA DE ENTRADA: Controla el nivel antes de las valvulas para excitar mas calor armonico.", 0.0, goldAccent);
    inputAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "inputGain", inputSlider);

    setupKnob (outputSlider, outputLabel, "SALIDA", "GANANCIA DE SALIDA: Ajusta el volumen final despues de todo el procesamiento.", 0.0, goldAccent);
    outputAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "outputGain", outputSlider);

    setupCombo (analogModeBox, { "Circuito: Clean Master", "Circuito: Vintage Tube", "Circuito: Hot Iron" },
                "CIRCUITO ANALOGICO: Clean Master (transparente), Vintage Tube (valvula calida) o Hot Iron (saturacion de transformador en graves).");
    analogModeAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "analogMode", analogModeBox);

    setupKnob (tubeDriveSlider, tubeDriveLabel, "DRIVE", "SATURACION ANALOGICA: Cantidad de color armonico de valvula o nucleo de transformador.", 2.0, lilacAccent);
    tubeAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "tubeDrive", tubeDriveSlider);

    setupKnob (mixSlider, mixLabel, "MEZCLA", "MEZCLA PARALELA (Dry/Wet): Combina la senal original con la procesada (0% seca, 100% procesada).", 100.0, cyanAccent);
    mixAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "mix", mixSlider);

    setupKnob (toleranceSlider, toleranceLabel, "TOL L/R", "TOLERANCIA ANALOGICA L/R: Simula micro-diferencias reales entre canal L y R para mayor anchura.", 0.35, cyanAccent);
    tolAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "analogTolerance", toleranceSlider);

    addAndMakeVisible (gainMatchBtn);
    gainMatchAtt = std::make_unique<ButtonAtt> (audioProcessor.apvts, "gainMatch", gainMatchBtn);
    registerHelp (&gainMatchBtn, "AUTO GAIN MATCH: Iguala automaticamente el volumen percibido de salida con el de entrada.");

    addAndMakeVisible (lockOutputBtn);
    registerHelp (&lockOutputBtn, "BLOQUEAR OUT/MIX: Mantiene fijos Entrada, Salida, Gain Match y Mezcla al cambiar de preset.");

    setupCombo (oversamplingBox, { "OS: Off (1x)", "OS: 2x HQ", "OS: 4x Ultra", "OS: 8x Master" },
                "OVERSAMPLING (hasta 8x): Aumenta la resolucion interna para eliminar aliasing en saturacion y agudos extremos.");
    osAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "oversampling", oversamplingBox);

    setupCombo (headroomBox, { "Cal: -18 dBFS", "Cal: -14 dBFS", "Cal: -12 dBFS" },
                "CALIBRACION HEADROOM: Define a que nivel dBFS empieza a saturar con fuerza la etapa analogica.");
    headroomAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "headroom", headroomBox);

    setupCombo (lowFreqBox, { "20 Hz", "30 Hz", "60 Hz", "100 Hz" },
                "FRECUENCIA DE GRAVES (CPS): Selecciona la frecuencia grave central para el realce y atenuacion simultanea.");
    lowFreqAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "lowFreq", lowFreqBox);

    setupKnob (lowBoostSlider, lowBoostLabel, "REALCE GRAVES",
               "REALCE DE GRAVES (Low Boost): Empuja subgraves y cuerpo. Usado junto a Atenuacion crea el 'truco Pultec'.", 0.0, blueAccent);
    lowBoostAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "lowBoost", lowBoostSlider);

    setupKnob (lowAttenSlider, lowAttenLabel, "ATEN. GRAVES",
               "ATENUACION DE GRAVES (Low Atten): Recorta ligeramente por encima de la frecuencia elegida, limpiando 200-300 Hz.", 0.0, blueAccent);
    lowAttenAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "lowAtten", lowAttenSlider);

    setupCombo (highFreqBox, { "3 kHz", "4 kHz", "5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz" },
                "FRECUENCIA REALCE AGUDOS (KCS): Elige la frecuencia de campana ancha para dar brillo o aire sedoso.");
    highFreqAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "highFreq", highFreqBox);

    setupKnob (highBoostSlider, highBoostLabel, "REALCE AGUDOS",
               "REALCE DE AGUDOS (High Boost): Anade brillo musical y aire sedoso sin sonar metalico ni estridente.", 0.0, lilacAccent);
    highBoostAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "highBoost", highBoostSlider);

    setupKnob (highBandwidthSlider, highBandwidthLabel, "ANCHO BANDA",
               "ANCHO DE BANDA (Bandwidth): Controla la amplitud de campana de agudos (Izquierda = mas enfocado, Derecha = muy abierta).", 0.5, lilacAccent);
    highBwAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "highBandwidth", highBandwidthSlider);

    setupCombo (highAttenSelBox, { "Aten: 5 kHz", "Aten: 10 kHz", "Aten: 20 kHz" },
                "SELECTOR ATENUACION AGUDOS: Elige el punto de corte del filtro suave de atenuacion en agudos.");
    highAttenSelAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "highAttenSel", highAttenSelBox);

    setupKnob (highAttenSlider, highAttenLabel, "ATEN. AGUDOS",
               "ATENUACION DE AGUDOS (High Atten): Suaviza agudos asperos o excesivos en el extremo superior.", 0.0, lilacAccent);
    highAttenAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "highAtten", highAttenSlider);

    addAndMakeVisible (meqActiveBtn);
    meqActiveAtt = std::make_unique<ButtonAtt> (audioProcessor.apvts, "meqActive", meqActiveBtn);
    registerHelp (&meqActiveBtn, "ACTIVAR MEDIOS MEQ-5: Enciende el modulo clasico de medios Pultec MEQ-5 (dos realces y un recorte central).");

    setupCombo (meqLowFreqBox, { "200 Hz", "300 Hz", "500 Hz", "700 Hz", "1 kHz" },
                "FREC. REALCE MEDIO-GRAVE: Selecciona la frecuencia para dar calidez y cuerpo en medios-graves.");
    meqLowFreqAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "meqLowPeakFreq", meqLowFreqBox);
    setupKnob (meqLowSlider, meqLowLabel, "MEDIO-GRAVE +",
               "REALCE MEDIO-GRAVE (Low Mid Peak): Da cuerpo y calidez a guitarras, cajas o voces finas.", 0.0, goldAccent);
    meqLowAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "meqLowPeak", meqLowSlider);

    setupCombo (meqDipFreqBox, { "200 Hz", "300 Hz", "500 Hz", "700 Hz", "1 kHz", "1.5 kHz", "2 kHz", "3 kHz", "4 kHz", "5 kHz", "7 kHz" },
                "FREC. RECORTE MEDIOS: Selecciona la frecuencia donde limpiar sonido acartonado, nasal o dureza.");
    meqDipFreqAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "meqDipFreq", meqDipFreqBox);
    setupKnob (meqDipSlider, meqDipLabel, "RECORTE MEDIOS",
               "RECORTE DE MEDIOS (Mid Dip): Atenua frecuencias molestas o acartonadas en el centro de la mezcla.", 0.0, goldAccent);
    meqDipAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "meqDip", meqDipSlider);

    setupCombo (meqHighFreqBox, { "1.5 kHz", "2 kHz", "3 kHz", "4 kHz", "5 kHz" },
                "FREC. PRESENCIA MEDIO-ALTA: Selecciona la frecuencia para acercar voces, solos o ataque de percusion.");
    meqHighFreqAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "meqHighPeakFreq", meqHighFreqBox);
    setupKnob (meqHighSlider, meqHighLabel, "MEDIO-ALTO +",
               "REALCE MEDIO-ALTO (High Mid Peak): Anade definicion y presencia frontal en medios-altos.", 0.0, goldAccent);
    meqHighAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "meqHighPeak", meqHighSlider);

    addAndMakeVisible (helpBarLabel);
    helpBarLabel.setText ("  Pasa el cursor sobre cualquier control (usa la rueda del raton). Ctrl+Z Deshacer | Doble clic Resetea | Shift+arrastrar Ajuste fino.",
                          juce::dontSendNotification);
    helpBarLabel.setColour (juce::Label::backgroundColourId, juce::Colour (0xff10131b));
    helpBarLabel.setColour (juce::Label::textColourId, juce::Colour (0xffd8dee9));
    helpBarLabel.setJustificationType (juce::Justification::centredLeft);

    addMouseListener (this, true);
    startTimerHz (25);
}

PultecLilacProAudioProcessorEditor::~PultecLilacProAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

bool PultecLilacProAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress ('z', juce::ModifierKeys::ctrlModifier, 0))
    {
        audioProcessor.undoManager.undo();
        helpBarLabel.setText ("  DESHACER (Ctrl+Z): Ultimo cambio deshecho.", juce::dontSendNotification);
        return true;
    }
    if (key == juce::KeyPress ('y', juce::ModifierKeys::ctrlModifier, 0)
        || key == juce::KeyPress ('z', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0))
    {
        audioProcessor.undoManager.redo();
        helpBarLabel.setText ("  REHACER (Ctrl+Y): Cambio vuelto a aplicar.", juce::dontSendNotification);
        return true;
    }
    return false;
}

void PultecLilacProAudioProcessorEditor::mouseWheelMove (const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    if (std::abs (wheel.deltaY) < 0.001f) return;

    auto* comp = event.eventComponent;
    while (comp != nullptr)
    {
        if (auto* combo = dynamic_cast<juce::ComboBox*> (comp))
        {
            int num = combo->getNumItems();
            if (num > 0)
            {
                int cur = combo->getSelectedItemIndex();
                int next = juce::jlimit (0, num - 1, cur + (wheel.deltaY > 0 ? -1 : 1));
                combo->setSelectedItemIndex (next, juce::sendNotification);
                updateHelpBarForComponent (combo);
            }
            return;
        }
        if (auto* slider = dynamic_cast<juce::Slider*> (comp))
        {
            double step = (slider->getMaximum() - slider->getMinimum()) * (event.mods.isShiftDown() ? 0.005 : 0.025);
            double newVal = slider->getValue() + (wheel.deltaY > 0 ? step : -step);
            slider->setValue (juce::jlimit (slider->getMinimum(), slider->getMaximum(), newVal), juce::sendNotification);
            updateHelpBarForComponent (slider);
            return;
        }
        comp = comp->getParentComponent();
    }
}

void PultecLilacProAudioProcessorEditor::mouseDown (const juce::MouseEvent& event)
{
    auto rel = event.getEventRelativeTo (this);
    float sx = (float) getWidth() / 1120.0f;
    float sy = (float) getHeight() / 740.0f;
    juce::Rectangle<int> meterZone (juce::roundToInt (890 * sx), juce::roundToInt (530 * sy),
                                    juce::roundToInt (205 * sx), juce::roundToInt (165 * sy));
    if (meterZone.contains (rel.getPosition()))
    {
        audioProcessor.resetPeakHold();
        helpBarLabel.setText ("  MEDIDORES: Indicadores de pico maximo y saturacion (Clip) reiniciados.", juce::dontSendNotification);
    }
}

void PultecLilacProAudioProcessorEditor::setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& name,
                                                   const juce::String& helpText, double defaultVal, juce::Colour accent)
{
    addAndMakeVisible (slider);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 17);
    slider.setDoubleClickReturnValue (true, defaultVal);
    slider.setScrollWheelEnabled (true);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffeceff4));
    slider.onValueChange = [this, &slider]
    {
        if (hoveredComponent == &slider)
            updateHelpBarForComponent (&slider);
    };

    addAndMakeVisible (label);
    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, juce::Colour (0xffd8dee9));

    registerHelp (&slider, helpText);
    registerHelp (&label, helpText);
}

void PultecLilacProAudioProcessorEditor::setupCombo (juce::ComboBox& box, const juce::StringArray& items, const juce::String& helpText)
{
    addAndMakeVisible (box);
    box.addItemList (items, 1);
    box.setSelectedId (1, juce::dontSendNotification);
    registerHelp (&box, helpText);
}

void PultecLilacProAudioProcessorEditor::registerHelp (juce::Component* comp, const juce::String& text)
{
    helpTexts[comp] = text;
}

juce::String PultecLilacProAudioProcessorEditor::getLiveValueReadout (juce::Component* comp) const
{
    if (comp == &lowBoostSlider || comp == &lowBoostLabel)
        return " [Valor real: +" + juce::String (lowBoostSlider.getValue() * 1.35, 1) + " dB en " + lowFreqBox.getText() + "]";
    if (comp == &lowAttenSlider || comp == &lowAttenLabel)
        return " [Valor real: -" + juce::String (lowAttenSlider.getValue() * 1.65, 1) + " dB sobre " + lowFreqBox.getText() + "]";
    if (comp == &highBoostSlider || comp == &highBoostLabel)
        return " [Valor real: +" + juce::String (highBoostSlider.getValue() * 1.60, 1) + " dB en " + highFreqBox.getText() + "]";
    if (comp == &highAttenSlider || comp == &highAttenLabel)
        return " [Valor real: -" + juce::String (highAttenSlider.getValue() * 1.50, 1) + " dB (" + highAttenSelBox.getText() + ")]";
    if (comp == &meqLowSlider || comp == &meqLowLabel)
        return " [Valor real: +" + juce::String (meqLowSlider.getValue() * 1.00, 1) + " dB en " + meqLowFreqBox.getText() + "]";
    if (comp == &meqDipSlider || comp == &meqDipLabel)
        return " [Valor real: -" + juce::String (meqDipSlider.getValue() * 1.10, 1) + " dB en " + meqDipFreqBox.getText() + "]";
    if (comp == &meqHighSlider || comp == &meqHighLabel)
        return " [Valor real: +" + juce::String (meqHighSlider.getValue() * 1.00, 1) + " dB en " + meqHighFreqBox.getText() + "]";
    if (comp == &inputSlider || comp == &inputLabel)
        return " [Ganancia: " + juce::String (inputSlider.getValue(), 1) + " dB]";
    if (comp == &outputSlider || comp == &outputLabel)
        return " [Salida: " + juce::String (outputSlider.getValue(), 1) + " dB]";
    if (comp == &tubeDriveSlider || comp == &tubeDriveLabel)
        return " [Drive: " + juce::String (tubeDriveSlider.getValue() * 10.0, 0) + "%]";
    if (comp == &mixSlider || comp == &mixLabel)
        return " [Mezcla: " + juce::String (mixSlider.getValue(), 0) + "% Wet]";
    return {};
}

void PultecLilacProAudioProcessorEditor::updateHelpBarForComponent (juce::Component* comp)
{
    auto* cur = comp;
    while (cur != nullptr)
    {
        auto it = helpTexts.find (cur);
        if (it != helpTexts.end())
        {
            hoveredComponent = cur;
            helpBarLabel.setText ("  " + it->second + getLiveValueReadout (cur), juce::dontSendNotification);
            return;
        }
        cur = cur->getParentComponent();
    }
}

void PultecLilacProAudioProcessorEditor::mouseMove (const juce::MouseEvent& event)
{
    updateHelpBarForComponent (event.eventComponent);
}

void PultecLilacProAudioProcessorEditor::mouseEnter (const juce::MouseEvent& event)
{
    updateHelpBarForComponent (event.eventComponent);
}

std::vector<juce::String> PultecLilacProAudioProcessorEditor::getLockedParameterIDs() const
{
    std::vector<juce::String> locks;
    if (lockOutputBtn.getToggleState())
    {
        locks.push_back ("inputGain");
        locks.push_back ("outputGain");
        locks.push_back ("gainMatch");
        locks.push_back ("mix");
    }
    return locks;
}

void PultecLilacProAudioProcessorEditor::promptSaveUserPreset()
{
    auto* dialog = new juce::AlertWindow ("Guardar Preset de Usuario",
                                          "Escribe un nombre para guardar tu ajuste actual en Mis Presets:",
                                          juce::MessageBoxIconType::NoIcon);
    dialog->addTextEditor ("presetName", "Mi Ajuste Pultec", "Nombre:");
    dialog->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    dialog->enterModalState (true, juce::ModalCallbackFunction::create ([this, dialog] (int result)
    {
        if (result == 1)
        {
            auto name = dialog->getTextEditorContents ("presetName");
            if (audioProcessor.saveUserPreset (name))
            {
                populatePresetsMenu();
                presetCategoryBox.setText ("Mis Presets", juce::sendNotificationSync);
                presetItemBox.setText (name, juce::dontSendNotification);
                helpBarLabel.setText ("  PRESET GUARDADO: '" + name + "' anadido a la categoria Mis Presets.", juce::dontSendNotification);
            }
        }
        delete dialog;
    }));
}

void PultecLilacProAudioProcessorEditor::populatePresetsMenu()
{
    const auto& all = audioProcessor.getPresets();
    juce::StringArray categories;
    for (const auto& p : all)
        categories.addIfNotAlreadyThere (p.category);
    categories.add ("Mis Presets");

    presetCategoryBox.clear (juce::dontSendNotification);
    presetCategoryBox.addItemList (categories, 1);
    presetCategoryBox.setSelectedId (1, juce::dontSendNotification);

    auto refreshItems = [this]
    {
        presetItemBox.clear (juce::dontSendNotification);
        juce::String selectedCat = presetCategoryBox.getText();

        if (selectedCat == "Mis Presets")
        {
            cachedUserFiles = audioProcessor.getUserPresetFiles();
            for (int i = 0; i < cachedUserFiles.size(); ++i)
                presetItemBox.addItem (cachedUserFiles[i].getFileNameWithoutExtension(), 1000 + i);
        }
        else
        {
            const auto& list = audioProcessor.getPresets();
            for (int i = 0; i < (int) list.size(); ++i)
            {
                if (list[i].category == selectedCat)
                    presetItemBox.addItem (list[i].name, i + 1);
            }
        }

        if (presetItemBox.getNumItems() > 0)
            presetItemBox.setSelectedItemIndex (0, juce::dontSendNotification);
    };

    presetCategoryBox.onChange = refreshItems;
    presetItemBox.onChange = [this]
    {
        int id = presetItemBox.getSelectedId();
        auto locks = getLockedParameterIDs();

        if (id >= 1000)
        {
            int fileIdx = id - 1000;
            if (fileIdx >= 0 && fileIdx < cachedUserFiles.size())
            {
                audioProcessor.loadUserPreset (cachedUserFiles[fileIdx], locks);
                helpBarLabel.setText ("  PRESET DE USUARIO cargado: " + cachedUserFiles[fileIdx].getFileNameWithoutExtension(), juce::dontSendNotification);
            }
        }
        else if (id >= 1)
        {
            int presetIdx = id - 1;
            audioProcessor.loadFactoryPreset (presetIdx, locks);
            const auto& p = audioProcessor.getPresets()[presetIdx];
            helpBarLabel.setText ("  PRESET [" + p.category + " - " + p.name + "]: " + p.description, juce::dontSendNotification);
        }
    };

    refreshItems();
}

void PultecLilacProAudioProcessorEditor::timerCallback()
{
    currentInDb = audioProcessor.getInputLevelDb();
    currentOutDb = audioProcessor.getOutputLevelDb();
    currentInPeakDb = audioProcessor.getInputPeakHoldDb();
    currentOutPeakDb = audioProcessor.getOutputPeakHoldDb();
    currentInLufs = audioProcessor.getInputLoudnessLufs();
    currentOutLufs = audioProcessor.getOutputLoudnessLufs();
    inClipped = audioProcessor.hasInputClipped();
    outClipped = audioProcessor.hasOutputClipped();

    if (audioProcessor.isAnalyzing())
    {
        int pct = (int) (audioProcessor.getAnalysisProgress() * 100.0f);
        smartAssistBtn.setButtonText ("ANALIZANDO " + juce::String (pct) + "%");
    }
    else
    {
        smartAssistBtn.setButtonText ("SMART ASSIST");
    }

    repaint();
}

void PultecLilacProAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float scaleX = (float) getWidth() / 1120.0f;
    const float scaleY = (float) getHeight() / 740.0f;
    juce::Graphics::ScopedSaveState stateGuard (g);
    g.addTransform (juce::AffineTransform::scale (scaleX, scaleY));

    juce::ColourGradient bg (juce::Colour (0xff191e29), 0.0f, 0.0f,
                             juce::Colour (0xff11141c), 0.0f, 740.0f, false);
    g.setGradientFill (bg);
    g.fillRect (0, 0, 1120, 740);

    g.setColour (juce::Colour (0xff0f1219));
    g.fillRect (0, 0, 1120, 44);

    g.setColour (juce::Colour (0xffb48ead));
    g.setFont (juce::FontOptions (18.5f, juce::Font::bold));
    g.drawText ("PULTEC-1A LILAC PRO", 14, 6, 225, 32, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff151923));
    g.fillRect (0, 44, 1120, 38);

    juce::Rectangle<float> curveArea (14.0f, 90.0f, 856.0f, 128.0f);
    g.setColour (juce::Colour (0xff10131b));
    g.fillRoundedRectangle (curveArea, 8.0f);
    g.setColour (juce::Colour (0xff3b4252));
    g.drawRoundedRectangle (curveArea, 8.0f, 1.2f);

    g.setColour (juce::Colour (0xff232836));
    float zeroY = curveArea.getCentreY();
    g.drawLine (curveArea.getX() + 6, zeroY, curveArea.getRight() - 6, zeroY, 1.0f);
    g.drawLine (curveArea.getX() + 6, zeroY - 30.0f, curveArea.getRight() - 6, zeroY - 30.0f, 0.7f);
    g.drawLine (curveArea.getX() + 6, zeroY + 30.0f, curveArea.getRight() - 6, zeroY + 30.0f, 0.7f);

    const float gridFreqs[] = { 30.0f, 60.0f, 100.0f, 250.0f, 500.0f, 1000.0f, 2500.0f, 5000.0f, 10000.0f, 16000.0f };
    const char* gridLabels[] = { "30", "60", "100", "250", "500", "1k", "2.5k", "5k", "10k", "16k" };
    g.setFont (juce::FontOptions (9.5f));
    for (int i = 0; i < 10; ++i)
    {
        float normX = std::log10 (gridFreqs[i] / 20.0f) / 3.0f;
        float gx = curveArea.getX() + 8.0f + normX * (curveArea.getWidth() - 16.0f);
        g.setColour (juce::Colour (0xff232836));
        g.drawLine (gx, curveArea.getY() + 4, gx, curveArea.getBottom() - 14, 0.8f);
        g.setColour (juce::Colour (0xff6c768f));
        g.drawText (gridLabels[i], (int) gx - 16, (int) curveArea.getBottom() - 14, 32, 12, juce::Justification::centred);
    }

    std::array<float, 64> preSpec {}, postSpec {};
    audioProcessor.getSpectrumData (preSpec, postSpec);

    if (showPreSpectrumBtn.getToggleState())
    {
        juce::Path prePath;
        prePath.startNewSubPath (curveArea.getX() + 6, curveArea.getBottom() - 14);
        for (int b = 0; b < 64; ++b)
        {
            float sx = curveArea.getX() + 6.0f + ((float) b / 63.0f) * (curveArea.getWidth() - 12.0f);
            float normDb = juce::jlimit (0.0f, 1.0f, (preSpec[b] + 75.0f) / 75.0f);
            float sy = (curveArea.getBottom() - 14.0f) - normDb * (curveArea.getHeight() - 22.0f);
            prePath.lineTo (sx, sy);
        }
        prePath.lineTo (curveArea.getRight() - 6, curveArea.getBottom() - 14);
        prePath.closeSubPath();
        g.setColour (juce::Colour (0xffd8dee9).withAlpha (0.09f));
        g.fillPath (prePath);
    }

    juce::Path postPath;
    postPath.startNewSubPath (curveArea.getX() + 6, curveArea.getBottom() - 14);
    for (int b = 0; b < 64; ++b)
    {
        float sx = curveArea.getX() + 6.0f + ((float) b / 63.0f) * (curveArea.getWidth() - 12.0f);
        float normDb = juce::jlimit (0.0f, 1.0f, (postSpec[b] + 75.0f) / 75.0f);
        float sy = (curveArea.getBottom() - 14.0f) - normDb * (curveArea.getHeight() - 22.0f);
        postPath.lineTo (sx, sy);
    }
    postPath.lineTo (curveArea.getRight() - 6, curveArea.getBottom() - 14);
    postPath.closeSubPath();
    g.setColour (juce::Colour (0xff88c0d0).withAlpha (0.16f));
    g.fillPath (postPath);

    std::vector<float> freqs, mags;
    audioProcessor.getMagnitudeResponseCurve (freqs, mags);
    if (! freqs.empty())
    {
        juce::Path eqPath;
        for (size_t i = 0; i < freqs.size(); ++i)
        {
            float normX = (float) i / (float) (freqs.size() - 1);
            float px = curveArea.getX() + 6.0f + normX * (curveArea.getWidth() - 12.0f);
            float clampedDb = juce::jlimit (-18.0f, 18.0f, mags[i]);
            float py = zeroY - (clampedDb / 18.0f) * (curveArea.getHeight() * 0.42f);
            if (i == 0) eqPath.startNewSubPath (px, py);
            else eqPath.lineTo (px, py);
        }
        g.setColour (juce::Colour (0xffb48ead));
        g.strokePath (eqPath, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    auto drawPanel = [&] (juce::Rectangle<int> area, const juce::String& title, juce::Colour borderCol)
    {
        g.setColour (juce::Colour (0xff1c212e));
        g.fillRoundedRectangle (area.toFloat(), 8.0f);
        g.setColour (borderCol.withAlpha (0.55f));
        g.drawRoundedRectangle (area.toFloat(), 8.0f, 1.5f);

        g.setColour (borderCol);
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.drawText (title, area.getX() + 12, area.getY() + 6, area.getWidth() - 24, 20, juce::Justification::centredLeft);
    };

    drawPanel ({ 14, 228, 360, 246 }, "EQP-1A GRAVES (CPS)", juce::Colour (0xff5e81ac));
    drawPanel ({ 386, 228, 484, 246 }, "EQP-1A AGUDOS (KCS)", juce::Colour (0xffb48ead));
    drawPanel ({ 14, 484, 856, 214 }, "MEQ-5 ECUALIZADOR DE MEDIOS", juce::Colour (0xff88c0d0));
    drawPanel ({ 882, 90, 224, 608 }, "NIVELES, VALVULAS Y MASTER", juce::Colour (0xffebcb8b));

    slotABtn.setColour (juce::TextButton::buttonColourId,
                        audioProcessor.getActiveSlot() == 0 ? juce::Colour (0xff5e81ac) : juce::Colour (0xff2c3242));
    slotBBtn.setColour (juce::TextButton::buttonColourId,
                        audioProcessor.getActiveSlot() == 1 ? juce::Colour (0xff5e81ac) : juce::Colour (0xff2c3242));

    auto drawMeter = [&] (int x, int y, int w, int h, float db, float peakDb, bool clipped, const juce::String& tag)
    {
        g.setColour (clipped ? juce::Colours::red : juce::Colour (0xff252a38));
        g.fillRoundedRectangle ((float) x, (float) (y - 10), (float) w, 7.0f, 2.0f);

        g.setColour (juce::Colour (0xff10131a));
        g.fillRoundedRectangle ((float) x, (float) y, (float) w, (float) h, 3.0f);

        float norm = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        int fillH = (int) (h * norm);
        juce::Colour mCol = (db > -1.0f) ? juce::Colours::red : (db > -12.0f ? juce::Colour (0xffebcb8b) : juce::Colour (0xffa3be8c));
        g.setColour (mCol);
        g.fillRoundedRectangle ((float) x + 2, (float) (y + h - fillH), (float) w - 4, (float) fillH, 2.0f);

        float peakNorm = juce::jlimit (0.0f, 1.0f, (peakDb + 60.0f) / 60.0f);
        int peakY = y + h - (int) (h * peakNorm);
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.drawLine ((float) x + 1, (float) peakY, (float) (x + w - 1), (float) peakY, 1.5f);

        g.setColour (juce::Colours::lightgrey);
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.drawText (tag, x - 4, y + h + 2, w + 8, 14, juce::Justification::centred);
    };

    drawMeter (902, 556, 16, 116, currentInDb, currentInPeakDb, inClipped, "IN");
    drawMeter (1068, 556, 16, 116, currentOutDb, currentOutPeakDb, outClipped, "OUT");

    float deltaLufs = currentOutLufs - currentInLufs;
    juce::String inLufsStr  = (currentInLufs < -55.0f)  ? "--.-" : juce::String (currentInLufs, 1);
    juce::String outLufsStr = (currentOutLufs < -55.0f) ? "--.-" : juce::String (currentOutLufs, 1);
    juce::String deltaStr   = (currentInLufs < -55.0f)  ? "0.0"  : ((deltaLufs >= 0.0f ? "+" : "") + juce::String (deltaLufs, 1));

    g.setColour (juce::Colour (0xffeceff4));
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("LUFS In:  " + inLufsStr,  924, 552, 138, 16, juce::Justification::centred);
    g.drawText ("LUFS Out: " + outLufsStr, 924, 569, 138, 16, juce::Justification::centred);

    g.setColour (juce::Colour (0xffebcb8b));
    g.drawText ("Delta: " + deltaStr + " LU", 924, 587, 138, 16, juce::Justification::centred);

    g.setColour (juce::Colour (0xffa3be8c));
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    float gmDb = audioProcessor.getGainMatchCompensationDb();
    g.drawText ("Comp GM: " + juce::String (gmDb, 1) + " dB", 924, 608, 138, 16, juce::Justification::centred);

    int lat = audioProcessor.getLatencySamples();
    g.setColour (juce::Colour (0xff81a1c1));
    g.setFont (juce::FontOptions (10.0f));
    g.drawText ("Latencia: " + juce::String (lat) + " smp", 924, 626, 138, 16, juce::Justification::centred);

    g.setColour (juce::Colour (0xff6c768f));
    g.setFont (juce::FontOptions (9.5f));
    g.drawText ("Clic: Reset Picos", 924, 646, 138, 15, juce::Justification::centred);
}

void PultecLilacProAudioProcessorEditor::resized()
{
    const int baseW = 1120;
    const int baseH = 740;
    const float sx = (float) getWidth() / (float) baseW;
    const float sy = (float) getHeight() / (float) baseH;

    audioProcessor.savedEditorWidth = getWidth();
    audioProcessor.savedEditorHeight = getHeight();

    auto setScaledBounds = [sx, sy] (juce::Component& c, int x, int y, int w, int h)
    {
        c.setBounds (juce::roundToInt (x * sx),
                     juce::roundToInt (y * sy),
                     juce::jmax (1, juce::roundToInt (w * sx)),
                     juce::jmax (1, juce::roundToInt (h * sy)));
    };

    setScaledBounds (bypassBtn, 232, 8, 72, 26);
    setScaledBounds (presetCategoryBox, 308, 8, 116, 26);
    setScaledBounds (presetItemBox, 428, 8, 152, 26);
    setScaledBounds (savePresetBtn, 584, 8, 56, 26);
    setScaledBounds (resetAllBtn, 644, 8, 46, 26);
    setScaledBounds (slotABtn, 696, 8, 26, 26);
    setScaledBounds (slotBBtn, 725, 8, 26, 26);
    setScaledBounds (copyABBtn, 754, 8, 44, 26);
    setScaledBounds (undoBtn, 804, 8, 58, 26);
    setScaledBounds (redoBtn, 865, 8, 56, 26);
    setScaledBounds (smartTargetBox, 926, 8, 92, 26);
    setScaledBounds (smartAssistBtn, 1022, 8, 86, 26);

    setScaledBounds (phaseModeBox, 14, 50, 195, 26);
    setScaledBounds (stereoModeBox, 217, 50, 210, 26);
    setScaledBounds (hpfBox, 435, 50, 175, 26);
    setScaledBounds (lpfBox, 618, 50, 175, 26);
    setScaledBounds (soloBandBox, 801, 50, 155, 26);
    setScaledBounds (showPreSpectrumBtn, 964, 50, 142, 26);

    setScaledBounds (lowFreqBox, 134, 256, 120, 26);
    setScaledBounds (lowBoostLabel, 36, 290, 140, 18);
    setScaledBounds (lowBoostSlider, 36, 308, 140, 148);
    setScaledBounds (lowAttenLabel, 212, 290, 140, 18);
    setScaledBounds (lowAttenSlider, 212, 308, 140, 148);

    setScaledBounds (highFreqBox, 466, 256, 125, 26);
    setScaledBounds (highAttenSelBox, 718, 256, 125, 26);

    setScaledBounds (highBoostLabel, 404, 290, 140, 18);
    setScaledBounds (highBoostSlider, 404, 308, 140, 148);

    setScaledBounds (highBandwidthLabel, 558, 290, 140, 18);
    setScaledBounds (highBandwidthSlider, 558, 308, 140, 148);

    setScaledBounds (highAttenLabel, 712, 290, 140, 18);
    setScaledBounds (highAttenSlider, 712, 308, 140, 148);

    setScaledBounds (meqActiveBtn, 704, 490, 152, 24);

    setScaledBounds (meqLowFreqBox, 105, 514, 125, 24);
    setScaledBounds (meqLowLabel, 100, 540, 135, 16);
    setScaledBounds (meqLowSlider, 100, 556, 135, 132);

    setScaledBounds (meqDipFreqBox, 380, 514, 125, 24);
    setScaledBounds (meqDipLabel, 375, 540, 135, 16);
    setScaledBounds (meqDipSlider, 375, 556, 135, 132);

    setScaledBounds (meqHighFreqBox, 655, 514, 125, 24);
    setScaledBounds (meqHighLabel, 650, 540, 135, 16);
    setScaledBounds (meqHighSlider, 650, 556, 135, 132);

    setScaledBounds (inputLabel, 896, 118, 92, 16);
    setScaledBounds (inputSlider, 896, 134, 92, 98);

    setScaledBounds (outputLabel, 1000, 118, 92, 16);
    setScaledBounds (outputSlider, 1000, 134, 92, 98);

    setScaledBounds (analogModeBox, 896, 240, 196, 25);

    setScaledBounds (tubeDriveLabel, 896, 272, 92, 16);
    setScaledBounds (tubeDriveSlider, 896, 288, 92, 98);

    setScaledBounds (mixLabel, 1000, 272, 92, 16);
    setScaledBounds (mixSlider, 1000, 288, 92, 98);

    setScaledBounds (toleranceLabel, 896, 396, 92, 16);
    setScaledBounds (toleranceSlider, 896, 412, 92, 94);

    setScaledBounds (gainMatchBtn, 992, 404, 106, 24);
    setScaledBounds (lockOutputBtn, 992, 432, 106, 24);
    setScaledBounds (oversamplingBox, 992, 460, 106, 25);
    setScaledBounds (headroomBox, 992, 490, 106, 25);

    int barH = juce::jmax (24, juce::roundToInt (30 * sy));
    helpBarLabel.setBounds (0, getHeight() - barH, getWidth(), barH);
    if (resizerCorner != nullptr)
    {
        int cornerSize = juce::jmax (14, juce::roundToInt (18 * juce::jmin (sx, sy)));
        resizerCorner->setBounds (getWidth() - cornerSize, getHeight() - cornerSize, cornerSize, cornerSize);
    }
}
