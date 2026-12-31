#include "PluginEditor.h"
using namespace juce;

JHLookAndFeel::JHLookAndFeel()
{
    setColour(Slider::textBoxTextColourId, Colour(0xffcfe8a8));
    setColour(Slider::textBoxBackgroundColourId, Colour(0xff0e110e));
    setColour(Slider::textBoxOutlineColourId, Colour(0xff2c332a));
    setColour(Label::textColourId, Colour(0xffe9f0e2));
    setColour(ComboBox::backgroundColourId, Colour(0xff171b16));
    setColour(ComboBox::textColourId, Colour(0xffe9f0e2));
    setColour(ComboBox::outlineColourId, Colour(0xff39422f));
    setColour(ComboBox::arrowColourId, Colour(0xff8be000));
    setColour(TextButton::buttonColourId, Colour(0xff1c211a));
    setColour(TextButton::buttonOnColourId, Colour(0xff3d5a12));
    setColour(TextButton::textColourOffId, Colour(0xffe9f0e2));
    setColour(TextButton::textColourOnId, Colours::white);
    setColour(PopupMenu::backgroundColourId, Colour(0xff141814));
    setColour(PopupMenu::textColourId, Colour(0xffe9f0e2));
    setColour(PopupMenu::highlightedBackgroundColourId, Colour(0xff3d5a12));
    setColour(Slider::thumbColourId, Colour(0xff8be000));
    setColour(Slider::trackColourId, Colour(0xff39422f));
    setColour(Slider::backgroundColourId, Colour(0xff1c211a));
}

