#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>
#include <sstream>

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
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("lpHz",     "Anti-fizz Hz",3000, 18000, 9500)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("palm",     "Palm mute",    0, 1, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("pedal",    "Pedal TS",     0, 1, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pfStep("distType", "Distorsion",   0, 3, 0)));
    // Anadidos al final: las sesiones viejas conservan sus parametros.
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("gateHold",    "Puerta hold ms",    0, 200, 40)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("gateRelease", "Puerta release ms", 10, 300, 60)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pfStep("guitars", "Guitarras", 0, 2, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("noiseRed", "Anti-ruido", 0, 1, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("blend", "Blend limpio", 0, 1, 0)));
    // Amplificadores/cabinets reales (al final: sesiones viejas compatibles)
    params.push_back(std::unique_ptr<RangedAudioParameter>(pfStep("ampMode", "Amplificador", 0, 1, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("namIn",  "Captura entrada dB", -24, 24, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("namOut", "Captura salida dB",  -24, 24, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pfStep("cabMode", "Cabinet", 0, 1, 0)));
    // Reductor de ruido de la DI (al final: sesiones viejas compatibles;
    // defecto musical 0,6: limpia el hiss de la guitarra antes del ampli)
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("denoise", "Limpiar DI (ruido y masa)", 0, 1, 0.6f)));
    // Prueba Null / Fase (al final: sesiones viejas compatibles).
    // 0 apagada, 1 medir, 2 escuchar solo la diferencia,
    // 3 bypass seco alineado a la latencia declarada.
    params.push_back(std::unique_ptr<RangedAudioParameter>(pfStep("nullMode", "Prueba Null", 0, 3, 0)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pfStep("nullAdj", "Null ajuste muestras", -128, 128, 0)));
    // Sala de mezcla + EQ dinamico + suavizador DI (al final: compatibles)
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("roomMix", "Sala de mezcla", 0, 1, 0.15f)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("sootheAmt", "Suavizador DI cantidad", 0, 1, 0.35f)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("sootheDepth", "Suavizador DI profundidad", 0, 1, 0.5f)));
    params.push_back(std::unique_ptr<RangedAudioParameter>(pf("sootheMix", "Suavizador DI mezcla", 0, 1, 1.0f)));
    {
        const float df[6] = {80, 250, 700, 1800, 3500, 8000};
        const float dt[6] = {1, 0, 0, 0, 0, 2};
        for (int i = 0; i < 6; i++)
        {
            String b = "dyn" + String(i);
            params.push_back(std::unique_ptr<RangedAudioParameter>(pf(b+"Freq", "EQ din banda "+String(i+1)+" Hz", 25, 18000, df[i])));
            params.push_back(std::unique_ptr<RangedAudioParameter>(pf(b+"Gain", "EQ din banda "+String(i+1)+" dB", -18, 18, 0)));
            params.push_back(std::unique_ptr<RangedAudioParameter>(pf(b+"Q", "EQ din banda "+String(i+1)+" Q", 0.3f, 10, 1.0f)));
            params.push_back(std::unique_ptr<RangedAudioParameter>(pfStep(b+"Type", "EQ din banda "+String(i+1)+" tipo", 0, 4, dt[i])));
            params.push_back(std::unique_ptr<RangedAudioParameter>(pf(b+"Thresh", "EQ din banda "+String(i+1)+" umbral dB", -60, 0, -24)));
            params.push_back(std::unique_ptr<RangedAudioParameter>(pf(b+"Range", "EQ din banda "+String(i+1)+" rango dB", -15, 15, i == 4 ? -4.0f : 0.0f)));
        }
    }
    return { params.begin(), params.end() };
}

JHHurtadoProcessor::JHHurtadoProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", AudioChannelSet::stereo(), true)
          .withOutput("Output", AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "JHHurtado", createLayout())
{
    for (auto& s : spectrum) s.store(-100.0f);
    irSynthetic[0] = jh::makeSyntheticCabIR(48000, 0.4f);
    irSynthetic[1] = jh::makeSyntheticCabIR(48000, 0.8f);
    loadFactoryIRs();      // cabinets reales CC0 en las ranuras externas
    loadFactoryNam(0);     // captura real lista al cambiar a modo captura
    // Carga headless para pruebas automatizadas (REAPER sin GUI): rutas por
    // entorno. En uso normal se carga desde la ventana o arrastrando.
    if (auto* env = std::getenv("JH_NAM_PATH"); env && File(env).existsAsFile())
        namEnvOverride = loadNamFile(File(env));
    else if (auto* env = std::getenv("JH_FACTORY_NAM"); env)
        namEnvOverride = loadFactoryNam(std::atoi(env));
    if (auto* env = std::getenv("JH_IR_A"); env && File(env).existsAsFile())
        loadIRFile(0, File(env));
    if (auto* env = std::getenv("JH_IR_B"); env && File(env).existsAsFile())
        loadIRFile(1, File(env));
}

bool JHHurtadoProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    auto in = layouts.getMainInputChannelSet();
    auto out = layouts.getMainOutputChannelSet();
    return (in == AudioChannelSet::mono() || in == AudioChannelSet::stereo())
        && out == AudioChannelSet::stereo();
}

void JHHurtadoProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    currentBlockSize = jmax(1, samplesPerBlock);
    for (int v = 0; v < 4; v++)
    {
        voiceIn[v].assign((size_t) currentBlockSize, 0.0f);
        voiceAmp[v].assign((size_t) currentBlockSize, 0.0f);
    }
    keyBuf.assign((size_t) currentBlockSize, 0.0f);
    monoBuf.assign((size_t) currentBlockSize, 0.0f);
    inLBuf.assign((size_t) currentBlockSize, 0.0f);
    inRBuf.assign((size_t) currentBlockSize, 0.0f);
    dryLBuf.assign((size_t) currentBlockSize, 0.0f);
    dryRBuf.assign((size_t) currentBlockSize, 0.0f);
    nullRingL.assign(16384, 0.0f);
    nullRingR.assign(16384, 0.0f);
    nullRingPos = 0;
    nullSxx = nullSxy = nullSyy = 0;
    nullAutoGain = 1.0f;
    const float apFreq[4] = {0.0f, 2600.0f, 3400.0f, 0.0f}; // solo agudos: mono solido
    for (int v = 0; v < 4; v++)
    {
        voices[v].prepare(sampleRate, 1.0f);
        voices[v].voiceApFreq = apFreq[v];
        if (apFreq[v] > 0)
        {
            voices[v].voiceAp1.allpass(sampleRate, apFreq[v], 0.707);
            voices[v].voiceAp2.allpass(sampleRate, apFreq[v] * 2.7, 0.707);
        }
    }
    voiceParamsInit = false;
    fxDelayL.prepare(sampleRate); fxDelayR.prepare(sampleRate);
    fxReverbL.prepare(sampleRate, 1.0f);
    roomL.prepare(sampleRate, 0.42f);   // sala corta de mezcla
    roomR.prepare(sampleRate, 0.45f);
    dynEq.prepare(sampleRate);
    smoother.prepare(sampleRate);
    fxReverbR.prepare(sampleRate, 1.027f); // reverb descorrelacionada = anchura
    blendDelay = (int) std::round(232.0 * sampleRate / 48000.0); // onset medido +229
    blendBuf.assign((size_t) std::round(1024.0 * sampleRate / 48000.0) + 1, 0.0f);
    blendPos = 0;
    blendHp.highpass(sampleRate, 120, 0.707);
    blendLp.lowpass(sampleRate, 6000, 0.707);
    denoiseL.prepare(sampleRate); denoiseR.prepare(sampleRate);
    tuner.prepare(sampleRate);
    irSynthetic[0] = jh::makeSyntheticCabIR(sampleRate, 0.4f);
    irSynthetic[1] = jh::makeSyntheticCabIR(sampleRate, 0.8f);
    // Si cambia la frecuencia de muestreo, la captura se recarga para ella
    // (NeuralAudio ajusta WaveNet al cargar) y las IR externas se releen.
    if (namPath.isNotEmpty() && File(namPath).existsAsFile())
        loadNamFile(File(namPath));
    else
        loadFactoryNam(factoryNamIndex);
    bool anyExternalIR = false;
    for (int slot = 0; slot < 2; slot++)
        if (irPath[slot].isNotEmpty() && File(irPath[slot]).existsAsFile())
        { loadIRFile(slot, File(irPath[slot])); anyExternalIR = true; }
    if (!anyExternalIR) loadFactoryIRs();
    irDirty = true;
    lastCabMode = -1;
    rebuildIRs(0);
    // latencia declarada: oversampling + convolucion (183 medido a 48 kHz)
    // + lookahead del gate (64). Verificado por impulso en las pruebas.
    setLatencySamples((int) std::round(247.0 * sampleRate / 48000.0));
}

void JHHurtadoProcessor::rebuildIRs(int cabMode)
{
    if (!irDirty && cabMode == lastCabMode) return;
    irDirty = false;
    lastCabMode = cabMode;
    // Cabinet interno A/B de fabrica, o IR externa cargada (si falta una
    // ranura externa se usa la interna de ese lado: nunca silencio).
    auto pick = [&](int slot) {
        if (cabMode == 1 && !irData[slot].empty()) return irData[slot];
        return irSynthetic[slot];
    };
    auto a = pick(0);
    auto b = jh::alignIR(a, pick(1)); // alineacion de fase A/B por correlacion
    for (auto& v : voices) { v.conv1.loadIR(a); v.conv2.loadIR(b); }
}

void JHHurtadoProcessor::requestFadeDip()
{
    // Rampa anti-click: baja a silencio en ~5 ms y vuelve a subir. El
    // procesador la aplica a la salida al cambiar de ampli o de captura.
    fadeTarget = 0.0f;
}

bool JHHurtadoProcessor::loadNamFile(const File& file)
{
#ifdef JH_ENABLE_NAM
    // Una instancia por voz (quad = 4 cadenas independientes). Se crean
    // fuera del hilo de audio y se intercambian con lock + rampa.
    std::unique_ptr<NeuralAudio::NeuralModel> models[4];
    float inCal = 0.0f, outCal = 0.0f;
    for (int v = 0; v < 4; v++)
    {
        NeuralAudio::NeuralModelLoader loader;
        loader.SetExternalSampleRate((float) currentSampleRate);
        loader.SetDefaultMaxAudioBufferSize(jmax(512, currentBlockSize));
        loader.SetAudioInputLevelDBu(12.0f);
        models[v].reset(loader.CreateFromFile(
            std::filesystem::path(file.getFullPathName().toStdString())));
        if (!models[v]) return false;
        inCal = models[v]->GetRecommendedInputDBAdjustment();
        outCal = models[v]->GetRecommendedOutputDBAdjustment();
    }
    {
        ScopedLock lock(namLock);
        for (int v = 0; v < 4; v++) namModels[v] = std::move(models[v]);
        namPath = file.getFullPathName();
        namName = file.getFileName();
    }
    namInCalDb.store(jlimit(-24.0f, 24.0f, inCal));
    namOutCalDb.store(jlimit(-24.0f, 24.0f, outCal));
    namLoaded.store(true);
    requestFadeDip();
    return true;
#else
    juce::ignoreUnused(file);
    return false;
#endif
}

