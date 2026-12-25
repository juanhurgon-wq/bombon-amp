#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

static AudioParameterFloat* pf(const String& id, const String& name,
                               float lo, float hi, float def)
{
    return new AudioParameterFloat(ParameterID(id, 1), name,
                                   NormalisableRange<float>(lo, hi), def);
}
static AudioParameterFloat* pfStep(const String& id, const String& name,
                                   float lo, float hi, float def)
{
    return new AudioParameterFloat(ParameterID(id, 1), name,
                                   NormalisableRange<float>(lo, hi, 1.0f), def);
}

AudioProcessorValueTreeState::ParameterLayout JHHurtadoProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> params;
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("input",    "Entrada dB",   -24, 24, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("gate",     "Puerta dB",    -80, -20, -55)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("drive",    "Drive",        0, 1, 0.35f)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("neural",   "Neuronal",     0, 1, 0.0f)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pfStep("channel",  "Canal",        0, 2, 1)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("damping",  "Damping",      0, 1, 0.5f)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("bass",     "Graves",       0, 1, 0.5f)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("mid",      "Medios",       0, 1, 0.5f)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("treble",   "Agudos",       0, 1, 0.5f)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("presence", "Presencia",    0, 1, 0.5f)));
    const char* eqNames[7] = {"EQ 80","EQ 200","EQ 500","EQ 1k","EQ 2k","EQ 4k","EQ 8k"};
    for (int i = 0; i < 7; i++)
        params.push_back(std::unique_ptr<RangedAudioParameter>(
            pf("eq" + String(i), eqNames[i], -12, 12, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("irBlend",  "Mezcla IR",    0, 1, 0.5f)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pfStep("irOn",     "Cabina on",    0, 1, 1)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("delayMix", "Delay",        0, 0.8f, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("delayMs",  "Delay ms",     40, 1200, 320)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("reverb",   "Reverb",       0, 0.8f, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("boost",    "Chute salida", 0, 1, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("master",   "Master dB",    -30, 6, -6)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("chug",     "Chug",         0, 1, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("hpHz",     "Pasa-altos Hz",20, 250, 75)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("lpHz",     "Pasa-bajos Hz",3000, 18000, 12000)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("palm",     "Palm mute",    0, 1, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("pedal",    "Pedal TS",     0, 1, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pfStep("distType", "Distorsion",   0, 3, 0)));
    return { params.begin(), params.end() };
}

JHHurtadoProcessor::JHHurtadoProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", AudioChannelSet::stereo(), true)
          .withOutput("Output", AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "JHHurtado", createLayout())
{
    for (auto& s : spectrum) s.store(-100.0f);
    irData[0] = jh::makeSyntheticCabIR(48000, 0.4f);
    irData[1] = jh::makeSyntheticCabIR(48000, 0.8f);
}

bool JHHurtadoProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    auto in = layouts.getMainInputChannelSet();
    auto out = layouts.getMainOutputChannelSet();
    return (in == AudioChannelSet::mono() || in == AudioChannelSet::stereo())
        && out == AudioChannelSet::stereo();
}

void JHHurtadoProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    ampL.prepare(sampleRate);
    ampR.prepare(sampleRate);
    tuner.prepare(sampleRate);
    if (irPath[0].isEmpty()) irData[0] = jh::makeSyntheticCabIR(sampleRate, 0.4f);
    if (irPath[1].isEmpty()) irData[1] = jh::makeSyntheticCabIR(sampleRate, 0.8f);
    irDirty = true;
    rebuildIRs();
    // latencia declarada: oversampling + bloque de convolucion
    // medida real en VM a 48 kHz: pico a 183 muestras con IR
    setLatencySamples((int) std::round(183.0 * sampleRate / 48000.0));
}

void JHHurtadoProcessor::rebuildIRs()
{
    if (!irDirty) return;
    irDirty = false;
    auto a = irData[0];
    auto b = jh::alignIR(irData[0], irData[1]); // alineacion de fase
    ampL.conv1.loadIR(a); ampL.conv2.loadIR(b);
    ampR.conv1.loadIR(a); ampR.conv2.loadIR(b);
}

void JHHurtadoProcessor::loadIRFile(int slot, const File& file)
{
    AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> reader(fm.createReaderFor(file));
    if (!reader) return;
    int len = (int) jmin<int64>(reader->lengthInSamples, (int64)(currentSampleRate * 0.5));
    AudioBuffer<float> buf((int) reader->numChannels, len);
    reader->read(&buf, 0, len, 0, true, true);
    std::vector<float> mono(len, 0.0f);
    for (int ch = 0; ch < buf.getNumChannels(); ch++)
        for (int i = 0; i < len; i++)
            mono[i] += buf.getSample(ch, i) / (float) buf.getNumChannels();
    // normalizar por energia para no disparar el nivel
    double e = 0; for (float v : mono) e += (double) v * v;
    if (e > 0) { float g = (float)(0.55 / std::sqrt(e)); for (auto& v : mono) v *= g; }
    {
        ScopedLock lock(irLock);
        irData[slot] = mono;
        irPath[slot] = file.getFullPathName();
        irName[slot] = file.getFileName();
        irDirty = true;
    }
}

void JHHurtadoProcessor::pushSpectrum(float x)
{
    fftFifo[fftPos++] = x;
    if (fftPos < fftSize) return;
    fftPos = 0;
    std::vector<std::complex<float>> buf(fftSize);
    for (int i = 0; i < fftSize; i++)
    {
        float w = 0.5f - 0.5f * std::cos(2.0f * MathConstants<float>::pi * i / (fftSize - 1));
        buf[i] = fftFifo[i] * w;
    }
    jh::fft(buf, false);
    for (int i = 0; i < fftSize / 2; i++)
    {
        float mag = std::abs(buf[i]) / fftSize;
        float db = 20.0f * std::log10(mag + 1e-9f);
        float prev = spectrum[i].load();
        spectrum[i].store(jmax(db, prev - 1.5f)); // caida suave
    }
}

void JHHurtadoProcessor::processBlock(AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    {
        ScopedLock lock(irLock);
        rebuildIRs();
    }
    auto get = [&](const char* id) {
        return apvts.getRawParameterValue(id)->load();
    };
    jh::Params p;
    p.inputGainDb = get("input");  p.gateDb = get("gate");
    p.drive = get("drive");        p.neural = get("neural");
    p.channel = (int) std::round(get("channel"));
    p.damping = get("damping");
    p.bass = get("bass"); p.mid = get("mid");
    p.treble = get("treble"); p.presence = get("presence");
    for (int i = 0; i < 7; i++) p.eqDb[i] = get(("eq" + String(i)).toRawUTF8());
    p.irBlend = get("irBlend"); p.irOn = get("irOn") > 0.5f;
    p.delayMix = get("delayMix"); p.delayMs = get("delayMs");
    p.reverbMix = get("reverb"); p.boost = get("boost");
    p.masterDb = get("master");
    p.chug = get("chug"); p.hpHz = get("hpHz"); p.lpHz = get("lpHz");
    p.palm = get("palm"); p.pedal = get("pedal");
    p.distType = (int) std::round(get("distType"));
    ampL.updateTone(p);
    ampR.updateTone(p);

    int n = buffer.getNumSamples();
    int inCh = getTotalNumInputChannels();
    float inPeak = 0, outPeak = 0;
    for (int i = 0; i < n; i++)
    {
        float inL = buffer.getSample(0, i);
        float inR = inCh > 1 ? buffer.getSample(1, i) : inL;
        inPeak = jmax(inPeak, std::abs(inL));
        tuner.push(inL);
        float outL = ampL.process(inL, p);
        float outR = ampR.process(inR, p);
        buffer.setSample(0, i, outL);
        if (buffer.getNumChannels() > 1) buffer.setSample(1, i, outR);
        outPeak = jmax(outPeak, std::abs(outL));
        pushSpectrum(outL);
    }
    inLevel.store(inPeak);
    outLevel.store(outPeak);
    if ((tunerCounter += n) >= 2048) { tunerCounter = 0; tunerHz.store((float) tuner.estimateHz()); }
}

const std::vector<JHHurtadoProcessor::Preset>& JHHurtadoProcessor::factoryPresets()
{
    static const std::vector<Preset> presets = {
        { "Limpio cristal",   {{"channel",0},{"drive",0.08f},{"neural",0},{"reverb",0.25f},{"master",-4}} },
        { "Crunch neuronal",  {{"channel",1},{"drive",0.35f},{"neural",0.45f},{"delayMix",0.16f},{"reverb",0.2f},{"master",-9}} },
        { "High gain",        {{"channel",2},{"drive",0.8f},{"gate",-45},{"bass",0.62f},{"mid",0.38f},{"treble",0.6f},{"presence",0.65f},{"boost",0.4f},{"palm",0.6f},{"pedal",0.5f},{"distType",1},{"master",-10}} },
        { "Solo con chute",   {{"channel",2},{"drive",0.65f},{"neural",0.3f},{"delayMix",0.28f},{"delayMs",380},{"reverb",0.3f},{"boost",0.7f},{"mid",0.62f},{"master",-9}} },
        { "Sneap metal",      {{"channel",2},{"drive",0.72f},{"gate",-48},{"bass",0.55f},{"mid",0.42f},{"treble",0.58f},{"presence",0.6f},{"damping",0.7f},{"chug",0.65f},{"hpHz",80},{"lpHz",11000},{"eq2",-2.5f},{"irBlend",0.35f},{"boost",0.25f},{"palm",0.75f},{"pedal",0.6f},{"master",-10}} },
        { "Palm mute potente",{{"channel",2},{"drive",0.68f},{"gate",-48},{"bass",0.5f},{"mid",0.48f},{"treble",0.6f},{"presence",0.68f},{"damping",0.75f},{"chug",0.8f},{"hpHz",85},{"lpHz",11500},{"palm",0.9f},{"pedal",0.75f},{"distType",3},{"boost",0.2f},{"master",-10}} },
        { "Fuzz",             {{"channel",1},{"drive",0.55f},{"gate",-50},{"bass",0.6f},{"mid",0.45f},{"treble",0.5f},{"distType",2},{"master",-11}} },
        { "Ritmica seca",     {{"channel",1},{"drive",0.5f},{"gate",-42},{"delayMix",0},{"reverb",0.05f},{"damping",0.8f},{"palm",0.85f},{"pedal",0.7f},{"distType",3},{"chug",0.6f},{"master",-9}} },
    };
    return presets;
}

void JHHurtadoProcessor::applyPreset(int index)
{
    if (index < 0 || index >= (int) factoryPresets().size()) return;
    // primero todo a valores de fabrica: un preset no hereda restos del anterior
    for (auto* param : getParameters())
        if (auto* ranged = dynamic_cast<RangedAudioParameter*>(param))
            param->setValueNotifyingHost(ranged->getDefaultValue());
    for (auto& kv : factoryPresets()[index].values)
        if (auto* param = apvts.getParameter(kv.first))
            param->setValueNotifyingHost(param->convertTo0to1(kv.second));
}

void JHHurtadoProcessor::getStateInformation(MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("skin", skinIndex, nullptr);
    state.setProperty("namPath", namPath, nullptr);
    state.setProperty("irPath0", irPath[0], nullptr);
    state.setProperty("irPath1", irPath[1], nullptr);
    std::unique_ptr<XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void JHHurtadoProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (!xml) return;
    auto state = ValueTree::fromXml(*xml);
    apvts.replaceState(state);
    skinIndex = (int) state.getProperty("skin", 0);
    namPath = state.getProperty("namPath").toString();
    for (int slot = 0; slot < 2; slot++)
    {
        auto path = state.getProperty("irPath" + String(slot)).toString();
        if (path.isNotEmpty() && File(path).existsAsFile())
            loadIRFile(slot, File(path));
    }
}

AudioProcessorEditor* JHHurtadoProcessor::createEditor()
{
    return new JHHurtadoEditor(*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JHHurtadoProcessor();
}
