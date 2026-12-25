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
        for(int i=0;i<N;i++) y+=h[i]*buf[(pos-i+N)%N];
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

// ---------- Noise gate con histeresis ----------
struct Gate {
    float env=0, gain=0; bool open=false;
    float thresholdDb=-50, attackMs=1, releaseMs=120, sr=48000;
    Biquad sideHp;
    void prepare(double s){sr=(float)s; sideHp.highpass(s,90,0.707);}
    inline float process(float x){
        float det=std::abs(sideHp.process(x));
        float aA=std::exp(-1.0f/(0.001f*attackMs*sr));
        float aR=std::exp(-1.0f/(0.001f*releaseMs*sr));
        env = det>env ? aA*env+(1-aA)*det : aR*env+(1-aR)*det;
        float th=dbToGain(thresholdDb);
        if(!open && env>th) open=true;
        if(open && env<th*0.5f) open=false; // histeresis -6 dB
        float target=open?1.0f:0.0f;
        float coeff = target>gain? std::exp(-1.0f/(0.001f*2.0f*sr))
                                  : std::exp(-1.0f/(0.001f*releaseMs*sr));
        gain=coeff*gain+(1-coeff)*target;
        return x*gain;
    }
    void reset(){env=gain=0;open=false;sideHp.reset();}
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
                for(int i=0;i<FFTN;i++) acc[i]+=in[i]*irParts[p][i];
            }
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
    int len=(int)(sr*0.12);
    std::vector<float> ir(len,0.0f);
    Biquad hp,lp,peak1,peak2;
    hp.highpass(sr,80,0.707); lp.lowpass(sr,3800+3200*brightness,0.707);
    peak1.peaking(sr,420,1.2,4.0); peak2.peaking(sr,2400,1.5,3.0*brightness);
    unsigned seed=22222;
    for(int i=0;i<len;i++){
        seed=seed*1664525u+1013904223u;
        float noise=((seed>>9)&0x7FFFFF)/4194304.0f-1.0f;
        float env=std::exp(-i/(sr*0.045));
        float v=noise*env;
        v=hp.process(v); v=peak1.process(v); v=peak2.process(v); v=lp.process(v);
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
    for(size_t i=0;i<ir.size();i++){ long j=(long)i-bestShift;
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
    Comb combs[4]; Allpass aps[2]; float mix=0.0f;
    void prepare(double sr){
        const int base[4]={1557,1617,1491,1422};
        for(int i=0;i<4;i++){ combs[i].b.assign((size_t)(base[i]*sr/44100),0); combs[i].p=0; }
        aps[0].b.assign((size_t)(225*sr/44100),0); aps[1].b.assign((size_t)(556*sr/44100),0);
    }
    void reset(){ for(auto&c:combs){std::fill(c.b.begin(),c.b.end(),0.f);c.lp=0;}
                  for(auto&a:aps) std::fill(a.b.begin(),a.b.end(),0.f); }
    inline float process(float x){
        if(mix<=0.001f) return x;
        float y=0; for(auto&c:combs) y+=c.process(x*1.4f,0.86f,0.18f);
        y*=0.70f; y=aps[0].process(y); y=aps[1].process(y);
        return x + y*mix; // seco fijo + cola sumada, audible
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
    float env=0, gainSm=1, sr=48000;
    void prepare(double s){ sr=(float)s;
        lp1.lowpass(s,300,0.707); lp2.lowpass(s,300,0.707);
        hp1.highpass(s,120,0.707); hp2.highpass(s,120,0.707); }
    void reset(){ lp1.reset();lp2.reset();hp1.reset();hp2.reset(); env=0; gainSm=1; }
    inline float process(float x, float amount){
        float low=lp2.process(lp1.process(x));
        float band=hp2.process(hp1.process(low));
        float rest=x-band;
        if(amount<=0.001f) return x;
        float det=std::abs(band);
        float aA=std::exp(-1.0f/(0.003f*sr));   // ataque 3 ms: caza el chug
        float aR=std::exp(-1.0f/(0.090f*sr));   // release 90 ms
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

// ---------- Parametros ----------
struct Params {
    float inputGainDb=0, gateDb=-55, drive=0.35f, neural=0.0f;
    float bass=0.5f, mid=0.5f, treble=0.5f, presence=0.5f;
    float eqDb[7]={0,0,0,0,0,0,0};
    float irBlend=0.5f; bool irOn=true;
    float delayMix=0, delayMs=320, reverbMix=0;
    float boost=0.0f, masterDb=-6;
    float chug=0.0f;              // compresion 120-300 Hz estilo Sneap
    float hpHz=75.0f, lpHz=12000.0f; // filtros musicales post-cabina
    int channel=1;        // 0 limpio, 1 crunch, 2 high-gain (voicings propios)
    float damping=0.5f;   // respuesta de etapa: resonancia graves/agudos
};

// ---------- Ampli completo (mono in, estereo out con mismo proceso x2) ----------
struct AmpChannel {
    Gate gate; Oversampler4x os; AdaaTanh shaper1, shaper2;
    NeuralSlot neural;
    Biquad preHp, bassF, midF, trebF, presF, eqF[7], postHp, postLp;
    ChugComp chugComp;
    Convolver conv1, conv2;
    Delay delay; Reverb reverb;
    double sr=48000;
    void prepare(double s){
        sr=s; gate.prepare(s); delay.prepare(s); reverb.prepare(s); chugComp.prepare(s);
        preHp.highpass(s,70,0.707);
        updateTone(Params{});
    }
    void updateTone(const Params& p){
        // apriete pre-drive: mas drive, mas recorte de barro antes de saturar
        preHp.highpass(sr, 65.0 + p.drive*55.0, 0.707);
        postHp.highpass(sr, clampf(p.hpHz,20.0f,250.0f), 0.707);
        postLp.lowpass(sr, clampf(p.lpHz,3000.0f,18000.0f), 0.707);
        bassF.lowshelf(sr,120,0.9,(p.bass-0.5f)*24+(0.5f-p.damping)*6.0f);
        midF.peaking(sr,650,0.9,(p.mid-0.5f)*20);
        trebF.highshelf(sr,3200,0.9,(p.treble-0.5f)*24);
        presF.highshelf(sr,6000,0.9,(p.presence-0.5f)*16+(p.damping-0.5f)*5.0f);
        const double f[7]={80,200,500,1000,2000,4000,8000};
        for(int i=0;i<7;i++) eqF[i].peaking(sr,f[i],1.1,p.eqDb[i]);
    }
    void reset(){ gate.reset(); os.reset(); shaper1.reset(); shaper2.reset();
        neural.reset(); conv1.reset(); conv2.reset(); delay.reset(); reverb.reset(); chugComp.reset(); }
    inline float process(float x, const Params& p){
        x*=dbToGain(p.inputGainDb);
        gate.thresholdDb=p.gateDb;
        x=gate.process(x);
        x=preHp.process(x);
        float chGain = p.channel==0?0.25f:(p.channel==2?1.8f:1.0f);
        float drv=1.0f+p.drive*p.drive*60.0f*chGain;
        shaper1.drive=drv; shaper2.drive=1.0f+p.drive*6.0f;
        x=os.process(x,[&](float v){
            v=shaper1.process(v);
            v=shaper2.process(v*0.8f);
            return v;
        });
        x*=0.55f/(1.0f+p.drive*0.9f);
        neural.amount=p.neural;
        x=neural.process(x);
        x=bassF.process(x); x=midF.process(x); x=trebF.process(x); x=presF.process(x);
        for(int i=0;i<7;i++) x=eqF[i].process(x);
        if(p.irOn){
            float a=conv1.process(x), b=conv2.process(x);
            // mezcla proporcional con ley de igual potencia
            float g1=std::cos(p.irBlend*1.5707963f), g2=std::sin(p.irBlend*1.5707963f);
            x=(a*g1+b*g2)*1.15f;
        }
        x=chugComp.process(x, p.chug);   // control de chugs 120-300 Hz
        x=postHp.process(x);            // fuera barro
        x=postLp.process(x);            // fuera fizz
        delay.mix=p.delayMix; delay.timeMs=p.delayMs;
        reverb.mix=p.reverbMix;
        x=delay.process(x); x=reverb.process(x);
        // chute de salida: boost con saturacion suave + techo
        float bg=1.0f+p.boost*3.0f;
        float sat=std::tanh(x*bg)*0.85f;
        x=x*(1.0f-p.boost)+sat*p.boost;
        x*=1.0f+p.boost*0.6f;
        x*=dbToGain(p.masterDb);
        float ax=std::abs(x); // limitador suave, sin clamp duro
        if(ax<=0.85f) return x;
        return (x<0?-1.0f:1.0f)*(0.85f+0.14f*std::tanh((ax-0.85f)/0.14f));
    }
};

} // namespace jh