const char* JHHurtadoProcessor::factoryNamName(int index)
{
    // Nombres genericos en la UI (sin marcas); procedencia en CREDITOS-LICENCIAS.txt
    static const char* names[numFactoryNam] = {
        "Captura: High-gain bloque", "Captura: High-gain rojo",
        "Captura: Crunch britanico", "Captura: Crunch moderno",
        "Captura: Crunch plexi", "Captura: Limpio brillante",
        "Captura: Limpio chime" };
    return names[jlimit(0, numFactoryNam - 1, index)];
}

bool JHHurtadoProcessor::loadNamData(const void* data, int size, const String& name)
{
#ifdef JH_ENABLE_NAM
    std::unique_ptr<NeuralAudio::NeuralModel> models[4];
    float inCal = 0.0f, outCal = 0.0f;
    for (int v = 0; v < 4; v++)
    {
        NeuralAudio::NeuralModelLoader loader;
        loader.SetExternalSampleRate((float) currentSampleRate);
        loader.SetDefaultMaxAudioBufferSize(jmax(512, currentBlockSize));
        loader.SetAudioInputLevelDBu(12.0f);
        std::istringstream stream(std::string((const char*) data, (size_t) size));
        models[v].reset(loader.CreateFromStream(stream, ".nam"));
        if (!models[v]) return false;
        inCal = models[v]->GetRecommendedInputDBAdjustment();
        outCal = models[v]->GetRecommendedOutputDBAdjustment();
    }
    {
        ScopedLock lock(namLock);
        for (int v = 0; v < 4; v++) namModels[v] = std::move(models[v]);
        namPath.clear();
        namName = name;
    }
    namInCalDb.store(jlimit(-24.0f, 24.0f, inCal));
    namOutCalDb.store(jlimit(-24.0f, 24.0f, outCal));
    namLoaded.store(true);
    requestFadeDip();
    return true;
#else
    juce::ignoreUnused(data, size, name);
    return false;
#endif
}

bool JHHurtadoProcessor::loadFactoryNam(int index)
{
    struct Asset { const char* data; int size; };
    const Asset assets[numFactoryNam] = {
        { BinaryData::highgainbloque_nam, BinaryData::highgainbloque_namSize },
        { BinaryData::highgainrojo_nam, BinaryData::highgainrojo_namSize },
        { BinaryData::crunchbritanico_nam, BinaryData::crunchbritanico_namSize },
        { BinaryData::crunchmoderno_nam, BinaryData::crunchmoderno_namSize },
        { BinaryData::crunchplexi_nam, BinaryData::crunchplexi_namSize },
        { BinaryData::limpiobrillante_nam, BinaryData::limpiobrillante_namSize },
        { BinaryData::limpiochime_nam, BinaryData::limpiochime_namSize } };
    index = jlimit(0, numFactoryNam - 1, index);
    factoryNamIndex = index;
    bool ok = loadNamData(assets[index].data, assets[index].size,
                          factoryNamName(index));
    if (ok)
    {
        // Estas capturas no traen metadatos de loudness/calibrado: ajuste de
        // salida medido en REAPER con la DI real para igualar sonoridad con
        // el ampli propio (sin esto sonaban 3-17 dB bajas).
        static const float trimDb[numFactoryNam] = { 16, 13, 3, 12, 3, 16, 4 };
        namOutCalDb.store(namOutCalDb.load() + trimDb[index]);
    }
    return ok;
}

void JHHurtadoProcessor::loadFactoryIRs()
{
    // Pareja de fabrica: A = 4x12 V30 (cuerpo/high-gain),
    // B = 4x12 Greenback (brillo/crunch), alineadas en fase al mezclar.
    auto loadMem = [this](int slot, const char* data, int size, const String& name) {
        AudioFormatManager fm;
        fm.registerBasicFormats();
        auto stream = std::make_unique<MemoryInputStream>(data, (size_t) size, false);
        std::unique_ptr<AudioFormatReader> reader(fm.createReaderFor(std::move(stream)));
        if (!reader) return;
        int len = (int) reader->lengthInSamples;
        AudioBuffer<float> buf((int) reader->numChannels, len);
        reader->read(&buf, 0, len, 0, true, true);
        std::vector<float> mono((size_t) len, 0.0f);
        for (int ch = 0; ch < buf.getNumChannels(); ch++)
            for (int i = 0; i < len; i++)
                mono[(size_t) i] += buf.getSample(ch, i) / (float) buf.getNumChannels();
        if (std::abs(reader->sampleRate - currentSampleRate) > 1.0)
        {
            double ratio = currentSampleRate / reader->sampleRate;
            std::vector<float> rs((size_t) std::round(len * ratio), 0.0f);
            for (size_t i = 0; i < rs.size(); i++)
            {
                double pos = (double) i / ratio;
                size_t j = (size_t) pos;
                float frac = (float) (pos - (double) j);
                float a = mono[std::min(j, mono.size() - 1)];
                float b = mono[std::min(j + 1, mono.size() - 1)];
                rs[i] = a + (b - a) * frac;
            }
            mono = std::move(rs);
        }
        double e = 0; for (float v : mono) e += (double) v * v;
        if (e > 0) { float g = (float)(0.55 / std::sqrt(e)); for (auto& v : mono) v *= g; }
        ScopedLock lock(irLock);
        irData[slot] = mono;
        irName[slot] = name;
        irDirty = true;
    };
    loadMem(0, BinaryData::cabina4x12v30_wav, BinaryData::cabina4x12v30_wavSize,
            "4x12 V30 real (fabrica)");
    loadMem(1, BinaryData::cabina4x12greenback_wav, BinaryData::cabina4x12greenback_wavSize,
            "4x12 Greenback real (fabrica)");
}

