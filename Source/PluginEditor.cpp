#include "PluginEditor.h"
using namespace juce;

JHLookAndFeel::JHLookAndFeel()
{
    setColour(Slider::textBoxTextColourId, Colours::white);
    setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour(Label::textColourId, Colour(0xffe8e2d6));
    setColour(ComboBox::backgroundColourId, Colour(0xff2a2622));
    setColour(ComboBox::textColourId, Colours::white);
    setColour(TextButton::buttonColourId, Colour(0xff3a332c));
    setColour(TextButton::textColourOffId, Colours::white);
}

void JHLookAndFeel::drawRotarySlider(Graphics& g, int x, int y, int w, int h,
                                         float pos, float start, float end, Slider&)
{
    auto bounds = Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(6.0f);
    float radius = jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centre = bounds.getCentre();
    float angle = start + pos * (end - start);
    // arco de recorrido
    Path arc;
    arc.addCentredArc(centre.x, centre.y, radius, radius, 0, start, end, true);
    g.setColour(Colour(0xff554c42));
    g.strokePath(arc, PathStrokeType(3.0f));
    Path arcOn;
    arcOn.addCentredArc(centre.x, centre.y, radius, radius, 0, start, angle, true);
    g.setColour(accent);
    g.strokePath(arcOn, PathStrokeType(3.0f));
    // cuerpo del knob
    auto knob = Rectangle<float>(centre.x - radius * 0.78f, centre.y - radius * 0.78f,
                                 radius * 1.56f, radius * 1.56f);
    ColourGradient grad(Colour(0xff4a423a), knob.getX(), knob.getY(),
                        Colour(0xff1c1916), knob.getRight(), knob.getBottom(), false);
    g.setGradientFill(grad);
    g.fillEllipse(knob);
    g.setColour(Colour(0xff0d0b0a));
    g.drawEllipse(knob, 1.5f);
    // marca
    Point<float> p1(centre.x + radius * 0.45f * std::sin(angle),
                    centre.y - radius * 0.45f * std::cos(angle));
    Point<float> p2(centre.x + radius * 0.72f * std::sin(angle),
                    centre.y - radius * 0.72f * std::cos(angle));
    g.setColour(Colours::white);
    g.drawLine(p1.x, p1.y, p2.x, p2.y, 3.0f);
}

void SpectrumView::paint(Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour(Colour(0xff141210));
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(Colour(0xff3a332c));
    g.drawRoundedRectangle(r, 6.0f, 1.0f);
    // rejilla de frecuencias (log)
    g.setFont(10.0f);
    const double freqs[] = {80, 200, 500, 1000, 2000, 4000, 8000};
    for (double f : freqs)
    {
        float x = r.getX() + r.getWidth() *
            (float)(std::log(f / 40.0) / std::log(16000.0 / 40.0));
        g.setColour(Colour(0xff2c2721));
        g.drawVerticalLine((int)x, r.getY(), r.getBottom());
        g.setColour(Colour(0xff9a8f7d));
        g.drawText(f >= 1000 ? String(f / 1000, 0) + "k" : String((int)f),
                   (int)x - 14, (int)r.getBottom() - 14, 28, 12,
                   Justification::centred);
    }
    // curva de espectro
    Path path;
    int bins = JHHurtadoProcessor::fftSize / 2;
    for (int i = 2; i < bins; i++)
    {
        double f = i * 48000.0 / JHHurtadoProcessor::fftSize;
        if (f < 40 || f > 16000) continue;
        float x = r.getX() + r.getWidth() *
            (float)(std::log(f / 40.0) / std::log(16000.0 / 40.0));
        float db = proc.spectrum[i].load();
        float y = r.getBottom() - jlimit(0.0f, 1.0f, (db + 90.0f) / 70.0f) * r.getHeight();
        if (path.isEmpty()) path.startNewSubPath(x, y);
        else path.lineTo(x, y);
    }
    g.setColour(Colour(0xffff9f2e));
    g.strokePath(path, PathStrokeType(1.6f));
}

