// JHHurtado - DSP core (codigo propio, sin dependencias)
// Cadena: input -> gate -> drive (oversampling 4x + ADAA tanh) -> red neuronal
// ligera (GRU/MLP propio) -> tone stack -> EQ grafico 7 bandas -> doble IR con
// mezcla proporcional y alineacion de fase -> delay/reverb -> boost de salida.
#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <complex>
#include <cstring>

namespace jh {

inline float dbToGain(float db) { return std::pow(10.0f, db / 20.0f); }
inline float clampf(float x, float lo, float hi) { return std::min(hi, std::max(lo, x)); }

// ---------- Biquad (RBJ) ----------
struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0, x1=0,x2=0,y1=0,y2=0;
    void reset(){x1=x2=y1=y2=0;}
    void setCoeffs(double B0,double B1,double B2,double A0,double A1,double A2){
        b0=B0/A0;b1=B1/A0;b2=B2/A0;a1=A1/A0;a2=A2/A0;}
    void lowpass(double sr,double f,double q){
        double w=2*3.14159265358979323846*f/sr, cw=std::cos(w), sw=std::sin(w), al=sw/(2*q);
        setCoeffs((1-cw)/2,1-cw,(1-cw)/2,1+al,-2*cw,1-al);}
    void highpass(double sr,double f,double q){
        double w=2*3.14159265358979323846*f/sr, cw=std::cos(w), sw=std::sin(w), al=sw/(2*q);
        setCoeffs((1+cw)/2,-(1+cw),(1+cw)/2,1+al,-2*cw,1-al);}
    void peaking(double sr,double f,double q,double gainDb){
        double A=std::pow(10.0,gainDb/40.0), w=2*3.14159265358979323846*f/sr, cw=std::cos(w), sw=std::sin(w), al=sw/(2*q);
        setCoeffs(1+al*A,-2*cw,1-al*A,1+al/A,-2*cw,1-al/A);}
    void lowshelf(double sr,double f,double q,double gainDb){
        double A=std::pow(10.0,gainDb/40.0), w=2*3.14159265358979323846*f/sr, cw=std::cos(w), sw=std::sin(w);
        double al=sw/(2*q), t=2*std::sqrt(A)*al;
        setCoeffs(A*((A+1)-(A-1)*cw+t), 2*A*((A-1)-(A+1)*cw), A*((A+1)-(A-1)*cw-t),
                  (A+1)+(A-1)*cw+t, -2*((A-1)+(A+1)*cw), (A+1)+(A-1)*cw-t);}
    void highshelf(double sr,double f,double q,double gainDb){
        double A=std::pow(10.0,gainDb/40.0), w=2*3.14159265358979323846*f/sr, cw=std::cos(w), sw=std::sin(w);
        double al=sw/(2*q), t=2*std::sqrt(A)*al;
        setCoeffs(A*((A+1)+(A-1)*cw+t), -2*A*((A-1)+(A+1)*cw), A*((A+1)+(A-1)*cw-t),
                  (A+1)-(A-1)*cw+t, 2*((A-1)-(A+1)*cw), (A+1)-(A-1)*cw-t);}
    void bandpass(double sr,double f,double q){ // pico constante 0 dB
        double w=2*3.14159265358979323846*f/sr, cw=std::cos(w), sw=std::sin(w), al=sw/(2*q);
        setCoeffs(al,0,-al,1+al,-2*cw,1-al);}
    void allpass(double sr,double f,double q){
        double w=2*3.14159265358979323846*f/sr, cw=std::cos(w), sw=std::sin(w), al=sw/(2*q);
        setCoeffs(1-al,-2*cw,1+al,1+al,-2*cw,1-al);}
    inline float process(float x){
        double y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;
        x2=x1;x1=x;y2=y1;y1=y; return (float)y;}
};

// ---------- Oversampling 4x (FIR ventana sinc, 2 etapas x2) ----------
struct Halfband {
    static constexpr int N=31;
    float h[N]; float buf[N]={}; int pos=0;
    Halfband(){ // pasa-bajos corte 0.25*sr_os, ventana Blackman
        double fc=0.25, sum=0;
        for(int i=0;i<N;i++){ double n=i-(N-1)/2.0;
            double s = (std::abs(n)<1e-9)? 2*fc : std::sin(2*3.14159265358979323846*fc*n)/(3.14159265358979323846*n);
            double w=0.42-0.5*std::cos(2*3.14159265358979323846*i/(N-1))+0.08*std::cos(4*3.14159265358979323846*i/(N-1));
            h[i]=(float)(s*w); sum+=h[i]; }
        for(int i=0;i<N;i++) h[i]/=(float)sum;
    }
    inline float process(float x){ buf[pos]=x; float y=0;
        int p=pos;
        for(int i=0;i<N;i++){ y+=h[i]*buf[p]; if(--p<0) p=N-1; }
        pos=(pos+1)%N; return y; }
    void reset(){ std::memset(buf,0,sizeof(buf)); pos=0; }
};
struct Oversampler4x {
    Halfband up1,up2,dn1,dn2;
    void reset(){up1.reset();up2.reset();dn1.reset();dn2.reset();}
    // f procesa una muestra a 4x
    template<typename F> inline float process(float x, F&& f){
        float a[2]={up1.process(x*2.0f), up1.process(0.0f)};
        float out=0;
        for(int i=0;i<2;i++){
            float b[2]={up2.process(a[i]*2.0f), up2.process(0.0f)};
            for(int j=0;j<2;j++) b[j]=f(b[j]);
            float d=dn2.process(b[0]); dn2.process(b[1]);
            if(i==0) out=dn1.process(d); else dn1.process(d);
        }
        return out;
    }
    static constexpr int latencySamples(){ return 47; } // aprox. FIR 63 x2 etapas /4
};

// ---------- Waveshaper ADAA1 tanh ----------
struct AdaaTanh {
    float xPrev=0; float drive=1.0f;
    static float F(float x){ // primitiva de tanh: log(cosh(x)), estable
        float ax=std::abs(x);
        if(ax>4.0f) return ax - 0.6931471805599453f; // exp(-2ax)<3e-4: CPU
        return ax + std::log1p(std::exp(-2.0f*ax)) - 0.6931471805599453f;
    }
    inline float process(float x){
        float xd=x*drive, xp=xPrev*drive; xPrev=x;
        float d=xd-xp;
        float y = (std::abs(d)<1e-4f) ? std::tanh(0.5f*(xd+xp))
                                      : (F(xd)-F(xp))/d;
        return y;
    }
    void reset(){xPrev=0;}
};

