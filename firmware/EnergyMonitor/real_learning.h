#pragma once
#include <vector>
#include <string>
#include <cstring>
#include "online_model.h"
// Only explicitly labelled, eligible physical windows enter this model.
class RealLearning {
 float pending[24][FEATURE_COUNT]={};
 uint32_t started=0,lastAt=0,lastSeq=0;
 bool haveFrame=false;
public:
 OnlineSignatureModel model;
 static constexpr int TARGET=24;
 static constexpr size_t MAX_BLOB=22+128+LEARN_CLASSES*LEARN_CAPACITY*FEATURE_COUNT*4;
 bool busy=false,saved=false,pendingSave=false;
 int selected=0,captured=0;
 uint32_t revision=0;
 std::string status="Capture no-load baseline, then learn";
 bool learn(int label,uint32_t now){
  if(busy||pendingSave||label<0||label>2)return false;
  selected=label;captured=0;started=now;haveFrame=false;busy=true;status="Waiting for stable sensor windows";return true;
 }
 void identify(){busy=false;captured=0;status="Identification mode";}
 void tick(uint32_t now){if(busy&&uint32_t(now-started)>=90000){identify();status="Learning timed out; incomplete run discarded";}}
 void clear(){identify();model.clear();saved=false;pendingSave=false;revision++;status="Training cleared";}
 bool observe(const float* f,bool eligible,uint32_t now,uint32_t seq){
  if(!busy)return false;
  tick(now);if(!busy)return false;
  if(!eligible){status="Waiting: need valid stable load above noise floor";return false;}
  for(int j=0;j<FEATURE_COUNT;j++)if(!std::isfinite(f[j]))return false;
  if(haveFrame&&(seq==lastSeq||uint32_t(now-lastAt)<1000))return false;
  lastSeq=seq;lastAt=now;haveFrame=true;
  for(int j=0;j<FEATURE_COUNT;j++)pending[captured][j]=f[j];captured++;
  status="Capturing sensor signatures";
  if(captured<TARGET)return false;
  for(int k=0;k<TARGET;k++)model.add(selected,pending[k]);
  busy=false;saved=false;pendingSave=true;revision++;status="Run captured; saving training";return true;
 }
 static uint32_t checksum(const uint8_t* p,size_t n){uint32_t v=2166136261u;for(size_t i=0;i<n;i++){v^=p[i];v*=16777619u;}return v;}
 std::vector<uint8_t> serialize(const std::string& tag)const{
  if(tag.empty()||tag.size()>128)return {};
  std::vector<uint8_t> out;out.reserve(MAX_BLOB);
  auto u16=[&](uint16_t v){out.push_back(v&255);out.push_back(v>>8);};
  auto u32=[&](uint32_t v){for(int k=0;k<4;k++)out.push_back((v>>(8*k))&255);};
  u32(0x314c5253);u16(2);u16(FEATURE_COUNT);u16(tag.size());
  for(int c=0;c<LEARN_CLASSES;c++)u16(model.count(c));
  out.insert(out.end(),tag.begin(),tag.end());
  for(int c=0;c<LEARN_CLASSES;c++)for(int k=0;k<model.count(c);k++)for(int j=0;j<FEATURE_COUNT;j++){float f=model.chronologicalFeature(c,k,j);uint32_t b;memcpy(&b,&f,4);u32(b);}
  u32(checksum(out.data(),out.size()));return out;
 }
 bool restore(const uint8_t* p,size_t n,const std::string& tag){
  if(busy||!p||n<22||n>MAX_BLOB)return false;
  auto u16=[&](size_t at){return uint16_t(p[at])|(uint16_t(p[at+1])<<8);};
  auto u32=[&](size_t at){uint32_t v=0;for(int k=0;k<4;k++)v|=uint32_t(p[at+k])<<(8*k);return v;};
  if(u32(0)!=0x314c5253||u16(4)!=2||u16(6)!=FEATURE_COUNT||u32(n-4)!=checksum(p,n-4))return false;
  size_t length=u16(8);if(length==0||length>128||18+length+4>n)return false;
  if(std::string(reinterpret_cast<const char*>(p+18),length)!=tag)return false;
  int counts[LEARN_CLASSES],total=0;for(int c=0;c<LEARN_CLASSES;c++){counts[c]=u16(10+2*c);if(counts[c]>LEARN_CAPACITY)return false;total+=counts[c];}
  if(n!=22+length+size_t(total)*FEATURE_COUNT*4)return false;
  for(size_t at=18+length;at<n-4;at+=4){uint32_t b=u32(at);float f;memcpy(&f,&b,4);if(!std::isfinite(f))return false;}
  model.clear();size_t at=18+length;float f[FEATURE_COUNT];
  for(int c=0;c<LEARN_CLASSES;c++)for(int k=0;k<counts[c];k++){for(int j=0;j<FEATURE_COUNT;j++){uint32_t b=u32(at);memcpy(&f[j],&b,4);at+=4;}model.add(c,f);}
  saved=true;pendingSave=false;captured=0;revision++;status="Saved physical training restored";return true;
 }
};
