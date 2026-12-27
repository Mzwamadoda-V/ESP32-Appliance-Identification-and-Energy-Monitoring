#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "esp_random.h"
#include "esp_adc/adc_continuous.h"
#include "soc/soc_caps.h"
#include "config.h"
#include "energy_dsp.h"
#include "energy_math.h"
#include "reading.h"
#include "demo_learning.h"
#include "real_learning.h"
#include "raw_policy.h"
#include "current_signature.h"
RawPolicy rawPolicy;
float rawTrainingCurrent=0;
#include "oled.h"
#include "web_ui.h"
#if !CONFIG_IDF_TARGET_ESP32
#error This pin map and ADC result format require a classic ESP32, not S3/C3/S2.
#endif
static_assert(WINDOW_N==2048 && SAMPLE_HZ==12800,"Update DSP validation if changing sample settings");
static_assert(PHASE_SAMPLES>=-16 && PHASE_SAMPLES<=16,"Phase adjustment out of supported range");
static_assert(sizeof(AP_PASSWORD)-1>=8 && sizeof(AP_PASSWORD)-1<=63,"Wi-Fi password must contain 8-63 characters");
static_assert(sizeof(AP_NAME)-1<=32,"Wi-Fi network name is too long");
static_assert(VOLTAGE_GPIO==34 && CURRENT_GPIO==35 && VOLTAGE_ADC_CHANNEL==6 && CURRENT_ADC_CHANNEL==7,"Pin map requires classic ESP32 ADC1 GPIO34/35");
static_assert(TARIFF_R_PER_KWH>=0,"Tariff cannot be negative");
static_assert(VOLTS_PER_COUNT>0 && AMPS_PER_COUNT>0,"Calibration gains must be positive; correct CT direction physically");
WebServer server(80); Preferences prefs; Oled oled;
bool wifiTxPowerOK=false;
adc_continuous_handle_t adc=nullptr;
SemaphoreHandle_t lock;
portMUX_TYPE gapMux=portMUX_INITIALIZER_UNLOCKED;
volatile uint32_t overflows=0;
uint32_t storedGaps=0;
bool prefsReady=false,checkpointOK=true,oledPresent=false;
String calibrationId;
DemoLearning demoLearning;Preferences demoPrefs;bool demoStorageReady=false;
char demoCandidate[48]="";int demoConsistent=0;
RealLearning realLearning;Preferences realPrefs;bool realStorageReady=false;
SemaphoreHandle_t learningMutex;
struct LearningGuard {LearningGuard(){xSemaphoreTake(learningMutex,portMAX_DELAY);}~LearningGuard(){xSemaphoreGive(learningMutex);}};
bool physicalModelReady(){LearningGuard guard;return realLearning.model.readyClasses()>=1;}

