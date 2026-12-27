#ifndef VEZILE_ENERGY_DSP_H
#define VEZILE_ENERGY_DSP_H
#include <cmath>
#include <algorithm>
#include "frequency.h"
constexpr int FEATURE_COUNT = 9;
struct Metrics {
  float vrms=0, irms=0, watts=0, va=0, pf=0, hz=0, crest=0;
  float h3=0, h5=0, h7=0, h9=0, thd_odd9=0, area=0;
  float frequencyJitter=0;int frequencyPeriods=0;bool frequencyPeriodic=false;
  float features[FEATURE_COUNT] = {};
};
// In-place radix-2 FFT, no heap allocation. n must be a power of two.
inline void fft(float* re, float* im, int n) {
  for (int j=0,i=1;i<n;i++) {
    int bit=n>>1; for (;j&bit;bit>>=1) j^=bit; j^=bit;
    if(i<j) { std::swap(re[i],re[j]); std::swap(im[i],im[j]); }
  }
  for(int len=2;len<=n;len<<=1) {
    float a=-6.28318530718f/len, cr=cosf(a), ci=sinf(a);
    for(int base=0;base<n;base+=len) {
      float wr=1,wi=0;
      for(int j=0;j<len/2;j++) {
        int x=base+j,y=x+len/2;
        float tr=wr*re[y]-wi*im[y], ti=wr*im[y]+wi*re[y];
        re[y]=re[x]-tr; im[y]=im[x]-ti; re[x]+=tr; im[x]+=ti;
        float next=wr*cr-wi*ci; wi=wr*ci+wi*cr; wr=next;
      }
    }
  }
}
inline float band(const float* re,const float* im,int n,float fs,float f) {
  int k=int(f*n/fs+0.5f); float p=0;
  for(int b=std::max(1,k-1);b<=std::min(n/2-1,k+1);b++)
    p+=re[b]*re[b]+im[b]*im[b];
  return p;
}
// v and i are signed, calibrated, time-aligned samples. scratch length = n.
inline Metrics extract(const float* v,const float* i,int n,float fs,float* re,float* im) {
  Metrics m; double vv=0,ii=0,vi=0; float peak=0,area=0;
  for(int k=0;k<n;k++) {
    vv+=v[k]*v[k]; ii+=i[k]*i[k]; vi+=v[k]*i[k];
    peak=std::max(peak,fabsf(i[k]));
    if(k) area+=v[k-1]*i[k]-v[k]*i[k-1];
  }
  m.vrms=sqrt(vv/n); m.irms=sqrt(ii/n); m.watts=vi/n;
  m.va=m.vrms*m.irms;
  m.pf=m.va>1e-6f ? std::max(-1.f,std::min(1.f,m.watts/m.va)):0;
  m.crest=m.irms>1e-6f?peak/m.irms:0;
  auto frequency=estimateFrequency(v,n,fs);
  m.hz=frequency.hz;m.frequencyJitter=frequency.periodJitter;
  m.frequencyPeriods=frequency.periods;m.frequencyPeriodic=frequency.periodic;
  for(int k=0;k<n;k++) {
    re[k]=i[k]*(0.5f-0.5f*cosf(6.28318530718f*k/(n-1))); im[k]=0;
  }
  fft(re,im,n);
  float f=m.hz>=45 && m.hz<=65?m.hz:50;
  float p1=band(re,im,n,fs,f);
  if(p1>1e-9f) {
    m.h3=sqrtf(band(re,im,n,fs,3*f)/p1);
    m.h5=sqrtf(band(re,im,n,fs,5*f)/p1);
    m.h7=sqrtf(band(re,im,n,fs,7*f)/p1);
    m.h9=sqrtf(band(re,im,n,fs,9*f)/p1);
  }
  m.thd_odd9=sqrtf(m.h3*m.h3+m.h5*m.h5+m.h7*m.h7+m.h9*m.h9);
  m.area=m.va>1e-6f && m.hz>0 ? area/(2*m.va*(n/fs)*m.hz):0;
  float ftr[]={m.watts,m.irms,m.pf,m.crest,m.h3,m.h5,m.h7,m.h9,m.area};
  for(int j=0;j<FEATURE_COUNT;j++) m.features[j]=ftr[j];
  return m;
}
#endif
