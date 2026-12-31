#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "LibraryBrowser.h"
#include "DynEqView.h"

// Look propio: knobs metalicos sobre cabezal oscuro (sin assets de terceros)
class JHLookAndFeel : public juce::LookAndFeel_V4
{
public:
    JHLookAndFeel();
    juce::Colour accent { 0xff8be000 };
    bool muisca = false; // skin precolombina: oro tumbaga + esmeralda
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h,
                          float sliderPos, float startAngle, float endAngle,
                          juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&,
                              const juce::Colour&, bool, bool) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int,
                      juce::ComboBox&) override;
};

class SpectrumView : public juce::Component, private juce::Timer
{
public:
    explicit SpectrumView(JHHurtadoProcessor& p) : proc(p) { startTimerHz(30); }
    void paint(juce::Graphics&) override;
private:
    void timerCallback() override { repaint(); }
    JHHurtadoProcessor& proc;
};

class JHHurtadoEditor : public juce::AudioProcessorEditor, private juce::Timer, public juce::FileDragAndDropTarget
{
public:
    explicit JHHurtadoEditor(JHHurtadoProcessor&);
    ~JHHurtadoEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int, int) override;
private:
    void timerCallback() override;
    void addKnob(juce::Slider& s, juce::Label& l, const juce::String& name,
                 const juce::String& paramId);
    JHHurtadoProcessor& proc;
    JHLookAndFeel lnf;
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    juce::Slider input, gate, drive, neural, damping, bass, mid, treble,
                 presence, irBlend, delayMix, reverb, boost, master, chug, hpHz, lpHz,
                 palm, pedal, gateHold, gateRelease, noiseRed, blend, namIn, namOut, denoise;
    juce::Label inputL, gateL, driveL, neuralL, dampingL, bassL, midL, trebleL,
                presenceL, irBlendL, delayL, reverbL, boostL, masterL, chugL, hpL, lpL,
                palmL, pedalL, gateHoldL, gateReleaseL, noiseRedL, blendL, namInL, namOutL, denoiseL;
    std::vector<std::unique_ptr<Attachment>> attachments;
    juce::Slider eqSliders[7];
    juce::ComboBox presetBox, channelBox, skinBox, distBox, guitarsBox, ampBox, cabBox, nullBox;
    juce::Slider nullAdj; juce::Label nullAdjL, nullLabel;
    struct Skin { juce::Colour bg, panel, header, text, muted, accent; };
    Skin skin() const;
    juce::TextButton irBtn[2], irOnBtn, toneBtn, namBtn, aiBtn, pcBtn, randomBtn, dynEqBtn, favBtn;
    DynEqView dynEqView;
    juce::Slider room; juce::Label roomL, randomLabel;
    LibraryBrowser library;
    juce::Label irLabel[2], tunerLabel, titleLabel, subtitleLabel;
    juce::Image logoImage, tunjoImage, aguilaImage, solImage;
    void applySkin();
    SpectrumView spectrum;
    std::unique_ptr<juce::FileChooser> chooser;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JHHurtadoEditor)
};