// ---------- Noise gate v2: lookahead + detector sobre DI limpia ----------
// Como las suites DSP de referencia (gate de entrada de un knob): el detector
// escucha la DI SIN el trim de entrada, asi el umbral en dBFS significa lo
// mismo subas lo que subas la entrada. Detector filtrado 80 Hz-4,5 kHz: el
// hiss agudo no mantiene la puerta abierta y el hum grave tampoco la dispara.
// Lookahead de 64 muestras: la ganancia ya esta abierta cuando llega el
// ataque de pua (no se come el transitorio ni hace chasquido al abrir).
// Hold + histeresis -6 dB: no tiembla entre notas; cierre con rampa suave
// (release ajustable) para no cortar colas ni palm-mutes de golpe.
// El gate va ANTES del drive: al cerrar, el ruido blanco desaparece del todo
// y las colas de delay/reverb (despues) siguen sonando naturales.
struct Gate {
    static constexpr int LOOKAHEAD=64;
    float env2=0, gain=0; bool open=false; // env2 = potencia (detector RMS)
    float thresholdDb=-55, holdMs=40, releaseMs=60, sr=48000;
    float aEnvA=0, aEnvR=0, aGainA=0, aGainR=0, thLin=0;
    int holdLeft=0;
    Biquad sideHp, sideLp;
    float delayBuf[LOOKAHEAD]={}; int dPos=0;
    void prepare(double s){ sr=(float)s;
        sideHp.highpass(s,80,0.707); sideLp.lowpass(s,4500,0.707);
        updateCoeffs(); }
    void updateCoeffs(){
        aEnvA=std::exp(-1.0f/(0.002f*sr));              // detector RMS: ataque 2 ms (las crestas del hiss no lo reabren)
        aEnvR=std::exp(-1.0f/(0.060f*sr));              // detector: caida 60 ms
        aGainA=std::exp(-1.0f/(0.00025f*sr));           // apertura 0,25 ms (con lookahead)
        float rel=std::max(5.0f,releaseMs);
        aGainR=std::exp(-1.0f/(0.001f*(rel/3.0f)*sr));  // cierre ~release completo
        thLin=dbToGain(thresholdDb);
    }
    // key = DI limpia (pre-trim, enlazada estereo desde el procesador);
    // x = senal a procesar (ya con trim). Devuelve x retardada LOOKAHEAD.
    inline float process(float x, float key){
        float det=sideLp.process(sideHp.process(key));
        float det2=det*det;
        env2 = det2>env2 ? aEnvA*env2+(1-aEnvA)*det2 : aEnvR*env2+(1-aEnvR)*det2;
        float th2=thLin*thLin;
        if(env2>th2){ open=true; holdLeft=(int)(holdMs*0.001f*sr); }
        else if(open){
            if(env2>th2*0.25f) holdLeft=(int)(holdMs*0.001f*sr); // histeresis -6 dB
            else if(holdLeft>0) holdLeft--;
            else open=false;
        }
        float target=open?1.0f:0.0f;
        float coeff = target>gain? aGainA : aGainR;
        gain=coeff*gain+(1-coeff)*target;
        if(gain<1e-4f && !open) gain=0.0f; // silencio digital real entre notas
        float delayed=delayBuf[dPos]; delayBuf[dPos]=x; dPos=(dPos+1)%LOOKAHEAD;
        return delayed*gain;
    }
    void reset(){env2=gain=0;open=false;holdLeft=0;sideHp.reset();sideLp.reset();
                 std::memset(delayBuf,0,sizeof(delayBuf)); dPos=0;}
};

