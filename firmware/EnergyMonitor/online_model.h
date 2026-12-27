#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
#include "energy_dsp.h"
// Supervised, in-memory, three-nearest-neighbour classifier. No preset model.
constexpr int LEARN_CLASSES=4,LEARN_CAPACITY=64,LEARN_MIN_SAMPLES=12;
inline const char* learnedClassName(int c){static const char* names[]={"IRON","HEATER","FAN","OTHER"};return c>=0&&c<LEARN_CLASSES?names[c]:"UNKNOWN";}
struct LearnedPrediction {int label=-1;float distance=0;const char* status="UNTRAINED";};
class OnlineSignatureModel {
 float examples[LEARN_CLASSES][LEARN_CAPACITY][FEATURE_COUNT]={};
 uint16_t sizes[LEARN_CLASSES]={},next[LEARN_CLASSES]={};
public:
 void clear(){for(int c=0;c<LEARN_CLASSES;c++)sizes[c]=next[c]=0;}
 int count(int c)const{return c>=0&&c<LEARN_CLASSES?sizes[c]:0;}
 float feature(int c,int n,int j)const{return examples[c][n][j];}
 // Persistence must retain insertion order so the oldest example is replaced
 // after a restart, just as it is during uninterrupted operation.
 float chronologicalFeature(int c,int n,int j)const{
  int at=sizes[c]==LEARN_CAPACITY?(next[c]+n)%LEARN_CAPACITY:n;
  return examples[c][at][j];
 }
 int readyClasses()const{int n=0;for(int c=0;c<LEARN_CLASSES;c++)n+=sizes[c]>=LEARN_MIN_SAMPLES;return n;}
 bool add(int label,const float* x){
  if(label<0||label>=LEARN_CLASSES)return false;
  for(int j=0;j<FEATURE_COUNT;j++)if(!std::isfinite(x[j]))return false;
  int at=next[label];for(int j=0;j<FEATURE_COUNT;j++)examples[label][at][j]=x[j];
  next[label]=(at+1)%LEARN_CAPACITY;if(sizes[label]<LEARN_CAPACITY)sizes[label]++;return true;
 }
 LearnedPrediction predict(const float* x,int requiredClasses=2)const{
  LearnedPrediction result;if(readyClasses()<requiredClasses){result.status="TEACH LABELS";return result;}
  const float scales[]={250.0f,1.0f,.12f,.30f,.12f,.08f,.06f,.04f,.50f};
  for(int j=0;j<FEATURE_COUNT;j++)if(!std::isfinite(x[j])){result.status="INVALID";return result;}
  float best[3]={1e30f,1e30f,1e30f},classBest[LEARN_CLASSES]={1e30f,1e30f,1e30f,1e30f};int owners[3]={-1,-1,-1};
  for(int c=0;c<LEARN_CLASSES;c++)if(sizes[c]>=LEARN_MIN_SAMPLES)for(int n=0;n<sizes[c];n++){
   float sum=0;for(int j=0;j<FEATURE_COUNT;j++){float d=(x[j]-examples[c][n][j])/scales[j];sum+=d*d;}
   float distance=sqrtf(sum/FEATURE_COUNT);classBest[c]=std::min(classBest[c],distance);
   for(int k=0;k<3;k++)if(distance<best[k]){for(int m=2;m>k;m--){best[m]=best[m-1];owners[m]=owners[m-1];}best[k]=distance;owners[k]=c;break;}
  }
  // Distant neighbours cannot vote. A single isolated outlier is insufficient
  // evidence even when the other two nearest examples share its label.
  int votes[LEARN_CLASSES]={};for(int k=0;k<3;k++)if(owners[k]>=0&&best[k]<=1.5f)votes[owners[k]]++;
  int winner=0;for(int c=1;c<LEARN_CLASSES;c++)if(votes[c]>votes[winner])winner=c;
  float other=1e30f;for(int c=0;c<LEARN_CLASSES;c++)if(c!=winner)other=std::min(other,classBest[c]);
  result.distance=classBest[winner];result.status="UNKNOWN";
  if(votes[winner]<2)return result;
  float total=0;for(int k=0;k<3;k++)if(owners[k]==winner&&best[k]<=1.5f)total+=best[k];
  result.distance=total/votes[winner];
  if(other<result.distance+.08f){result.status="AMBIGUOUS";return result;}
  result.label=winner;result.status=learnedClassName(winner);return result;
 }
};
