#include "DynEqView.h"
using namespace juce;

DynEqView::DynEqView(JHHurtadoProcessor& p) : proc(p)
{
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible(closeBtn);
    typeBox.addItemList({ "Campana", "Shelf graves", "Shelf agudos",
                          "Corte graves", "Corte agudos" }, 1);
    typeBox.onChange = [this] {
        setParam("dyn" + String(selected) + "Type",
                 (float)(typeBox.getSelectedId() - 1));
    };
    addAndMakeVisible(typeBox);
    auto knob = [this](Slider& s, Label& l, const String& name) {
        s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(Slider::TextBoxBelow, false, 70, 16);
        addAndMakeVisible(s);
        l.setText(name, dontSendNotification);
        l.setJustificationType(Justification::centred);
        l.setFont(Font(FontOptions(12.0f, Font::bold)));
        addAndMakeVisible(l);
    };
    knob(freqS, freqL, "Frecuencia");
    knob(gainS, gainL, "Ganancia dB");
    knob(qS, qL, "Q");
    knob(threshS, threshL, "Umbral dB");
    knob(rangeS, rangeL, "Rango din. dB");
    auto onKnob = [this](Slider& s, const String& suffix) {
        s.onValueChange = [this, &s, suffix] {
            setParam("dyn" + String(selected) + suffix, (float) s.getValue());
        };
    };
    onKnob(freqS, "Freq"); onKnob(gainS, "Gain"); onKnob(qS, "Q");
    onKnob(threshS, "Thresh"); onKnob(rangeS, "Range");
    bandLabel.setFont(Font(FontOptions(15.0f, Font::bold)));
    addAndMakeVisible(bandLabel);
    knob(sootheAmtS, sootheAmtL, "Cantidad");
    knob(sootheDepthS, sootheDepthL, "Profundidad");
    knob(sootheMixS, sootheMixL, "Mezcla");
    attachments.push_back(std::make_unique<Attachment>(proc.apvts, "sootheAmt", sootheAmtS));
    attachments.push_back(std::make_unique<Attachment>(proc.apvts, "sootheDepth", sootheDepthS));
    attachments.push_back(std::make_unique<Attachment>(proc.apvts, "sootheMix", sootheMixS));
    syncControls();
    startTimerHz(20);
}

float DynEqView::getParam(const String& id) const
{
    return proc.apvts.getRawParameterValue(id)->load();
}
void DynEqView::setParam(const String& id, float v)
{
    if (auto* par = proc.apvts.getParameter(id))
        par->setValueNotifyingHost(par->convertTo0to1(v));
}
Rectangle<float> DynEqView::plotArea() const
{
    return getLocalBounds().toFloat().reduced(24.0f)
        .withTrimmedTop(56.0f).withTrimmedBottom(210.0f);
}
float DynEqView::freqToX(float f) const
{
    auto a = plotArea();
    return a.getX() + a.getWidth()
        * (float)(std::log(f / 25.0) / std::log(18000.0 / 25.0));
}
float DynEqView::xToFreq(float x) const
{
    auto a = plotArea();
    double t = jlimit(0.0f, 1.0f, (x - a.getX()) / a.getWidth());
    return (float)(25.0 * std::pow(18000.0 / 25.0, t));
}
float DynEqView::gainToY(float db) const
{
    auto a = plotArea();
    return a.getCentreY() - db / 18.0f * (a.getHeight() / 2.0f);
}
float DynEqView::yToGain(float y) const
{
    auto a = plotArea();
    return jlimit(-18.0f, 18.0f,
                  (a.getCentreY() - y) / (a.getHeight() / 2.0f) * 18.0f);
}

void DynEqView::syncControls()
{
    String b = "dyn" + String(selected);
    freqS.setRange(25, 18000, 1); freqS.setSkewFactorFromMidPoint(1000);
    gainS.setRange(-18, 18, 0.1); qS.setRange(0.3, 10, 0.01);
    threshS.setRange(-60, 0, 0.5); rangeS.setRange(-15, 15, 0.1);
    freqS.setValue(getParam(b + "Freq"), dontSendNotification);
    gainS.setValue(getParam(b + "Gain"), dontSendNotification);
    qS.setValue(getParam(b + "Q"), dontSendNotification);
    threshS.setValue(getParam(b + "Thresh"), dontSendNotification);
    rangeS.setValue(getParam(b + "Range"), dontSendNotification);
    typeBox.setSelectedId((int) std::round(getParam(b + "Type")) + 1,
                          dontSendNotification);
    bandLabel.setText("Banda " + String(selected + 1)
        + "  (arrastra el nodo, rueda = Q, rango negativo doma solo "
          "cuando la frecuencia supera el umbral)", dontSendNotification);
}