// ---------- Reductor de ruido de la DI (multibanda adaptativo, pre-ampli) ----------
// El ruido que se oye en las grabaciones nace en la DI (hiss + zumbido de
// pastilla simple): el high-gain comprime ~25 dB de dinamica a ~7 dB y sube
// ese ruido en las colas casi al nivel de la nota. El gate silencia entre
// notas y el anti-ruido post baja la cola, pero durante la nota el hiss
// entra con la senal. Este reductor va ANTES del ampli (y del blend limpio,
// que antes metia DI cruda sin limpiar): 5 bandas por resta (la suma con
// ganancias a 1 es la senal exacta, sin peine), cada banda con expansor
// suave contra un suelo de ruido aprendido por minimos (baja en ~0,3 s en
// silencio, sube en ~8 s: no aprende la nota). Bandas agudas reducen mas
// (ahi vive el hiss y la guitarra solo pasa a ratos); graves reducen poco
// para no bombear el fundamental. Sin FFT: latencia ~0 y sin "musical
// noise" de puerta espectral; ganancias lentas (ataque 3 ms, cierre 90 ms).
struct Denoiser {
    static constexpr int NB=5;
    Biquad lp[NB-1];
    float env[NB]={}, noise[NB]={}, gain[NB]={1,1,1,1,1};
    float cEnvA=0,cEnvR=0,cGainA=0,cGainR=0,cNoiseDown=0,cNoiseUp=0;
    bool primed=false;
    // Hum de masa: notches estrechos (Q=30, unos pocos Hz) a 50 Hz y
    // armonicos (red europea) + 60/120/180/240 por si la grabacion es de
    // red americana. ADAPTATIVOS: un detector resonante por frecuencia
    // mide si hay hum; el notch solo profundiza si lo hay medido, con
    // enganche lento (~0,25 s) para no tocar ataques ni fundamentales.
    static constexpr int NH=9;
    static constexpr double humFreq[NH]={50,60,100,120,150,180,200,240,250};
    Biquad humDet[NH], humNotch[NH];
    float humEnv[NH]={}, humDepth[NH]={}; // profundidad actual 0..1
    float cHumEnv=0; int humCounter=0; double srD=48000;
    void prepare(double s){
        srD=s;
        const double f[NB-1]={300,1200,3500,7000};
        for(int i=0;i<NB-1;i++) lp[i].lowpass(s,f[i],0.707);
        cEnvA=std::exp(-1.0f/(0.003f*(float)s));  cEnvR=std::exp(-1.0f/(0.060f*(float)s));
        cGainA=std::exp(-1.0f/(0.003f*(float)s)); cGainR=std::exp(-1.0f/(0.090f*(float)s));
        cNoiseDown=std::exp(-1.0f/(0.20f*(float)s)); cNoiseUp=std::exp(-1.0f/(1.2f*(float)s));
        cHumEnv=std::exp(-1.0f/(0.25f*(float)s));
        for(int i=0;i<NH;i++){ humDet[i].bandpass(s,humFreq[i],18.0);
                               humNotch[i].peaking(s,humFreq[i],30.0,0.0); }
        reset();
    }
    void reset(){ for(auto&f:lp)f.reset();
        for(int i=0;i<NB;i++){env[i]=noise[i]=0;gain[i]=1;} primed=false;
        for(int i=0;i<NH;i++){humDet[i].reset();humNotch[i].reset();humEnv[i]=humDepth[i]=0;}
        humCounter=0; }
    float broadEnv=0;
    inline float processHum(float x, float amount){
        float ax=std::abs(x);
        broadEnv = ax>broadEnv ? cEnvA*broadEnv+(1-cEnvA)*ax
                               : cHumEnv*broadEnv+(1-cHumEnv)*ax;
        for(int i=0;i<NH;i++){
            float d=std::abs(humDet[i].process(x));
            humEnv[i]=cHumEnv*humEnv[i]+(1-cHumEnv)*d;
        }
        if(++humCounter>=128){ // actualizar profundidades ~375 veces/s
            humCounter=0;
            // Solo en silencios/colas: con nota fuerte el hum queda tapado
            // y un notch a 200/250 Hz se comeria el fundamental.
            float humGate=clampf((0.012f-broadEnv)/0.008f,0.0f,1.0f);
            for(int i=0;i<NH;i++){
                // hum medido: envolvente resonante sobre ~-72 dBFS
                float over=humEnv[i]/0.00025f;
                float target=clampf((over-1.0f)*0.7f,0.0f,1.0f)*amount*humGate;
                humDepth[i]+= (target-humDepth[i])*0.08f; // enganche lento
                humNotch[i].peaking(srD,humFreq[i],30.0,-20.0*humDepth[i]);
            }
        }
        for(int i=0;i<NH;i++) if(humDepth[i]>0.01f) x=humNotch[i].process(x);
        return x;
    }
    // amount 0..1 (0 = bypass exacto). Devuelve la DI limpia.
    inline float process(float x, float amount){
        if(amount<=0.001f) return x;
        x=processHum(x,amount); // primero fuera el hum de masa
        float band[NB]; float r=x;
        for(int i=0;i<NB-1;i++){ band[i]=lp[i].process(r); r-=band[i]; }
        band[NB-1]=r;
        // reduccion maxima por banda (dB a amount=1) y margen sobre el suelo
        static const float maxRedDb[NB]={5,7,11,16,20};
        static const float margin[NB]={1.8f,2.0f,2.4f,2.8f,3.2f}; // x suelo (~5-10 dB)
        // Techo del suelo aprendido: sin el, si se empieza tocando el suelo
        // "aprende" la nota y el reductor se come tono en limpio/crunch.
        static const float noiseCap[NB]={0.008f,0.008f,0.005f,0.003f,0.002f};
        float y=0;
        for(int i=0;i<NB;i++){
            float a=std::abs(band[i]);
            env[i]= a>env[i] ? cEnvA*env[i]+(1-cEnvA)*a : cEnvR*env[i]+(1-cEnvR)*a;
            if(!primed) noise[i]=noiseCap[i]*0.5f;
            else if(env[i]<noise[i]) noise[i]=cNoiseDown*noise[i]+(1-cNoiseDown)*env[i];
            else noise[i]=cNoiseUp*noise[i]+(1-cNoiseUp)*env[i]; // min-tracking con techo
            noise[i]=std::min(noise[i],noiseCap[i]);
            float th=std::max(noise[i]*margin[i], 1e-5f);
            float ratio=env[i]/th;
            float floorG=dbToGain(-maxRedDb[i]*amount);
            float target = ratio>=1.0f ? 1.0f
                : std::max(floorG, std::pow(ratio, 0.6f+1.1f*amount));
            float c = target>gain[i]? cGainA : cGainR;
            gain[i]=c*gain[i]+(1-c)*target;
            y+=band[i]*gain[i];
        }
        primed=true;
        return y;
    }
};

// ---------- Red neuronal ligera propia (MLP recurrente tipo GRU simplificada) ----------
// Ranura neuronal: pesos cargables desde JSON propio; de fabrica trae una
// saturacion "aprendida a mano" (mezcla tanh asimetrica) como modelo base.
// Para capturas .nam reales se recomienda integrar NeuralAmpModelerCore (MIT)
// o NeuralAudio (MIT): ver INFORME.md. Aqui no se copia codigo de terceros.
struct NeuralSlot {
    static constexpr int H=8;
    float h[H]={};
    // pesos de fabrica (deterministas, suaves)
    float Wx[H]={0.9f,-0.7f,0.5f,1.2f,-0.4f,0.8f,-1.0f,0.6f};
    float Wh[H]={0.30f,0.25f,0.35f,0.20f,0.30f,0.28f,0.22f,0.32f};
    float Wo[H]={0.35f,-0.25f,0.20f,0.30f,-0.15f,0.25f,-0.30f,0.20f};
    float amount=0.0f; // 0 = bypass
    void reset(){std::memset(h,0,sizeof(h));}
    inline float process(float x){
        if(amount<=0.001f) return x;
        float y=0;
        for(int i=0;i<H;i++){
            h[i]=std::tanh(Wx[i]*x + Wh[i]*h[i]);
            y+=Wo[i]*h[i];
        }
        y=std::tanh(y*1.4f);
        return x*(1.0f-amount) + y*0.62f*amount; // nivel compensado
    }
};

// ---------- FFT radix-2 + convolucion particionada uniforme ----------
inline void fft(std::vector<std::complex<float>>& a, bool inverse){
    int n=(int)a.size();
    for(int i=1,j=0;i<n;i++){ int bit=n>>1;
        for(; j&bit; bit>>=1) j^=bit; j^=bit;
        if(i<j) std::swap(a[i],a[j]); }
    for(int len=2;len<=n;len<<=1){
        float ang=2*(float)3.14159265358979323846/len*(inverse?1:-1);
        std::complex<float> wn(std::cos(ang),std::sin(ang));
        for(int i=0;i<n;i+=len){ std::complex<float> w(1,0);
            for(int j=0;j<len/2;j++){
                auto u=a[i+j], v=a[i+j+len/2]*w;
                a[i+j]=u+v; a[i+j+len/2]=u-v; w*=wn; } }
    }
    if(inverse) for(auto& v:a) v/=(float)n;
}

