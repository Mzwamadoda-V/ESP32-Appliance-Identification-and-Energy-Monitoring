#pragma once
#include "energy_dsp.h"
// Uses the current FFT already computed by extract(). Voltage is excluded.
// Feature layout preserves the model's numerical scales; unused terms are zero.
struct CurrentSignature {
 static float features(float rms,float crest,const float* re,const float* im,
                       int n,float fs,float nominalHz,float* out){
  double total=0;for(int k=1;k<n/2;k++)total+=double(re[k])*re[k]+double(im[k])*im[k];
  float fundamental=band(re,im,n,fs,nominalHz);
  float fraction=total>1e-12?std::min(1.f,float(fundamental/total)):0;
  out[0]=750.f*std::log2(std::max(rms,1e-6f));
  out[1]=0;out[2]=0;out[3]=crest;
  for(int j=0;j<4;j++)out[j+4]=fundamental>1e-9f?sqrtf(band(re,im,n,fs,(3+2*j)*nominalHz)/fundamental):0;
  out[8]=0;return fraction;
 }
 static bool repeatable(float fraction){return std::isfinite(fraction)&&fraction>=.35f;}
};
