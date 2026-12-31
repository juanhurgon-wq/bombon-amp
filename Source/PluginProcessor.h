#pragma once
#include <JuceHeader.h>
#include "DSP/AmpDSP.h"
#include <atomic>
#include <memory>
#ifdef JH_ENABLE_NAM
#include <NeuralAudio/NeuralModel.h>
#endif

class JHHurtadoProcessor : public juce::AudioProcessor
{
public:
    JHHurtadoProcessor();
    ~JHHurtadoProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // IR de cabina (doble, mezcla proporcional)
    bool loadIRFile(int slot, const juce::File& file);
    juce::String irName[2] { "Cabina de fabrica A", "Cabina de fabrica B" };
    juce::String irPath[2];
    // Captura .nam real (NeuralAudio MIT): una instancia por voz para que
    // el quad sean 4 cadenas independientes tambien con captura.
    bool loadNamFile(const juce::File& file);
    bool loadNamData(const void* data, int size, const juce::String& name);
    bool loadFactoryNam(int index);   // capturas reales de fabrica (GPL-3.0)
    void loadFactoryIRs();            // cabinets reales de fabrica (CC0)
    static const char* factoryNamName(int index);
    static constexpr int numFactoryNam = 7;
    juce::String namPath;
    juce::String namName { "Sin captura" };
    int factoryNamIndex = 0;
    bool namEnvOverride = false; // JH_NAM_PATH (pruebas headless) manda sobre el estado
    std::atomic<float> namInCalDb { 0.0f }, namOutCalDb { 0.0f };
    std::atomic<bool> namLoaded { false };

    // Para la GUI: espectro + afinador + niveles
    static constexpr int fftOrder = 11, fftSize = 1 << fftOrder;
    std::atomic<float> spectrum[fftSize / 2];
    int skinIndex = 0; // 0 Metal negro, 1 Claro, 2 Acero, 3 Burdeos, 4 Precolombino muisca
    std::atomic<float> tunerHz { 0.0f }, inLevel { 0.0f }, outLevel { 0.0f };
    // Prueba Null / Fase: residuo (procesado - seco alineado en latencia
    // y nivel), relacion residuo/procesado, ganancia de ajuste y
    // correlacion L/R de la salida. Los lee la GUI.
    std::atomic<float> nullResidDb { -120.0f }, nullRatioDb { -120.0f },
                       nullGainDb { 0.0f }, nullCorr { 1.0f };
    // Aleatorio inteligente: elige un par IR A/B que encaje (ver .cpp).
    // Devuelve mensaje para la GUI con los nombres elegidos.
    juce::String pickRandomIRPair();
    // Curvas para la GUI: reduccion del suavizador DI (12 bandas) y
    // ganancia dinamica del EQ (6 bandas), en dB.
    std::atomic<float> sootheRed[12] {};
    std::atomic<float> dynGain[6] {};

    struct Preset { const char* name; std::map<juce::String, float> values; };
    static const std::vector<Preset>& factoryPresets();
    void applyPreset(int index);

private:
    // Cadenas paralelas COMPLETAS por voz (quad Sneap): cada guitarra su
    // gate (detector comun), drive, tono, IR A/B alineada y anti-fizz.
    // Delay/reverb compartidos al final en estereo: no embarran ni
    // multiplican el ruido por voz.
    jh::AmpChannel voices[4];
    jh::Delay fxDelayL, fxDelayR;
    jh::Reverb roomL, roomR;          // sala de mezcla (cola corta compartida)
    jh::DynEq dynEq;                  // EQ dinamico post-cabina
    jh::ResonanceSmoother smoother;   // limpieza de resonancias EN LA DI
    jh::Reverb fxReverbL, fxReverbR;
    jh::Params lastVoiceParams[4]; bool voiceParamsInit = false;
    // Blend limpio en paralelo, retardado la latencia del ampli para que
    // sume EN FASE con la distorsion (sin peine).
    std::vector<float> blendBuf; int blendPos = 0, blendDelay = 247;
    jh::Biquad blendHp, blendLp;
    // Reductor multibanda del ruido de la DI, antes de las voces y del
    // blend (el blend antes metia DI cruda con hiss sin pasar por gate).
    jh::Denoiser denoiseL, denoiseR;
    jh::Tuner tuner;
    double currentSampleRate = 48000.0;
    int currentBlockSize = 512;
    std::vector<float> irData[2];       // IR externa cargada (si la hay)
    std::vector<float> irSynthetic[2];  // cabinets internos A/B de fabrica
    juce::CriticalSection irLock;
    bool irDirty = true;
    int lastCabMode = -1;
    void rebuildIRs(int cabMode);
#ifdef JH_ENABLE_NAM
    std::unique_ptr<NeuralAudio::NeuralModel> namModels[4];
#endif
    juce::CriticalSection namLock;
    // Buffers por voz para procesar la captura por bloque (no muestra a muestra)
    std::vector<float> voiceIn[4], voiceAmp[4], keyBuf, monoBuf, inLBuf, inRBuf;
    // Prueba Null: anillo con la entrada seca cruda (antes de Limpiar DI)
    // para restarla alineada en latencia de la salida procesada.
    std::vector<float> dryLBuf, dryRBuf, nullRingL, nullRingR;
    int nullRingPos = 0;
    double nullSxx = 0, nullSxy = 0, nullSyy = 0; // estadisticas suavizadas
    float nullAutoGain = 1.0f;
    float fadeGain = 1.0f, fadeTarget = 1.0f; // rampa anti-click al cambiar ampli/captura
    int lastAmpMode = 0;
    void requestFadeDip();
    // FIFO espectro
    float fftFifo[fftSize] {}; int fftPos = 0; int tunerCounter = 0;
    void pushSpectrum(float x);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JHHurtadoProcessor)
};
