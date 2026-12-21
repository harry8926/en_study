#include "lesson.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>
#include <numeric>

namespace practice {
using namespace std;
namespace {
const int N=512;
const double pi=3.141592653589793;
typedef array<double,12> Frame;

// Pre-emphasized 25 ms Hamming windows, sampled every 20 ms.
// Omit the energy coefficient and center across the active frames.
vector<Frame> features(const Audio& x) {
    array<double,400> win = {};
    array<double,256> mel = {};
    for(int j=0;j<400;j++) win[j]=.54-.46*cos(2*pi*j/399);
    for(int k=0;k<256;k++) mel[k]=27*log((700.+k*16000./N)/800.)/log(7900./800.);
    vector<double> power;
    for(size_t i=0;i+400<=x.size();i+=320)
        power.push_back(inner_product(x.begin()+i,x.begin()+i+400,x.begin()+i,0.));
    if(power.empty()) return vector<Frame>();
    double threshold=max(.0004,.0005 * *max_element(power.begin(),power.end()));
    vector<Frame> out;
    Frame mean = {};
    for(size_t t=0;t<power.size();++t) {
        if(power[t]<threshold) continue;
        array<complex<double>,N> f = {};
        for(int j=0;j<400;++j) {
            size_t k=t*320+j;
            f[j]=win[j]*(x[k]-(k?.97*x[k-1]:0));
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
        array<double,26> energy = {};
        for(int k=1;k<256;k++) {
            double band=mel[k];
            if(band<=0 || band>=27) continue;
            int b=int(band);
            if(b>0) energy[b-1]+=norm(f[k])*(1-band+b);
            if(b<26) energy[b]+=norm(f[k])*(band-b);
        }
        Frame v = {};
        for(int b=0;b<26;b++) {
            double e=log(max(1e-12,energy[b]));
            for(int d=0;d<12;d++) v[d]+=cos(pi*(d+1)*(b+.5)/26)*e;
        }
        for(int d=0;d<12;d++) mean[d]+=v[d];
        out.push_back(v);
    }
    for(size_t i=0;i<out.size();++i) {
        Frame& v=out[i];
        for(int d=0;d<12;d++) v[d]-=mean[d]/out.size();
        double length=sqrt(inner_product(v.begin(),v.end(),v.begin(),0.));
        if(length>.0001) for(size_t j=0;j<v.size();++j) v[j]/=length;
    }
    return out;
}
}
int basicSimilarity(const Audio& a,const Audio& b) {
    auto x=features(a);
    auto y=features(b);
    int n=int(x.size()),m=int(y.size());
    if(min(n,m)<8) return 0;
    const double inf=numeric_limits<double>::infinity();
    vector<double> prev(m+1,inf),row(m+1);
    prev[0]=0;
    for(int i=1;i<=n;++i) {
        fill(row.begin(),row.end(),inf);
        int center=i*m/n,r=max(m/4,2+m/n);
        for(int j=max(1,center-r);j<=min(m,center+r);++j) {
            double cost=1-inner_product(x[i-1].begin(),x[i-1].end(),y[j-1].begin(),0.);
            row[j]=min(prev[j-1]+2*cost,min(row[j-1],prev[j])+cost+.06);
        }
        prev.swap(row);
    }
    double coverage=min(1.,1.5*min(n,m)/max(n,m));
    return int(rounded(100*coverage*bounded(1-prev[m]/(n+m),0.,1.)));
}
}
