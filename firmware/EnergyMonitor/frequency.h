#pragma once
#include <cmath>
#include <algorithm>

struct FrequencyEstimate {
 float hz=0, periodJitter=0;
 int periods=0;
 bool periodic=false;
};

// Frequency only: the original ADC samples still determine range guards,
// RMS, power and waveform plots. Filtering here never repairs ADC clipping.
inline FrequencyEstimate estimateFrequency(const float* samples,int n,float fs){
 FrequencyEstimate result;
 if(!samples||n<16||!std::isfinite(fs)||fs<=0)return result;
 double sum=0;for(int k=0;k<n;k++){if(!std::isfinite(samples[k]))return result;sum+=samples[k];}
 float mean=sum/n;
 // Two cascaded 250 Hz low-pass sections reject high-frequency recrossings.
 const float alpha=1.f-std::exp(-6.28318530718f*250.f/fs);
 float one=0,two=0;double energy=0;
 for(int k=0;k<n;k++){one+=alpha*(samples[k]-mean-one);two+=alpha*(one-two);energy+=two*two;}
 const float rms=std::sqrt(energy/n),hysteresis=.2f*rms;
 if(!std::isfinite(rms)||rms<1e-6f)return result;
 float intervals[64],lastCross=0,previous=0;int count=0;
 bool armed=false,haveCross=false;one=two=0;
 for(int k=0;k<n;k++){
  one+=alpha*(samples[k]-mean-one);two+=alpha*(one-two);
  if(two<-hysteresis)armed=true;
  if(k&&armed&&previous<=0&&two>0){
   float cross=k-1-previous/(two-previous);armed=false;
   if(haveCross){if(count==64)return result;intervals[count++]=cross-lastCross;}
   haveCross=true;lastCross=cross;
  }
  previous=two;
 }
 result.periods=count;if(count<4)return result;
 std::sort(intervals,intervals+count);
 float median=count%2?intervals[count/2]:.5f*(intervals[count/2-1]+intervals[count/2]);
 if(median<=0)return result;
 // Discard the first filter transient through a robust interval spread check.
 // One irregular interval is tolerated; repeated extra crossings are rejected.
 float errors[64];for(int k=0;k<count;k++)errors[k]=std::fabs(intervals[k]-median)/median;
 std::sort(errors,errors+count);
 result.periodJitter=errors[count>=6?count-2:count-1];
 result.periodic=result.periodJitter<=.08f;
 if(result.periodic)result.hz=fs/median;
 return result;
}
