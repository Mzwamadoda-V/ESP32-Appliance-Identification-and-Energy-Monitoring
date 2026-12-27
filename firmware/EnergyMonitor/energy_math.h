#ifndef VEZILE_ENERGY_MATH_H
#define VEZILE_ENERGY_MATH_H
#include <cmath>
#include <cstdint>
// Integrate the captured window duration, independent of display/network timing.
inline bool addCapturedEnergy(float watts,double duration,bool valid,double& kwh,double& seconds) {
  if(!valid || !std::isfinite(watts) || !std::isfinite(duration) || duration<=0) return false;
  kwh+=(watts>0 ? watts:0)*duration/3600000.0;
  seconds+=duration;
  return true;
}
struct EnergyCheckpoint {
  uint32_t magic=0x56455A32,version=2;
  double kwh=0,seconds=0;
  uint32_t gaps=0,reserved=0;
  bool valid() const {
    return magic==0x56455A32 && version==2 && std::isfinite(kwh) && kwh>=0 &&
      std::isfinite(seconds) && seconds>=0;
  }
};
#endif