char startupFault[96]="";
uint16_t rawV[WINDOW_N],rawI[WINDOW_N];
float v[WINDOW_N],i[WINDOW_N],re[WINDOW_N],im[WINDOW_N];
Reading latest;
uint32_t bootId=0;
bool IRAM_ATTR overflowCallback(adc_continuous_handle_t,const adc_continuous_evt_data_t*,void*) {
  portENTER_CRITICAL_ISR(&gapMux);
  overflows=overflows+1;
  portEXIT_CRITICAL_ISR(&gapMux);
  return false;
}
uint32_t gapCount() { portENTER_CRITICAL(&gapMux);uint32_t n=overflows;portEXIT_CRITICAL(&gapMux);return n; }
void markGap() { portENTER_CRITICAL(&gapMux);overflows=overflows+1;portEXIT_CRITICAL(&gapMux); }
Reading snapshot() { xSemaphoreTake(lock,portMAX_DELAY); Reading r=latest; xSemaphoreGive(lock); return r; }
void publish(const Reading& r) { xSemaphoreTake(lock,portMAX_DELAY); latest=r; xSemaphoreGive(lock); }
// I process 2,048 samples at a time. At 12.8 kHz, each window covers 160 ms.
void processWindow(Reading& r) {
  uint32_t began=micros();
  double mv=0,mi=0; bool rail=false;
  r.voltageRange={};r.currentRange={};
  r.vmin=r.imin=4095;r.vmax=r.imax=0;
  for(int k=0;k<WINDOW_N;k++) {
    mv+=rawV[k];mi+=rawI[k];
    r.vmin=std::min(r.vmin,rawV[k]);r.vmax=std::max(r.vmax,rawV[k]);
    r.imin=std::min(r.imin,rawI[k]);r.imax=std::max(r.imax,rawI[k]);
    r.voltageRange.add(rawV[k],ADC_LOW_GUARD,ADC_HIGH_GUARD);
    r.currentRange.add(rawI[k],ADC_LOW_GUARD,ADC_HIGH_GUARD);
  }
  rail=!r.voltageRange.ok()||!r.currentRange.ok();
  mv/=WINDOW_N;mi/=WINDOW_N;
  r.voltageRawMean=mv;r.currentRawMean=mi;
  double vv=0,ii=0;
  for(int k=0;k<WINDOW_N;k++) { double dv=rawV[k]-mv,di=rawI[k]-mi;vv+=dv*dv;ii+=di*di; }
  r.voltageRawRms=sqrt(vv/WINDOW_N);r.currentRawRms=sqrt(ii/WINDOW_N);
  for(int k=0;k<WINDOW_N;k++) {
    v[k]=(rawV[k]-mv)*(CALIBRATED?VOLTS_PER_COUNT:1.f);
    // I samples occur half a channel period after V. Correct this nominal skew
    // plus calibrated sensor phase. Clamp only the window's short edge region.
    float at=k-0.5f+PHASE_SAMPLES;
    at=std::max(0.f,std::min(float(WINDOW_N-1),at));
    int a=int(at),b=std::min(WINDOW_N-1,a+1);
    i[k]=((1-(at-a))*rawI[a]+(at-a)*rawI[b]-mi)*(CALIBRATED?AMPS_PER_COUNT:1.f);
  }
  float previous=r.m.watts;
  r.m=extract(v,i,WINDOW_N,SAMPLE_HZ,re,im);
  r.seq++;r.stamp=millis();r.gaps=storedGaps+gapCount();
  // Delivery rate is a wall-clock diagnostic, not a replacement ADC clock.
  static uint32_t deliveryAt=0,deliveryWindows=0;
  if(!deliveryAt)deliveryAt=r.stamp;
  else {
    deliveryWindows++;uint32_t elapsed=r.stamp-deliveryAt;
    if(elapsed>=1000){r.deliveredPairsHz=deliveryWindows*float(WINDOW_N)*1000.f/elapsed;deliveryWindows=0;deliveryAt=r.stamp;}
  }
  r.valid=CALIBRATED && !rail && r.m.hz>=45 && r.m.hz<=65 &&
    r.m.vrms>=MIN_VOLTAGE_V && r.m.vrms<=MAX_VOLTAGE_V && r.m.watts>=-5 &&
    std::isfinite(r.m.watts) && std::isfinite(r.m.irms);
  r.signalValid=RawPolicy::signalOK(!r.currentRange.ok(),r.voltageRawRms,r.currentRawRms,r.m.hz);
  static float previousRaw=0;static uint32_t previousGaps=0;
  bool gap=r.gaps!=previousGaps;previousGaps=r.gaps;
  r.event=CALIBRATED?fabsf(r.m.watts-previous)>EVENT_W:
      fabsf(r.currentRawRms-previousRaw)>std::max(2.f,previousRaw*.15f);
  previousRaw=r.currentRawRms;
  static int settled=0;
  bool usable=CALIBRATED?r.valid:r.signalValid;
  if(!usable || r.event || gap) settled=0;
  else if(settled<STABLE_WINDOWS) settled++;
  r.stable=usable && settled>=STABLE_WINDOWS;
  const char* state="UNKNOWN";r.score=0;bool matched=false,aboveNoise=false;
  {LearningGuard guard;
    if(!CALIBRATED){
      if(gap&&rawPolicy.capturing)rawPolicy.restartCapture();
      rawPolicy.observe(r.signalValid&&!gap,r.currentRawRms,millis(),r.seq);
      r.currentToneFraction=CurrentSignature::features(r.currentRawRms,r.m.crest,re,im,WINDOW_N,SAMPLE_HZ,RECOGNITION_HZ,r.m.features);
      r.m.h3=r.m.features[4];r.m.h5=r.m.features[5];r.m.h7=r.m.features[6];r.m.h9=r.m.features[7];
      r.m.thd_odd9=sqrtf(r.m.h3*r.m.h3+r.m.h5*r.m.h5+r.m.h7*r.m.h7+r.m.h9*r.m.h9);
    }
    bool above=CALIBRATED?r.m.irms>=MIN_CURRENT_A:rawPolicy.loadOK(r.currentRawRms);
    aboveNoise=above;
    bool toneOK=CurrentSignature::repeatable(r.currentToneFraction);
    bool eligible=usable&&r.stable&&above&&!gap&&toneOK;
    // Do not mix a heater's thermostat-off fan state into an active-heat run.
    if(!CALIBRATED&&realLearning.busy&&!RawPolicy::sameRun(r.currentRawRms,rawTrainingCurrent))eligible=false;
    r.learningEligible=eligible;r.identificationValid=false;
    realLearning.observe(r.m.features,eligible,millis(),r.seq);
    if(!usable)state="CHECK SIGNAL";
    else if(!CALIBRATED&&rawPolicy.capturing)state="BASELINE";
    else if(!CALIBRATED&&!rawPolicy.baselineReady)state="NEED BASELINE";
    else if(!above)state="LOW LOAD";
    else if(!toneOK)state="NOISY CURRENT";
    else if(!r.stable)state="SETTLING";
    else if(realLearning.busy){static const char* names[]={"LEARN IRON","LEARN HEATER","LEARN FAN"};state=names[realLearning.selected];}
    else if(realLearning.model.readyClasses()<1)state="UNTRAINED";
    else {auto result=realLearning.model.predict(r.m.features,1);state=result.status;if(result.label>=0){matched=true;r.score=std::max(0.f,1.f-result.distance/1.5f);}}
  }
  // Three consistent windows before publishing a class; events remain visible.
  static char candidate[48]="";static int count=0;
  if(strcmp(state,candidate)) { snprintf(candidate,sizeof(candidate),"%s",state);count=1; }
  else if(count<3) count++;
  if(count>=3 || !usable || !r.stable) snprintf(r.label,sizeof(r.label),"%s",state);
  else snprintf(r.label,sizeof(r.label),"TRANSITION");
  r.identificationValid=matched&&r.learningEligible&&count>=3;
  if(!r.identificationValid)r.score=0;
  if(!CALIBRATED) {
    if(!r.signalValid)snprintf(r.alert,sizeof(r.alert),"CURRENT INPUT RANGE: inspect clamp output and ADC connection");
    else if(!CurrentSignature::repeatable(r.currentToneFraction)&&aboveNoise)
      snprintf(r.alert,sizeof(r.alert),"CURRENT TOO NOISY: need a repeatable load above baseline");
    else snprintf(r.alert,sizeof(r.alert),"CURRENT SIGNATURE PROTOTYPE - voltage ignored; watts/energy unavailable");
  }
  else if(rail) snprintf(r.alert,sizeof(r.alert),"ADC RANGE - inspect sensor signals");
  else if(!r.valid) snprintf(r.alert,sizeof(r.alert),"INVALID SIGNAL - check voltage, frequency and CT direction");
  else if(r.m.watts>HIGH_POWER_W) snprintf(r.alert,sizeof(r.alert),"HIGH POWER - informational alert");
  else if(r.gaps) snprintf(r.alert,sizeof(r.alert),"DATA GAPS recorded - energy is incomplete");
  else {LearningGuard guard;snprintf(r.alert,sizeof(r.alert),"%s",realLearning.status.c_str());}
  addCapturedEnergy(r.m.watts,WINDOW_N/double(SAMPLE_HZ),r.valid,r.kwh,r.seconds);
  // Show only the first 20 ms, decimated to 3.2 kHz; visualization only.
  for(int k=0;k<64;k++) { r.wv[k]=v[k*4];r.wi[k]=i[k*4]; }
  r.processingUs=micros()-began;
  publish(r);
}
// I check for gaps in the incoming samples so that incomplete data does not affect appliance identification.
void acquisition(void*) {
  Reading r=snapshot(); alignas(4) uint8_t buf[1024];uint32_t bytes=0,seen=gapCount();
  int n=0; bool haveV=false;
  for(;;) {
    esp_err_t err=adc_continuous_read(adc,buf,sizeof(buf),&bytes,1000);
    if(err!=ESP_OK) markGap();
    if(seen!=gapCount()) {
      seen=gapCount(); n=0; haveV=false;
      adc_continuous_stop(adc);
      esp_err_t flushed=adc_continuous_flush_pool(adc), restarted=adc_continuous_start(adc);
      r.valid=false;r.signalValid=false;r.learningEligible=false;r.identificationValid=false;r.stable=false;r.score=0;r.event=false;r.gaps=storedGaps+seen;r.stamp=millis();
      snprintf(r.alert,sizeof(r.alert),"%s",flushed==ESP_OK&&restarted==ESP_OK?"DATA GAP - acquisition restarted":"ADC RESTART FAILED - inspect Serial Monitor");
      snprintf(r.label,sizeof(r.label),"INVALID");publish(r);
      if(flushed!=ESP_OK||restarted!=ESP_OK) {Serial.println(r.alert);vTaskDelay(pdMS_TO_TICKS(1000));}
      continue;
    }
    if(err!=ESP_OK) continue;
    for(uint32_t j=0;j+SOC_ADC_DIGI_RESULT_BYTES<=bytes;j+=SOC_ADC_DIGI_RESULT_BYTES) {
      const adc_digi_output_data_t* p=reinterpret_cast<adc_digi_output_data_t*>(buf+j);
      int channel=p->type1.channel, value=p->type1.data;
      if(channel==VOLTAGE_ADC_CHANNEL) {
        if(haveV) { markGap();break; }
        rawV[n]=value;haveV=true;
      } else if(channel==CURRENT_ADC_CHANNEL) {
        if(!haveV) continue; // initial partial pair
        rawI[n]=value;haveV=false;
        if(++n==WINDOW_N) {
          if(seen==gapCount()) processWindow(r);
          n=0;
        }
      } else { markGap();break; }
    }
  }
}
bool adcOK(esp_err_t err,const char* operation) {
  if(err==ESP_OK)return true;
  snprintf(startupFault,sizeof(startupFault),"ADC %s: %s",operation,esp_err_to_name(err));
  Serial.println(startupFault);return false;
}
bool startADC() {
  adc_continuous_handle_cfg_t h={};h.max_store_buf_size=16384;h.conv_frame_size=1024;
  if(!adcOK(adc_continuous_new_handle(&h,&adc),"allocation"))return false;
  adc_digi_pattern_config_t pattern[2]={};
  for(int k=0;k<2;k++) { pattern[k].atten=ADC_ATTEN_DB_12;pattern[k].channel=k?CURRENT_ADC_CHANNEL:VOLTAGE_ADC_CHANNEL;
    pattern[k].unit=ADC_UNIT_1;pattern[k].bit_width=12; }
  adc_continuous_config_t c={};c.sample_freq_hz=2*SAMPLE_HZ;c.conv_mode=ADC_CONV_SINGLE_UNIT_1;
  c.format=ADC_DIGI_OUTPUT_FORMAT_TYPE1;c.pattern_num=2;c.adc_pattern=pattern;
  if(!adcOK(adc_continuous_config(adc,&c),"configuration"))return false;
  adc_continuous_evt_cbs_t callbacks={};callbacks.on_pool_ovf=overflowCallback;
  if(!adcOK(adc_continuous_register_event_callbacks(adc,&callbacks,nullptr),"callbacks"))return false;
  if(!adcOK(adc_continuous_start(adc),"start"))return false;
  if(xTaskCreatePinnedToCore(acquisition,"sampling",8192,nullptr,3,nullptr,1)!=pdPASS) {
    adc_continuous_stop(adc);snprintf(startupFault,sizeof(startupFault),"ADC task allocation failed");return false;
  }
  return true;
}
void invalidateDemo(const char* state) {
  demoCandidate[0]=0;demoConsistent=0;
  Reading r=snapshot();snprintf(r.label,sizeof(r.label),"%s",state);r.score=0;publish(r);
}
void restoreDemoTraining() {
  if(!DEMO_MODE)return;
  demoStorageReady=demoPrefs.begin("demo-ml",false);
  if(!demoStorageReady)return;
  size_t size=demoPrefs.getBytesLength("dataset");
  if(size>=20&&size<=DemoLearning::MAX_BLOB){
    std::vector<uint8_t> bytes(size);
    if(demoPrefs.getBytes("dataset",bytes.data(),size)==size)demoLearning.restore(bytes.data(),size);
  }
}
bool strictFloat(const String& text,float& value) {
  char* end=nullptr;value=strtof(text.c_str(),&end);
  return text.length()&&end!=text.c_str()&&!*end&&std::isfinite(value);
}
bool strictLabel(const String& text,int& value) {
  char* end=nullptr;long n=strtol(text.c_str(),&end,10);
  if(!text.length()||end==text.c_str()||*end||n<0||n>=LEARN_CLASSES)return false;
  value=int(n);return true;
}
// I save the labelled examples on the ESP32 so that the user does not have to train the system again after every restart.
bool savePhysicalTraining(){
  if(!realStorageReady)return false;
  std::vector<uint8_t> bytes;uint32_t revision;
  {LearningGuard guard;if(realLearning.busy)return false;bytes=realLearning.serialize(calibrationId.c_str());revision=realLearning.revision;realLearning.pendingSave=false;}
  bool ok=!bytes.empty()&&realPrefs.putBytes("dataset",bytes.data(),bytes.size())==bytes.size();
  {LearningGuard guard;if(revision==realLearning.revision){realLearning.saved=ok;realLearning.status=ok?"Training saved on ESP32":"SAVE FAILED: press Save training to retry";}}
  return ok;
}
void restorePhysicalTraining(){
  realStorageReady=realPrefs.begin("current-ml-v1",false);
  if(!realStorageReady){realLearning.status="Training storage unavailable";return;}
  size_t size=realPrefs.getBytesLength("dataset");
  if(size){
    if(size>RealLearning::MAX_BLOB){realLearning.status="Stored training invalid; clear and relearn";return;}
    std::vector<uint8_t> bytes(size);
    if(realPrefs.getBytes("dataset",bytes.data(),size)!=size||!realLearning.restore(bytes.data(),size,calibrationId.c_str()))realLearning.status="Saved training incompatible or corrupt; relearn";
  }
}
bool physicalAction(const String& action,const String& labelText,String& message){
  if(DEMO_MODE){message="Select real sensor firmware";return false;}
  if(action=="save"){bool ok=savePhysicalTraining();message=ok?"Physical training saved":"Could not save training; wait for capture and check storage";return ok;}
  if(action=="learn"||action=="teach"){
    int label;if(!strictLabel(labelText,label)||label>2){message="Choose IRON HEATER or FAN";return false;}
    Reading r=snapshot();
    if(!r.learningEligible||!r.stable||millis()-r.stamp>DATA_STALE_MS){message="Need fresh valid stable signal and load above baseline; capture baseline first in raw mode";return false;}
    LearningGuard guard;
    // Recheck mutable baseline state, not only an earlier reading snapshot.
    if(!CALIBRATED&&!rawPolicy.learningReady(r.signalValid,r.stable,r.currentRawRms)){message="Capture a current no-load baseline before learning";return false;}
    if(rawPolicy.capturing||!realStorageReady||!realLearning.learn(label,millis())){message="Wait for learning or saving to finish; storage must be available";return false;}
    rawTrainingCurrent=r.currentRawRms;
    message="Learning 24 real windows then saving automatically";return true;
  }
  if(action=="baseline"){
    Reading r=snapshot();LearningGuard guard;
    if(CALIBRATED||!realStorageReady||!r.signalValid||millis()-r.stamp>DATA_STALE_MS||realLearning.busy||realLearning.pendingSave||rawPolicy.capturing){message=String("Baseline blocked: ")+r.alert+"; check signal diagnostics and learner/storage status";return false;}
    rawPolicy.begin(millis());message="Capturing 12 no-load windows; keep monitored appliances OFF";return true;
  }
  if(action=="identify"){LearningGuard guard;rawPolicy.cancel();realLearning.identify();message="Identification mode; unfinished run discarded";return true;}
  if(action=="clear"){
    LearningGuard guard;
    if(realStorageReady&&realPrefs.isKey("dataset")&&!realPrefs.remove("dataset")){message="Saved training could not be removed";return false;}
    realLearning.clear();message="Physical training cleared";return true;
  }
  message="Unsupported physical learner command";return false;
}
String physicalLearningJson(){
  LearningGuard guard;
  String s="{\"enabled\":true,\"scope\":\"physical_sensors\",\"method\":\"knn3\",\"ready\":";
  s+=realLearning.model.readyClasses()>=1?"true":"false";
  s+=",\"raw_mode\":";s+=CALIBRATED?"false":"true";
  s+=",\"baseline_ready\":";s+=rawPolicy.baselineReady?"true":"false";
  s+=",\"baseline_busy\":";s+=rawPolicy.capturing?"true":"false";
  s+=",\"baseline_remaining\":"+String(rawPolicy.capturing?RawPolicy::TARGET-rawPolicy.captured:0);
  s+=",\"noise_counts\":"+String(rawPolicy.noise,4)+",\"load_threshold_counts\":"+String(rawPolicy.threshold(),4);
  s+=",\"calibrated\":";s+=CALIBRATED?"true":"false";
  s+=",\"counts\":[";for(int c=0;c<LEARN_CLASSES;c++){if(c)s+=",";s+=String(realLearning.model.count(c));}
  s+="],\"busy\":";s+=realLearning.busy?"true":"false";
  s+=",\"remaining\":"+String(realLearning.busy?RealLearning::TARGET-realLearning.captured:0);
  s+=",\"selected\":"+String(realLearning.selected)+",\"saved\":";s+=realLearning.saved?"true":"false";
  s+=",\"saving\":";s+=realLearning.pendingSave?"true":"false";
  s+=",\"storage_ready\":";s+=realStorageReady?"true":"false";
  s+=",\"status\":\""+String(realLearning.status.c_str())+"\"}";return s;
}
void postPhysicalControl(){
 String message;bool ok=physicalAction(server.arg("action"),server.arg("label"),message);
 server.send(ok?200:400,"application/json",String("{\"ok\":")+(ok?"true":"false")+",\"message\":\""+message+"\"}");
}

