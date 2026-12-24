#include "lesson.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>
#include <numeric>

namespace practice {
using namespace std;
namespace {
const int N=SIMILARITY_FFT_SIZE;
const double pi=3.141592653589793;
typedef array<double,SIMILARITY_FEATURES> Frame;

// Pre-emphasized 25 ms Hamming windows, sampled every 20 ms.
// Omit the energy coefficient and center across the active frames.
vector<Frame> features(const Audio& x) {
    array<double,SIMILARITY_WINDOW_SAMPLES> win = {};
    array<double,N/2> mel = {};
    for(int j=0;j<SIMILARITY_WINDOW_SAMPLES;j++)
        win[j]=HAMMING_BASE-HAMMING_WAVE*cos(2*pi*j/(SIMILARITY_WINDOW_SAMPLES-1));
    for(int k=0;k<N/2;k++)
        mel[k]=(SIMILARITY_BANDS+1)*log((MEL_BASE_HZ+k*double(AUDIO_SAMPLES_PER_SECOND)/N)/(MEL_BASE_HZ+MEL_LOWEST_HZ))/
            log((MEL_BASE_HZ+MEL_HIGHEST_HZ)/(MEL_BASE_HZ+MEL_LOWEST_HZ));
    vector<double> power;
    for(size_t i=0;i+SIMILARITY_WINDOW_SAMPLES<=x.size();i+=SIMILARITY_STEP_SAMPLES)
        power.push_back(inner_product(x.begin()+i,x.begin()+i+SIMILARITY_WINDOW_SAMPLES,x.begin()+i,0.));
    if(power.empty()) return vector<Frame>();
    double threshold=max(ACTIVE_MIN_POWER,ACTIVE_POWER_PART * *max_element(power.begin(),power.end()));
    vector<Frame> out;
    Frame mean = {};
    for(size_t t=0;t<power.size();++t) {
        if(power[t]<threshold) continue;
        array<complex<double>,N> f = {};
        for(int j=0;j<SIMILARITY_WINDOW_SAMPLES;++j) {
            size_t k=t*SIMILARITY_STEP_SAMPLES+j;
            f[j]=win[j]*(x[k]-(k?PRE_EMPHASIS*x[k-1]:0));
        }
        for(int i=1,j=0;i<N;++i) {
            int b=N/2;
            for(;j&b;b>>=1) j^=b;
            j^=b;
            if(i<j) swap(f[i],f[j]);
        }
        for(int n=2;n<=N;n*=2) {
            auto step=polar(1.,-2*pi/n);
            for(int i=0;i<N;i+=n) {
                complex<double> w=1;
                for(int j=i;j<i+n/2;j++,w*=step) {
                    auto v=w*f[j+n/2];
                    f[j+n/2]=f[j]-v;
                    f[j]+=v;
                }
            }
        }
        array<double,SIMILARITY_BANDS> energy = {};
        for(int k=1;k<N/2;k++) {
            double band=mel[k];
            if(band<=0 || band>=SIMILARITY_BANDS+1) continue;
            int b=int(band);
            if(b>0) energy[b-1]+=norm(f[k])*(1-band+b);
            if(b<SIMILARITY_BANDS) energy[b]+=norm(f[k])*(band-b);
        }
        Frame v = {};
        for(int b=0;b<SIMILARITY_BANDS;b++) {
            double e=log(max(MIN_BAND_ENERGY,energy[b]));
            for(int d=0;d<SIMILARITY_FEATURES;d++) v[d]+=cos(pi*(d+1)*(b+.5)/SIMILARITY_BANDS)*e;
        }
        for(int d=0;d<SIMILARITY_FEATURES;d++) mean[d]+=v[d];
        out.push_back(v);
    }
    for(size_t i=0;i<out.size();++i) {
        Frame& v=out[i];
        for(int d=0;d<SIMILARITY_FEATURES;d++) v[d]-=mean[d]/out.size();
        double length=sqrt(inner_product(v.begin(),v.end(),v.begin(),0.));
        if(length>MIN_FEATURE_LENGTH) for(size_t j=0;j<v.size();++j) v[j]/=length;
    }
    return out;
}
}
int basicSimilarity(const Audio& a,const Audio& b) {
    auto x=features(a);
    auto y=features(b);
    int n=int(x.size()),m=int(y.size());
    if(min(n,m)<SIMILARITY_MIN_STEPS) return 0;
    const double inf=numeric_limits<double>::infinity();
    vector<double> prev(m+1,inf),row(m+1);
    prev[0]=0;
    for(int i=1;i<=n;++i) {
        fill(row.begin(),row.end(),inf);
        int center=i*m/n,r=max(m/4,2+m/n);
        for(int j=max(1,center-r);j<=min(m,center+r);++j) {
            double cost=1-inner_product(x[i-1].begin(),x[i-1].end(),y[j-1].begin(),0.);
            row[j]=min(prev[j-1]+2*cost,min(row[j-1],prev[j])+cost+STRETCH_COST);
        }
        prev.swap(row);
    }
    double coverage=min(1.,COVERAGE_FACTOR*min(n,m)/max(n,m));
    return int(rounded(SCORE_MAX*coverage*bounded(1-prev[m]/(n+m),0.,1.)));
}
}
