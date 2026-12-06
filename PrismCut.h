// Analog low-pass prototype with a 0.025 dB passband and 94 dB stopband.
// The prototype is constructed before playback; cutoff changes only remap poles.
struct CutPrototype {
    static constexpr int pairs=8;
    std::array<std::complex<double>,pairs> poles{}, zeros{};
    CutPrototype() {
        using F=juce::dsp::SpecialFunctions;
        using C=std::complex<double>;
        const C j{0,1};
        const double ep=std::sqrt(std::expm1(.025*std::log(10.)/10));
        const double k1=ep/std::sqrt(std::pow(10.,9.4)-1.);
        double a,b; F::ellipticIntegralK(k1,a,b);
        double lo=.01,hi=.999999;
        for(int it=0;it<48;++it){
            double k=(lo+hi)*.5,K,Kp;F::ellipticIntegralK(k,K,Kp);
            if(K/Kp < (2*pairs)*a/b)lo=k;else hi=k;
        }
        const double k=(lo+hi)*.5;
        const auto shift=F::asne(j/ep,k1)/double(2*pairs);
        for(int n=0;n<pairs;++n){
            const double u=(2*(pairs-n)-1.)/(2*pairs);
            poles[n]=j*F::cde(u-shift,k);
            zeros[n]=j/(k*F::cde(u,k));
        }
    }
};
inline const CutPrototype& cutPrototype(){static const CutPrototype prototype;return prototype;}