void DynEqView::mouseDown(const MouseEvent& e)
{
    float best = 1e9f; int bestBand = selected;
    for (int i = 0; i < 6; i++)
    {
        String b = "dyn" + String(i);
        float dx = e.position.x - freqToX(getParam(b + "Freq"));
        float dy = e.position.y - gainToY(getParam(b + "Gain"));
        float d = dx * dx + dy * dy;
        if (d < best) { best = d; bestBand = i; }
    }
    if (best < 60.0f * 60.0f) { selected = bestBand; syncControls(); }
    mouseDrag(e);
}
void DynEqView::mouseDrag(const MouseEvent& e)
{
    if (!plotArea().contains(e.position)) return;
    String b = "dyn" + String(selected);
    setParam(b + "Freq", xToFreq(e.position.x));
    setParam(b + "Gain", yToGain(e.position.y));
    freqS.setValue(getParam(b + "Freq"), dontSendNotification);
    gainS.setValue(getParam(b + "Gain"), dontSendNotification);
    repaint();
}
void DynEqView::mouseWheelMove(const MouseEvent&,
                               const MouseWheelDetails& wheel)
{
    String b = "dyn" + String(selected);
    float q = jlimit(0.3f, 10.0f,
                     getParam(b + "Q") * (wheel.deltaY > 0 ? 1.15f : 0.87f));
    setParam(b + "Q", q);
    qS.setValue(q, dontSendNotification);
    repaint();
}