struct Convolver {
    static constexpr int B=128;            // bloque
    static constexpr int FFTN=256;
    std::vector<std::vector<std::complex<float>>> irParts; // espectro por particion
    std::vector<std::vector<std::complex<float>>> inHist;  // espectro entradas
    std::vector<float> inBuf, outBuf, overlap;
    std::vector<std::complex<float>> spec, acc;
    int fill=0, histPos=0; bool loaded=false;
    void loadIR(const std::vector<float>& ir){
        int parts=std::max(1,(int)((ir.size()+B-1)/B));
        irParts.assign(parts, std::vector<std::complex<float>>(FFTN));
        for(int p=0;p<parts;p++){
            std::vector<std::complex<float>> buf(FFTN);
            for(int i=0;i<B;i++){ size_t idx=(size_t)p*B+i;
                if(idx<ir.size()) buf[i]=ir[idx]; }
            fft(buf,false); irParts[p]=buf;
        }
        inHist.assign(parts, std::vector<std::complex<float>>(FFTN));
        inBuf.assign(B,0); outBuf.assign(B,0); overlap.assign(B,0);
        spec.assign(FFTN,{}); acc.assign(FFTN,{});
        fill=0; histPos=0; loaded=true;
    }
    void reset(){ if(!loaded) return;
        for(auto& v:inHist) std::fill(v.begin(),v.end(),std::complex<float>(0,0));
        std::fill(inBuf.begin(),inBuf.end(),0.f);
        std::fill(outBuf.begin(),outBuf.end(),0.f);
        std::fill(overlap.begin(),overlap.end(),0.f); fill=0; }
    inline float process(float x){
        if(!loaded) return x;
        float y=outBuf[fill];
        inBuf[fill++]=x;
        if(fill==B){
            fill=0;
            std::fill(spec.begin(),spec.end(),std::complex<float>(0,0));
            for(int i=0;i<B;i++) spec[i]=inBuf[i];
            fft(spec,false);
            inHist[histPos]=spec;
            std::fill(acc.begin(),acc.end(),std::complex<float>(0,0));
            int P=(int)irParts.size();
            for(int p=0;p<P;p++){
                auto& in=inHist[(histPos-p+P)%P];
                for(int i=0;i<=FFTN/2;i++) acc[i]+=in[i]*irParts[p][i];
            }
            for(int i=1;i<FFTN/2;i++) acc[FFTN-i]=std::conj(acc[i]);
            histPos=(histPos+1)%P;
            fft(acc,true);
            for(int i=0;i<B;i++){ outBuf[i]=acc[i].real()+overlap[i];
                                  overlap[i]=acc[i+B].real(); }
        }
        return y;
    }
    static constexpr int latencySamples(){ return B; }
};

// IR de cabina sintetico de fabrica (propio): resonancias + caida
inline std::vector<float> makeSyntheticCabIR(double sr, float brightness=0.5f){
    int len=(int)(sr*0.06); // cabina seca: cola corta, palm-mute definido
    std::vector<float> ir(len,0.0f);
    Biquad hp,lp,lp2,peak1,peak2;
    hp.highpass(sr,80,0.707);
    // Caida de altavoz real: 24 dB/oct sobre ~4,4-5,5 kHz. Antes un solo
    // biquad a 5-6,4 kHz dejaba pasar el fizz de la distorsion.
    double cut=3400+2600*brightness;
    lp.lowpass(sr,cut,0.541); lp2.lowpass(sr,cut,1.307);
    peak1.peaking(sr,420,1.2,4.0); peak2.peaking(sr,2400,1.5,3.0*brightness);
    unsigned seed=22222;
    for(int i=0;i<len;i++){
        seed=seed*1664525u+1013904223u;
        float noise=((seed>>9)&0x7FFFFF)/4194304.0f-1.0f;
        float env=std::exp(-i/(sr*0.016));
        float v=noise*env;
        v=hp.process(v); v=peak1.process(v); v=peak2.process(v); v=lp2.process(lp.process(v));
        ir[i]=v;
    }
    double e=0; for(float v:ir) e+=(double)v*v;
    float g=e>0? (float)(0.55/std::sqrt(e)) : 1.0f;
    for(float& v:ir) v*=g;
    return ir;
}

// Alineacion de fase: desplaza ir2 para maximizar correlacion con ir1
inline std::vector<float> alignIR(const std::vector<float>& ref,
                                  const std::vector<float>& ir, int maxShift=512){
    int bestShift=0; double best=-1e30;
    int n=std::min((int)ref.size(),4096);
    for(int s=-maxShift;s<=maxShift;s++){
        double c=0;
        for(int i=0;i<n;i++){ int j=i+s;
            if(j>=0 && j<(int)ir.size()) c+=(double)ref[i]*ir[j]; }
        if(c>best){best=c;bestShift=s;}
    }
    std::vector<float> out(ir.size(),0.0f);
    for(size_t i=0;i<ir.size();i++){ long j=(long)i+bestShift;
        if(j>=0 && j<(long)ir.size()) out[i]=ir[(size_t)j]; }
    return out;
}

// ---------- Delay + reverb Schroeder ----------
struct Delay {
    std::vector<float> buf; int pos=0; float sr=48000;
    float timeMs=320, feedback=0.35f, mix=0.0f; Biquad lp;
    void prepare(double s){sr=(float)s; buf.assign((size_t)(s*2),0); lp.lowpass(s,3500,0.707);}
    void reset(){std::fill(buf.begin(),buf.end(),0.f); lp.reset();}
    inline float process(float x){
        if(mix<=0.001f) return x;
        int d=std::min((int)buf.size()-1,(int)(timeMs*0.001f*sr));
        int rp=(pos-d+(int)buf.size())%(int)buf.size();
        float wet=lp.process(buf[rp]);
        buf[pos]=x+wet*feedback; pos=(pos+1)%(int)buf.size();
        return x + wet*mix*0.8f; // seco fijo + eco sumado
    }
};
struct Reverb {
    struct Comb{ std::vector<float> b; int p=0; float lp=0;
        float process(float x,float fb,float damp){
            float y=b[p]; lp=lp*(1-damp)+y*damp; b[p]=x+lp*fb;
            p=(p+1)%(int)b.size(); return y; } };
    struct Allpass{ std::vector<float> b; int p=0;
        float process(float x){ float y=b[p]; float v=x+y*0.5f; b[p]=v;
            p=(p+1)%(int)b.size(); return y-v*0.5f; } };
    Comb combs[4]; Allpass aps[2]; float mix=0.0f; Biquad wetLp;
    void prepare(double sr, float scale=1.0f){
        const int base[4]={1557,1617,1491,1422};
        for(int i=0;i<4;i++){ combs[i].b.assign((size_t)(base[i]*scale*sr/44100),0); combs[i].p=0; }
        aps[0].b.assign((size_t)(225*scale*sr/44100),0); aps[1].b.assign((size_t)(556*scale*sr/44100),0);
        wetLp.lowpass(sr,4200,0.707); // la cola no debe brillar mas que la cabina
    }
    void reset(){ for(auto&c:combs){std::fill(c.b.begin(),c.b.end(),0.f);c.lp=0;}
                  for(auto&a:aps) std::fill(a.b.begin(),a.b.end(),0.f); wetLp.reset(); }
    inline float process(float x){
        if(mix<=0.001f) return x;
        float y=0; for(auto&c:combs) y+=c.process(x*1.4f,0.84f,0.32f);
        y*=0.70f; y=aps[0].process(y); y=aps[1].process(y);
        return x + wetLp.process(y)*mix; // seco fijo + cola sumada, audible
    }
};