void JHLookAndFeel::drawRotarySlider(Graphics& g, int x, int y, int w, int h,
                                         float pos, float start, float end, Slider&)
{
    auto bounds = Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(7.0f);
    float radius = jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centre = bounds.getCentre();
    float angle = start + pos * (end - start);
    if (muisca)
    {
        // Mando disco solar de oro tumbaga con rayos y puntero esmeralda
        const Colour oro(0xffc9962e), oroClaro(0xffe8c877), oroOscuro(0xff6e4f14),
                     esmeralda(0xff12d67a);
        for (int i = 0; i < 24; i++)
        {
            float a = start + (end - start) * (float)i / 23.0f;
            float largo = (i % 2 == 0) ? 5.0f : 3.0f;
            g.setColour(i % 2 == 0 ? oro : oroOscuro);
            g.drawLine(centre.x + (radius - 1.0f) * std::sin(a),
                       centre.y - (radius - 1.0f) * std::cos(a),
                       centre.x + (radius + largo - 4.0f) * std::sin(a),
                       centre.y - (radius + largo - 4.0f) * std::cos(a), 1.6f);
        }
        Path arc;
        arc.addCentredArc(centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0, start, end, true);
        g.setColour(Colour(0xff3a2c12));
        g.strokePath(arc, PathStrokeType(3.0f, PathStrokeType::curved, PathStrokeType::rounded));
        Path arcOn;
        arcOn.addCentredArc(centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0, start, angle, true);
        g.setColour(esmeralda);
        g.strokePath(arcOn, PathStrokeType(3.0f, PathStrokeType::curved, PathStrokeType::rounded));
        auto knob = Rectangle<float>(centre.x - radius * 0.70f, centre.y - radius * 0.70f,
                                     radius * 1.40f, radius * 1.40f);
        ColourGradient grad(oroClaro, knob.getCentreX(), knob.getY(),
                            oroOscuro, knob.getCentreX(), knob.getBottom(), false);
        g.setGradientFill(grad);
        g.fillEllipse(knob);
        g.setColour(oroOscuro); g.drawEllipse(knob, 1.6f);
        g.setColour(oro.withAlpha(0.8f)); g.drawEllipse(knob.reduced(3.5f), 1.0f);
        g.setColour(Colour(0xff2a1e08)); g.drawEllipse(knob.reduced(7.0f), 0.8f);
        Point<float> p1(centre.x + radius * 0.30f * std::sin(angle),
                        centre.y - radius * 0.30f * std::cos(angle));
        Point<float> p2(centre.x + radius * 0.62f * std::sin(angle),
                        centre.y - radius * 0.62f * std::cos(angle));
        g.setColour(Colour(0xff241806));
        g.drawLine(p1.x, p1.y, p2.x, p2.y, 3.4f);
        g.setColour(esmeralda);
        g.fillEllipse(p2.x - 2.6f, p2.y - 2.6f, 5.2f, 5.2f);
        g.setColour(oroOscuro);
        g.fillEllipse(centre.x - 2.0f, centre.y - 2.0f, 4.0f, 4.0f);
        return;
    }
    // marcas de recorrido
    for (int i = 0; i <= 10; i++)
    {
        float a = start + (end - start) * (float)i / 10.0f;
        Point<float> p1(centre.x + (radius + 1.0f) * std::sin(a),
                        centre.y - (radius + 1.0f) * std::cos(a));
        Point<float> p2(centre.x + (radius + 4.0f) * std::sin(a),
                        centre.y - (radius + 4.0f) * std::cos(a));
        g.setColour(i == 5 ? Colour(0xff8a9782) : Colour(0xff454f40));
        g.drawLine(p1.x, p1.y, p2.x, p2.y, 1.2f);
    }
    Path arc;
    arc.addCentredArc(centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0, start, end, true);
    g.setColour(Colour(0xff2c332a));
    g.strokePath(arc, PathStrokeType(3.5f, PathStrokeType::curved, PathStrokeType::rounded));
    Path arcOn;
    arcOn.addCentredArc(centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0, start, angle, true);
    g.setColour(accent);
    g.strokePath(arcOn, PathStrokeType(3.5f, PathStrokeType::curved, PathStrokeType::rounded));
    // cuerpo metalico con luz cenital
    auto knob = Rectangle<float>(centre.x - radius * 0.72f, centre.y - radius * 0.72f,
                                 radius * 1.44f, radius * 1.44f);
    ColourGradient grad(Colour(0xff565e52), knob.getCentreX(), knob.getY(),
                        Colour(0xff141713), knob.getCentreX(), knob.getBottom(), false);
    g.setGradientFill(grad);
    g.fillEllipse(knob);
    g.setColour(Colour(0xff050605));
    g.drawEllipse(knob, 1.5f);
    g.setColour(Colour(0x33ffffff));
    g.drawEllipse(knob.reduced(2.0f), 1.0f);
    // puntero luminoso
    Point<float> p1(centre.x + radius * 0.34f * std::sin(angle),
                    centre.y - radius * 0.34f * std::cos(angle));
    Point<float> p2(centre.x + radius * 0.64f * std::sin(angle),
                    centre.y - radius * 0.64f * std::cos(angle));
    g.setColour(accent.brighter(0.4f));
    g.drawLine(p1.x, p1.y, p2.x, p2.y, 3.2f);
}

