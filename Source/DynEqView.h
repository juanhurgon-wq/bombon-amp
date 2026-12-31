#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// Ventana EQ dinamico propio (estilo Pro-Q, sin marca ajena) + curva de
// reduccion del suavizador de resonancias de la DI.
// Curva arrastrable: 6 nodos (frecuencia x ganancia), rueda = Q,
// clic selecciona banda y abajo se ajusta tipo/umbral/rango dinamico.
// Analizador de espectro detras de la curva (el que ya calcula el plugin).
class DynEqView : public juce::Component, private juce::Timer
{
public:
    explicit DynEqView(JHHurtadoProcessor& p);
    void paint(juce::Graphics&) override;
    void resized() override;
    std::function<void()> onClose;
private:
    void timerCallback() override { repaint(); }
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&,
                        const juce::MouseWheelDetails&) override;
    float getParam(const juce::String& id) const;
    void setParam(const juce::String& id, float v);
    juce::Rectangle<float> plotArea() const;
    float freqToX(float f) const;
    float xToFreq(float x) const;
    float gainToY(float db) const;
    float yToGain(float y) const;
    void syncControls();

    JHHurtadoProcessor& proc;
    int selected = 4;
    juce::TextButton closeBtn { "Cerrar" };
    juce::ComboBox typeBox;
    juce::Slider freqS, gainS, qS, threshS, rangeS;
    juce::Label bandLabel, freqL, gainL, qL, threshL, rangeL;
    juce::Slider sootheAmtS, sootheDepthS, sootheMixS;
    juce::Label sootheAmtL, sootheDepthL, sootheMixL;
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<Attachment>> attachments;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DynEqView)
};