bool demoAction(const String& action,const String& a,const String& b,const String& c,String& message) {
  if(!DEMO_MODE){message="Demo teaching is disabled for real sensor mode";return false;}
  if(action=="input") {
    float w,phase,harmonic;
    if(!strictFloat(a,w)||!strictFloat(b,phase)||!strictFloat(c,harmonic)||!demoLearning.setInput(w,phase,harmonic)){message="Wait for teaching to finish or use values within the slider ranges";return false;}
    invalidateDemo("IDENTIFYING");message="Synthetic input updated";return true;
  }
  if(action=="label"||action=="teach") {
    int label;
    if(!strictLabel(a,label)){message="Choose IRON HEATER FAN or OTHER";return false;}
    bool ok=action=="label"?demoLearning.select(label):demoLearning.teach(label);
    if(!ok){message="Wait for teaching to finish and use nonzero power";return false;}
    if(action=="teach")invalidateDemo("TRAINING");
    message=action=="teach"?"Teaching 20 synthetic windows":"Teaching label selected";return true;
  }
  if(action=="examples") {
    if(!demoLearning.examples()){message="Teaching is already running";return false;}
    invalidateDemo("TRAINING");message="Training 108 labelled synthetic example windows";return true;
  }
  if(action=="save") {
    if(demoLearning.busy||!demoStorageReady){message="Wait for teaching to finish; storage must be available";return false;}
    auto bytes=demoLearning.serialize();
    if(demoPrefs.putBytes("dataset",bytes.data(),bytes.size())!=bytes.size()){message="Training could not be saved; export CSV as a record";return false;}
    demoLearning.saved=true;message="Synthetic training saved on ESP32";return true;
  }
  if(action=="clear") {
    demoLearning.clear();invalidateDemo("UNTRAINED");
    if(demoStorageReady&&demoPrefs.isKey("dataset")&&!demoPrefs.remove("dataset")){message="RAM cleared but saved training could not be removed";return false;}
    message="Demo training cleared";return true;
  }
  if(action=="reset") {
    Reading r=snapshot();r.kwh=0;r.seconds=0;publish(r);message="Simulated energy reset";return true;
  }
  message="Unknown demo command";return false;
}
String learningJson() {
  if(!DEMO_MODE)return physicalLearningJson();
  String s="{\"enabled\":true,\"scope\":\"synthetic_demo\",\"method\":\"knn3\",\"ready\":";
  s+=demoLearning.model.readyClasses()>=2?"true":"false";
  s+=",\"counts\":[";
  for(int c=0;c<LEARN_CLASSES;c++){if(c)s+=",";s+=String(demoLearning.model.count(c));}
  s+="],\"selected\":"+String(demoLearning.selected)+",\"busy\":";
  s+=demoLearning.busy?"true":"false";
  s+=",\"remaining\":"+String(demoLearning.remaining)+",\"saved\":";
  s+=demoLearning.saved?"true":"false";
  s+=",\"storage_ready\":";s+=demoStorageReady?"true":"false";
  s+=",\"input\":{\"power\":"+String(demoLearning.input.watts,3)+",\"phase\":"+String(demoLearning.input.phaseDegrees,3)+",\"harmonic\":"+String(demoLearning.input.h3,5)+"}}";
  return s;
}
String demoTrainingCsv() {
  String out="source,label,power,current,pf,crest,h3,h5,h7,h9,area\n";out.reserve(32768);
  for(int c=0;c<LEARN_CLASSES;c++)for(int n=0;n<demoLearning.model.count(c);n++){
    out+="SYNTHETIC_ESP32_DEMO,";out+=learnedClassName(c);
    for(int j=0;j<FEATURE_COUNT;j++){out+=",";out+=String(demoLearning.model.feature(c,n,j),7);}out+="\n";
  }
  return out;
}
void postDemoControl() {
  String message;bool ok=demoAction(server.arg("action"),server.arg("a"),server.arg("b"),server.arg("c"),message);
  server.send(ok?200:400,"application/json",String("{\"ok\":")+(ok?"true":"false")+",\"message\":\""+message+"\"}");
}
void sendDemoAck(unsigned long id,bool ok,const String& message) {
  Serial.printf("{\"ack\":%lu,\"ok\":%s,\"message\":\"%s\"}\n",id,ok?"true":"false",message.c_str());
}
void emitTrainingRows(unsigned long id) {
  for(int c=0;c<LEARN_CLASSES;c++)for(int n=0;n<demoLearning.model.count(c);n++){
    String row="{\"export\":"+String(id)+",\"class\":"+String(c)+",\"features\":[";
    for(int j=0;j<FEATURE_COUNT;j++){if(j)row+=",";row+=String(demoLearning.model.feature(c,n,j),7);}
    row+="]}";Serial.println(row);
  }
}
void pollDemoCommands() {
  static char line[128];static size_t length=0;static bool discard=false;
  while(Serial.available()){
    char c=char(Serial.read());if(c=='\r')continue;
    if(c!='\n'){if(!discard){if(length<sizeof(line)-1)line[length++]=c;else{discard=true;length=0;}}continue;}
    if(discard){discard=false;length=0;continue;}line[length]=0;length=0;
    char* fields[7]={};int count=0;char* context=nullptr;
    for(char* token=strtok_r(line," \t",&context);token&&count<7;token=strtok_r(nullptr," \t",&context))fields[count++]=token;
    if(count<3||strcmp(fields[0],"CTRL"))continue;
    char* end=nullptr;unsigned long id=strtoul(fields[1],&end,10);if(*end||!id||id>2147483647UL)continue;
    String action=fields[2];action.toLowerCase();
    int expected=action=="input"?6:(action=="teach"||action=="label"||action=="learn")?4:3;
    if(count!=expected){sendDemoAck(id,false,"Wrong command parameters");continue;}
    if(action=="export"){
      if(!DEMO_MODE||demoLearning.busy){sendDemoAck(id,false,"Wait for demo teaching to finish");continue;}
      int total=0;for(int label=0;label<LEARN_CLASSES;label++)total+=demoLearning.model.count(label);
      emitTrainingRows(id);Serial.printf("{\"ack\":%lu,\"ok\":true,\"rows\":%d,\"message\":\"Synthetic training exported\"}\n",id,total);continue;
    }
    String message;bool ok=DEMO_MODE?demoAction(action,fields[3]?fields[3]:"",fields[4]?fields[4]:"",fields[5]?fields[5]:"",message):physicalAction(action,fields[3]?fields[3]:"",message);
    sendDemoAck(id,ok,message);
  }
}