void JHLookAndFeel::drawButtonBackground(Graphics& g, Button& b,
                                         const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    if (muisca)
    {
        Colour base = b.getToggleState() ? Colour(0xff14532d) : Colour(0xff1b1712);
        if (down) base = base.darker(0.25f);
        else if (highlighted) base = base.brighter(0.20f);
        ColourGradient grad(base.brighter(0.25f), r.getCentreX(), r.getY(),
                            base.darker(0.25f), r.getCentreX(), r.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(r, 5.0f);
        g.setColour(b.getToggleState() ? Colour(0xff12d67a) : Colour(0xffc9962e));
        g.drawRoundedRectangle(r, 5.0f, 1.2f);
        g.setColour(Colour(0x55c9962e));
        g.drawRoundedRectangle(r.reduced(2.0f), 4.0f, 0.7f);
        return;
    }
    Colour base = b.getToggleState() ? Colour(0xff3d5a12) : Colour(0xff1c211a);
    if (down) base = base.darker(0.25f);
    else if (highlighted) base = base.brighter(0.18f);
    ColourGradient grad(base.brighter(0.22f), r.getCentreX(), r.getY(),
                        base.darker(0.2f), r.getCentreX(), r.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(b.getToggleState() ? accent : Colour(0xff39422f));
    g.drawRoundedRectangle(r, 6.0f, 1.0f);
}

void JHLookAndFeel::drawComboBox(Graphics& g, int w, int h, bool,
                                 int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float>(0, 0, (float)w, (float)h).reduced(0.5f);
    ColourGradient grad(muisca ? Colour(0xff241d14) : Colour(0xff20261e),
                        r.getCentreX(), r.getY(),
                        muisca ? Colour(0xff120e09) : Colour(0xff12160f),
                        r.getCentreX(), r.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(box.hasKeyboardFocus(false) ? accent
                : (muisca ? Colour(0xffc9962e) : Colour(0xff39422f)));
    g.drawRoundedRectangle(r, 6.0f, 1.0f);
    auto arrow = Rectangle<float>((float)w - 22.0f, 0, 16.0f, (float)h);
    Path tri;
    tri.addTriangle(arrow.getCentreX() - 5.0f, arrow.getCentreY() - 3.0f,
                    arrow.getCentreX() + 5.0f, arrow.getCentreY() - 3.0f,
                    arrow.getCentreX(), arrow.getCentreY() + 4.0f);
    g.setColour(accent);
    g.fillPath(tri);
}

void SpectrumView::paint(Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const bool muisca = proc.skinIndex == 4;
    g.setColour(muisca ? Colour(0xff100c07) : Colour(0xff0c100c));
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(muisca ? Colour(0xffc9962e) : Colour(0xff39422f));
    g.drawRoundedRectangle(r, 6.0f, 1.0f);
    // rejilla de frecuencias (log)
    g.setFont(10.0f);
    const double freqs[] = {80, 200, 500, 1000, 2000, 4000, 8000};
    for (double f : freqs)
    {
        float x = r.getX() + r.getWidth() *
            (float)(std::log(f / 40.0) / std::log(16000.0 / 40.0));
        g.setColour(muisca ? Colour(0xff2e2412) : Colour(0xff1e261c));
        g.drawVerticalLine((int)x, r.getY(), r.getBottom());
        g.setColour(muisca ? Colour(0xffc9a45c) : Colour(0xff8a9782));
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
    g.setColour(muisca ? Colour(0xffe8c877) : Colour(0xff8be000));
    g.strokePath(path, PathStrokeType(1.6f));
}

JHHurtadoEditor::Skin JHHurtadoEditor::skin() const
{
    switch (proc.skinIndex) {
        case 1: return { Colour(0xfff2efe9), Colour(0xffffffff), Colour(0xffe4ded2), Colour(0xff22201c), Colour(0xff6b655a), Colour(0xffc96a12) };
        case 2: return { Colour(0xff161a20), Colour(0xff1e242e), Colour(0xff11151b), Colour(0xffe8edf2), Colour(0xff93a1b3), Colour(0xff5aa7d6) };
        case 3: return { Colour(0xff201416), Colour(0xff2a1a1e), Colour(0xff170e10), Colour(0xfff3e7e4), Colour(0xffb08d8d), Colour(0xffd6544e) };
        // Precolombino muisca (diseno aprobado por Juan): piedra oscura,
        // oro tumbaga y esmeralda.
        case 4: return { Colour(0xff14100b), Colour(0xff1d1710), Colour(0xff0d0a07), Colour(0xfff0dfba), Colour(0xffc9a45c), Colour(0xff12d67a) };
        default: return { Colour(0xff0a0c0a), Colour(0xff141814), Colour(0xff050605), Colour(0xffe9f0e2), Colour(0xff8a9782), Colour(0xff8be000) };
    }
}
JHHurtadoEditor::JHHurtadoEditor(JHHurtadoProcessor& p)
    : AudioProcessorEditor(&p), proc(p), spectrum(p), library(p), dynEqView(p)
{
    setLookAndFeel(&lnf);
    setSize(1120, 700);
    setResizable(true, true);
    setResizeLimits(900, 560, 1600, 1000);

    logoImage = ImageCache::getFromMemory(BinaryData::logo_jpg,
                                          BinaryData::logo_jpgSize);
    tunjoImage = ImageCache::getFromMemory(BinaryData::muiscatunjo_jpg,
                                           BinaryData::muiscatunjo_jpgSize);
    aguilaImage = ImageCache::getFromMemory(BinaryData::muiscaaguila_jpg,
                                            BinaryData::muiscaaguila_jpgSize);
    solImage = ImageCache::getFromMemory(BinaryData::muiscasol_jpg,
                                         BinaryData::muiscasol_jpgSize);
    titleLabel.setText("JH HURTADO", dontSendNotification);
    titleLabel.setFont(Font(FontOptions(30.0f, Font::bold)));
    titleLabel.setColour(Label::textColourId, Colour(0xffe9f0e2));
    addAndMakeVisible(titleLabel);
    subtitleLabel.setText("AMPLIFICADOR VIRTUAL  -  CAPTURAS REALES  -  QUAD EN FASE",
                          dontSendNotification);
    subtitleLabel.setFont(Font(FontOptions(11.0f, Font::bold)));
    subtitleLabel.setColour(Label::textColourId, Colour(0xff8be000));
    addAndMakeVisible(subtitleLabel);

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
    skinBox.addItemList({"Metal negro","Claro","Acero","Burdeos",
                         "Precolombino muisca"}, 1);
    skinBox.setSelectedId(proc.skinIndex + 1, dontSendNotification);
    skinBox.onChange = [this] { proc.skinIndex = skinBox.getSelectedId() - 1;
        applySkin(); };
    applySkin();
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
    addKnob(irBlend, irBlendL, "Mezcla A/B", "irBlend");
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
    // Aleatorio inteligente + EQ dinamico/suavizador + sala de mezcla
    randomBtn.setButtonText("Aleatorio inteligente");
    randomBtn.onClick = [this] {
        randomLabel.setText(proc.pickRandomIRPair(), dontSendNotification);
        irLabel[0].setText(proc.irName[0], dontSendNotification);
        irLabel[1].setText(proc.irName[1], dontSendNotification);
        auto setP = [this](const char* id, float v) {
            if (auto* par = proc.apvts.getParameter(id))
                par->setValueNotifyingHost(par->convertTo0to1(v));
        };
        setP("cabMode", 1.0f); setP("irOn", 1.0f); setP("irBlend", 0.5f);
        cabBox.setSelectedId(2, dontSendNotification);
    };
    addAndMakeVisible(randomBtn);
    favBtn.setButtonText("Guardar esta combinacion");
    favBtn.onClick = [this] {
        randomLabel.setText(LibraryBrowser::saveCurrentCombination(proc),
                            dontSendNotification);
    };
    addAndMakeVisible(favBtn);
    randomLabel.setFont(Font(FontOptions(12.0f)));
    addAndMakeVisible(randomLabel);
    dynEqBtn.setButtonText("EQ dinamico + Suavizador DI");
    dynEqBtn.onClick = [this] { dynEqView.setVisible(true);
                                dynEqView.toFront(false); };
    addAndMakeVisible(dynEqBtn);
    dynEqView.onClose = [this] { dynEqView.setVisible(false); };
    addChildComponent(dynEqView);
    addKnob(room, roomL, "Sala", "roomMix");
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

void JHHurtadoEditor::applySkin()
{
    const bool muisca = proc.skinIndex == 4;
    lnf.muisca = muisca;
    lnf.accent = skin().accent;
    lnf.setColour(Label::textColourId, skin().text);
    lnf.setColour(ComboBox::textColourId, skin().text);
    lnf.setColour(ComboBox::arrowColourId, skin().accent);
    lnf.setColour(TextButton::textColourOffId, skin().text);
    lnf.setColour(Slider::textBoxTextColourId,
                  muisca ? Colour(0xffe8c877) : Colour(0xffcfe8a8));
    lnf.setColour(Slider::textBoxBackgroundColourId,
                  muisca ? Colour(0xff120e09) : Colour(0xff0e110e));
    lnf.setColour(Slider::textBoxOutlineColourId,
                  muisca ? Colour(0xff6e4f14) : Colour(0xff2c332a));
    lnf.setColour(Slider::thumbColourId,
                  muisca ? Colour(0xff12d67a) : Colour(0xff8be000));
    lnf.setColour(Slider::trackColourId,
                  muisca ? Colour(0xff6e4f14) : Colour(0xff39422f));
    titleLabel.setColour(Label::textColourId,
                         muisca ? Colour(0xffe8c877) : Colour(0xffe9f0e2));
    subtitleLabel.setText(muisca
        ? "SOL MUISCA  -  TUMBAGA  -  PIEDRA  -  ESMERALDA"
        : "AMPLIFICADOR VIRTUAL  -  CAPTURAS REALES  -  QUAD EN FASE",
        dontSendNotification);
    subtitleLabel.setColour(Label::textColourId,
                            muisca ? Colour(0xffc9a45c) : skin().accent);
    setLookAndFeel(nullptr);
    setLookAndFeel(&lnf);
    resized();
    repaint();
}

JHHurtadoEditor::~JHHurtadoEditor() { setLookAndFeel(nullptr); }

void JHHurtadoEditor::addKnob(Slider& s, Label& l, const String& name,
                              const String& paramId)
{
    s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(Slider::TextBoxBelow, false, 64, 16);
    s.setNumDecimalPlacesToDisplay(2);
    addAndMakeVisible(s);
    l.setText(name, dontSendNotification);
    l.setJustificationType(Justification::centred);
    l.setFont(Font(FontOptions(13.0f, Font::bold)));
    addAndMakeVisible(l);
    attachments.push_back(std::make_unique<Attachment>(proc.apvts, paramId, s));
    s.textFromValueFunction = [](double v) { return String(v, 2); };
    s.updateText();
}

void JHHurtadoEditor::timerCallback()
{
    static int favTick = 0;
    if (++favTick % 10 == 0) // estrella de favorito al dia, 1 vez/s
        favBtn.setButtonText(LibraryBrowser::currentCombinationIsSaved(proc)
            ? String(CharPointer_UTF8("\xe2\x98\x85 Combinacion guardada"))
            : "Guardar esta combinacion");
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
    // fondo con degradado sobrio
    ColourGradient bg(sk.bg.brighter(0.12f), r.getCentreX(), 0,
                      sk.bg.darker(0.3f), r.getCentreX(), r.getBottom(), false);
    g.setGradientFill(bg); g.fillAll();
    // cabecera negra con el logotipo metalero de Juan
    g.setColour(sk.header);
    g.fillRect(0.0f, 0.0f, r.getWidth(), 88.0f);
    if (logoImage.isValid())
    {
        auto logoBox = Rectangle<float>(6.0f, 2.0f, 84.0f, 84.0f);
        g.saveState();
        Path clip; clip.addRoundedRectangle(logoBox, 10.0f);
        g.reduceClipRegion(clip);
        g.drawImage(logoImage, logoBox, RectanglePlacement::centred);
        g.restoreState();
        g.setColour(sk.accent.withAlpha(0.55f));
        g.drawRoundedRectangle(logoBox, 10.0f, 1.0f);
    }
    const bool muisca = proc.skinIndex == 4;
    const Colour oro(0xffc9962e), oroClaro(0xffe8c877), esmeralda(0xff12d67a);
    float w = r.getWidth(), h = r.getHeight();
    if (muisca)
    {
        // Piedra oscura moteada (determinista, sin parpadeo)
        Random rnd(20261231);
        for (int i = 0; i < 900; i++)
        {
            float px = rnd.nextFloat() * w, py = rnd.nextFloat() * h;
            g.setColour(Colour(rnd.nextBool() ? 0x14ffffff : 0x18000000));
            g.fillEllipse(px, py, 1.0f + rnd.nextFloat() * 2.2f,
                          1.0f + rnd.nextFloat() * 1.6f);
        }
        // Sol muisca en la cabecera, entre el titulo y los selectores
        if (solImage.isValid())
        {
            auto solBox = Rectangle<float>(386.0f, 1.0f, 86.0f, 86.0f);
            g.saveState();
            Path clip; clip.addEllipse(solBox);
            g.reduceClipRegion(clip);
            g.setOpacity(0.95f);
            g.drawImage(solImage, solBox, RectanglePlacement::centred);
            g.restoreState();
            g.setColour(oro.withAlpha(0.8f));
            g.drawEllipse(solBox, 1.4f);
        }
    }
    g.setColour(muisca ? oro : sk.accent);
    g.fillRect(0.0f, 88.0f, r.getWidth(), 2.0f);
    // Greca escalonada muisca repetida en horizontal
    auto greca = [&](float gx, float gy, float gw) {
        if (!muisca) return;
        g.setColour(oro.withAlpha(0.75f));
        for (float x = gx; x < gx + gw - 14.0f; x += 18.0f)
        {
            Path p;
            p.startNewSubPath(x, gy + 8.0f);
            p.lineTo(x + 12.0f, gy + 8.0f); p.lineTo(x + 12.0f, gy);
            p.lineTo(x + 4.0f, gy); p.lineTo(x + 4.0f, gy + 5.0f);
            p.lineTo(x + 9.0f, gy + 5.0f);
            g.strokePath(p, PathStrokeType(1.4f));
        }
    };
    auto esmeraldaRombo = [&](float cx, float cy, float s) {
        Path p;
        p.startNewSubPath(cx, cy - s); p.lineTo(cx + s * 0.7f, cy);
        p.lineTo(cx, cy + s); p.lineTo(cx - s * 0.7f, cy);
        p.closeSubPath();
        ColourGradient grad(Colour(0xff5ff2a8), cx, cy - s,
                            Colour(0xff067a3d), cx, cy + s, false);
        g.setGradientFill(grad); g.fillPath(p);
        g.setColour(oro); g.strokePath(p, PathStrokeType(1.2f));
    };
    // paneles de seccion
    auto panel = [&](Rectangle<float> b, const String& title) {
        ColourGradient pg(sk.panel.brighter(0.10f), b.getCentreX(), b.getY(),
                          sk.panel.darker(0.15f), b.getCentreX(), b.getBottom(), false);
        g.setGradientFill(pg);
        g.fillRoundedRectangle(b, 10.0f);
        g.setColour(muisca ? oro.withAlpha(0.85f) : Colour(0xff39422f));
        g.drawRoundedRectangle(b, 10.0f, muisca ? 1.4f : 1.0f);
        if (muisca)
        {
            g.setColour(oro.withAlpha(0.35f));
            g.drawRoundedRectangle(b.reduced(3.0f), 8.0f, 0.8f);
            esmeraldaRombo(b.getX() + 14.0f, b.getY() + 11.0f, 5.0f);
        }
        else
        {
            g.setColour(sk.accent);
            g.fillRoundedRectangle(Rectangle<float>(b.getX() + 10, b.getY() + 9, 18, 3), 1.5f);
        }
        g.setColour(muisca ? oroClaro : sk.muted);
        g.setFont(Font(FontOptions(12.0f, Font::bold)));
        g.drawText(title, b.withHeight(20).translated(34, 3),
                   Justification::centredLeft);
    };
    panel({12, 100, w * 0.46f, 200}, "AMPLIFICADOR");
    panel({w * 0.48f, 100, w * 0.50f, 200}, "FRECUENCIAS (EQ + ESPECTRO)");
    panel({12, 310, w * 0.46f, 168}, "CABINA - DOBLE IR PROPORCIONAL");
    panel({w * 0.48f, 310, w * 0.50f, 168}, "EFECTOS Y SALIDA");
    panel({12, 488, w - 24, h - 500}, "AFINADOR + PRUEBA NULL / FASE");
    if (muisca)
    {
        // Tunjo y aguila del diseno aprobado, como relieve tras los
        // controles (no tapan nada: los controles se pintan encima).
        if (tunjoImage.isValid())
        {
            g.saveState(); g.setOpacity(0.52f);
            g.drawImage(tunjoImage,
                        Rectangle<float>(12.0f, 100.0f, 84.0f, 380.0f),
                        RectanglePlacement::centred);
            g.restoreState();
        }
        if (aguilaImage.isValid())
        {
            g.saveState(); g.setOpacity(0.52f);
            g.drawImage(aguilaImage,
                        Rectangle<float>(w - 96.0f, 100.0f, 84.0f, 380.0f),
                        RectanglePlacement::centred);
            g.restoreState();
        }
        greca(14.0f, 92.0f, w - 28.0f);
        greca(14.0f, h - 12.0f, w - 28.0f);
        // Marco dorado doble y esmeraldas en las esquinas
        g.setColour(oro.withAlpha(0.9f));
        g.drawRect(r.reduced(2.0f), 1.6f);
        g.setColour(oro.withAlpha(0.4f));
        g.drawRect(r.reduced(5.0f), 0.8f);
        esmeraldaRombo(14.0f, 14.0f, 6.0f);
        esmeraldaRombo(w - 14.0f, 14.0f, 6.0f);
        esmeraldaRombo(14.0f, h - 18.0f, 6.0f);
        esmeraldaRombo(w - 14.0f, h - 18.0f, 6.0f);
    }
}

void JHHurtadoEditor::resized()
{
    auto r = getLocalBounds();
    float w = (float) r.getWidth();
    titleLabel.setBounds(98, 12, 300, 40);
    subtitleLabel.setBounds(100, 52, 420, 18);
    if (proc.skinIndex == 4)
    {
        // Cabecera muisca: hueco para el sol entre titulo y selectores
        distBox.setBounds(480, 26, juce::jmax(72, (int)(w - 560) - 480), 34);
    }
    else
        distBox.setBounds(430, 26, juce::jmax(100, (int)(w - 560) - 440), 34);
    skinBox.setBounds((int)(w - 560), 26, 170, 34);
    presetBox.setBounds((int)(w - 380), 26, 180, 34);
    channelBox.setBounds((int)(w - 190), 26, 174, 34);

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
             {&drive,&driveL},{&palm,&palmL},{&neural,&neuralL}}, 24, 124, ampW);
    knobRow({{&bass,&bassL},{&mid,&midL},{&treble,&trebleL},
             {&presence,&presenceL},{&chug,&chugL},{&damping,&dampingL}}, 24, 210, ampW);

    int eqX = (int)(w * 0.48f) + 12;
    int eqW = (int)(w * 0.50f) - 24;
    spectrum.setBounds(eqX, 124, eqW, 84);
    for (int i = 0; i < 7; i++)
        eqSliders[i].setBounds(eqX + i * (eqW / 7) + 8, 214, eqW / 7 - 16, 80);

    irBtn[0].setBounds(24, 344, 150, 30);
    irLabel[0].setBounds(182, 344, 220, 30);
    irBtn[1].setBounds(24, 380, 150, 30);
    irLabel[1].setBounds(182, 380, 220, 30);
    irBlend.setBounds(24, 400, 70, 52);
    irBlendL.setBounds(14, 458, 90, 16);
    irOnBtn.setBounds(416, 344, 88, 30);
    guitarsBox.setBounds(150, 416, 190, 30);
    ampBox.setBounds((int)(w * 0.46f) - 204, 104, 204, 24);
    cabBox.setBounds((int)(w * 0.46f) - 204, 314, 204, 24);
    namIn.setBounds(356, 406, 52, 44);
    namInL.setBounds(344, 392, 76, 14);
    namOut.setBounds(420, 406, 52, 44);
    namOutL.setBounds(408, 392, 76, 14);
    toneBtn.setBounds((int)(w * 0.48f) + 264, 440, 220, 28);
    namBtn.setBounds(0, 0, 0, 0);
    aiBtn.setBounds((int)(w * 0.48f) + 12, 444, 240, 28);
    // botones biblioteca/Tone3000 en el panel de cabina
    toneBtn.setBounds(110, 444, 196, 28);
    randomBtn.setBounds(314, 444, 196, 28);
    favBtn.setBounds(518, 444, 240, 28);
    randomLabel.setBounds(110, 466, 648, 12);
    dynEqBtn.setBounds(getWidth() - 264, getHeight() - 88, 240, 30);
    dynEqView.setBounds(getLocalBounds());
    pcBtn.setBounds((int)(w * 0.48f) + 264, 444, 220, 28);
    library.setBounds(getLocalBounds());

    int fxX = (int)(w * 0.48f) + 12;
    int fxW = (int)(w * 0.50f) - 24;
    knobRow({{&delayMix,&delayL},{&reverb,&reverbL},
             {&hpHz,&hpL},{&lpHz,&lpL},
             {&gateHold,&gateHoldL},{&gateRelease,&gateReleaseL},
             {&noiseRed,&noiseRedL},{&blend,&blendL},{&denoise,&denoiseL},
             {&room,&roomL},{&boost,&boostL},{&master,&masterL}}, fxX, 344, fxW);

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