JHHurtadoEditor::Skin JHHurtadoEditor::skin() const
{
    switch (proc.skinIndex) {
        case 1: return { Colour(0xfff2efe9), Colour(0xffffffff), Colour(0xffe4ded2), Colour(0xff22201c), Colour(0xff6b655a), Colour(0xffc96a12) };
        case 2: return { Colour(0xff161a20), Colour(0xff1e242e), Colour(0xff11151b), Colour(0xffe8edf2), Colour(0xff93a1b3), Colour(0xff5aa7d6) };
        case 3: return { Colour(0xff201416), Colour(0xff2a1a1e), Colour(0xff170e10), Colour(0xfff3e7e4), Colour(0xffb08d8d), Colour(0xffd6544e) };
        default: return { Colour(0xff1b1b1d), Colour(0xff242426), Colour(0xff121213), Colour(0xfff0ede8), Colour(0xffa49c90), Colour(0xffff9f2e) };
    }
}
JHHurtadoEditor::JHHurtadoEditor(JHHurtadoProcessor& p)
    : AudioProcessorEditor(&p), proc(p), spectrum(p), library(p)
{
    setLookAndFeel(&lnf);
    setSize(1120, 700);
    setResizable(true, true);
    setResizeLimits(900, 560, 1600, 1000);

    titleLabel.setText("JH HURTADO", dontSendNotification);
    titleLabel.setFont(Font(FontOptions(30.0f, Font::bold)));
    titleLabel.setColour(Label::textColourId, Colour(0xffffc37a));
    addAndMakeVisible(titleLabel);

    presetBox.addItem("Presets...", 1);
    int id = 2;
    for (auto& pr : JHHurtadoProcessor::factoryPresets())
        presetBox.addItem(pr.name, id++);
    presetBox.setSelectedId(1, dontSendNotification);
    presetBox.onChange = [this] {
        int sel = presetBox.getSelectedId();
        if (sel >= 2) { proc.applyPreset(sel - 2); presetBox.setSelectedId(1, dontSendNotification); }
    };
    addAndMakeVisible(presetBox);

    channelBox.addItemList({"Canal limpio", "Canal crunch", "Canal high-gain"}, 1);
    channelBox.setSelectedId(2, dontSendNotification);
    channelBox.onChange = [this] {
        if (auto* param = proc.apvts.getParameter("channel"))
            param->setValueNotifyingHost(
                param->convertTo0to1((float)(channelBox.getSelectedId() - 1)));
    };
    addAndMakeVisible(channelBox);
    skinBox.addItemList({"Grafito","Claro","Acero","Burdeos"}, 1);
    skinBox.setSelectedId(proc.skinIndex + 1, dontSendNotification);
    skinBox.onChange = [this] { proc.skinIndex = skinBox.getSelectedId() - 1;
        lnf.accent = skin().accent; lnf.setColour(Label::textColourId, skin().text);
        titleLabel.setColour(Label::textColourId, skin().accent);
        setLookAndFeel(nullptr); setLookAndFeel(&lnf); repaint(); };
    lnf.accent = skin().accent; lnf.setColour(Label::textColourId, skin().text);
    titleLabel.setColour(Label::textColourId, skin().accent);
    addAndMakeVisible(skinBox);
    distBox.addItemList({"Dist: Valvula","Dist: Diodo","Dist: Fuzz","Dist: Moderno"}, 1);
    distBox.setSelectedId(1, dontSendNotification);
    distBox.onChange = [this] {
        if (auto* param = proc.apvts.getParameter("distType"))
            param->setValueNotifyingHost(
                param->convertTo0to1((float)(distBox.getSelectedId() - 1)));
    };
    addAndMakeVisible(distBox);

    addKnob(input, inputL, "Entrada", "input");
    addKnob(gate, gateL, "Puerta", "gate");
    addKnob(drive, driveL, "Drive", "drive");
    addKnob(neural, neuralL, "Neuronal", "neural");
    addKnob(damping, dampingL, "Damping", "damping");
    addKnob(bass, bassL, "Graves", "bass");
    addKnob(mid, midL, "Medios", "mid");
    addKnob(treble, trebleL, "Agudos", "treble");
    addKnob(presence, presenceL, "Presencia", "presence");
    addKnob(irBlend, irBlendL, "Mezcla IR", "irBlend");
    addKnob(delayMix, delayL, "Delay", "delayMix");
    addKnob(reverb, reverbL, "Reverb", "reverb");
    addKnob(boost, boostL, "Chute", "boost");
    addKnob(master, masterL, "Master", "master");
    addKnob(chug, chugL, "Chug", "chug");
    addKnob(hpHz, hpL, "Low-cut", "hpHz");
    addKnob(lpHz, lpL, "Anti-fizz", "lpHz");
    addKnob(palm, palmL, "Palm mute", "palm");
    addKnob(pedal, pedalL, "Pedal TS", "pedal");
    addKnob(gateHold, gateHoldL, "Gate hold", "gateHold");
    addKnob(gateRelease, gateReleaseL, "Gate rel.", "gateRelease");
    addKnob(noiseRed, noiseRedL, "Anti-ruido", "noiseRed");
    addKnob(blend, blendL, "Blend limpio", "blend");
    addKnob(denoise, denoiseL, "Limpiar DI", "denoise");
    guitarsBox.addItemList({"1 guitarra", "Estereo: 2 cadenas", "Quad Sneap: 4 cadenas"}, 1);
    guitarsBox.setSelectedId(1, dontSendNotification);
    guitarsBox.onChange = [this] {
        if (auto* param = proc.apvts.getParameter("guitars"))
            param->setValueNotifyingHost(
                param->convertTo0to1((float)(guitarsBox.getSelectedId() - 1)));
    };
    addAndMakeVisible(guitarsBox);
    // Amplificador: propio JH o captura .nam real; Cabinet: interno o IR externa
    ampBox.addItem("Ampli: propio JH", 1);
    for (int i = 0; i < JHHurtadoProcessor::numFactoryNam; i++)
        ampBox.addItem(JHHurtadoProcessor::factoryNamName(i), 2 + i);
    ampBox.addItem("Captura .nam de archivo...", 2 + JHHurtadoProcessor::numFactoryNam);
    ampBox.setSelectedId(1, dontSendNotification);
    ampBox.onChange = [this] {
        int sel = ampBox.getSelectedId();
        auto setMode = [this](float v) {
            if (auto* param = proc.apvts.getParameter("ampMode"))
                param->setValueNotifyingHost(param->convertTo0to1(v));
        };
        if (sel == 1) setMode(0.0f);
        else if (sel >= 2 && sel < 2 + JHHurtadoProcessor::numFactoryNam)
        {
            if (proc.loadFactoryNam(sel - 2)) setMode(1.0f);
        }
        else namBtn.onClick(); // elegir archivo .nam propio (Tone3000, etc.)
    };
    addAndMakeVisible(ampBox);
    cabBox.addItemList({"Cabinet: interno A/B", "Cabinet: real 4x12 / IR externa"}, 1);
    cabBox.setSelectedId(1, dontSendNotification);
    cabBox.onChange = [this] {
        if (auto* param = proc.apvts.getParameter("cabMode"))
            param->setValueNotifyingHost(
                param->convertTo0to1((float)(cabBox.getSelectedId() - 1)));
    };
    addAndMakeVisible(cabBox);
    addKnob(namIn, namInL, "Capt. entrada", "namIn");
    addKnob(namOut, namOutL, "Capt. salida", "namOut");

    for (int i = 0; i < 7; i++)
    {
        eqSliders[i].setSliderStyle(Slider::LinearVertical);
        eqSliders[i].setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible(eqSliders[i]);
        attachments.push_back(std::make_unique<Attachment>(
            proc.apvts, "eq" + String(i), eqSliders[i]));
    }

    for (int slot = 0; slot < 2; slot++)
    {
        irBtn[slot].setButtonText(slot == 0 ? "IR A cuerpo..." : "IR B brillo...");
        irBtn[slot].onClick = [this, slot] {
            chooser = std::make_unique<FileChooser>(
                "Elige un IR de cabina (WAV)",
                File::getSpecialLocation(File::userHomeDirectory), "*.wav;*.aif;*.flac");
            chooser->launchAsync(FileBrowserComponent::openMode
                                     | FileBrowserComponent::canSelectFiles,
                [this, slot](const FileChooser& fc) {
                    auto f = fc.getResult();
                    if (f.existsAsFile())
                    {
                        if (proc.loadIRFile(slot, f))
                        {
                            irLabel[slot].setText(proc.irName[slot], dontSendNotification);
                            if (auto* param = proc.apvts.getParameter("cabMode"))
                                param->setValueNotifyingHost(param->convertTo0to1(1.0f));
                            if (auto* param = proc.apvts.getParameter("irOn"))
                                param->setValueNotifyingHost(1.0f);
                            cabBox.setSelectedId(2, dontSendNotification);
                        }
                        else
                            irLabel[slot].setText("IR no valido: " + f.getFileName(),
                                                  dontSendNotification);
                    }
                });
        };
        addAndMakeVisible(irBtn[slot]);
        irLabel[slot].setText(proc.irName[slot], dontSendNotification);
        irLabel[slot].setFont(Font(FontOptions(12.0f)));
        addAndMakeVisible(irLabel[slot]);
    }
    irOnBtn.setButtonText("Cabina: ON");
    irOnBtn.setClickingTogglesState(true);
    irOnBtn.setToggleState(true, dontSendNotification);
    irOnBtn.onClick = [this] {
        bool on = irOnBtn.getToggleState();
        irOnBtn.setButtonText(on ? "Cabina: ON" : "Cabina: OFF");
        if (auto* param = proc.apvts.getParameter("irOn"))
            param->setValueNotifyingHost(on ? 1.0f : 0.0f);
    };
    addAndMakeVisible(irOnBtn);

    toneBtn.setButtonText("Tone3000 dentro del plugin");
    toneBtn.onClick = [this] { library.showTab(1); library.setVisible(true);
                               library.toFront(false); };
    addAndMakeVisible(toneBtn);
    pcBtn.setButtonText("Buscar IR/amplis en mi PC");
    pcBtn.onClick = [this] { library.showTab(0); library.setVisible(true);
                             library.toFront(false); };
    addAndMakeVisible(pcBtn);
    library.onClose = [this] { library.setVisible(false); };
    addChildComponent(library);
    namBtn.setButtonText("Captura .nam...");
    namBtn.onClick = [this] {
        chooser = std::make_unique<FileChooser>("Elige captura .nam de Tone3000",
            File::getSpecialLocation(File::userHomeDirectory), "*.nam");
        chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
            [this](const FileChooser& fc) { auto f = fc.getResult();
                if (f.existsAsFile() && proc.loadNamFile(f)) {
                    namBtn.setButtonText("NAM: " + f.getFileName());
                    if (auto* param = proc.apvts.getParameter("ampMode"))
                        param->setValueNotifyingHost(param->convertTo0to1(1.0f));
                } else if (f.existsAsFile())
                    namBtn.setButtonText("NAM: no se pudo cargar"); });
    };
    addAndMakeVisible(namBtn);
    aiBtn.setButtonText("Analizador: ajustar sonido");
    aiBtn.onClick = [this] {
        // Analiza el espectro real de salida y ajusta HP/LP/Chug/EQ graves
        auto band = [&](double lo, double hi) {
            double sum = 0; int n = 0;
            for (int i = 2; i < JHHurtadoProcessor::fftSize / 2; i++) {
                double f = i * 48000.0 / JHHurtadoProcessor::fftSize;
                if (f >= lo && f < hi) { sum += proc.spectrum[i].load(); n++; }
            }
            return n ? sum / n : -100.0;
        };
        double low = band(60, 250), mid = band(250, 2000), high = band(4000, 12000);
        auto setP = [&](const char* id, float v) {
            if (auto* par = proc.apvts.getParameter(id))
                par->setValueNotifyingHost(par->convertTo0to1(v));
        };
        if (low > mid + 6) { setP("chug", 0.7f); setP("hpHz", 90.0f); setP("eq1", -3.0f); }
        else if (low > mid) { setP("chug", 0.45f); setP("hpHz", 80.0f); }
        if (high > mid + 4) setP("lpHz", 8000.0f);
        else if (high < mid - 18) setP("lpHz", 12000.0f);
        aiBtn.setButtonText("Analizador: ajustado");
    };
    addAndMakeVisible(aiBtn);
    // Prueba Null / Fase: medir, escuchar la diferencia o bypass seco
    nullBox.addItemList({"Null: apagada", "Null: medir diferencia",
                         "Null: escuchar diferencia", "Null: bypass seco alineado"}, 1);
    nullBox.setSelectedId(1, dontSendNotification);
    nullBox.onChange = [this] {
        if (auto* param = proc.apvts.getParameter("nullMode"))
            param->setValueNotifyingHost(
                param->convertTo0to1((float)(nullBox.getSelectedId() - 1)));
    };
    addAndMakeVisible(nullBox);
    addKnob(nullAdj, nullAdjL, "Null ajuste", "nullAdj");
    nullLabel.setFont(Font(FontOptions(14.0f, Font::bold)));
    nullLabel.setJustificationType(Justification::centredLeft);
    nullLabel.setText("Null: apagada", dontSendNotification);
    addAndMakeVisible(nullLabel);
    tunerLabel.setFont(Font(FontOptions(16.0f, Font::bold)));
    tunerLabel.setJustificationType(Justification::centred);
    addAndMakeVisible(tunerLabel);
    addAndMakeVisible(spectrum);
    startTimerHz(10);
}