struct CutBank {
    std::array<Biquad,8> stages{};
    int used=0;
    // Match the analog amplitude at the corner and Nyquist, avoiding the
    // rapid frequency-axis compression of a plain bilinear cut near Nyquist.
    static Biquad matched(double rate,double hz,double q,bool hp,bool one) {
        const double w=2*pi*std::min(hz,rate*.485)/rate;
        const double x=std::pow(std::sin(w*.5),2), ratio=pi/w;
        if(one){
            if(hp){
                const double invNy=1+1/(ratio*ratio);
                const double n=(1-x)/(x*(2-invNy)), root=std::sqrt(n*invNy);
                return {std::sqrt(n)/(1+root),-std::sqrt(n)/(1+root),0,(1-root)/(1+root),0};
            }
            const double pole=std::exp(-w);
            const double dc=1-pole, ny=(1+pole)/std::sqrt(1+ratio*ratio);
            return {(dc+ny)*.5,(dc-ny)*.5,0,-pole,0};
        }
        const auto analogInv=[&](double f){
            const double r=hp?1/f:f;
            return (1-r*r)*(1-r*r)+r*r/(q*q);
        };
        if(hp){
            const double d0=w*w*w*w/16, ny=analogInv(ratio);
            const double sum=std::sqrt(d0), alt=std::sqrt(ny);
            const double end=(sum+alt)*.5, middle=(sum-alt)*.5;
            const double imag2=(x*x/(q*q)-std::pow(end*std::cos(w)+middle,2))/std::pow(std::sin(w),2);
            if(imag2>0){
                const double diff=std::sqrt(imag2), lead=(end+diff)*.5;
                return {.25/lead,-.5/lead,.25/lead,middle/lead,(end-diff)/ (2*lead)};
            }
        }else{
            const double d=.5/q;
            const double a2=std::exp(-2*w*d);
            const double a1=d<=1 ? -2*std::exp(-w*d)*std::cos(w*std::sqrt(1-d*d))
                                 : -(std::exp(-w*(d-std::sqrt(d*d-1)))+std::exp(-w*(d+std::sqrt(d*d-1))));
            const double dc=1+a1+a2, ny=(1-a1+a2)/std::sqrt(analogInv(ratio));
            const double end=(dc+ny)*.5, mid=(dc-ny)*.5;
            const auto z=std::polar(1.,-w);
            const double imag2=(q*q*std::norm(1.+a1*z+a2*z*z)-std::pow(end*std::cos(w)+mid,2))/std::pow(std::sin(w),2);
            if(imag2>=0){double diff=std::sqrt(imag2);return {(end+diff)*.5,mid,(end-diff)*.5,a1,a2};}
        }
        return filter(rate,hz,0,q,hp?4:3);
    }
    void design(int order,double rate,double hz,double resonance,bool highpass,bool brick) {
        const double t=std::tan(pi*std::min(hz,rate*.485)/rate);
        if(brick){
            const auto& proto=cutPrototype();
            for(int n=0;n<CutPrototype::pairs;++n){
                const auto map=[&](std::complex<double> root) {
                    const auto s=highpass?t/root:t*root;
                    return (1.+s)/(1.-s);
                };
                const auto p=map(proto.poles[n]),z=map(proto.zeros[n]);
                const double pass=highpass?-1.:1.;
                const double gain=std::norm(pass-p)/std::norm(pass-z);
                stages[used++]={gain,-2*gain*z.real(),gain*std::norm(z),-2*p.real(),std::norm(p)};
            }
            return;
        }
        if(order%2){
            stages[used++]=matched(rate,hz,1,highpass,true);
        }
        for(int n=order/2-1;n>=0;--n){
            // Only the highest-Q pole pair receives the user's resonance.
            double q=.5/std::sin(pi*(2*n+1)/(2*order));
            if(n==0)q*=resonance;
            stages[used++]=matched(rate,hz,q,highpass,false);
        }
    }
    using Memory=std::array<BiquadMemory,8>;
    float process(float x,Memory& memory) const {
        for(int n=0;n<used;++n)x=memory[n].process(x,stages[n]);
        return x;
    }
    std::complex<double> response(std::complex<double> z) const {
        std::complex<double> h=1.; const auto zz=z*z;
        for(int n=0;n<used;++n){
            const auto& f=stages[n];
            h*=(f.b0+f.b1*z+f.b2*zz)/(1.+f.a1*z+f.a2*zz);
        }
        return h;
    }
};
struct PrismCut {
    CutBank bank;
    PrismCut()=default;
    PrismCut(double rate,double hz,double q,double slope,bool highpass) {
        const double order=std::min(16.,slope/6.);
        const int n=int(order);
        const double fraction=order-n;
        if(fraction==0) {bank.design(n,rate,hz,q,highpass,slope>96.);return;}
        const double t=std::tan(pi*std::min(hz,rate*.485)/rate);
        // Transform (1 + zeta*s)/(1 + damping*s + c*s^2) from the
        // normalized low-pass prototype, including frequency inversion for HP.
        auto section=[&](double zeta,double damping,double c) {
            const double tt=t*t;
            const double den=highpass?1+damping*t+c*tt:tt+damping*t+c;
            if(highpass) return Biquad{(1+zeta*t)/den,-2/den,(1-zeta*t)/den,
                                      2*(c*tt-1)/den,(1-damping*t+c*tt)/den};
            return Biquad{(tt+zeta*t)/den,2*tt/den,(tt-zeta*t)/den,
                          2*(tt-c)/den,(tt-damping*t+c)/den};
        };
        if(n==0){
            // Stable rational fits around the turnover, measured at 0.5, 1
            // and 2 times cutoff. Interpolate the normalized analog coefficients.
            struct Fit {double slope,zero,damping,c;};
            constexpr Fit table[]={{0,1,1,0},{.5,.86557,1.08440,.08385},
                {1,.75050,1.11511,.11347},{2,.56514,1.15005,.14750},
                {3,.42843,1.17179,.16900},{4,.33275,1.19288,.19005},
                {5,.28777,1.23399,.23123},{5.5,.31691,1.29530,.29267},{6,.35,1.35,.35}};
            int i=1;while(slope>table[i].slope)++i;
            auto l=table[i-1],r=table[i];double f=(slope-l.slope)/(r.slope-l.slope);
            bank.stages[bank.used++]=section(l.zero+f*(r.zero-l.zero),
                    l.damping+f*(r.damping-l.damping),l.c+f*(r.c-l.c));
            return;
        }
        // Add a cancelled real pole at the lower endpoint, then move its
        // zero away and morph the pole-pair dampings to the next order.
        const int total=n+1;
        if(total%2) bank.design(1,rate,hz,1,highpass,false);
        std::array<double,8> damping{};
        double product=1;
        for(int i=0;i<total/2;++i){
            double a=i<n/2?2*std::sin(pi*(2*i+1)/(2*n)):2.;
            double b=2*std::sin(pi*(2*i+1)/(2*total));
            damping[i]=std::sqrt((1-fraction)*a*a+fraction*b*b);
            product*=damping[i];
        }
        const double resonance=n==1?1+fraction*(q-1):q;
        const double zero=std::sqrt(1-fraction)/(n==1?resonance:1.);
        const double target=n==1?std::sqrt((resonance*resonance+1-fraction)/(2-fraction)):q;
        damping[0]*=std::sqrt(2*(1+zero*zero))/(product*target*std::sqrt(total%2?2.:1.));
        for(int i=total/2-1;i>=0;--i)
            bank.stages[bank.used++]=section(i==0?zero:0,damping[i],1);
    }
    using Memory=CutBank::Memory;
    float process(float x,Memory& m) const {return bank.process(x,m);}
    double magnitude(std::complex<double> z) const {return std::abs(bank.response(z));}
};