#include "../src/DshotScale.h"
#include "../src/PositionTicks.h"
#include "../src/AdaptiveTravel.h"
#include "../src/MotionProfile.h"
#include "../src/MotionProgram.h"
#include "../src/SpeedController.h"
#include "../src/LightControl.h"

using namespace bldc;

constexpr bool checkLightOutputs() {
  for (uint8_t mask=0;mask<=LightModeMask;++mask) {
    const uint8_t state=encodeLightMask(mask);
    const auto on=lightOutputs(state,false,false,0);
    const auto blinkOff=lightOutputs(state,false,false,125);
    const auto blocked=lightOutputs(state,true,true,0);
    if (!validLight(state)||lightMask(state)!=mask) return false;
    if (on.red!=bool(mask&LightRed)||on.green!=bool(mask&LightGreen)||on.strobe!=bool(mask&LightStrobe)) return false;
    if (blinkOff.strobe||blocked.red||blocked.green||blocked.strobe) return false;
  }
  return true;
}
static_assert(checkLightOutputs());
static_assert(encodeLightMask(LightStrobe)==3);
static_assert(lightMask(toggleLight(encodeLightMask(7),LightRed))==(LightGreen|LightStrobe));
static_assert(lightMask(toggleLight(LightMuted|DefaultLight,LightGreen))==LightGreen);
static_assert(lightOutputs(DefaultLight,false,true,0).green&&lightOutputs(DefaultLight,false,true,0).strobe);


constexpr uint32_t manualRampTime() {
  uint32_t elapsed=0;
  for(uint16_t raw=ManualJogStartRaw;raw<ManualJogHighRaw;++raw)
    elapsed+=manualJogStepDelay(raw);
  return elapsed;
}
static_assert(manualRampTime()==1000);
static_assert(localJogRaw(0)==100);
static_assert(localJogRaw(999)==100);
static_assert(localJogRaw(1000)==100);
static_assert(localJogRaw(1500)==125);
static_assert(localJogRaw(2000)==150);
static_assert(localJogRaw(30000)==150);
static_assert(bldcDshotValue(bldcDutyForDshotCap(localJogRaw(0)))==100);
static_assert(bldcDshotValue(bldcDutyForDshotCap(localJogRaw(2000)))==150);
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

constexpr auto longPlan=planAdaptiveTravel(10.f,2.f,.4f,.3f,1.f,.8f,.16f,.8f,.2f,.015f,.1f);
static_assert(longPlan.peak>1.5f&&longPlan.accelZone<longPlan.length-longPlan.brakeZone);
constexpr bool checksSegment() {
  TravelSegment forward(-5,5,longPlan,.4f,.3f),reverse(5,-5,longPlan,.4f,.3f);
  if(forward.b()<=forward.a||forward.c()<=forward.b()||reverse.b()>=reverse.a||reverse.c()>=reverse.b())
    return false;
  const float before=forward.update(9.5f,.5f,20);
  if(before<=0||forward.phase()!=SegmentPhase::AB)return false;
  const float between=forward.update(8.9f,1.1f,20);
  if(between<=before||forward.phase()!=SegmentPhase::BC)return false;
  const float later=forward.update(8.f,1.7f,20);
  if(later<=between||forward.phase()!=SegmentPhase::BC)return false;
  const float brake=forward.update(longPlan.brakeZone,2.f,20);
  const float after=forward.update(longPlan.brakeZone*.5f,3.f,20);
  return forward.phase()==SegmentPhase::CD&&after<brake&&brake<=later&&
      forward.update(longPlan.margin,5.f,20)==0;
}
static_assert(checksSegment());

constexpr auto tiny=planAdaptiveTravel(.03f,2.f,.4f,.3f,1.f,.8f,.16f,.8f,.2f,.015f);
constexpr auto belowReserve=planAdaptiveTravel(.015f,2.f,.4f,.3f,1.f,.8f,.16f,.8f,.2f,.015f);
static_assert(tiny.peak>0&&tiny.peak<longPlan.peak);
static_assert(tiny.demand(.03f,.1f,.4f,.3f)>0);
static_assert(belowReserve.peak==0);
static_assert(tiny.safeSpeed(tiny.margin)==0);