JHHurtadoEditor::~JHHurtadoEditor() { setLookAndFeel(nullptr); }

void JHHurtadoEditor::addKnob(Slider& s, Label& l, const String& name,
                              const String& paramId)
{
    s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(Slider::TextBoxBelow, false, 64, 16);
    addAndMakeVisible(s);
    l.setText(name, dontSendNotification);
    l.setJustificationType(Justification::centred);
    l.setFont(Font(FontOptions(13.0f, Font::bold)));
    addAndMakeVisible(l);
    attachments.push_back(std::make_unique<Attachment>(proc.apvts, paramId, s));
}

void JHHurtadoEditor::timerCallback()
{
    if (auto* par = proc.apvts.getRawParameterValue("distType"))
    {
        int sel = (int) std::round(par->load()) + 1;
        if (distBox.getSelectedId() != sel) distBox.setSelectedId(sel, dontSendNotification);
    }
    if (auto* par = proc.apvts.getRawParameterValue("irOn"))
    {
        bool on = par->load() > 0.5f;
        if (irOnBtn.getToggleState() != on)
        { irOnBtn.setToggleState(on, dontSendNotification);
          irOnBtn.setButtonText(on ? "Cabina: ON" : "Cabina: OFF"); }
    }
    if (auto* par = proc.apvts.getRawParameterValue("guitars"))
    {
        int sel = (int) std::round(par->load()) + 1;
        if (guitarsBox.getSelectedId() != sel) guitarsBox.setSelectedId(sel, dontSendNotification);
    }
    if (auto* par = proc.apvts.getRawParameterValue("channel"))
    {
        int sel = (int) std::round(par->load()) + 1;
        if (channelBox.getSelectedId() != sel) channelBox.setSelectedId(sel, dontSendNotification);
    }
    if (auto* par = proc.apvts.getRawParameterValue("ampMode"))
    {
        bool nam = par->load() > 0.5f;
        int sel = ampBox.getSelectedId();
        if (!nam && sel != 1) ampBox.setSelectedId(1, dontSendNotification);
        if (nam && sel == 1)
            ampBox.setSelectedId(2 + proc.factoryNamIndex, dontSendNotification);
    }
    if (auto* par = proc.apvts.getRawParameterValue("cabMode"))
    {
        int sel = (int) std::round(par->load()) + 1;
        if (cabBox.getSelectedId() != sel) cabBox.setSelectedId(sel, dontSendNotification);
    }
    if (proc.namLoaded.load() && !namBtn.getButtonText().startsWith("NAM: "))
        namBtn.setButtonText("NAM: " + proc.namName);
    if (auto* par = proc.apvts.getRawParameterValue("nullMode"))
    {
        int mode = (int) std::round(par->load());
        if (nullBox.getSelectedId() != mode + 1)
            nullBox.setSelectedId(mode + 1, dontSendNotification);
        if (mode == 0)
            nullLabel.setText("Null: apagada (el sonido no se toca)",
                              dontSendNotification);
        else
            nullLabel.setText("Residuo " + String(proc.nullResidDb.load(), 1)
                + " dB | diferencia " + String(proc.nullRatioDb.load(), 1)
                + " dB | ajuste nivel " + String(proc.nullGainDb.load(), 1)
                + " dB | correlacion L/R " + String(proc.nullCorr.load(), 2),
                dontSendNotification);
    }
    float hz = proc.tunerHz.load();
    if (hz > 50 && hz < 1200)
    {
        const char* names[] = {"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"};
        double midi = 69 + 12 * std::log2(hz / 440.0);
        int note = (int) std::round(midi);
        int cents = (int) std::round((midi - note) * 100);
        tunerLabel.setText(String(names[((note % 12) + 12) % 12])
                           + String(note / 12 - 1) + "  "
                           + String(hz, 1) + " Hz  "
                           + (cents >= 0 ? "+" : "") + String(cents) + " cents",
                           dontSendNotification);
        tunerLabel.setColour(Label::textColourId,
                             std::abs(cents) <= 5 ? Colour(0xff7ee787)
                                                  : Colour(0xffffc37a));
    }
    else
        tunerLabel.setText("Afinador: toca una cuerda", dontSendNotification);
}