String readingJson() {
  Reading r=snapshot();String s;s.reserve(4500);
  s="{\"demo\":";s+=DEMO_MODE?"true":"false";
  s+=",\"calibrated\":";s+=CALIBRATED?"true":"false";
  s+=",\"raw_learning\":";s+=(!DEMO_MODE&&!CALIBRATED)?"true":"false";
  s+=",\"recognition_mode\":\"current_only\",\"current_tone_fraction\":"+String(r.currentToneFraction,5)+",\"nominal_feature_hz\":"+String(RECOGNITION_HZ,1);
  s+=",\"signal_valid\":";s+=r.signalValid?"true":"false";
  s+=",\"learning_eligible\":";s+=r.learningEligible?"true":"false";
  s+=",\"identification_valid\":";s+=r.identificationValid?"true":"false";
  s+=",\"valid\":";s+=r.valid?"true":"false";
  s+=",\"stable\":";s+=r.stable?"true":"false";
  s+=",\"model_ready\":";s+=(DEMO_MODE?demoLearning.model.readyClasses()>=2:physicalModelReady())?"true":"false";
  s+=",\"calibration\":\""+calibrationId+"\"";
  s+=",\"storage_ok\":";s+=prefsReady&&checkpointOK?"true":"false";
  s+=",\"oled_present\":null,\"oled_interface\":\"SPI\",\"oled_initialized\":";s+=oledPresent?"true":"false";
  s+=",\"firmware\":\""+String(FIRMWARE_VERSION)+"\",\"heap_bytes\":"+String(ESP.getFreeHeap());
  s+=",\"wifi_tx_power_ok\":"+String(wifiTxPowerOK?"true":"false")+",\"wifi_tx_quarter_dbm\":"+String(int(WiFi.getTxPower()));
  s+=",\"boot\":"+String(bootId)+",\"seq\":"+String(r.seq);
  s+=",\"age_ms\":"+String(millis()-r.stamp)+",\"gaps\":"+String(r.gaps);
  s+=",\"label\":\""+String(r.label)+"\",\"alert\":\""+String(r.alert)+"\"";
  s+=",\"event\":";s+=r.event?"true":"false";
  s+=",\"score\":"+String(r.score,4);
  s+=",\"learning\":"+learningJson();
  s+=",\"identification_method\":\""+String(DEMO_MODE?"demo_knn":"physical_knn")+"\"";
  const char* keys[]={"voltage","current","power","va","pf","hz","crest","h3","h5","h7","h9","thd_odd9","area"};
  float values[]={r.m.vrms,r.m.irms,r.m.watts,r.m.va,r.m.pf,r.m.hz,r.m.crest,
    r.m.h3,r.m.h5,r.m.h7,r.m.h9,r.m.thd_odd9,r.m.area};
  for(int j=0;j<13;j++) s+=",\""+String(keys[j])+"\":"+((!DEMO_MODE&&!CALIBRATED&&j<5)?String("null"):String(values[j],6));
  s+=",\"kwh\":"+((!DEMO_MODE&&!CALIBRATED)?String("null"):String(r.kwh,8))+",\"cost\":"+((!DEMO_MODE&&!CALIBRATED)?String("null"):String(r.kwh*TARIFF_R_PER_KWH,4));
  s+=",\"tariff\":"+String(TARIFF_R_PER_KWH,4)+",\"measured_seconds\":"+String(r.seconds,2);
  s+=",\"v_raw_rms\":"+String(r.voltageRawRms,5)+",\"i_raw_rms\":"+String(r.currentRawRms,5);
  s+=",\"v_raw_mean\":"+String(r.voltageRawMean,3)+",\"i_raw_mean\":"+String(r.currentRawMean,3);
  s+=",\"vmin\":"+String(r.vmin)+",\"vmax\":"+String(r.vmax)+",\"imin\":"+String(r.imin)+",\"imax\":"+String(r.imax);
  s+=",\"voltage_gain\":"+String(VOLTS_PER_COUNT,8)+",\"current_gain\":"+String(AMPS_PER_COUNT,8);
  s+=",\"phase_samples\":"+String(PHASE_SAMPLES,4);
  s+=",\"frequency_ok\":";s+=(r.m.frequencyPeriodic&&r.m.hz>=45&&r.m.hz<=65)?"true":"false";
  s+=",\"frequency_periods\":"+String(r.m.frequencyPeriods)+",\"frequency_jitter\":"+String(r.m.frequencyJitter,5);
  s+=",\"expected_pairs_hz\":"+String(SAMPLE_HZ)+",\"delivered_pairs_hz\":"+String(r.deliveredPairsHz,2);
  s+=",\"adc_low_guard\":"+String(ADC_LOW_GUARD)+",\"adc_high_guard\":"+String(ADC_HIGH_GUARD);
  s+=",\"v_low_count\":"+String(r.voltageRange.low)+",\"v_high_count\":"+String(r.voltageRange.high);
  s+=",\"i_low_count\":"+String(r.currentRange.low)+",\"i_high_count\":"+String(r.currentRange.high);
  s+=",\"v_zero_count\":"+String(r.voltageRange.zero)+",\"v_full_count\":"+String(r.voltageRange.full);
  s+=",\"i_zero_count\":"+String(r.currentRange.zero)+",\"i_full_count\":"+String(r.currentRange.full);
  s+=",\"window_samples\":"+String(WINDOW_N);
  s+=",\"processing_us\":"+String(r.processingUs);
  s+=",\"features\":[";
  for(int j=0;j<FEATURE_COUNT;j++) { if(j)s+=",";s+=String(r.m.features[j],7); }s+="]";
  for(int ch=0;ch<2;ch++) {
    s+=ch?",\"wave_i\":[":",\"wave_v\":[";
    for(int k=0;k<64;k++) { if(k)s+=",";s+=String(ch?r.wi[k]:r.wv[k],3); }s+="]";
  }
  s+="}";return s;
}
void api() {
  server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",readingJson());
}
void demoStep() {
  static uint32_t last=0;uint32_t now=millis();if(now-last<160)return;
  double duration=last?std::min(2.0,(now-last)/1000.0):0;last=now;
  Reading r=snapshot();float previous=r.m.watts;
  auto prediction=demoLearning.step(v,i,re,im,r.m);
  r.seq++;r.stamp=millis();r.valid=false;r.event=fabsf(r.m.watts-previous)>EVENT_W;r.score=0;
  const char* state=prediction.status;
  if(prediction.label>=0){
    if(strcmp(demoCandidate,state)){snprintf(demoCandidate,sizeof(demoCandidate),"%s",state);demoConsistent=1;}
    else if(demoConsistent<3)demoConsistent++;
    if(demoConsistent<3)state="IDENTIFYING";
    else r.score=std::max(0.f,1-prediction.distance/1.5f);
  }else{demoCandidate[0]=0;demoConsistent=0;}
  snprintf(r.label,sizeof(r.label),"%s",state);
  r.stable=strcmp(state,"TRAINING")&&strcmp(state,"IDENTIFYING");
  snprintf(r.alert,sizeof(r.alert),"SIMULATION - learned synthetic signatures; real appliance accuracy untested");
  addCapturedEnergy(r.m.watts,duration,true,r.kwh,r.seconds);
  for(int k=0;k<64;k++){r.wv[k]=v[k*4];r.wi[k]=i[k*4];}
  publish(r);
}

