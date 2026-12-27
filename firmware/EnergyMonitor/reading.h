#ifndef VEZILE_READING_H
#define VEZILE_READING_H
#include "energy_dsp.h"
#include "signal_checks.h"
struct Reading {
  Metrics m; uint32_t seq=0, stamp=0, gaps=0;
  double kwh=0, seconds=0; float score=0; bool valid=false, event=false, stable=false;
  bool signalValid=false, learningEligible=false, identificationValid=false;
  AdcRangeStats voltageRange,currentRange;
  float deliveredPairsHz=0,currentToneFraction=0;
  float voltageRawRms=0,currentRawRms=0,voltageRawMean=0,currentRawMean=0;
  uint16_t vmin=0,vmax=0,imin=0,imax=0;
  uint32_t processingUs=0;
  char label[48]="STARTING", alert[96]="Waiting for samples";
  float wv[64]={},wi[64]={};
};
#endif
