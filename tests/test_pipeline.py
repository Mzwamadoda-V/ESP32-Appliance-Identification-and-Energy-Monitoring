"""Exercise the actual processWindow implementation with generated ADC inputs.
Host clocks/publish/mutex are mocked; target drivers and physical NVS are not tested.
"""
from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[1];source=root/'firmware/EnergyMonitor'
body=(source/'EnergyMonitor.ino').read_text(encoding='utf-8').split('void processWindow(Reading& r) {',1)[1].split('\nvoid acquisition(',1)[0]
prefix=r'''
#include <cstdio>
#include <cstring>
#include <cassert>
#include <iostream>
#include "config.h"
#include "reading.h"
#include "real_learning.h"
#include "raw_policy.h"
#include "current_signature.h"
#include "energy_math.h"
uint32_t nowMs=1000,gaps=0,storedGaps=0;
uint32_t millis(){return nowMs;}uint32_t micros(){return nowMs*1000;}uint32_t gapCount(){return gaps;}
struct LearningGuard{};
static RealLearning realLearning;static RawPolicy rawPolicy;
float rawTrainingCurrent=0;bool prefsReady=false,checkpointOK=true;
uint16_t rawV[WINDOW_N],rawI[WINDOW_N];float v[WINDOW_N],i[WINDOW_N],re[WINDOW_N],im[WINDOW_N];
Reading published;void publish(const Reading& r){published=r;}
void processWindow(Reading& r) {
'''
suffix=r'''
uint32_t noiseSeed=123;
float noise(){noiseSeed=1664525*noiseSeed+1013904223;return (float((noiseSeed>>16)&65535)/65535-.5f)*2;}
void window(Reading& r,float amplitude,float phase=.02f,float h3=.01f,bool bad=false){
 for(int k=0;k<WINDOW_N;k++){
  float t=6.28318530718f*50*k/SAMPLE_HZ;
  rawV[k]=0; // voltage path deliberately unusable throughout this test
  rawI[k]=uint16_t(900+amplitude*(std::sin(t-phase)+h3*std::sin(3*t))+noise());
 }
 if(bad)rawI[5]=0;
 nowMs+=160;processWindow(r);
}
int main(){
 Reading r;
 for(int k=0;k<5;k++)window(r,0);
 assert(r.signalValid&&!r.learningEligible&&!r.identificationValid);
 assert(std::string(r.label)=="NEED BASELINE");
 rawPolicy.begin(nowMs);
 for(int k=0;k<100&&!rawPolicy.baselineReady;k++)window(r,0);
 assert(rawPolicy.baselineReady);
 for(int k=0;k<5;k++)window(r,400);
 assert(r.learningEligible&&!r.identificationValid&&r.score==0); // training before a model exists
 auto teach=[&](int label,float amplitude,float phase,float h3){
  for(int k=0;k<5;k++)window(r,amplitude,phase,h3);
  assert(rawPolicy.learningReady(r.signalValid,r.stable,r.currentRawRms));
  assert(r.learningEligible);rawTrainingCurrent=r.currentRawRms;assert(realLearning.learn(label,nowMs));
  int old=realLearning.model.count(label);
  for(int k=0;k<220&&realLearning.busy;k++)window(r,amplitude,phase,h3);
  assert(!realLearning.busy&&realLearning.pendingSave&&realLearning.model.count(label)==old+24);
  realLearning.pendingSave=false;realLearning.saved=true; // mock successful flash write
 };
 teach(0,400,.02f,.01f);
 for(int k=0;k<8;k++)window(r,404,.03f,.012f);
 assert(r.identificationValid&&std::string(r.label)=="IRON"); // one taught label is sufficient
 auto data=realLearning.serialize("current-test");RealLearning restored;
 assert(restored.restore(data.data(),data.size(),"current-test"));
 assert(restored.model.predict(r.m.features,1).label==0);
 assert(!restored.restore(data.data(),data.size(),"raw-v3/old-model"));
 teach(1,200,.03f,.015f);teach(2,50,.8f,.2f);
 for(int label=0;label<3;label++){
  float amplitude=label==0?404:label==1?202:50.5f,phase=label==2?.81f:.025f,h3=label==2?.205f:.012f;
  for(int k=0;k<8;k++)window(r,amplitude,phase,h3);
  assert(r.identificationValid&&std::string(r.label)==learnedClassName(label)&&r.score>0);
  int count=realLearning.model.count(label);
  window(r,amplitude,phase,h3,true);assert(!r.identificationValid&&!r.learningEligible&&r.score==0);
  assert(realLearning.model.count(label)==count); // no self-training
 }
 for(int k=0;k<8;k++)window(r,50,.8f,.2f);
 gaps++;window(r,50,.8f,.2f);assert(!r.identificationValid&&!r.learningEligible&&r.score==0);
 for(int k=0;k<10;k++)window(r,15,.1f,.01f);
 assert(r.learningEligible&&!r.identificationValid&&std::string(r.label)=="UNKNOWN");
 rawTrainingCurrent=r.currentRawRms;assert(realLearning.learn(0,nowMs));
 for(int frame=0;frame<20;frame++){
  for(int k=0;k<WINDOW_N;k++){rawV[k]=0;rawI[k]=uint16_t(900+300*noise());}
  nowMs+=160;processWindow(r);
 }
 assert(!r.learningEligible&&!r.identificationValid&&realLearning.captured==0);
 assert(std::string(r.label)=="NOISY CURRENT");
 assert(r.kwh==0&&r.seconds==0); // no raw-mode energy accumulation
 std::cout<<"PASS: actual processWindow: voltage absent, baseline, single-label recognition, persistence/tag isolation, three labels, new variations, clipping/gaps rejected, unknown load rejected, broadband noise capture blocked, no self-training or energy accumulation\n";
}
'''
out=Path(sys.argv[1]).resolve();out.parent.mkdir(parents=True,exist_ok=True);out.with_suffix('.cpp').write_text(prefix+body+suffix,encoding='utf-8')
subprocess.run(['g++','-std=c++17','-O2','-I',str(source),str(out.with_suffix('.cpp')),'-o',str(out)],check=True)
subprocess.run([str(out)],check=True)