void screen(const Reading& r) {
  oled.clear();char line[40];
  const bool fresh=millis()-r.stamp<=DATA_STALE_MS;
  const bool measurements=fresh && (DEMO_MODE || (CALIBRATED && r.valid));
  const bool energy=DEMO_MODE || (CALIBRATED && prefsReady && checkpointOK);
  const char* banner=DEMO_MODE?"DEMO VALUES":
    !fresh?"STALE DATA":!CALIBRATED?"UNCALIBRATED":!r.valid?"CHECK SIGNAL":
    r.m.watts>HIGH_POWER_W?"HIGH POWER":
    !prefsReady||!checkpointOK?"STORAGE ERROR":r.gaps?"DATA GAPS":"ENERGY MONITOR";
  oled.text(0,0,banner,1);
  // Original three-page dashboard, rotating every four seconds.
  int page=(millis()/4000)%3;
  if(page==0) {
    if(measurements)snprintf(line,sizeof(line),"%.0F W",r.m.watts);
    else snprintf(line,sizeof(line),"-- W");
    oled.text(0,12,line,3);
    oled.text(0,32,r.label,2);
    if(measurements)snprintf(line,sizeof(line),"%.1FV %.2FA",r.m.vrms,r.m.irms);
    else snprintf(line,sizeof(line),"--V --A");
    oled.text(0,48,line,2);
  } else if(page==1) {
    if(energy)snprintf(line,sizeof(line),"%.4F KWH",r.kwh);
    else snprintf(line,sizeof(line),"-- KWH");
    oled.text(0,14,line,2);
    if(energy)snprintf(line,sizeof(line),"R %.2F",r.kwh*TARIFF_R_PER_KWH);
    else snprintf(line,sizeof(line),"R --");
    oled.text(0,32,line,2);
    if(measurements)snprintf(line,sizeof(line),"PF %.2F %.1FHZ",r.m.pf,r.m.hz);
    else snprintf(line,sizeof(line),"PF -- --HZ");
    oled.text(0,50,line,1);
  } else {
    oled.text(0,14,"PHONE WI-FI",2);oled.text(0,30,AP_NAME,1);
    oled.text(0,42,"192.168.4.1",2);
    oled.text(0,57,measurements?"VALID SAMPLE":"CHECK DASHBOARD ALERTS",1);
  }
  oledPresent=oled.show();
}
void restoreEnergy() {
  if(DEMO_MODE||!CALIBRATED)return;
  prefsReady=prefs.begin("vezile-v2-real",false);
  if(!prefsReady) { checkpointOK=false;Serial.println("Energy persistence unavailable");return; }
  EnergyCheckpoint saved;
  size_t length=prefs.getBytesLength("checkpoint");
  if(length==0)return;
  if(length==sizeof(saved) && prefs.getBytes("checkpoint",&saved,sizeof(saved))==sizeof(saved) && saved.valid()) {
    latest.kwh=saved.kwh;latest.seconds=saved.seconds;latest.gaps=saved.gaps;storedGaps=saved.gaps;
  } else { checkpointOK=false;Serial.println("Stored checkpoint invalid; cumulative totals could not be restored"); }
}
void saveEnergy(const Reading& r) {
  if(DEMO_MODE||!CALIBRATED||!prefsReady)return;
  EnergyCheckpoint saved;saved.kwh=r.kwh;saved.seconds=r.seconds;saved.gaps=r.gaps;
  checkpointOK=prefs.putBytes("checkpoint",&saved,sizeof(saved))==sizeof(saved);
  if(!checkpointOK)Serial.println("Energy checkpoint write failed");
}
// I use the ESP32 as a Wi-Fi access point so the user can open the dashboard without an internet connection.
void setup() {
  Serial.begin(115200);lock=xSemaphoreCreateMutex();learningMutex=xSemaphoreCreateMutex();if(!lock||!learningMutex)abort();
  calibrationId=String(VOLTS_PER_COUNT,8)+"/"+String(AMPS_PER_COUNT,8)+"/"+String(PHASE_SAMPLES,4)+"/"+String(SAMPLE_HZ)+"/"+String(WINDOW_N);
  if(!CALIBRATED)calibrationId=String("current-v1/")+String(RECOGNITION_HZ,1)+"/"+String(PHASE_SAMPLES,4)+"/"+String(SAMPLE_HZ)+"/"+String(WINDOW_N);
  bootId=esp_random();oledPresent=oled.begin();
  restoreEnergy();restoreDemoTraining();if(!DEMO_MODE)restorePhysicalTraining();
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0));
  if(!WiFi.softAP(AP_NAME,AP_PASSWORD)) { Serial.println("Wi-Fi AP startup failed");abort(); }
  // Bench A/B tests found substantially less input noise at 2 dBm.
  // This reduces interference; it does not certify the analogue signal.
  wifiTxPowerOK=WiFi.setTxPower(WIFI_POWER_2dBm) && WiFi.getTxPower()==WIFI_POWER_2dBm;
  if(!wifiTxPowerOK)Serial.println("WARNING: low Wi-Fi TX power not applied; inspect noise before learning");
  server.on("/",HTTP_GET,[](){server.send_P(200,"text/html",WEB_UI);});
  server.on("/api",HTTP_GET,api);
  server.on("/demo/control",HTTP_POST,postDemoControl);
  server.on("/learn/control",HTTP_POST,postPhysicalControl);
  server.on("/demo/training.csv",HTTP_GET,[](){
    if(!DEMO_MODE||demoLearning.busy){server.send(409,"text/plain","Wait for demo teaching to finish");return;}
    server.sendHeader("Content-Disposition","attachment; filename=synthetic-esp32-training.csv");
    server.send(200,"text/csv",demoTrainingCsv());
  });
  server.begin();
  if(!DEMO_MODE && !startADC()) {
    latest.stamp=millis();snprintf(latest.label,sizeof(latest.label),"ADC ERROR");
    snprintf(latest.alert,sizeof(latest.alert),"%s",startupFault);
  }
  Serial.printf("Firmware %s | demo=%d calibrated=%d model=%d | OLED_SPI_TX_READY=%d (visual check required)\n",FIRMWARE_VERSION,DEMO_MODE,CALIBRATED,DEMO_MODE?demoLearning.model.readyClasses()>=2:physicalModelReady(),oledPresent);
  Serial.println("SSD1306 SPI test: D0=18 D1=23 RES=16 DC=17 CS=27; no display readback");
  Serial.println("Join configured Wi-Fi AP, then open http://192.168.4.1");
}
void loop() {
  pollDemoCommands();
  if(DEMO_MODE)demoStep();
  server.handleClient();
  if(!DEMO_MODE){bool pending;{LearningGuard guard;realLearning.tick(millis());rawPolicy.tick(millis());pending=realLearning.pendingSave;}if(pending)savePhysicalTraining();}
  static uint32_t displayAt=0,saveAt=0;
  if(millis()-displayAt>=OLED_PERIOD_MS) { displayAt=millis();if(oledPresent)screen(snapshot()); }
  if(millis()-saveAt>=CHECKPOINT_MS) {
    saveAt=millis();Reading r=snapshot();
    // At most 60 seconds of acquired energy lost on abrupt power failure.
    // Flash writes can disturb ADC; the overflow callback exposes any lost data.
    saveEnergy(r);
  }
  static uint32_t telemetryAt=0;
  if(SERIAL_TELEMETRY_ENABLED && millis()-telemetryAt>=SERIAL_TELEMETRY_MS) {
    telemetryAt=millis();Serial.println(readingJson());
  }
  delay(2);
}