// ---------- Afinador (YIN simplificado, sin subarmonicos) ----------
struct Tuner {
    std::vector<float> buf; int pos=0; double sr=48000;
    void prepare(double s){sr=s; buf.assign(4096,0); pos=0;}
    void push(float x){ buf[pos]=x; pos=(pos+1)%(int)buf.size(); }
    double estimateHz() const {
        int N=(int)buf.size();
        std::vector<float> x(N); double mean=0;
        for(int i=0;i<N;i++){ x[i]=buf[(pos+i)%N]; mean+=x[i]; }
        mean/=N; double energy=0;
        for(float& v:x){ v-=(float)mean; energy+=(double)v*v; }
        if(energy/N<1e-6) return 0;
        int minLag=(int)(sr/500), maxLag=(int)(sr/60);
        std::vector<double> cmnd(maxLag+2,1.0);
        double running=0;
        for(int lag=1;lag<=maxLag;lag++){
            double d=0; int n=N-lag;
            for(int i=0;i<n;i++){ double diff=(double)x[i]-x[i+lag]; d+=diff*diff; }
            d/=n; running+=d;
            cmnd[lag]= running>0 ? d*lag/running : 1.0;
        }
        int bestLag=0;
        for(int lag=minLag;lag<=maxLag;lag++){
            if(cmnd[lag]<0.12){
                while(lag+1<=maxLag && cmnd[lag+1]<cmnd[lag]) lag++;
                bestLag=lag; break;
            }
        }
        if(!bestLag){ double best=1e30;
            for(int lag=minLag;lag<=maxLag;lag++) if(cmnd[lag]<best){best=cmnd[lag];bestLag=lag;}
            if(best>0.35) return 0;
        }
        double shift=0;
        if(bestLag>minLag && bestLag<maxLag){
            double a=cmnd[bestLag-1], b=cmnd[bestLag], c=cmnd[bestLag+1];
            double den=a-2*b+c; if(std::abs(den)>1e-12) shift=0.5*(a-c)/den;
        }
        return sr/(bestLag+shift);
    }
};

// ---------- Chug: compresion dinamica solo 120-300 Hz (idea Sneap/C4) ----------
// Crossover sustractivo: separa la banda grave-media, la comprime con
// envolvente rapida y la recombina. Un knob: 0=off, 1=control fuerte.
struct ChugComp {
    Biquad lp1, lp2, hp1, hp2;
    float env=0, gainSm=1, sr=48000, aA=0, aR=0;
    void prepare(double s){ sr=(float)s;
        aA=std::exp(-1.0f/(0.003f*sr)); aR=std::exp(-1.0f/(0.090f*sr));
        lp1.lowpass(s,300,0.707); lp2.lowpass(s,300,0.707);
        hp1.highpass(s,120,0.707); hp2.highpass(s,120,0.707); }
    void reset(){ lp1.reset();lp2.reset();hp1.reset();hp2.reset(); env=0; gainSm=1; }
    inline float process(float x, float amount){
        float low=lp2.process(lp1.process(x));
        float band=hp2.process(hp1.process(low));
        float rest=x-band;
        if(amount<=0.001f) return x;
        float det=std::abs(band); // ataque 3 ms caza el chug, release 90 ms
        env = det>env ? aA*env+(1-aA)*det : aR*env+(1-aR)*det;
        float thresh=0.10f;
        float over=env>thresh? env/thresh : 1.0f;
        float ratio=1.0f+amount*5.0f;           // hasta 6:1
        float target=std::pow(over, -(1.0f-1.0f/ratio));
        target=std::max(target, 1.0f-amount*0.75f); // techo de reduccion
        float coeff=target<gainSm? aA : aR;
        gainSm=coeff*gainSm+(1-coeff)*target;
        return rest + band*gainSm;
    }
};

// ---------- EQ dinamico (propio, estilo Pro-Q sin marca ni codigo ajeno) --
// 6 bandas: campana / shelf grave / shelf agudo / corte grave / corte agudo.
// Cada banda puede reaccionar al nivel de su frecuencia: si supera el
// umbral, la ganancia se mueve hacia el rango dinamico (negativo = doma
// resonancias/fizz solo cuando aparecen; positivo = realza al tocar).
struct DynEqBand { float freq=1000, gainDb=0, q=1.0f; int type=0;
                   float threshDb=-24, rangeDb=0; };
struct DynEq {
    static constexpr int NB=6;
    Biquad filt[2][NB], det[NB];
    float env[NB]={}, curGain[NB]={}, sr=48000;
    int counter=0;
    void prepare(double s){ sr=(float)s; reset(); }
    void reset(){ for(auto&ch:filt) for(auto&f:ch) f.reset();
                  for(auto&f:det) f.reset();
                  for(int i=0;i<NB;i++){ env[i]=0; curGain[i]=0; } }
    // Devuelve la ganancia dinamica actual por banda (para la curva GUI)
    void process(float& L, float& R, const DynEqBand* bands, float* gainOut){
        float mono=0.5f*(L+R);
        if((counter++ & 31)==0){
            for(int i=0;i<NB;i++){
                det[i].bandpass(sr, clampf(bands[i].freq,30,16000),
                                clampf(bands[i].q,0.3f,8.0f));
                float envDb=20.0f*std::log10(env[i]+1e-7f);
                float over=clampf((envDb-bands[i].threshDb)/12.0f,0.0f,1.0f);
                float target=bands[i].gainDb + bands[i].rangeDb*over;
                curGain[i]+=0.35f*(target-curGain[i]); // suave, sin zipper
                for(int ch=0;ch<2;ch++){
                    float f=clampf(bands[i].freq,25,18000);
                    float q=clampf(bands[i].q,0.3f,10.0f);
                    switch(bands[i].type){
                        case 1: filt[ch][i].lowshelf(sr,f,q,curGain[i]); break;
                        case 2: filt[ch][i].highshelf(sr,f,q,curGain[i]); break;
                        case 3: filt[ch][i].highpass(sr,f,q); break;
                        case 4: filt[ch][i].lowpass(sr,f,q); break;
                        default: filt[ch][i].peaking(sr,f,q,curGain[i]); break;
                    }
                }
                if(gainOut) gainOut[i]=curGain[i]-bands[i].gainDb;
            }
        }
        for(int i=0;i<NB;i++){
            float d=std::abs(det[i].process(mono));
            float a=d>env[i]?0.02f:0.0008f; // ataque ~1ms, release ~150ms
            env[i]+=a*(d-env[i]);
            L=filt[0][i].process(L);
            R=filt[1][i].process(R);
        }
    }
};