bool JHHurtadoProcessor::loadIRFile(int slot, const File& file)
{
    AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> reader(fm.createReaderFor(file));
    if (!reader) return false;
    int len = (int) std::min<long long>(reader->lengthInSamples,
                                        (long long)(reader->sampleRate * 0.5));
    AudioBuffer<float> buf((int) reader->numChannels, len);
    reader->read(&buf, 0, len, 0, true, true);
    std::vector<float> mono(len, 0.0f);
    for (int ch = 0; ch < buf.getNumChannels(); ch++)
        for (int i = 0; i < len; i++)
            mono[i] += buf.getSample(ch, i) / (float) buf.getNumChannels();
    // Remuestreo lineal a la frecuencia del proyecto (IR de 44,1 en sesion
    // de 48 kHz sonaria desafinada y con la fase corrida si no se hace).
    if (std::abs(reader->sampleRate - currentSampleRate) > 1.0)
    {
        double ratio = currentSampleRate / reader->sampleRate;
        std::vector<float> rs((size_t) std::round(len * ratio), 0.0f);
        for (size_t i = 0; i < rs.size(); i++)
        {
            double pos = (double) i / ratio;
            size_t j = (size_t) pos;
            float frac = (float) (pos - (double) j);
            float a = mono[std::min(j, mono.size() - 1)];
            float b = mono[std::min(j + 1, mono.size() - 1)];
            rs[i] = a + (b - a) * frac;
        }
        mono = std::move(rs);
    }
    // Recorte del silencio inicial: el onset queda al principio (fase y
    // latencia correctas al mezclar A/B y con el blend limpio).
    float peak = 0.0f;
    for (float v : mono) peak = jmax(peak, std::abs(v));
    if (peak > 0)
    {
        size_t start = 0;
        while (start < mono.size() && std::abs(mono[start]) < peak * 0.001f) start++;
        start = start > 4 ? start - 4 : 0;
        if (start > 0) mono.erase(mono.begin(), mono.begin() + (long) start);
    }
    // normalizar por energia para no disparar el nivel (misma referencia
    // que los cabinets internos: mezclar/comparar a igual sonoridad)
    double e = 0; for (float v : mono) e += (double) v * v;
    if (e > 0) { float g = (float)(0.55 / std::sqrt(e)); for (auto& v : mono) v *= g; }
    {
        ScopedLock lock(irLock);
        irData[slot] = mono;
        irPath[slot] = file.getFullPathName();
        irName[slot] = file.getFileName();
        irDirty = true;
    }
    return peak > 0.0f;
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
    p.gateHoldMs = get("gateHold"); p.gateReleaseMs = get("gateRelease");
    p.palm = get("palm"); p.pedal = get("pedal");
    p.distType = (int) std::round(get("distType"));
    p.guitars = (int) std::round(get("guitars"));
    p.noiseRed = get("noiseRed"); p.blend = get("blend");
    p.ampMode = (int) std::round(get("ampMode"));
    p.namInDb = get("namIn"); p.namOutDb = get("namOut");
    p.cabMode = (int) std::round(get("cabMode"));
    p.denoise = get("denoise");
    const int nullMode = (int) std::round(get("nullMode"));
    const int nullAdj = (int) std::round(get("nullAdj"));
    const float roomMix = get("roomMix");
    const float sootheAmt = get("sootheAmt"), sootheDepth = get("sootheDepth"),
                sootheMix = get("sootheMix");
    jh::DynEqBand dynBands[6];
    for (int i = 0; i < 6; i++)
    {
        String b = "dyn" + String(i);
        dynBands[i].freq = get((b+"Freq").toRawUTF8());
        dynBands[i].gainDb = get((b+"Gain").toRawUTF8());
        dynBands[i].q = get((b+"Q").toRawUTF8());
        dynBands[i].type = (int) std::round(get((b+"Type").toRawUTF8()));
        dynBands[i].threshDb = get((b+"Thresh").toRawUTF8());
        dynBands[i].rangeDb = get((b+"Range").toRawUTF8());
    }
    float sootheRedNow[12] = {}, dynGainNow[6] = {};
    {
        ScopedLock lock(irLock);
        rebuildIRs(p.cabMode);
    }
    if (p.ampMode != lastAmpMode) { lastAmpMode = p.ampMode; requestFadeDip(); }
    // Variaciones por voz: como 4 tomas con el ampli tocado entre toma y
    // toma (drive/tono/IR/damping ligeramente distintos), no una copia.
    // Quad Sneap: exteriores principales (v0 L, v3 R), interiores de apoyo
    // (v1 L, v2 R) a -3 dB y tono mas oscuro/medioso.
    auto voiceParams = [&](int v) {
        jh::Params vp = p;
        vp.delayMix = 0; vp.reverbMix = 0; // FX compartidos al final
        if (p.guitars == 1) {          // estereo 2 cadenas
            if (v == 0) { vp.masterDb = p.masterDb + 0.6f;
                          vp.irBlend = jh::clampf(p.irBlend - 0.35f, 0, 1);
                          vp.damping = jh::clampf(p.damping - 0.12f, 0, 1);
                          vp.mid = jh::clampf(p.mid + 0.05f, 0, 1); }
            else { vp.masterDb = p.masterDb + 1.9f;
                   vp.drive = jh::clampf(p.drive * 1.08f, 0, 1);
                   vp.damping = jh::clampf(p.damping + 0.18f, 0, 1);
                   vp.irBlend = jh::clampf(p.irBlend + 0.35f, 0, 1);
                   vp.presence = jh::clampf(p.presence + 0.08f, 0, 1);
                   vp.treble = jh::clampf(p.treble + 0.05f, 0, 1); }
        } else if (p.guitars == 2) {   // quad 4 cadenas
            switch (v) {
              case 0: vp.irBlend = jh::clampf(p.irBlend - 0.15f, 0, 1); break;
              case 1: vp.drive = jh::clampf(p.drive * 0.88f, 0, 1);
                      vp.damping = jh::clampf(p.damping - 0.15f, 0, 1);
                      vp.irBlend = jh::clampf(p.irBlend - 0.4f, 0, 1);
                      vp.treble = jh::clampf(p.treble - 0.07f, 0, 1);
                      vp.mid = jh::clampf(p.mid + 0.06f, 0, 1);
                      vp.pedal = p.pedal * 0.8f; break;
              case 2: vp.drive = jh::clampf(p.drive * 0.93f, 0, 1);
                      vp.damping = jh::clampf(p.damping + 0.08f, 0, 1);
                      vp.irBlend = jh::clampf(p.irBlend + 0.4f, 0, 1);
                      vp.presence = p.presence;
                      vp.mid = jh::clampf(p.mid + 0.04f, 0, 1); break;
              default: vp.drive = jh::clampf(p.drive * 1.02f, 0, 1);
                      vp.damping = jh::clampf(p.damping + 0.05f, 0, 1);
                      vp.irBlend = jh::clampf(p.irBlend + 0.15f, 0, 1);
                      vp.treble = jh::clampf(p.treble + 0.04f, 0, 1); break;
            }
        }
        return vp;
    };
    jh::Params vp[4];
    for (int v = 0; v < 4; v++)
    {
        vp[v] = voiceParams(v);
        if (!voiceParamsInit || std::memcmp(&vp[v], &lastVoiceParams[v], sizeof(vp[v])) != 0)
        { voices[v].updateTone(vp[v]); lastVoiceParams[v] = vp[v]; }
    }
    voiceParamsInit = true;
    voices[0].voiceApOn = voices[3].voiceApOn = false;
    voices[1].voiceApOn = voices[2].voiceApOn = false; // allpass medido: rompe el mono, fuera
    fxDelayL.mix = fxDelayR.mix = p.delayMix;
    fxDelayL.timeMs = fxDelayR.timeMs = p.delayMs;
    fxReverbL.mix = fxReverbR.mix = p.reverbMix;

    int n = buffer.getNumSamples();
    int inCh = getTotalNumInputChannels();
    float inPeak = 0, outPeak = 0;
    // Bloques mayores que el preparado: se trocea (la captura tiene maximo).
    for (int base = 0; base < n; base += currentBlockSize)
    {
        int m = jmin(currentBlockSize, n - base);
        for (int i = 0; i < m; i++)
        {
            float inL = buffer.getSample(0, base + i);
            float inR = inCh > 1 ? buffer.getSample(1, base + i) : inL;
            inPeak = jmax(inPeak, std::abs(inL));
            dryLBuf[(size_t) i] = inL; dryRBuf[(size_t) i] = inR; // seco crudo p/ Null
            tuner.push(inL);
            // Limpia el ruido de la DI antes de todo (voces, gate, blend):
            // el hiss que entra con la nota ya no lo amplifica el ampli.
            inL = denoiseL.process(inL, p.denoise);
            inR = inCh > 1 ? denoiseR.process(inR, p.denoise) : inL;
            // Limpieza de resonancias EN LA DI, antes del amplificador:
            // la guitarra entra limpia y la distorsion no amplifica
            // resonancias ni dureza de la DI.
            smoother.process(inL, inR, sootheAmt, sootheDepth, sootheMix,
                             sootheRedNow);
            inLBuf[(size_t) i] = inL; inRBuf[(size_t) i] = inR;
            keyBuf[(size_t) i] = std::abs(inL) > std::abs(inR) ? inL : inR;
            monoBuf[(size_t) i] = inCh > 1 ? 0.5f * (inL + inR) : inL;
        }
        int numVoices = p.guitars == 2 ? 4 : 2;
        // 1) Pre por voz: gate (detector comun) + pedal. La captura recibe
        //    la senal ya limpia de ruido, como un ampli real tras el gate.
        for (int v = 0; v < numVoices; v++)
        {
            const float* src = p.guitars == 0 ? (v == 0 ? inLBuf.data() : inRBuf.data())
                                              : monoBuf.data();
            for (int i = 0; i < m; i++)
                voiceIn[v][(size_t) i] = voices[v].processPre(src[i], vp[v], keyBuf[(size_t) i]);
        }
        // 2) Nucleo de ampli por voz: propio JH o captura .nam real.
        //    Captura por voz (instancia independiente): en quad son 4
        //    cadenas completas tambien con captura, como 4 tomas reamplificadas.
        bool useNam = false;
#ifdef JH_ENABLE_NAM
        {
            ScopedLock lock(namLock);
            useNam = p.ampMode == 1 && namModels[0] != nullptr;
            if (useNam)
            {
                // Calibracion NAM: ajuste recomendado del modelo (nivel de
                // entrada/salida con el que se capturo) + ajuste del usuario.
                float inG = jh::dbToGain(jlimit(-36.0f, 36.0f,
                    namInCalDb.load() + p.namInDb));
                float outG = jh::dbToGain(jlimit(-36.0f, 36.0f,
                    namOutCalDb.load() + p.namOutDb));
                for (int v = 0; v < numVoices; v++)
                {
                    // Variacion entre voces en quad: +-0,7 dB de empuje,
                    // como tocar la ganancia entre tomas (sin cambiar captura).
                    float voiceDb = p.guitars == 2 ? (v == 1 ? -0.7f : v == 2 ? -0.4f : v == 3 ? 0.3f : 0.0f)
                                  : p.guitars == 1 ? (v == 1 ? 0.5f : 0.0f) : 0.0f;
                    float g = inG * jh::dbToGain(voiceDb);
                    for (int i = 0; i < m; i++) voiceIn[v][(size_t) i] *= g;
                    namModels[v]->Process(voiceIn[v].data(), voiceAmp[v].data(), (size_t) m);
                    for (int i = 0; i < m; i++) voiceAmp[v][(size_t) i] *= outG;
                }
            }
        }
#endif
        if (!useNam)
            for (int v = 0; v < numVoices; v++)
                for (int i = 0; i < m; i++)
                    voiceAmp[v][(size_t) i] = voices[v].processOwnAmp(voiceIn[v][(size_t) i], vp[v]);
        // 3) Post por voz + suma + blend + FX compartidos, muestra a muestra.
        // Blend retardado la latencia del ampli para sumar EN FASE: la
        // captura no tiene el oversampling del ampli propio (~55 muestras).
        int blendDelayNow = useNam
            ? (int) std::round(211.0 * currentSampleRate / 48000.0) // onset medido: captura 21 muestras antes que el propio
            : blendDelay;
        float fadeStep = 1.0f / (0.005f * (float) currentSampleRate); // 5 ms
        // Prueba Null: seco retardado el onset medido del ampli propio
        // (232 a 48 kHz) o de la captura (211), + ajuste fino del usuario.
        // El bypass seco usa la latencia declarada (247) para que la
        // compensacion del DAW lo alinee con la pista original.
        const int nullDelay = jlimit(0, 8192,
            (int) std::round((useNam ? 211.0 : 232.0) * currentSampleRate / 48000.0) + nullAdj);
        const int nullBypassDelay = (int) std::round(247.0 * currentSampleRate / 48000.0);
        double blkSxx = 0, blkSxy = 0, blkSyy = 0, blkSLL = 0, blkSRR = 0, blkSLR = 0;
        for (int i = 0; i < m; i++)
        {
            float key = keyBuf[(size_t) i];
            float outL, outR;
            if (p.guitars == 0) {
                outL = voices[0].processPost(voiceAmp[0][(size_t) i], vp[0], key);
                outR = voices[1].processPost(voiceAmp[1][(size_t) i], vp[1], key);
            } else if (p.guitars == 1) {
                outL = voices[0].processPost(voiceAmp[0][(size_t) i], vp[0], key);
                outR = voices[1].processPost(voiceAmp[1][(size_t) i], vp[1], key);
            } else {
                float v0 = voices[0].processPost(voiceAmp[0][(size_t) i], vp[0], key);
                float v1 = voices[1].processPost(voiceAmp[1][(size_t) i], vp[1], key);
                float v2 = voices[2].processPost(voiceAmp[2][(size_t) i], vp[2], key);
                float v3 = voices[3].processPost(voiceAmp[3][(size_t) i], vp[3], key);
                const float inner = 0.707f, comp = 0.56f;
                outL = comp * 1.04f * (v0 + inner * (0.94f * v1 + 0.34f * v2));
                outR = comp * 0.96f * (v3 + inner * (0.94f * v2 + 0.34f * v1));
            }
            {
                float clean = blendLp.process(blendHp.process(monoBuf[(size_t) i]));
                int rp = blendPos - blendDelayNow;
                rp %= (int) blendBuf.size(); if (rp < 0) rp += (int) blendBuf.size();
                float delayed = blendBuf[(size_t) rp];
                blendBuf[(size_t) blendPos] = clean;
                blendPos = (blendPos + 1) % (int) blendBuf.size();
                if (p.blend > 0.001f)
                {
                    float g = p.blend * 0.90f * jh::dbToGain(p.masterDb + 6.0f);
                    outL += delayed * g; outR += delayed * g;
                }
            }
            // EQ dinamico post-cabina (esculpir) + sala de mezcla
            // compartida en paralelo, antes de delay/reverb.
            dynEq.process(outL, outR, dynBands, dynGainNow);
            roomL.mix = roomMix * 0.55f; roomR.mix = roomMix * 0.55f;
            outL = roomL.process(outL); outR = roomR.process(outR);
            outL = fxReverbL.process(fxDelayL.process(outL));
            outR = fxReverbR.process(fxDelayR.process(outR));
            // Rampa anti-click al cambiar de ampli/captura
            if (fadeGain != fadeTarget)
            {
                fadeGain += fadeTarget > fadeGain ? fadeStep : -fadeStep;
                fadeGain = jlimit(0.0f, 1.0f, fadeGain);
                if (fadeGain == 0.0f) fadeTarget = 1.0f;
            }
            outL *= fadeGain; outR *= fadeGain;
            // --- Prueba Null / Fase (no altera el sonido si esta apagada)
            {
                const int ringSize = (int) nullRingL.size();
                nullRingL[(size_t) nullRingPos] = dryLBuf[(size_t) i];
                nullRingR[(size_t) nullRingPos] = dryRBuf[(size_t) i];
                auto ringRead = [&](const std::vector<float>& ring, int delay) {
                    int rp = (nullRingPos - delay) % ringSize;
                    if (rp < 0) rp += ringSize;
                    return ring[(size_t) rp];
                };
                float dryL = ringRead(nullRingL, nullDelay);
                float dryR = ringRead(nullRingR, nullDelay);
                nullRingPos = (nullRingPos + 1) % ringSize;
                if (nullMode > 0)
                {
                    // Estadisticas para el ajuste de nivel optimo
                    // (minimos cuadrados): ganancia = Sxy/Sxx y residuo
                    // minimo = Syy - Sxy^2/Sxx. Asi la resta no se
                    // contamina por una simple diferencia de volumen.
                    blkSxx += (double) dryL * dryL + (double) dryR * dryR;
                    blkSxy += (double) dryL * outL + (double) dryR * outR;
                    blkSyy += (double) outL * outL + (double) outR * outR;
                    blkSLL += (double) outL * outL;
                    blkSRR += (double) outR * outR;
                    blkSLR += (double) outL * outR;
                    if (nullMode == 2) // escuchar solo la diferencia
                    {
                        outL -= dryL * nullAutoGain;
                        outR -= dryR * nullAutoGain;
                    }
                    else if (nullMode == 3) // bypass seco alineado
                    {
                        // Lee antes de avanzar el anillo en la siguiente
                        // muestra: se recalcula con el retardo declarado.
                        int rp = (nullRingPos - 1 - nullBypassDelay) % ringSize;
                        if (rp < 0) rp += ringSize;
                        outL = nullRingL[(size_t) rp];
                        outR = nullRingR[(size_t) rp];
                    }
                }
            }
            buffer.setSample(0, base + i, outL);
            if (buffer.getNumChannels() > 1) buffer.setSample(1, base + i, outR);
            outPeak = jmax(outPeak, std::abs(outL));
            pushSpectrum(outL);
        }
        if (nullMode > 0 && m > 0)
        {
            // Suavizado ~0,5 s: medidor estable, sin saltos por bloque.
            const double alpha = jlimit(0.001, 1.0,
                (double) m / (0.5 * currentSampleRate));
            nullSxx += alpha * (blkSxx / m - nullSxx);
            nullSxy += alpha * (blkSxy / m - nullSxy);
            nullSyy += alpha * (blkSyy / m - nullSyy);
            if (nullSxx > 1e-12)
            {
                double gain = jlimit(0.01, 10.0, nullSxy / nullSxx);
                nullAutoGain = (float) gain;
                double resid = jmax(0.0, nullSyy - nullSxy * nullSxy / nullSxx);
                double residRms = std::sqrt(resid / 2.0);
                double outRms = std::sqrt(nullSyy / 2.0);
                nullResidDb.store((float) (20.0 * std::log10(residRms + 1e-9)));
                nullRatioDb.store((float) (20.0 * std::log10(
                    residRms / (outRms + 1e-9) + 1e-9)));
                nullGainDb.store((float) (20.0 * std::log10(gain + 1e-9)));
            }
            double denom = std::sqrt(blkSLL * blkSRR);
            if (denom > 1e-12)
                nullCorr.store((float) jlimit(-1.0, 1.0, blkSLR / denom));
        }
    }
    for (int i = 0; i < 12; i++) sootheRed[i].store(sootheRedNow[i]);
    for (int i = 0; i < 6; i++) dynGain[i].store(dynGainNow[i]);
    inLevel.store(inPeak);
    outLevel.store(outPeak);
    if ((tunerCounter += n) >= 2048) { tunerCounter = 0; tunerHz.store((float) tuner.estimateHz()); }
}

