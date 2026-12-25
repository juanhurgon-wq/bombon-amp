#pragma once
#include <JuceHeader.h>
#include "DSP/AmpDSP.h"
#include <atomic>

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
    void loadIRFile(int slot, const juce::File& file);
    juce::String irName[2] { "Cabina de fabrica A", "Cabina de fabrica B" };
    juce::String irPath[2];
    juce::String namPath; // captura Tone3000 elegida; motor .nam en siguiente paso

    // Para la GUI: espectro + afinador + niveles
    static constexpr int fftOrder = 11, fftSize = 1 << fftOrder;
    std::atomic<float> spectrum[fftSize / 2];
    int skinIndex = 0; // 0 Grafito, 1 Claro, 2 Acero, 3 Burdeos
    std::atomic<float> tunerHz { 0.0f }, inLevel { 0.0f }, outLevel { 0.0f };

    struct Preset { const char* name; std::map<juce::String, float> values; };
    static const std::vector<Preset>& factoryPresets();
    void applyPreset(int index);

private:
    jh::AmpChannel ampL, ampR;
    jh::Tuner tuner;
    double currentSampleRate = 48000.0;
    std::vector<float> irData[2];
    juce::CriticalSection irLock;
    bool irDirty = true;
    void rebuildIRs();
    // FIFO espectro
    float fftFifo[fftSize] {}; int fftPos = 0; int tunerCounter = 0;
    void pushSpectrum(float x);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JHHurtadoProcessor)
};