// ---------- Suavizador de resonancias en la DI (propio, estilo Soothe) --
// Va AL PRINCIPIO, sobre la DI limpia antes del amplificador: detecta
// picos resonantes/dureza de la guitarra (300 Hz-9 kHz) comparando cada
// banda con sus vecinas y los atenua solo cuando sobresalen. Asi la
// distorsion no amplifica resonancias ni harshness de la DI.
struct ResonanceSmoother {
    static constexpr int NB=12;
    Biquad det[NB], cut[2][NB];
    float env[NB]={}, red[NB]={}, sr=48000;
    int counter=0;
    static float bandFreq(int i){ return 300.0f*std::pow(30.0f,(float)i/(NB-1)); } // 300..9000
    void prepare(double s){ sr=(float)s; reset();
        for(int i=0;i<NB;i++) det[i].bandpass(sr,bandFreq(i),2.2); }
    void reset(){ for(auto&f:det) f.reset();
                  for(auto&ch:cut) for(auto&f:ch) f.reset();
                  for(int i=0;i<NB;i++){ env[i]=0; red[i]=0; } }
    // amount 0..1 cantidad, depth 0..1 selectividad/profundidad,
    // mix 0..1 mezcla (escala la reduccion), redOut dB de reduccion/banda
    void process(float& L, float& R, float amount, float depth, float mix,
                 float* redOut){
        if(amount<=0.001f || mix<=0.001f){
            if(redOut) for(int i=0;i<NB;i++) redOut[i]=0;
            return;
        }
        float mono=0.5f*(L+R);
        if((counter++ & 31)==0){
            float q=1.2f+depth*5.0f;              // mas selectivo con depth
            float maxCut=(3.0f+depth*7.0f)*amount*mix;
            for(int i=0;i<NB;i++){
                float lo=env[std::max(0,i-2)], hi=env[std::min(NB-1,i+2)];
                float neigh=0.5f*(lo+hi)+1e-7f;
                float excessDb=20.0f*std::log10((env[i]+1e-7f)/neigh);
                // solo si sobresale de las vecinas y hay senal real
                float levelDb=20.0f*std::log10(env[i]+1e-7f);
                float target=0.0f;
                if(levelDb>-55.0f && excessDb>1.5f)
                    target=-std::min(maxCut,(excessDb-1.5f)*(0.5f+depth));
                red[i]+=0.30f*(target-red[i]);
                for(int ch=0;ch<2;ch++)
                    cut[ch][i].peaking(sr,bandFreq(i),q,red[i]);
                if(redOut) redOut[i]=red[i];
            }
        }
        for(int i=0;i<NB;i++){
            float d=std::abs(det[i].process(mono));
            float a=d>env[i]?0.03f:0.0012f;
            env[i]+=a*(d-env[i]);
            if(red[i]<-0.05f){ L=cut[0][i].process(L); R=cut[1][i].process(R); }
        }
    }
};

// ---------- Parametros ----------
struct Params {
    float inputGainDb=0, gateDb=-55, gateHoldMs=40, gateReleaseMs=60, drive=0.35f, neural=0.0f;
    float bass=0.5f, mid=0.5f, treble=0.5f, presence=0.5f;
    float eqDb[7]={0,0,0,0,0,0,0};
    float irBlend=0.5f; bool irOn=true;
    float delayMix=0, delayMs=320, reverbMix=0;
    float boost=0.0f, masterDb=-6;
    float chug=0.0f;              // compresion 120-300 Hz estilo Sneap
    float palm=0.0f;              // palm-mute: apriete + ataque de pua definido
    float pedal=0.0f;             // pedal tipo TS delante: recorta barro, empuja medios
    int distType=0;               // 0 valvula, 1 diodo, 2 fuzz, 3 moderno
    float hpHz=75.0f, lpHz=9500.0f; // low-cut / anti-fizz (24 dB/oct, al final)
    int channel=1;        // 0 limpio, 1 crunch, 2 high-gain (voicings propios)
    float damping=0.5f;   // respuesta de etapa: resonancia graves/agudos
    float noiseRed=0.0f;  // reduccion de ruido en senal (expansor + LP dinamico)
    int guitars=0;        // 0=1 guitarra, 1=estereo 2 cadenas, 2=quad 4 (Sneap)
    float blend=0.0f;     // limpio en paralelo bajo la distorsion (ataque)
    int ampMode=0;        // 0=ampli propio JH, 1=captura .nam real
    float namInDb=0.0f;   // ajuste extra de entrada a la captura (sobre calibracion)
    float namOutDb=0.0f;  // ajuste extra de salida de la captura
    int cabMode=0;        // 0=cabinets internos A/B, 1=IR externa cargada
    float denoise=0.0f;   // reductor multibanda de ruido de la DI (pre-ampli)
};

