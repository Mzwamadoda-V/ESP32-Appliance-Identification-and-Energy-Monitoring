#pragma once
#include <vector>
#include <cstring>
#include "online_model.h"
#include "pot_signal.h"

class DemoLearning {
  PotSignature restoreInput={1500,2,.02};
  uint32_t noise=0x1d235b17;
  bool exampleJob=false;
  int completed=0,restoreSelected=0;
  float jitter(){noise=noise*1664525u+1013904223u;return float((noise>>8)&0xffff)/32767.5f-1;}
public:
  OnlineSignatureModel model;
  PotSignature input={1500,2,.02};
  int selected=0,remaining=0;
  bool busy=false,saved=false;
  static constexpr int EXAMPLE_WINDOWS=108;
  static constexpr size_t MAX_BLOB=20+LEARN_CLASSES*LEARN_CAPACITY*FEATURE_COUNT*4;
  static bool validInput(float w,float phase,float harmonic){return std::isfinite(w)&&std::isfinite(phase)&&std::isfinite(harmonic)&&w>=0&&w<=3000&&phase>=0&&phase<=70&&harmonic>=0&&harmonic<=.8f;}
  bool setInput(float w,float phase,float harmonic){if(busy||!validInput(w,phase,harmonic))return false;input={w,phase,harmonic};return true;}
  bool select(int label){if(busy||label<0||label>=LEARN_CLASSES)return false;selected=label;return true;}
  bool teach(int label){if(busy||input.watts<5||!select(label))return false;busy=true;exampleJob=false;remaining=20;completed=0;return true;}
  bool examples(){if(busy)return false;restoreInput=input;restoreSelected=selected;model.clear();saved=false;busy=true;exampleJob=true;remaining=EXAMPLE_WINDOWS;completed=0;return true;}
  void clear(){model.clear();busy=false;remaining=0;exampleJob=false;saved=false;}
  LearnedPrediction step(float* voltage,float* current,float* re,float* im,Metrics& metrics){
    const bool training=busy;
    if(exampleJob&&busy){
      static const PotSignature profiles[]={{1300,2,.02},{1500,2,.02},{1700,2,.02},{600,2,.02},{800,2,.02},{1000,2,.02},{80,40,.20},{120,45,.225},{160,50,.25}};
      const int profile=completed/12;selected=profile/3;input=profiles[profile];
      input.watts*=1+.015f*jitter();input.phaseDegrees+=.2f*jitter();input.h3+=.001f*jitter();
    }
    generatePotSignal(input,voltage,current);metrics=extract(voltage,current,POT_N,POT_FS,re,im);
    if(training){
      model.add(selected,metrics.features);saved=false;completed++;remaining--;
      if(remaining<=0){busy=false;if(exampleJob){input=restoreInput;selected=restoreSelected;}exampleJob=false;}
      LearnedPrediction result;result.status="TRAINING";return result;
    }
    if(input.watts<5){LearnedPrediction result;result.status="IDLE";return result;}
    if(model.readyClasses()<2){LearnedPrediction result;result.status="UNTRAINED";return result;}
    return model.predict(metrics.features);
  }
  static uint32_t checksum(const uint8_t* data,size_t length){uint32_t value=2166136261u;for(size_t i=0;i<length;i++){value^=data[i];value*=16777619u;}return value;}
  std::vector<uint8_t> serialize()const{
    std::vector<uint8_t> out;out.reserve(MAX_BLOB);
    auto u16=[&](uint16_t x){out.push_back(x&255);out.push_back(x>>8);};
    auto u32=[&](uint32_t x){for(int k=0;k<4;k++)out.push_back((x>>(8*k))&255);};
    u32(0x31444d53u);u16(2);u16(FEATURE_COUNT); // Synthetic Demo Model, chronological format 2.
    for(int c=0;c<LEARN_CLASSES;c++)u16(model.count(c));
    for(int c=0;c<LEARN_CLASSES;c++)for(int n=0;n<model.count(c);n++)for(int j=0;j<FEATURE_COUNT;j++){float f=model.chronologicalFeature(c,n,j);uint32_t bits;static_assert(sizeof(float)==4);memcpy(&bits,&f,4);u32(bits);}
    uint32_t sum=checksum(out.data(),out.size());u32(sum);return out;
  }
  bool restore(const uint8_t* data,size_t size){
    if(busy||!data||size<20||size>MAX_BLOB)return false;
    auto u16=[&](size_t p){return uint16_t(data[p])|(uint16_t(data[p+1])<<8);};
    auto u32=[&](size_t p){uint32_t x=0;for(int k=0;k<4;k++)x|=uint32_t(data[p+k])<<(8*k);return x;};
    if(u32(0)!=0x31444d53u||u16(4)!=2||u16(6)!=FEATURE_COUNT||u32(size-4)!=checksum(data,size-4))return false;
    int counts[LEARN_CLASSES],total=0;
    for(int c=0;c<LEARN_CLASSES;c++){counts[c]=u16(8+2*c);if(counts[c]>LEARN_CAPACITY)return false;total+=counts[c];}
    if(size!=size_t(20+total*FEATURE_COUNT*4))return false;
    // Validate before changing the active model; no large stack copy is needed.
    for(size_t p=16;p<size-4;p+=4){uint32_t bits=u32(p);float f;memcpy(&f,&bits,4);if(!std::isfinite(f))return false;}
    model.clear();size_t at=16;float features[FEATURE_COUNT];
    for(int c=0;c<LEARN_CLASSES;c++)for(int n=0;n<counts[c];n++){
      for(int j=0;j<FEATURE_COUNT;j++){uint32_t bits=u32(at);memcpy(&features[j],&bits,4);at+=4;}model.add(c,features);
    }
    saved=true;return true;
  }
};
