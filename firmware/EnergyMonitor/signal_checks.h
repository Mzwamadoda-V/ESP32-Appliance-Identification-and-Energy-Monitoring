#pragma once
#include <cstdint>
struct AdcRangeStats {
 uint16_t low=0,high=0,zero=0,full=0;
 void add(uint16_t value,uint16_t lower,uint16_t upper){
  if(value<lower)low++;if(value>upper)high++;
  if(value==0)zero++;if(value>=4095)full++;
 }
 bool ok()const{return low==0&&high==0;}
};