// ---------- Ampli completo (mono in, estereo out con mismo proceso x2) ----------
struct AmpChannel {
    Gate gate; Oversampler4x os; AdaaTanh shaper1, shaper2;
    NeuralSlot neural;
    Biquad preHp, bassF, midF, trebF, presF, eqF[7], postHp, postLp, postLp2;
    Biquad pedalMid, palmShelf, pickPeak, dcBlock;
    // Reduccion de ruido en senal + descorrelacion de voz (quad)
    float nrEnv=0, nrGain=1, nrLp1=0, nrLp2=0, cNrA=0, cNrR=0, cNrGA=0, cNrGR=0;
    Biquad voiceAp1, voiceAp2; float voiceApFreq=0; bool voiceApOn=false;
    float envFast=0, envSlow=0, palmEnv=0, palmGain=1, peakSlow=0;
    ChugComp chugComp;
    Convolver conv1, conv2;
    Delay delay; Reverb reverb;
    double sr=48000;
    // Coeficientes de envolvente precalculados (antes: exp() por muestra)
    float cEnvF=0,cEnvS=0,cPalmA=0,cPalmR=0,cPeak=0;
    void prepare(double s, float widthScale=1.0f){
        sr=s; gate.prepare(s); delay.prepare(s); reverb.prepare(s,widthScale); chugComp.prepare(s);
        cEnvF=std::exp(-1.0f/(0.0015f*(float)s)); cEnvS=std::exp(-1.0f/(0.060f*(float)s));
        cPalmA=std::exp(-1.0f/(0.002f*(float)s)); cPalmR=std::exp(-1.0f/(0.030f*(float)s));
        cPeak=std::exp(-1.0f/(1.5f*(float)s));
        cNrA=std::exp(-1.0f/(0.002f*(float)s)); cNrR=std::exp(-1.0f/(0.090f*(float)s));
        cNrGA=std::exp(-1.0f/(0.003f*(float)s)); cNrGR=std::exp(-1.0f/(0.070f*(float)s));
        preHp.highpass(s,70,0.707);
        updateTone(Params{});
    }
    void updateTone(const Params& p){
        // apriete pre-drive: mas drive, mas recorte de barro antes de saturar
        // Palm-mute claro: fuera barro ANTES de saturar (si entra, la
        // distorsion lo convierte en bola y el chug pierde definicion)
        preHp.highpass(sr, std::min(150.0, 65.0 + p.drive*35.0 + p.palm*55.0 + p.pedal*25.0), 0.707); // cap: no comerse el fundamental
        pedalMid.peaking(sr, 750, 0.9, p.pedal*7.0);      // empuje medios pedal
        palmShelf.lowshelf(sr, 180, 0.9, -p.palm*3.0);    // menos bola grave
        pickPeak.peaking(sr, 2800, 1.1, p.palm*2.5);      // ataque de pua
        postHp.highpass(sr, clampf(p.hpHz,20.0f,250.0f), 0.707);
        // Anti-fizz Butterworth 24 dB/oct (antes 12): a 9,5 kHz quita el
        // silbido ultra-agudo sin apagar el ataque de pua (2-5 kHz).
        double lpF=clampf(p.lpHz,3000.0f,18000.0f);
        postLp.lowpass(sr, lpF, 0.541); postLp2.lowpass(sr, lpF, 1.307);
        bassF.lowshelf(sr,120,0.9,(p.bass-0.5f)*20+(0.5f-p.damping)*6.0f);
        midF.peaking(sr,650,0.9,(p.mid-0.5f)*20);
        trebF.highshelf(sr,3200,0.9,(p.treble-0.5f)*18);
        presF.highshelf(sr,6000,0.9,(p.presence-0.5f)*12+(p.damping-0.5f)*4.0f);
        const double f[7]={80,200,500,1000,2000,4000,8000};
        eqF[0].lowshelf(sr,80,0.9,p.eqDb[0]);        // extremos como shelves:
        for(int i=1;i<6;i++) eqF[i].peaking(sr,f[i],1.1,p.eqDb[i]);
        eqF[6].highshelf(sr,8000,0.9,p.eqDb[6]);     // bajar 8k mata fizz de verdad
    }
    void reset(){ gate.reset(); os.reset(); shaper1.reset(); shaper2.reset();
        neural.reset(); conv1.reset(); conv2.reset(); delay.reset(); reverb.reset(); chugComp.reset();
        pedalMid.reset(); palmShelf.reset(); pickPeak.reset(); dcBlock.reset();
        preHp.reset();bassF.reset();midF.reset();trebF.reset();presF.reset();postHp.reset();postLp.reset();postLp2.reset();
        for(auto&f:eqF)f.reset(); envFast=envSlow=palmEnv=peakSlow=0; palmGain=1;
        nrEnv=0; nrGain=1; nrLp1=nrLp2=0; voiceAp1.reset(); voiceAp2.reset(); }
    // Cadena dividida en tres tramos para poder sustituir el nucleo del
    // ampli propio por una captura .nam real (bloque) sin perder gate,
    // pedal, tono, cabina IR, anti-fizz ni anti-ruido:
    //   processPre (gate+pedal) -> [ampli propio | captura .nam] -> processPost
    // key: DI limpia pre-trim (enlace estereo). Sin key, se usa la propia x.
    inline float processPre(float x, const Params& p, float key){
        float raw=x;
        x*=dbToGain(p.inputGainDb);
        gate.thresholdDb=p.gateDb;
        gate.holdMs=p.gateHoldMs;
        // Palm alto = cierre mas rapido (huecos limpios entre chugs),
        // sin bajar de 25 ms para no hacer chasquidos.
        gate.releaseMs=std::max(25.0f, p.gateReleaseMs*(1.0f-p.palm*0.5f));
        gate.updateCoeffs();
        x=gate.process(x, key);
        (void)raw;
        // detector de ataque: realza el transitorio de pua con Palm
        float det=std::abs(x);
        envFast=cEnvF*envFast+(1-cEnvF)*det; envSlow=cEnvS*envSlow+(1-cEnvS)*det;
        float transient=clampf((envFast-envSlow)*4.0f,0.0f,1.0f);
        x*=1.0f+p.palm*0.35f*transient;
        // Expansor palm: detector sobre la senal LIMPIA (la distorsion
        // comprime y su envolvente ya no distingue golpe de hueco),
        // ganancia aplicada tras saturar: baja el sustain entre chugs
        // y deja el ataque entero = palm-mute definido.
        if(p.palm>0.001f){
            float aA2=cPalmA, aR2=cPalmR;
            palmEnv=det>palmEnv? aA2*palmEnv+(1-aA2)*det : aR2*palmEnv+(1-aR2)*det;
            peakSlow=det>peakSlow? det : cPeak*peakSlow+(1-cPeak)*det;
            float th=std::max(0.05f,0.42f*peakSlow); // adaptativo al nivel de guitarra
            float target=palmEnv>=th?1.0f:std::max(1.0f-p.palm*0.9f,std::pow(palmEnv/th,p.palm*2.6f));
            float c2=target>palmGain?aA2:aR2;
            palmGain=c2*palmGain+(1-c2)*target;
        } else palmGain=1.0f;
        x=preHp.process(x);
        x=pedalMid.process(x); x=palmShelf.process(x);
        x*=1.0f+p.pedal*0.8f; // pedal empuja la entrada del ampli
        return x;
    }
    // Nucleo del ampli propio JH (sustituible por captura .nam en el procesador)
    inline float processOwnAmp(float x, const Params& p){
        float chGain = p.channel==0?0.25f:(p.channel==2?1.8f:1.0f);
        float drv=1.0f+p.drive*p.drive*60.0f*chGain;
        shaper1.drive=drv; shaper2.drive=1.0f+p.drive*6.0f;
        x=os.process(x,[&](float v){
            switch(p.distType){
              case 1: // diodo: recorte duro asimetrico, agresivo y seco
                v=shaper1.process(v*1.15f);
                v=std::tanh(v*1.9f-0.12f)*0.92f+0.08f; // soft-clip asimetrico, sin alias de clamp
                return v*1.05f;
              case 2: // fuzz: casi cuadrado + octava por asimetria
                v*=0.35f+p.drive*1.1f; // el fuzz responde al knob drive
                v=v+0.28f*std::abs(v);
                v=(v<0?-1.0f:1.0f)*(1.0f-std::exp(-std::abs(v)*2.6f));
                return shaper2.process(v*0.9f)*1.15f;
              case 3: // moderno: mas ganancia, apretado, palm-mute potente
                v=shaper1.process(v*1.5f);
                v=std::tanh(v*1.6f-0.06f)*0.96f+0.04f; // techo firme suave, ataque seco
                v=shaper2.process(v*0.9f);
                return v*1.05f;
              default: // valvula: dos etapas tanh ADAA
                v=shaper1.process(v);
                v=shaper2.process(v*0.8f);
                return v;
            }
        });
        dcBlock.highpass(sr,15,0.707); x=dcBlock.process(x); // fuera DC de diodo/fuzz
        x=pickPeak.process(x);
        x*=0.55f/(1.0f+p.drive*1.1f);
        neural.amount=p.neural;
        x=neural.process(x);
        return x;
    }
    // Post: tono, EQ, cabina IR, chug, anti-ruido, chute, anti-fizz.
    // key sigue siendo la DI limpia (detector anti-ruido).
    inline float processPost(float x, const Params& p, float key){
        x=bassF.process(x); x=midF.process(x); x=trebF.process(x); x=presF.process(x);
        for(int i=0;i<7;i++) x=eqF[i].process(x);
        if(p.irOn){
            float a=conv1.process(x), b=conv2.process(x);
            // mezcla proporcional con ley de igual potencia
            float g1=std::cos(p.irBlend*1.5707963f), g2=std::sin(p.irBlend*1.5707963f);
            x=(a*g1+b*g2)*1.15f;
        }
        x=chugComp.process(x, p.chug);   // control de chugs 120-300 Hz
        x=postHp.process(x);            // low-cut: fuera barro (antes de FX)
        x*=palmGain; // expansor palm tras cabina: la IR no rellena el hueco
        // ---- Reduccion de ruido DURANTE la nota (el gate ya silencia entre
        // notas; lo que quedaba es el hiss de la DI amplificado en la cola,
        // donde el high-gain comprime la dinamica a ~7 dB). Expansor suave
        // hacia abajo con detector sobre la DI limpia + pasa-bajos dinamico:
        // con la nota fuerte no toca nada; al caer la cola baja el nivel y
        // cierra agudos, que es donde el hiss se oye. Sin artefactos de
        // reduccion espectral (sin "agua"): solo ganancia y filtro lentos.
        {
            float kdet=std::abs(key);
            nrEnv = kdet>nrEnv ? cNrA*nrEnv+(1-cNrA)*kdet : cNrR*nrEnv+(1-cNrR)*kdet;
            if(p.noiseRed>0.001f){
                const float th=0.036f; // -31 dBFS pico sobre la DI: entra en la cola
                float ratio=nrEnv/th;
                float target = ratio>=1.0f ? 1.0f
                    : std::max(1.0f-p.noiseRed*0.90f, std::pow(ratio, p.noiseRed*1.8f));
                float c = target>nrGain? cNrGA : cNrGR;
                nrGain=c*nrGain+(1-c)*target;
                x*=nrGain;
                // LP dinamico 2 polos: abierto con nota, ~3,2 kHz en la cola
                float open=clampf(ratio,0.0f,1.0f);
                float cut=3200.0f+(14000.0f-3200.0f)*open;
                float a=1.0f-std::exp(-6.2831853f*cut/(float)sr);
                float amt=p.noiseRed*(1.0f-open); // solo filtra al caer la cola
                nrLp1+=a*(x-nrLp1); nrLp2+=a*(nrLp1-nrLp2);
                x=x*(1.0f-amt)+nrLp2*amt;
            } else { nrGain=1.0f; nrLp1=nrLp2=x; }
        }
        // Descorrelacion de voz (quad): allpass = magnitud plana, solo fase
        // en agudos. Cada voz con su frecuencia: anchura sin peine de delay.
        if(voiceApOn){ x=voiceAp2.process(voiceAp1.process(x)); }
        delay.mix=p.delayMix; delay.timeMs=p.delayMs;
        reverb.mix=p.reverbMix;
        x=delay.process(x); x=reverb.process(x);
        // chute de salida: boost con saturacion suave
        float bg=1.0f+p.boost*3.0f;
        float sat=std::tanh(x*bg)*0.85f;
        x=x*(1.0f-p.boost)+sat*p.boost;
        x*=1.0f+p.boost*0.35f; // antes 0.6: picos demasiado justos
        x*=dbToGain(p.masterDb);
        { float ax=std::abs(x); // limitador suave con headroom (-0,5 dB)
          if(ax>0.80f) x=(x<0?-1.0f:1.0f)*(0.80f+0.14f*std::tanh((ax-0.80f)/0.14f)); }
        // Anti-fizz AL FINAL: el chute y el limitador regeneran armonicos
        // agudos; si el pasa-bajos va antes (como antes), ese fizz nuevo
        // salia sin filtrar. Ahora nada suena por encima del corte.
        x=postLp2.process(postLp.process(x));
        float ax=std::abs(x); // techo de seguridad tras el anti-fizz
        if(ax<=0.92f) return x;
        return (x<0?-1.0f:1.0f)*(0.92f+0.06f*std::tanh((ax-0.92f)/0.06f));
    }
    inline float process(float x, const Params& p, float key){
        return processPost(processOwnAmp(processPre(x,p,key),p),p,key);
    }
    inline float process(float x, const Params& p){ return process(x,p,x); }
};

} // namespace jh
