#pragma once
#include <cmath>
#include "energy_dsp.h"
constexpr int POT_N=2048,POT_FS=12800;
struct PotSignature {float watts=0,phaseDegrees=0,h3=0;};
inline void generatePotSignal(const PotSignature& p,float* v,float* i){
 const float phase=p.phaseDegrees*.01745329252f;
 const float fundamentalRms=p.watts/(230.0f*cosf(phase));
 for(int k=0;k<POT_N;k++){
  float a=6.28318530718f*50*k/POT_FS;
  v[k]=325.269119f*sinf(a);
  i[k]=1.41421356237f*fundamentalRms*(sinf(a-phase)+p.h3*sinf(3*a)+p.h3*.5f*sinf(5*a)+p.h3*.25f*sinf(7*a)+p.h3*.125f*sinf(9*a));
 }
}