// Aleatorio inteligente de IR/cabinets: analiza los impulsos de las
// carpetas tipicas (Documentos, Descargas, Escritorio, Musica) y elige
// al azar un par A/B que encaje: sin silencios ni clips, duracion sana,
// nivel RMS parecido y espectro complementario (uno con cuerpo/graves,
// otro con brillo/presencia). Si no hay impulsos en el PC, usa la pareja
// de fabrica V30 + Greenback. Cada pulsacion, una combinacion nueva.
String JHHurtadoProcessor::pickRandomIRPair()
{
    struct Cand { File file; double rmsDb, low, high, durMs, peak; };
    Array<File> files;
    auto roots = { File::getSpecialLocation(File::userDocumentsDirectory),
                   File::getSpecialLocation(File::userHomeDirectory).getChildFile("Downloads"),
                   File::getSpecialLocation(File::userDesktopDirectory),
                   File::getSpecialLocation(File::userMusicDirectory) };
    for (auto& root : roots)
        if (root.isDirectory())
            root.findChildFiles(files, File::findFiles, true,
                                "*.wav;*.aif;*.flac");
    // barajar y analizar un maximo razonable (no bloquear la ventana)
    Random rng(Time::currentTimeMillis());
    for (int i = files.size() - 1; i > 0; i--)
        files.swap(i, rng.nextInt(i + 1));
    std::vector<Cand> cands;
    AudioFormatManager fm; fm.registerBasicFormats();
    int analysed = 0;
    for (auto& f : files)
    {
        if (analysed >= 70 || cands.size() >= 40) break;
        if (f.getSize() > 8 * 1024 * 1024) continue; // un IR no pesa eso
        std::unique_ptr<AudioFormatReader> r(fm.createReaderFor(f));
        if (!r || r->sampleRate < 8000) continue;
        double durMs = 1000.0 * (double) r->lengthInSamples / r->sampleRate;
        if (durMs < 15.0 || durMs > 600.0) continue; // ni click ni cancion
        analysed++;
        int len = (int) std::min<long long>(r->lengthInSamples, 8192);
        AudioBuffer<float> buf((int) r->numChannels, len);
        r->read(&buf, 0, len, 0, true, true);
        double sum2 = 0; float peak = 0; int clipped = 0;
        std::vector<std::complex<float>> fft(8192);
        for (int i = 0; i < len; i++)
        {
            float v = 0;
            for (int ch = 0; ch < buf.getNumChannels(); ch++)
                v += buf.getSample(ch, i) / (float) buf.getNumChannels();
            sum2 += (double) v * v;
            peak = jmax(peak, std::abs(v));
            if (std::abs(v) > 0.999f) clipped++;
            fft[(size_t) i] = v;
        }
        double rms = std::sqrt(sum2 / jmax(1, len));
        if (rms < 0.002 || peak <= 0.0f) continue;          // silencio
        if (clipped > len / 50) continue;                   // clip duro
        jh::fft(fft, false);
        double low = 0, high = 0, total = 0;
        for (int i = 1; i < 4096; i++)
        {
            double freq = i * r->sampleRate / 8192.0;
            double mag = std::abs(fft[(size_t) i]);
            total += mag;
            if (freq >= 60 && freq < 300) low += mag;
            if (freq >= 2500 && freq < 9000) high += mag;
        }
        if (total <= 0) continue;
        cands.push_back({ f, 20.0 * std::log10(rms + 1e-9),
                          low / total, high / total, durMs, peak });
    }
    if (cands.size() < 2)
    {
        loadFactoryIRs();
        return "Aleatorio: pareja de fabrica 4x12 V30 (cuerpo) + "
               "4x12 Greenback (brillo). No encontre impulsos en tu PC: "
               "usa Mi PC para escanear o anade una carpeta.";
    }
    // Puntuar parejas: complementarias y de nivel parecido
    struct Pair { int a, b; double score; };
    std::vector<Pair> pairs;
    for (int i = 0; i < (int) cands.size(); i++)
        for (int j = 0; j < (int) cands.size(); j++)
        {
            if (i == j) continue;
            auto& A = cands[(size_t) i]; auto& B = cands[(size_t) j];
            double score = 0;
            score += (A.low - B.low) * 2.0;        // A con cuerpo
            score += (B.high - A.high) * 2.0;      // B con brillo
            score -= std::abs(A.rmsDb - B.rmsDb) * 0.08; // nivel parecido
            score -= std::abs(A.durMs - B.durMs) / 600.0;
            pairs.push_back({ i, j, score });
        }
    std::sort(pairs.begin(), pairs.end(),
              [](const Pair& x, const Pair& y) { return x.score > y.score; });
    int top = jmin((int) pairs.size(), 12);
    auto chosen = pairs[(size_t) rng.nextInt(top)]; // azar entre las buenas
    auto& A = cands[(size_t) chosen.a];
    auto& B = cands[(size_t) chosen.b];
    if (!loadIRFile(0, A.file) || !loadIRFile(1, B.file))
    {
        loadFactoryIRs();
        return "Aleatorio: pareja de fabrica (no pude cargar la elegida).";
    }
    return "Aleatorio inteligente: A cuerpo = " + A.file.getFileName()
         + "  |  B brillo = " + B.file.getFileName()
         + "  (mezcla A/B al 50%, ajustala a oido)";
}