constexpr bool controllerChecks() {
  SpeedCapGuard guard;
  if(guard.update(2.f,1.99f,2.f,.02f,.5f/3.6f)!=0||!guard.held())return false;
  if(guard.update(1.7f,1.7f,2.f,.02f,.5f/3.6f)!=0||!guard.held())return false;
  if(guard.update(1.5f,1.5f,2.f,.02f,.5f/3.6f)<=0||guard.held())return false;
  float integral=.08f;
  const float slow=encoderSpeedDuty(1.f,1.05f,.8f,.02f,.4f,.02f,integral,.5f,1.f);
  if(slow<.379f||slow>.381f||integral!=.08f)return false;
  const float capped=encoderSpeedDuty(1.f,1.05f,.1f,.02f,.4f,.02f,integral,.5f,1.f);
  if(capped>.1f)return false;
  const float neutral=encoderSpeedDuty(0.f,1.05f,.8f,.02f,.4f,.02f,integral,.5f,1.f);
  return neutral==0&&integral==0;
}
static_assert(controllerChecks());

constexpr bool profileValidationChecks() {
  const MotionProfile defaults{};
  const auto crc=MotionProfileRecord::checksum(defaults);
  MotionProfileRecord record{MotionProfileRecord::Version,defaults,crc};
  if(!record.valid())return false;
  record.version=3;
  if(record.valid())return false;
  record.version=MotionProfileRecord::Version;
  record.profile.tuning.stopMm=25;
  if(record.valid()||!record.profile.valid())return false;
  record.profile.start=0;
  record.crc=MotionProfileRecord::checksum(record.profile);
  return !record.valid();
}
static_assert(profileValidationChecks());
static_assert(offsetof(MotionTuning,reservedV2)==8);
constexpr bool legacyProfileChecks() {
  MotionProfileRecord record{};
  record.profile.tuning.reservedV2=25;
  record.crc=MotionProfileRecord::checksum(record.profile);
  if(!record.valid())return false;
  record.profile.tuning.reservedV2=50;
  return !record.valid()&&record.profile.valid();
}
static_assert(legacyProfileChecks());

constexpr bool programChecks() {
  LadderStep ladder;
  ladder.reset(2);
  constexpr float expected[]={-2,2,-4,4,-5,5,-4,4,-2,2,-4,4};
  for(float point:expected)
    if(ladder.next(0,2,5,false)!=point)return false;
  ladder.reset(1);
  return ladder.next(2,1,2,true)==3&&ladder.next(2,1,2,true)==1&&
      oppositePendulumEnd(9,-9,9)==-9&&oppositePendulumEnd(-9,-9,9)==9;
}
static_assert(programChecks());

// Synthetic one-inertia plant. This checks PI behavior, not a loaded carriage.
constexpr bool syntheticSpeedLoop() {
  constexpr float dt=.02f,target=1.4f,ceiling=.8f;
  float speed=0,integral=0,duty=0;
  for(unsigned i=0;i<800;++i) {
    duty=encoderSpeedDuty(target,speed,ceiling,dt,duty,dt,integral,.5f,1.f);
    if(duty<0||duty>ceiling)return false;
    speed+=(4.f*duty-speed)*dt/.5f;
  }
  if(speed<target-.5f/3.6f||speed>target+.5f/3.6f)return false;
  duty=encoderSpeedDuty(0,speed,ceiling,dt,duty,dt,integral,.5f,1.f);
  return duty==0&&integral==0;
}
static_assert(syntheticSpeedLoop());

constexpr float ceilingKmh(float metres) { return distanceSpeedCeilingMps(metres)*3.6f; }
static_assert(ceilingKmh(0.f)==0.f);
static_assert(ceilingKmh(1.f)>.99f&&ceilingKmh(1.f)<1.01f);
static_assert(ceilingKmh(2.f)>1.99f&&ceilingKmh(2.f)<2.01f);
static_assert(ceilingKmh(3.f)>2.99f&&ceilingKmh(3.f)<3.01f);
static_assert(ceilingKmh(4.f)>3.99f&&ceilingKmh(4.f)<4.01f);
static_assert(ceilingKmh(5.f)>4.99f&&ceilingKmh(5.f)<5.01f);
static_assert(ceilingKmh(6.f)>7.49f&&ceilingKmh(6.f)<7.51f);
static_assert(ceilingKmh(10.f)>14.99f&&ceilingKmh(10.f)<15.01f);
static_assert(ceilingKmh(15.f)>19.99f&&ceilingKmh(15.f)<20.01f);
static_assert(ceilingKmh(30.f)<20.01f);
static_assert(sharedDistanceSpeedCeilingMps(5.f)*3.6f>9.99f);
static_assert(std::min(5.f/3.6f,distanceSpeedCeilingMps(5.f))*3.6f<=5.f);