void JHHurtadoEditor::paint(Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    auto sk = skin();
    g.setColour(sk.bg); g.fillAll();
    g.setColour(sk.header);
    g.fillRect(0.0f, 0.0f, r.getWidth(), 64.0f);
    g.setColour(sk.accent);
    g.fillRect(0.0f, 64.0f, r.getWidth(), 2.0f);
    // logotipo JH en la esquina (vector, sin assets)
    auto logo = Rectangle<float>(12.0f, 10.0f, 44.0f, 44.0f);
    g.setColour(sk.accent); g.fillRoundedRectangle(logo, 8.0f);
    g.setColour(sk.header); g.setFont(Font(FontOptions(20.0f, Font::bold)));
    g.drawText("JH", logo, Justification::centred);
    // paneles de seccion
    auto panel = [&](Rectangle<float> b, const String& title) {
        g.setColour(sk.panel);
        g.fillRoundedRectangle(b, 8.0f);
        g.setColour(Colour(0xff3a332c));
        g.drawRoundedRectangle(b, 8.0f, 1.0f);
        g.setColour(sk.muted);
        g.setFont(Font(FontOptions(12.0f, Font::bold)));
        g.drawText(title, b.withHeight(20).translated(10, 4),
                   Justification::centredLeft);
    };
    float w = r.getWidth(), h = r.getHeight();
    panel({12, 76, w * 0.46f, 210}, "AMPLIFICADOR");
    panel({w * 0.48f, 76, w * 0.50f, 210}, "FRECUENCIAS (EQ + ESPECTRO)");
    panel({12, 296, w * 0.46f, 150}, "CABINA - DOBLE IR PROPORCIONAL");
    panel({w * 0.48f, 296, w * 0.50f, 150}, "EFECTOS Y SALIDA");
    panel({12, 456, w - 24, h - 468}, "AFINADOR + PRUEBA NULL / FASE");
}