const std::vector<JHHurtadoProcessor::Preset>& JHHurtadoProcessor::factoryPresets()
{
    static const std::vector<Preset> presets = {
        { "Limpio cristal",   {{"channel",0},{"drive",0.08f},{"neural",0},{"gate",-62},{"reverb",0.25f},{"lpHz",12000},{"master",-4}} },
        { "Crunch neuronal",  {{"channel",1},{"drive",0.35f},{"neural",0.45f},{"gate",-58},{"noiseRed",0.5f},{"denoise",0.55f},{"guitars",1},{"delayMix",0.16f},{"reverb",0.2f},{"lpHz",10000},{"master",-9}} },
        { "High gain",        {{"channel",2},{"drive",0.8f},{"gate",-44},{"noiseRed",0.85f},{"denoise",0.7f},{"guitars",1},{"bass",0.62f},{"mid",0.38f},{"treble",0.58f},{"presence",0.6f},{"boost",0.4f},{"palm",0.6f},{"pedal",0.5f},{"distType",1},{"lpHz",9000},{"eq6",-2.0f},{"master",-10}} },
        { "Solo con chute",   {{"channel",2},{"drive",0.65f},{"neural",0.3f},{"delayMix",0.28f},{"delayMs",380},{"reverb",0.3f},{"boost",0.7f},{"mid",0.62f},{"gate",-55},{"lpHz",10000},{"master",-9}} },
        { "Sneap metal",      {{"channel",2},{"drive",0.72f},{"gate",-44},{"noiseRed",0.85f},{"denoise",0.75f},{"guitars",2},{"blend",0.18f},{"bass",0.55f},{"mid",0.42f},{"treble",0.58f},{"presence",0.6f},{"damping",0.7f},{"chug",0.65f},{"hpHz",80},{"lpHz",9000},{"eq2",-2.5f},{"eq6",-2.0f},{"irBlend",0.35f},{"boost",0.25f},{"palm",0.75f},{"pedal",0.6f},{"master",-10}} },
        { "Palm mute potente",{{"channel",2},{"drive",0.68f},{"gate",-44},{"noiseRed",0.85f},{"denoise",0.75f},{"guitars",2},{"blend",0.12f},{"bass",0.5f},{"mid",0.48f},{"treble",0.6f},{"presence",0.68f},{"damping",0.75f},{"chug",0.8f},{"hpHz",85},{"lpHz",9000},{"eq6",-2.0f},{"palm",0.9f},{"pedal",0.75f},{"distType",3},{"boost",0.2f},{"master",-10}} },
        { "Fuzz",             {{"channel",1},{"drive",0.55f},{"gate",-52},{"noiseRed",0.55f},{"denoise",0.6f},{"bass",0.6f},{"mid",0.45f},{"treble",0.5f},{"distType",2},{"lpHz",8500},{"master",-11}} },
        { "Ritmica seca",     {{"channel",1},{"drive",0.5f},{"gate",-42},{"noiseRed",0.7f},{"denoise",0.75f},{"guitars",2},{"delayMix",0},{"reverb",0.05f},{"damping",0.8f},{"palm",0.85f},{"pedal",0.7f},{"distType",3},{"chug",0.6f},{"lpHz",9000},{"master",-9}} },
        { "Captura real quad",{{"ampMode",1},{"cabMode",1},{"gate",-44},{"noiseRed",0.85f},{"denoise",0.7f},{"guitars",2},{"blend",0.12f},{"chug",0.5f},{"hpHz",80},{"lpHz",9500},{"master",-8}} },
        { "Captura real limpia",{{"ampMode",1},{"cabMode",1},{"gate",-62},{"reverb",0.25f},{"lpHz",12000},{"master",-6}} },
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
    state.setProperty("factoryNamIndex", factoryNamIndex, nullptr);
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
    if (!namEnvOverride)
    {
        namPath = state.getProperty("namPath").toString();
        factoryNamIndex = (int) state.getProperty("factoryNamIndex", 0);
        if (namPath.isNotEmpty() && File(namPath).existsAsFile())
            loadNamFile(File(namPath));
        else
            loadFactoryNam(factoryNamIndex);
    }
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
