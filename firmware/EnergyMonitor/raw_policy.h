#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include "energy_dsp.h"

// Raw units only. This policy establishes repeatability, not electrical safety
// or physical-unit calibration. Baseline is deliberately required each boot.
class RawPolicy {
public:
 bool baselineReady=false, capturing=false;
 int captured=0;
 float noise=0;
 uint32_t started=0,lastAt=0,lastSeq=0;
 static constexpr int TARGET=12;
 static bool signalOK(bool rail,float,float irms,float){
  return !rail && std::isfinite(irms) && irms>=0;
 }
 void begin(uint32_t now){capturing=true;baselineReady=false;captured=0;noise=0;started=now;}
 void restartCapture(){if(capturing){captured=0;noise=0;}} // preserve original timeout across acquisition gaps
 void cancel(){capturing=false;}
 bool tick(uint32_t now){if(capturing&&uint32_t(now-started)>=30000){capturing=false;return true;}return false;}
 bool observe(bool signal,float current,uint32_t now,uint32_t seq){
  if(tick(now)||!capturing||!signal||!std::isfinite(current)||current<0)return false;
  if(captured&&(seq==lastSeq||uint32_t(now-lastAt)<1000))return false;
  noise=std::max(noise,current);lastAt=now;lastSeq=seq;captured++;
  if(captured<TARGET)return false;
  capturing=false;baselineReady=true;return true;
 }
 float threshold()const{return std::max(8.f,std::max(noise*3,noise+5));}
 bool loadOK(float rms)const{return baselineReady&&!capturing&&std::isfinite(rms)&&rms>threshold();}
 bool learningReady(bool signal,bool stable,float rms)const{return signal&&stable&&loadOK(rms);}
 static bool sameRun(float current,float start){return std::isfinite(current)&&std::isfinite(start)&&start>0&&std::fabs(current-start)<=std::max(2.f,start*.25f);}
 static void features(const Metrics& raw,float* out){
  // Map log amplitudes into the model's fixed scales. These are not watts or
  // amperes. Relative amplitude and shape remain tied to the same hardware.
  out[0]=250.f*std::log2(std::max(raw.irms,1e-6f)/std::max(raw.vrms,1e-6f));
  out[1]=std::log2(std::max(raw.irms,1e-6f));
  out[2]=raw.pf;out[3]=raw.crest;out[4]=raw.h3;out[5]=raw.h5;
  out[6]=raw.h7;out[7]=raw.h9;out[8]=raw.area;
 }
};