void JHHurtadoEditor::resized()
{
    auto r = getLocalBounds();
    float w = (float) r.getWidth();
    titleLabel.setBounds(64, 10, 260, 44);
    distBox.setBounds(336, 16, juce::jmax(110, (int)(w - 520) - 346), 32);
    skinBox.setBounds((int)(w - 520), 16, 130, 32);
    presetBox.setBounds((int)(w - 380), 16, 180, 32);
    channelBox.setBounds((int)(w - 190), 16, 174, 32);

    auto knobRow = [&](std::initializer_list<std::pair<Slider*, Label*>> items,
                       int x, int y, int width) {
        int n = (int) items.size();
        int kw = width / n;
        int i = 0;
        for (auto& it : items)
        {
            it.first->setBounds(x + i * kw, y, kw, 70);
            it.second->setBounds(x + i * kw, y + 68, kw, 16);
            i++;
        }
    };
    int ampW = (int)(w * 0.46f) - 24;
    knobRow({{&input,&inputL},{&gate,&gateL},{&pedal,&pedalL},
             {&drive,&driveL},{&palm,&palmL},{&neural,&neuralL}}, 24, 100, ampW);
    knobRow({{&bass,&bassL},{&mid,&midL},{&treble,&trebleL},
             {&presence,&presenceL},{&chug,&chugL},{&damping,&dampingL}}, 24, 186, ampW);

    int eqX = (int)(w * 0.48f) + 12;
    int eqW = (int)(w * 0.50f) - 24;
    spectrum.setBounds(eqX, 100, eqW, 92);
    for (int i = 0; i < 7; i++)
        eqSliders[i].setBounds(eqX + i * (eqW / 7) + 8, 198, eqW / 7 - 16, 80);

    irBtn[0].setBounds(24, 330, 150, 30);
    irLabel[0].setBounds(182, 330, 220, 30);
    irBtn[1].setBounds(24, 368, 150, 30);
    irLabel[1].setBounds(182, 368, 220, 30);
    irBlend.setBounds(24, 398, 90, 44);
    irBlendL.setBounds(118, 410, 90, 18);
    irOnBtn.setBounds(416, 330, 88, 30);
    guitarsBox.setBounds(214, 398, 196, 30);
    ampBox.setBounds((int)(w * 0.46f) - 204, 80, 204, 24);
    cabBox.setBounds((int)(w * 0.46f) - 204, 300, 204, 24);
    namIn.setBounds(416, 392, 44, 40);
    namInL.setBounds(404, 432, 68, 14);
    namOut.setBounds(468, 392, 44, 40);
    namOutL.setBounds(456, 432, 68, 14);
    toneBtn.setBounds((int)(w * 0.48f) + 264, 440, 220, 28);
    namBtn.setBounds(252, 440, 190, 28);
    aiBtn.setBounds((int)(w * 0.48f) + 12, 440, 240, 28);
    // botones biblioteca/Tone3000 en el panel de cabina
    toneBtn.setBounds(24, 440, 220, 28);
    pcBtn.setBounds((int)(w * 0.48f) + 264, 440, 220, 28);
    library.setBounds(getLocalBounds());

    int fxX = (int)(w * 0.48f) + 12;
    int fxW = (int)(w * 0.50f) - 24;
    knobRow({{&delayMix,&delayL},{&reverb,&reverbL},
             {&hpHz,&hpL},{&lpHz,&lpL},
             {&gateHold,&gateHoldL},{&gateRelease,&gateReleaseL},
             {&noiseRed,&noiseRedL},{&blend,&blendL},{&denoise,&denoiseL},
             {&boost,&boostL},{&master,&masterL}}, fxX, 330, fxW);

    tunerLabel.setBounds(24, getHeight() - 132, getWidth() - 48, 40);
    nullBox.setBounds(24, getHeight() - 88, 240, 30);
    nullAdj.setBounds(272, getHeight() - 96, 64, 44);
    nullAdjL.setBounds(264, getHeight() - 54, 80, 16);
    nullLabel.setBounds(356, getHeight() - 88, getWidth() - 380, 30);
}

