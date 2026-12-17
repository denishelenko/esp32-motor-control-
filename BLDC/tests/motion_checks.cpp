#include "../src/DshotScale.h"
#include "../src/PositionTicks.h"

using namespace bldc;

constexpr uint32_t manualRampTime() {
  uint32_t elapsed=0;
  for(uint16_t raw=ManualJogStartRaw;raw<ManualJogHighRaw;++raw)
    elapsed+=manualJogStepDelay(raw);
  return elapsed;
}
static_assert(manualRampTime()==1000);
static_assert(bldcDshotValue(ManualJogStartDuty)==120);
static_assert(bldcDshotValue(ManualJogHighDuty)==250);
static_assert(DshotCommandTimeoutMs==120);
static_assert(!dshotTaskLate(120,0));
static_assert(dshotTaskLate(121,0));
static_assert(!dshotTaskLate(99,100));
static_assert(dshotTaskLate(100,UINT32_MAX-30));
static_assert(dshotOutputPermitted(true,true,false,false,0,false));
static_assert(!dshotOutputPermitted(false,true,false,false,0,false));
static_assert(!dshotOutputPermitted(true,false,false,false,0,false));
static_assert(!dshotOutputPermitted(true,true,true,false,0,false));
static_assert(!dshotOutputPermitted(true,true,false,true,0,false));
static_assert(!dshotOutputPermitted(true,true,false,false,1,false));
static_assert(!dshotOutputPermitted(true,true,false,false,2,false));
static_assert(!dshotOutputPermitted(true,true,false,false,3,false));
static_assert(!dshotOutputPermitted(true,true,false,false,0,true));

constexpr double step=0.0006911503837897546;
constexpr float halfWheelbase=0.1415805f;
constexpr float edge=trackCentreLimit(19,halfWheelbase);
constexpr int64_t raw=3'000'000'000;
static_assert(centralPositionM(-edge,0,step)==-edge);
static_assert(centralPositionM(0,0,step)==0);
static_assert(centralPositionM(edge,0,step)==edge);
static_assert(centralPositionM(-edge,1500,step)>-edge+1);
static_assert(centralPositionM(edge,-1500,step)<edge-1);

constexpr bool calibratingClearsSpeed() {
  CentreSpeedSample sample;
  sample.reset(raw,100);
  sample.update(raw+20,120);
  if(sample.countsPerSecond()!=1000)return false;
  sample.reset(0,121);
  if(sample.countsPerSecond()!=0||sample.takePeriod()!=0)return false;
  sample.update(0,141);
  return sample.countsPerSecond()==0;
}
static_assert(calibratingClearsSpeed());

constexpr auto right=centralTargetError(4,1,0,step);
constexpr auto left=centralTargetError(-4,-1,0,step);
static_assert(right.actualM==4&&left.actualM==4);
static_assert(right.controlM==left.controlM&&right.controlM<=4&&right.controlM>4-step);
static_assert(withinTrackCentre(edge,19,halfWheelbase));
static_assert(withinTrackCentre(-edge,19,halfWheelbase));
static_assert(!withinTrackCentre(edge+step,19,halfWheelbase));
static_assert(!withinTrackCentre(-edge-step,19,halfWheelbase));
static_assert(!withinTrackCentre(NAN,19,halfWheelbase));