void DynEqView::paint(Graphics& g)
{
    g.fillAll(Colour(0xff0a0c0a));
    g.setColour(Colour(0xffe9f0e2));
    g.setFont(Font(FontOptions(20.0f, Font::bold)));
    g.drawText("EQ DINAMICO  +  SUAVIZADOR DE RESONANCIAS EN LA DI",
               24, 14, getWidth() - 160, 28, Justification::centredLeft);
    auto a = plotArea();
    g.setColour(Colour(0xff10140f));
    g.fillRoundedRectangle(a, 8.0f);
    g.setColour(Colour(0xff39422f));
    g.drawRoundedRectangle(a, 8.0f, 1.0f);
    // rejilla
    g.setFont(10.0f);
    const double freqs[] = {50,100,200,500,1000,2000,4000,8000,16000};
    for (double f : freqs)
    {
        float x = freqToX((float) f);
        g.setColour(Colour(0xff1e261c));
        g.drawVerticalLine((int) x, a.getY(), a.getBottom());
        g.setColour(Colour(0xff8a9782));
        g.drawText(f >= 1000 ? String(f / 1000, 0) + "k" : String((int) f),
                   (int) x - 14, (int) a.getBottom() + 2, 28, 12,
                   Justification::centred);
    }
    for (float db : {-12.0f, -6.0f, 0.0f, 6.0f, 12.0f})
    {
        float y = gainToY(db);
        g.setColour(db == 0 ? Colour(0xff39422f) : Colour(0xff1e261c));
        g.drawHorizontalLine((int) y, a.getX(), a.getRight());
    }
    // analizador de espectro detras
    Path spec;
    int bins = JHHurtadoProcessor::fftSize / 2;
    for (int i = 2; i < bins; i++)
    {
        double f = i * 48000.0 / JHHurtadoProcessor::fftSize;
        if (f < 25 || f > 18000) continue;
        float x = freqToX((float) f);
        float db = proc.spectrum[i].load();
        float y = a.getBottom()
            - jlimit(0.0f, 1.0f, (db + 90.0f) / 70.0f) * a.getHeight();
        if (spec.isEmpty()) spec.startNewSubPath(x, y);
        else spec.lineTo(x, y);
    }
    g.setColour(Colour(0x668be000));
    g.strokePath(spec, PathStrokeType(1.2f));
    // curva del EQ (aproximacion visual por bandas) + dinamica en vivo
    auto curveDb = [this](float f, bool dynamic) {
        double sum = 0;
        for (int i = 0; i < 6; i++)
        {
            String b = "dyn" + String(i);
            float bf = getParam(b + "Freq");
            float gain = getParam(b + "Gain")
                + (dynamic ? proc.dynGain[i].load() : 0.0f);
            float q = getParam(b + "Q");
            int type = (int) std::round(getParam(b + "Type"));
            double oct = std::log2(f / bf);
            if (type == 0)
                sum += gain * std::exp(-oct * oct * q * q * 1.4);
            else if (type == 1)
                sum += gain / (1.0 + std::exp(oct * 3.0));
            else if (type == 2)
                sum += gain / (1.0 + std::exp(-oct * 3.0));
            else if (type == 3)
                sum += oct < 0 ? oct * 12.0 * q : 0.0;
            else
                sum += oct > 0 ? -oct * 12.0 * q : 0.0;
        }
        return (float) sum;
    };
    for (int pass = 0; pass < 2; pass++)
    {
        Path curve;
        for (float x = a.getX(); x <= a.getRight(); x += 3.0f)
        {
            float y = gainToY(jlimit(-18.0f, 18.0f,
                                     curveDb(xToFreq(x), pass == 1)));
            if (curve.isEmpty()) curve.startNewSubPath(x, y);
            else curve.lineTo(x, y);
        }
        g.setColour(pass == 0 ? Colour(0xff5a6b4a) : Colour(0xff8be000));
        g.strokePath(curve, PathStrokeType(pass == 0 ? 1.4f : 2.4f));
    }
    // reduccion del suavizador DI (curva roja bajo el cero)
    Path red;
    for (int i = 0; i < 12; i++)
    {
        float f = 300.0f * std::pow(30.0f, (float) i / 11.0f);
        float x = freqToX(f);
        float y = gainToY(proc.sootheRed[i].load());
        if (red.isEmpty()) red.startNewSubPath(x, gainToY(0));
        red.lineTo(x, y);
    }
    red.lineTo(freqToX(9000.0f), gainToY(0));
    g.setColour(Colour(0x55ff5544));
    g.fillPath(red);
    g.setColour(Colour(0xffff7766));
    g.setFont(11.0f);
    g.drawText("rojo = lo que el suavizador quita en la DI",
               (int) a.getX() + 8, (int) a.getY() + 6, 340, 14,
               Justification::centredLeft);
    // nodos
    for (int i = 0; i < 6; i++)
    {
        String b = "dyn" + String(i);
        float x = freqToX(getParam(b + "Freq"));
        float y = gainToY(getParam(b + "Gain"));
        bool sel = i == selected;
        g.setColour(sel ? Colour(0xff8be000) : Colour(0xffcfe8a8));
        g.fillEllipse(x - (sel ? 9.0f : 7.0f), y - (sel ? 9.0f : 7.0f),
                      sel ? 18.0f : 14.0f, sel ? 18.0f : 14.0f);
        g.setColour(Colours::black);
        g.setFont(Font(FontOptions(11.0f, Font::bold)));
        g.drawText(String(i + 1), (int) x - 8, (int) y - 7, 16, 14,
                   Justification::centred);
    }
}

void DynEqView::resized()
{
    closeBtn.setBounds(getWidth() - 110, 12, 86, 30);
    int y = getHeight() - 196;
    bandLabel.setBounds(24, y, getWidth() - 48, 22);
    typeBox.setBounds(24, y + 28, 170, 30);
    int x = 24, ky = y + 66, kw = 110;
    auto place = [&](Slider& s, Label& l) {
        s.setBounds(x, ky, kw, 74); l.setBounds(x, ky + 72, kw, 16);
        x += kw + 8;
    };
    place(freqS, freqL); place(gainS, gainL); place(qS, qL);
    place(threshS, threshL); place(rangeS, rangeL);
    x += 30;
    place(sootheAmtS, sootheAmtL);
    place(sootheDepthS, sootheDepthL);
    place(sootheMixS, sootheMixL);
}