bool JHHurtadoEditor::isInterestedInFileDrag(const StringArray& files)
{
    for (auto& f : files) if (f.endsWithIgnoreCase(".wav") || f.endsWithIgnoreCase(".aif") || f.endsWithIgnoreCase(".flac") || f.endsWithIgnoreCase(".nam")) return true;
    return false;
}
void JHHurtadoEditor::filesDropped(const StringArray& files, int, int)
{
    for (auto& fn : files) {
        File f(fn);
        if (fn.endsWithIgnoreCase(".wav") || fn.endsWithIgnoreCase(".aif")
            || fn.endsWithIgnoreCase(".flac")) {
            if (proc.loadIRFile(0, f)) {
                irLabel[0].setText(proc.irName[0], dontSendNotification);
                if (auto* param = proc.apvts.getParameter("cabMode"))
                    param->setValueNotifyingHost(param->convertTo0to1(1.0f));
                if (auto* param = proc.apvts.getParameter("irOn"))
                    param->setValueNotifyingHost(1.0f);
            }
        }
        if (fn.endsWithIgnoreCase(".nam") && proc.loadNamFile(f)) {
            namBtn.setButtonText("NAM: " + f.getFileName());
            if (auto* param = proc.apvts.getParameter("ampMode"))
                param->setValueNotifyingHost(param->convertTo0to1(1.0f));
        }
    }
}
