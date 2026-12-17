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
static_assert(dshotOutputPermitted(true,true,false,false,0));
static_assert(!dshotOutputPermitted(false,true,false,false,0));
static_assert(!dshotOutputPermitted(true,false,false,false,0));
static_assert(!dshotOutputPermitted(true,true,true,false,0));
static_assert(!dshotOutputPermitted(true,true,false,true,0));
static_assert(!dshotOutputPermitted(true,true,false,false,1));
static_assert(!dshotOutputPermitted(true,true,false,false,2));
static_assert(!dshotOutputPermitted(true,true,false,false,3));

constexpr double step=0.0006911503837897546;
constexpr double halfWheelbase=0.1415805;
constexpr double edge=9.5-halfWheelbase;
constexpr int64_t raw=3'000'000'000;
static_assert(centralPositionM(-edge,raw,raw,step)==-edge);
static_assert(centralPositionM(0,raw,raw,step)==0);
static_assert(centralPositionM(edge,raw,raw,step)==edge);
static_assert(centralPositionM(-edge,raw+1500,raw,step)>-edge+1);
static_assert(centralPositionM(edge,raw-1500,raw,step)<edge-1);

constexpr auto right=centralTargetError(4,1,0,step);
constexpr auto left=centralTargetError(-4,-1,0,step);
static_assert(right.actualM==4&&left.actualM==4);
static_assert(right.controlM==left.controlM&&right.controlM<=4&&right.controlM>4-step);
static_assert(withinTrackCentre(edge,19,halfWheelbase));
static_assert(withinTrackCentre(-edge,19,halfWheelbase));
static_assert(!withinTrackCentre(edge+step,19,halfWheelbase));
static_assert(!withinTrackCentre(-edge-step,19,halfWheelbase));
static_assert(!withinTrackCentre(NAN,19,halfWheelbase));
