#pragma once
#include <Preferences.h>
#include "MotionTypes.h"
#include "DshotPair.h"
#include "SpeedProfile.h"
#include "AdaptiveTravel.h"
#include "SpeedController.h"
#include "MotionProfile.h"
#include "MotionProgram.h"
#include "LastRunTrace.h"
#include "PositionTicks.h"
#include "SharedPairSequence.h"
#include "EndpointProgress.h"
#include "RecoveryPolicy.h"
#include "PrecisionApproach.h"
#include "IndependentProgramSync.h"

namespace bldc {
class MotorGroup {
 public:
  uint8_t speed = DefaultSpeedPreset, program = 1;
  explicit MotorGroup(uint8_t ceiling = DriverPwmCeilingPercent)
    : maxPwm(BLDC_BATTERY_CELLS==3?ceiling:std::min<uint8_t>(ceiling,80)), hardPwmCeiling_(ceiling) {}
  uint8_t maxPwm;
  uint8_t hardPwmCeiling() const {return hardPwmCeiling_;}
  uint16_t dshotLimit() const {return bldcScaledDshot(bldcDutyCeiling(maxPwm),rawCeiling_);}
  uint16_t dshotOutput() const {return esc_.rawOutput();}
  uint16_t rawCeiling() const {return rawCeiling_;}
  bool setDshotLimit(uint8_t percent,uint32_t now,uint16_t cap=1000) {
    if(BLDC_BATTERY_CELLS==3||cap!=1000||(cap!=1000&&(BLDC_ENABLE_RADIO||!independentPrecision()))||percent>hardPwmCeiling_||mode!=Mode::Idle||
       esc_.applied()||applied||!encoderQuiet(now,ReferenceQuietMs))return false;
    Preferences prefs;
    if(!prefs.begin("bldc-dshot",false))return false;
    const bool saved=prefs.putUInt("limit",(uint32_t(cap)<<8)|percent)==sizeof(uint32_t);
    prefs.end();if(!saved)return false;
    rawCeiling_=cap;esc_.setRawCeiling(cap);
    maxPwm=percent;
    integral_=0;
    log("BLDC","DShot limit %u%% = %u",unsigned(maxPwm),unsigned(dshotLimit()));
    return true;
  }
  const char* lastStopReason = "";
  uint32_t lastStopAt = 0;
  Mode mode = Mode::Idle;
  float position = 0, target = 0;
  int16_t targetCentiKmh = 0;
  int16_t applied=0;
  bool centered = false, encoderReady = false;
  int64_t rawTicks() const { return rawTicks_; }
  float countsPerSecond() const { return speedSample_.countsPerSecond(); }
  float centreMps() const { return countsPerSecond()*MetresPerTick; }
  float wheelPosition(bool right) const { return position+(right?HalfWheelbaseM:-HalfWheelbaseM); }
  bool faulted() const { return fault!=MotorFault::None||esc_.trackStopActive(); }
  MotorFault reportedFault() const { return esc_.trackStopActive()?MotorFault::TrackOverrun:fault; }
  bool voltageGraceEligible() const {
    return independentPrecision()&&(mode==Mode::Program||mode==Mode::Target)&&
        !waiting_&&!reversalWaiting_&&finalPhase_==FinalPhase::Drive&&
        (applied);
  }
  MotorFault fault = MotorFault::None;
  uint32_t stopSequence=0;
  DriveTracePoint stopPoint{};
  const EndpointReport& endpointReport() const{return endpointReport_;}
  uint32_t endpointWarning() const{return endpointWarnActive_?endpointWarnSerial_:0;}
  int traceDirection() const {return int8_t(direction_);}
  const TravelSegment& travelSegment() const {return segment_;}
  float segmentSpeedCeilingKmh() const {return segmentSpeedCeilingMps_*3.6f;}
  const char* outputCause() const {return outputCause_;}
  float planRequestedKmh() const {return segment_.active()?segmentRequestedMps_*3.6f:presetKmh(speed);}
  const char* targetRejectReason() const {return targetRejectReason_;}
  const char* profileStatus() const {return profileStatus_;}
  uint32_t maxEncoderUs() const {return maxEncoderUs_;}
  uint32_t maxNvsUs() const {return maxNvsUs_;}
  uint32_t maxRmtUs() const {return esc_.maxFrameUs();}
  uint32_t maxDshotGapMs() const {return esc_.maxFrameGapMs();}
  uint32_t maxCommandGapMs() const {return esc_.maxCommandGapMs();}
  DriveTracePoint tracePoint(uint32_t now) const {
    DriveTracePoint p{}; p.at=now; p.speedAgeMs=speedSample_.age(now);
    p.position=position;p.target=target;p.positionValid=centered&&calibrated();p.encoderValid=encoderReady;
    p.mode=uint8_t(mode);p.program=program;p.direction=int8_t(direction_);
    p.phase=reversalWaiting_?3:waiting_?4:uint8_t(finalPhase_);
    p.fault=uint8_t(reportedFault());
    p.requestedKmh=planRequestedKmh();p.profileKmh=targetCentiKmh/100.f;
    p.segmentPhase=uint8_t(segment_.phase());p.outputCause=outputCause_;
    p.raw=rawTicks_;p.speedKmh=centreMps()*3.6f;p.pi=integral_;
    p.command=applied;p.rawDshot=esc_.rawOutput();
    return p;
  }

  void begin(int side,bool) {
    side_=side;
    if(side_){low_=side_<0?-SharedOuterM:SharedInnerM;high_=side_<0?-SharedInnerM:SharedOuterM;}
    if(!BLDC_ENABLE_RADIO&&!side_) {
      Preferences p;
      float work=10.f;
      if(p.begin("bldc-track",true)){work=p.getFloat("work_v1",10.f);p.end();}
      if(!std::isfinite(work)||work<MinTrackLengthM||work>MaxTrackLengthM)work=10.f;
      workingHalfM_=work*.5f;
      separateLength_=work;
      high_=workingHalfM_+.5f;low_=-high_;
    }
    encoderReady=encoder_.begin(CentreEncoder);
    Preferences prefs;
    if (prefs.begin("bldc-encoder", true)) {
      encoderReverse_=prefs.getBool("reverse_v2", BLDC_ENCODER_REVERSE);
      prefs.end();
    }
    if(encoderReady) encoder_.setReverse(encoderReverse_);
    const bool output=esc_.begin();
    hardwareReady_=output;
    if(!encoderReady)latch(MotorFault::EncoderRead);
    if(!output)latch(MotorFault::PwmOutput);
    loadSpeedProfile();
    if constexpr(BLDC_BATTERY_CELLS==3) {
      rawCeiling_=2047;esc_.setRawCeiling(rawCeiling_);
      maxPwm=hardPwmCeiling_;
    } else if(!BLDC_ENABLE_RADIO&&!side_) {
      Preferences prefs;
      if(prefs.begin("bldc-dshot",true)) {
        const uint32_t v=prefs.getUInt("limit",(1000U<<8)|maxPwm);prefs.end();
        const uint32_t cap=v>>8;const unsigned percent=v&255;
        if(cap==1000&&percent<=hardPwmCeiling_){maxPwm=percent;}
      }
    }
    lastEncoderChange_=lastPowered_=millis();
    speedSample_.reset(rawTicks_,lastEncoderChange_);
    log("BLDC","central encoder DShot300 enable=%d diameter=%.2f ticks/turn=%.1f",
       int(BLDC_ENABLE_MOTION),double(WheelDiameterMm),double(BLDC_ENCODER_COUNTS_PER_TURN));
  }
  bool encoderReverse() const { return encoderReverse_; }
  bool setEncoderReverse(bool reverse,uint32_t now) {
    if(faulted()||!encoderReady||runtimeShared_||side_||pairCorridor_||!refreshEncoder(now)||
       !pairQuiet(now)||now-lastPowered_<ReferenceQuietMs) return false;
    if(reverse==encoderReverse_) return true;
    Preferences prefs;
    if(!prefs.begin("bldc-encoder",false)) return false;
    const bool saved=prefs.putBool("reverse_v2",reverse)==1;
    prefs.end();
    if(!saved) return false;
    encoder_.setReverse(reverse);
    encoderReverse_=reverse;
    centered=surveyed_=stopPending_=false;
    position=target=calibrationM_=0;
    resetCentreSample(now);
    log("ENCODER","reverse=%d; reference invalidated",int(reverse));
    return true;
  }
  bool calibrated() const {
    return CentreCountsPerM>0;
  }
  float selectedSpeedCapMps() const {
    return speedPreset(speed) ? presetKmh(speed)/3.6f : 0.f;
  }
  bool setSpeedProfile(uint8_t start, uint32_t finish, float rampMetres, const MotionTuning& nextTuning = MotionTuning{}) {
    if (mode!=Mode::Idle||applied||!encoderQuiet(millis(),ReferenceQuietMs)||
        !(rampMetres>=MinDecelDm/10.f&&rampMetres<=MaxDecelDm/10.f)||
        finish>MaxProfileSpeedDkmh||nextTuning.finalCm/100.f>=rampMetres)return false;
    const MotionProfile profile{start,uint8_t(finish),uint8_t(lroundf(rampMetres*10.f)),nextTuning};
    if(!profile.valid()){
      profileStatus_="Некоректний профіль. Діє попередній профіль.";
      return false;
    }
    const uint32_t began=micros();
    Preferences prefs;
    if(!prefs.begin("bldc-motion",false)){
      profileStatus_="Запис NVS недоступний. Діє попередній профіль.";
      maxNvsUs_=std::max(maxNvsUs_,uint32_t(micros()-began));
      return false;
    }
    const MotionProfileRecord record{MotionProfileRecord::Version,profile,MotionProfileRecord::checksum(profile)};
    MotionProfileRecord verify{};
    const bool saved=prefs.putBytes("profile_v2",&record,sizeof(record))==sizeof(record)&&
        prefs.getBytes("profile_v2",&verify,sizeof(verify))==sizeof(verify)&&
        verify.valid()&&!memcmp(&verify,&record,sizeof(record));
    prefs.end();
    maxNvsUs_=std::max(maxNvsUs_,uint32_t(micros()-began));
    if(!saved){
      profileStatus_="NVS не підтвердив запис. Діє попередній профіль.";
      return false;
    }
    applySpeedProfile(verify.profile);
    profileStatus_="Профіль збережено в NVS.";
    log("SPEED","model b=%.1f reaction=%u factor=%.2f gain=%.1f",tuning.brakeEstimate(),tuning.reactionMs(),tuning.boundaryFactor(),tuning.approachGain());
    log("SPEED", "start=%.1f km/h finish=%.1f km/h decel=%.1f m", start / 10.0f, finish / 10.0f, decelDm / 10.0f);
    return true;
  }
  bool setTrackLength(float totalMetres) {
    if (side_ || mode != Mode::Idle || !isfinite(totalMetres) ||
        totalMetres < MinTrackLengthM || totalMetres > MaxTrackLengthM) return false;
    const uint32_t now=millis();
    if(!refreshEncoder(now)||checkPhysicalBoundary(now)||esc_.trackStopActive())return false;
    if(!BLDC_ENABLE_RADIO&&independentPrecision()) {
      const float limit=totalMetres*.5f+.5f;
      if(applied||!encoderQuiet(now,ReferenceQuietMs)||(centered&&fabsf(position)>limit))return false;
      Preferences p;
      if(!p.begin("bldc-track",false))return false;
      const bool saved=p.putFloat("work_v1",totalMetres)==sizeof(float);
      p.end();
      if(!saved)return false;
      separateLength_=totalMetres;workingHalfM_=totalMetres*.5f;
      high_=limit;low_=-limit;target=position;stopPending_=false;
      return true;
    }
    const float centreLimit=trackCentreLimit(totalMetres,HalfWheelbaseM);
    if(centreLimit<=0||(centered&&!withinTrackCentre(position,totalMetres,HalfWheelbaseM)))return false;
    low_ = -centreLimit;
    high_ = centreLimit;
    if (totalMetres != separateLength_) workingHalfM_=0.f;
    separateLength_ = totalMetres;
    target = constrain(target, low_, high_);
    log("TRACK", "total=%.3f m centre limits=%+.3f..%+.3f m", totalMetres, low_, high_);
    return true;
  }
  float physicalCentreLimit() const {return !BLDC_ENABLE_RADIO&&independentPrecision()?high_:trackCentreLimit(trackLength(),HalfWheelbaseM);}
  float trackLength() const { return runtimeShared_?runtimeLength_:side_?SharedCableM:separateLength_; }
  bool configureSharedCable(bool enabled,float length,int side,uint32_t now) {
    if ((side_ && !runtimeShared_) || (side != -1 && side != 1) ||
        !refreshEncoder(now) || !canResetReference(now)) return false;
    const RuntimeSharedGeometry g{length,WheelbaseMm/1000.f};
    if (enabled && !g.valid()) return false;
    if (pairCorridor_) return false;
    if (runtimeShared_ == enabled && (!enabled || fabsf(length-runtimeLength_)<.001f)) return true;
    if (enabled) {
      if (centered && !faulted() && (position < -g.outer() ||
          position > g.outer())) return false;
      runtimeLength_=separateLength_=length; side_=side;
      low_=-g.outer();high_=g.outer();
      if (!allowedSharedPreset(speed)) speed=SharedMaxPreset;
    } else {
      side_=0;
      high_=separateLength_*.5f-HalfWheelbaseM;
      low_=-high_;
    }
    runtimeShared_=enabled;
    surveyed_=false;
    if(enabled) updateRuntimeZone(now);
    target=position;stopPending_=false;
    log("SHARED","enabled=%d length=%.3f reference=%d position=%+.3f",enabled,length,centered,position);
    return true;
  }
  void updateRuntimeZone(uint32_t now) {
    if(!runtimeShared_ || surveyed_ || pairCorridor_ || !centered || faulted() ||
        mode!=Mode::Idle || !encoderQuiet(now,ReferenceQuietMs)) return;
    const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};
    if(g.contains(side_,position)) {
      low_=g.low(side_);high_=g.high(side_);surveyed_=true;
      log("SHARED","zone ready %.3f..%.3f",low_,high_);
    }
  }
  bool recoverPairCorridor(uint32_t now) {
    if(!runtimeShared_||!refreshEncoder(now)||!pairQuiet(now))return false;
    const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};
    if(!g.valid())return false;
    pairCorridor_=false;surveyed_=false;
    low_=-g.outer();high_=g.outer();
    target=position;stopPending_=false;
    updateRuntimeZone(now);
    log("PAIR","recovery: corridor closed; reference retained; zone=%d",surveyed_);
    return true;
  }
  bool pairCorridor() const {return pairCorridor_;}
  bool pairQuiet(uint32_t now) const {
    return mode==Mode::Idle && !applied &&
        encoderQuiet(now,PairQuietMs) && fabsf(centreMps())<=.02f;
  }
  bool configurePairCorridor(bool enabled,uint32_t now,bool alignment=false) {
    if (!runtimeShared_ || !centered || (!surveyed_ && !alignment) || !ready() ||
        !refreshEncoder(now) || !pairQuiet(now)) return false;
    const PairGeometry g{runtimeLength_,WheelbaseMm/1000.f};
    if (!g.valid()) return false;
    const RuntimeSharedGeometry normal{runtimeLength_,WheelbaseMm/1000.f};
    if(enabled && alignment &&
       (position < -g.outer() ||
        position > g.outer())) return false;
    if (!enabled && (!normal.contains(side_,position) ||
        position<normal.low(side_) ||
        position>normal.high(side_))) return false;
    low_=enabled?-g.outer():normal.low(side_);
    high_=enabled?g.outer():normal.high(side_);
    pairCorridor_=enabled;
    surveyed_=true;
    target=position;stopPending_=false;
    log("PAIR","corridor=%d %.3f..%.3f",enabled,low_,high_);
    return true;
  }
  uint8_t startSpeedDkmh = DefaultStartSpeedDkmh, finishSpeedDkmh = DefaultFinishSpeedDkmh;
  uint8_t decelDm = DefaultDecelDm;
  MotionTuning tuning{};
  uint8_t limitMask() const {return esc_.limitMask();}
  DshotFault dshotFault() const {return esc_.fault();}
  bool limitOpen() const { return esc_.rawLimitMask()!=0; }
  bool shutdownLatched() const { return esc_.shutdownLatched(); }
  bool criticalDriveFault() const {
    const auto code=esc_.fault();
    return shutdownLatched()||(code!=DshotFault::None&&code!=DshotFault::CommandTimeout);
  }
  bool localResetReady(uint32_t now) const {
    return !limitOpen()&&!criticalDriveFault()&&pairQuiet(now)&&!esc_.applied()&&
      encoderQuiet(now,ReferenceQuietMs)&&(esc_.healthy()||esc_.timeoutResetReady());
  }
  const char* resetMotorFault(uint32_t now) {
    if(esc_.shutdownLatched())return "Виходи ESC заблоковані захистом. Перевірте живлення та перезапустіть контролер.";
    if(esc_.rawLimitMask())return "Кінцевик NC розімкнений або є обрив. Перевірте кінцевики та проводку.";
    esc_.supervise(now);
    const auto dshot=esc_.fault();
    if(dshot!=DshotFault::None&&dshot!=DshotFault::CommandTimeout)return dshotFaultText(dshot);
    if(!refreshEncoder(now))return "Енкодер недоступний. Перевірте підключення або перезапустіть контролер.";
    if(!pairQuiet(now)||!encoderQuiet(now,ReferenceQuietMs)||esc_.applied())
      return "Дочекайтеся зупинки каретки та стабільних відліків енкодера.";
    checkPhysicalBoundary(now);
    if(dshot==DshotFault::CommandTimeout&&!esc_.resetTimeout())
      return "DShot: контролер ще не підтвердив передавання нульових команд обом ESC.";
    if(!esc_.healthy())return "Підсистема DShot недоступна. Потрібен перезапуск або обслуговування.";
    if(!faulted()&&!esc_.limitMask()&&endpointWarning()==0&&dshot==DshotFault::None)
      return "Активних блокувань немає. Для руху потрібна нова команда.";
    if(!esc_.clearLimit())return "Кінцевик розімкнений.";
    if(esc_.trackStopActive()) {
      // The independent latch stays active until a verified mark is set.
      fault=MotorFault::None;
      return "TrackOverrun: підтвердіть фізичне положення та встановіть нову мітку.";
    }
    if(needsReference(fault))centered=surveyed_=stopPending_=false;
    stop(now,"operator reset: outputs idle");
    fault=MotorFault::None;endpointWarnActive_=false;
    target=position;speedSample_.reset(rawTicks_,now);filteredMps_=0;
    return centered?"Скидання виконано. Для руху потрібна нова команда.":
        "Скидання виконано. Фізично перевірте положення та встановіть мітку.";
  }
  bool ready() const { return maxPwm>0 && !esc_.limitMask() && BLDC_ENABLE_MOTION && hardwareReady_ && encoderReady && calibrated() && selectedSpeedCapMps()>0 && esc_.ready() && !faulted(); }
  bool encoderQuiet(uint32_t now, uint32_t duration) const {
    return encoderReady && now - lastEncoderChange_ >= duration;
  }
  static constexpr uint32_t ReferenceQuietMs = 500;
  bool referenceInsideLimits() const {
    return centered&&calibrated()&&encoderReady&&position>=low_&&position<=high_;
  }
  bool resetEligible() const {
    if(!faulted()||!hardwareReady_||esc_.trackStopActive())return false;
    if(fault==MotorFault::TrackOverrun)return referenceInsideLimits();
    if(fault==MotorFault::EncoderRead||fault==MotorFault::Reversed)return encoderReady;
    return !centered||referenceInsideLimits();
  }
  bool resetReady(uint32_t now) const {
    return resetEligible()&&mode==Mode::Idle&&!applied&&!pairCorridor_&&
      now-faultAt_>=500U&&now-lastPowered_>=ReferenceQuietMs&&encoderQuiet(now,ReferenceQuietMs);
  }
  bool trackFault() const {
    return reportedFault()==MotorFault::TrackOverrun;
  }
  bool calibrationResettable() const {
    return trackFault()||fault==MotorFault::TargetNotReached;
  }
  // Release a position/feedback fault for supervised jog, not automatic motion.
  bool prepareCalibration(uint32_t now,bool discardReference=false) {
    if(esc_.trackStopActive()||(side_&&!runtimeShared_)||pairCorridor_||!canResetReference(now)||
       !refreshEncoder(now)||!canResetReference(now))return false;
    if(faulted()&&!calibrationResettable())return false;
    if(discardReference) {centered=false;stopPending_=false;}
    surveyed_=false;
    if(runtimeShared_) {
      const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};
      low_=-g.outer();high_=g.outer();
    }
    fault=MotorFault::None;target=position;
    centreFeedback_.reset();
    log("ENCODER","calibration prepared; reference valid=%d; no automatic motion",centered);
    return true;
  }
  bool canResetReference(uint32_t now) const {
    return hardwareReady_&&esc_.healthy()&&!esc_.applied()&&calibrated()&&
        (fault==MotorFault::None||fault==MotorFault::TrackOverrun||fault==MotorFault::TargetNotReached) && mode == Mode::Idle && !applied &&
        now - lastPowered_ >= ReferenceQuietMs && encoderQuiet(now, ReferenceQuietMs);
  }
  bool canZero(uint32_t now) const {
    return canResetReference(now)&&!esc_.limitMask()&&(esc_.trackStopActive()||runtimeShared_||!side_||!centered||(!trackFault()&&atOuterMark()));
  }
  bool surveyed() const { return surveyed_; }
  bool clearReference(uint32_t now) {
    if (!side_ || mode != Mode::Idle || applied || !refreshEncoder(now) || !canResetReference(now)) return false;
    centered = surveyed_ = false;
    if(runtimeShared_) {const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};low_=-g.outer();high_=g.outer();}
    stopPending_ = false;
    log("ENCODER", "shared cable reference cleared");
    return true;
  }
  bool atOuterMark() const {
    const float mark = runtimeShared_ ? (side_ < 0 ? low_ : high_) : side_ * SharedOuterM;
    return centered && mode == Mode::Idle && fabsf(position - mark) <= TargetToleranceM;
  }
  bool parked(uint32_t now) const {
    return side_ && !runtimeShared_ && centered && mode == Mode::Idle && now - lastEncoderChange_ >= BrakeQuietMs &&
           fabsf(position - side_ * SharedOuterM) <= ParkToleranceM;
  }
  bool park(uint32_t now) {
    if (runtimeShared_ || !side_ || !surveyed_ || mode != Mode::Idle) return false;
    if (parked(now)) return true;
    parkCorrections_ = 0;
    return beginTarget(side_ * SharedOuterM, Mode::Park, now);
  }
  bool survey(uint32_t now) {
    if (runtimeShared_ || !side_ || !atOuterMark() || now - lastEncoderChange_ < BrakeQuietMs) return false;
    surveyed_ = false;
    return beginTarget(side_ * SharedInnerM, Mode::Survey, now);
  }
  bool zero(uint32_t now,int mark=0,bool zoneMark=false) {
    if(mark<-1||mark>1||(side_&&!runtimeShared_&&mark!=0))return false;
    if(runtimeShared_&&mark!=0&&mark!=side_&&!zoneMark)return false;
    if (!canZero(now)||!refreshEncoder(now)||!canZero(now)||!esc_.clearLimit())return false;
    const auto previousTicks=rawTicks_;
    waiting_=false;
    centered=true;
    endpointWarnActive_=false;
    surveyed_=false;
    if(runtimeShared_) {const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};low_=-g.outer();high_=g.outer();}
    calibrationM_=runtimeShared_?0.f:side_*SharedOuterM;
    if(mark) {
      if(runtimeShared_&&zoneMark) {
        const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};
        calibrationM_=mark<0?g.low(side_):g.high(side_);
      } else {
        calibrationM_=mark*(runtimeShared_?RuntimeSharedGeometry{runtimeLength_,WheelbaseMm/1000.f}.outer():
            (!BLDC_ENABLE_RADIO&&independentPrecision()?workingHalfM_:trackCentreLimit(trackLength(),HalfWheelbaseM)));
      }
    }
    resetCentreSample(now);
    position=target=calibrationM_;
    stopPending_=false;
    if(fault==MotorFault::TrackOverrun||fault==MotorFault::TargetNotReached) {
      fault=MotorFault::None;
    }
    if(esc_.trackStopActive()) {
      esc_.clearTrackStopAfterCalibration();
      log("LIMIT","TrackOverrun: operator calibration accepted at %+.4f m",position);
    }
    log("ENCODER","reference=%+.3f m raw=0 previous=%lld",position,(long long)previousTicks);
    return true;
  }
  bool resetFeedbackFault(uint32_t now) {
    if(esc_.trackStopActive()||(fault!=MotorFault::None&&fault!=MotorFault::TargetNotReached))return false;
    if(!pairQuiet(now)||!hardwareReady_||
       !refreshEncoder(now)||!pairQuiet(now))return false;
    if(centered&&calibrated()) {
      if(!referenceInsideLimits())return false;
    }
    if(!resetFault(now))return false;
    centreFeedback_.reset();
    log("FEEDBACK","Fault cleared; reference valid=%d; new command required",centered);
    return true;
  }
  bool resetFault(uint32_t now) {
    if (!faulted()) return true;
    if (mode != Mode::Idle || applied || now - faultAt_ < 500 || !hardwareReady_ ||
        !refreshEncoder(now) || !encoderQuiet(now, ReferenceQuietMs) || now - lastPowered_ < ReferenceQuietMs) return false;
    if (!resetReady(now)) return false;
    if(fault==MotorFault::TrackOverrun&&centered&&!referenceInsideLimits())return false;
    if(!esc_.healthy())return false;
    log("FAULT", "cleared %s after ESC outputs and central encoder became quiet", motorFaultMessage(fault));
    if(needsReference(fault))centered=surveyed_=stopPending_=false;
    fault = MotorFault::None;
    centreFeedback_.reset();
    
    return true;
  }
  void setSpeed(uint8_t kmh) {
    if (!speedPreset(kmh)) return;
    if (side_ && !allowedSharedPreset(kmh)) kmh=SharedMaxPreset;
    if (speed == kmh) return;
    log("MOTOR", "speed limit: %.1f km/h", presetKmh(kmh));
    speed = kmh;
  }
  // Explicit working span stays inside the physical safety envelope.
  float maxWorkingSpanM() const {
    if(!BLDC_ENABLE_RADIO&&independentPrecision())return MaxTrackLengthM;
    return 2.f*std::max(0.f,high_-PrecisionApproach::reserve(low_,high_));
  }
  float workingSpanM() const { return automaticHigh()-automaticLow(); }
  bool setWorkingSpan(float metres,uint32_t now) {
    if(BLDC_ENABLE_RADIO||!independentPrecision()||linkedGate_.active()||
       !centered||!std::isfinite(metres)||metres<.1f||metres>maxWorkingSpanM()||
       !canResetReference(now)||faulted()||!refreshEncoder(now)||
       !canResetReference(now)||checkPhysicalBoundary(now)||faulted())return false;
    return setTrackLength(metres);
  }
  float commandLowM() const { return automaticLow(); }
  float commandHighM() const { return automaticHigh(); }
  bool moveTo(float metres,uint32_t now) {
    targetRejectReason_=nullptr;
    if(independentPrecision()&&(metres<commandLowM()||metres>commandHighM()))return false;
    const auto previousCorrections=endpointCorrections_;
    endpointCorrections_=0;
    if(!beginTarget(metres,Mode::Target,now)){endpointCorrections_=previousCorrections;return false;}
    return true;
  }
  bool startProgram(uint8_t id, uint32_t now, uint32_t syncSeed=0, float syncScale=1.f) {
    if (id < 1 || id > 4 || (side_ && !surveyed_)) return false;
    if(syncSeed && ((!independentPrecision() && !(runtimeShared_&&surveyed_&&!pairCorridor_)) || mode!=Mode::Idle ||
        !std::isfinite(syncScale) || syncScale<=0.f || syncScale>1.f)) return false;
    if(mode==Mode::Program)stop(now,"program cancelled: replacement requested");
    linkedGate_.reset(syncSeed);
    linkedScale_=syncSeed?syncScale:1.f;
    linkedNormTarget_=runtimeShared_&&syncSeed?-1.f:0.f;
    program = id;
    programSegment_=0;
    ladderCentering_ = false;
    if (id == 2) {
      ladderCenterM_ = (automaticLow() + automaticHigh()) * 0.5f;
      ladderMaxRadiusM_ = min(ladderCenterM_ - automaticLow(), automaticHigh() - ladderCenterM_);
      ladderStepM_ = syncSeed ? ladderMaxRadiusM_*(2.f/LimitM) : 2.0f * distanceScale();
      const uint16_t maxLevel=syncSeed?uint16_t(max(0.f,ceilf(LimitM/2.f)-1.f)):
          uint16_t(max(0.f,ceilf(ladderMaxRadiusM_/ladderStepM_)-1.f));
      ladderStepState_.reset(maxLevel);
      ladderCentering_ = syncSeed || fabsf(position - ladderCenterM_) > TargetToleranceM;
    }
    // Establish a common logical starting point before subsequent passes.
    const float first = syncSeed ? (runtimeShared_ ? (linkedMirrored()?automaticHigh():automaticLow()) :
        (id==1?automaticHigh():(automaticLow()+automaticHigh())*.5f)) :
        id == 1 ? (position < automaticHigh() - 0.1f ? automaticHigh() : automaticLow()) :
        ladderCentering_ ? ladderCenterM_ : nextTarget();
    if(!beginTarget(first,Mode::Program,now)) {
      linkedGate_.reset();
      log("PROGRAM","id=%u rejected before start",unsigned(id));
      return false;
    }
    return true;
  }
  bool jogNeedsRelease() const { return jogNeedsRelease_; }
  void releaseJog() { jogNeedsRelease_=false; }
  bool jog(Direction direction, uint32_t now, bool calibration=false) {
    if(jogNeedsRelease_) {
      const bool expired=now-jogAt_>=ManualJogKeepaliveMs;
      jogAt_=now;
      if(!expired)return false;
      releaseJog();
    }
    if (!validDirection(direction) || pairCorridor_) return false;
    if (runtimeShared_ && !surveyed_ && !calibration) return false;
    if (side_ && !runtimeShared_ && !surveyed_ && (centered || int8_t(direction) != side_)) return false;
    const bool slow=calibration || (!side_ && !centered);
    if (slow && !calibrated()) return false;
    if (mode != Mode::Jog || direction_ != direction || calibrationJog_!=slow) {
      if (!start(Mode::Jog, direction, now, slow)) return false;
      calibrationJog_=slow;
      jogPressAt_=now; jogFirstOutputAt_=0; jogOutputStarted_=false;
      target = direction == Direction::Right ? high_ : low_;
      log("MOVE", "START %s jog from=%+.3f m calibration=%d", directionName(), position,slow);
    }
    jogAt_ = now;
    return true;
  }
  uint32_t linkedWaitToken(uint32_t now) const {
    if(mode!=Mode::Program || !linkedGate_.active() || faulted() ||
        applied || !encoderQuiet(now,ReferenceQuietMs)) return 0;
    const uint32_t pause=program==2?350U:program==3?150U:500U;
    return linkedGate_.waitToken(programSegment_,waiting_ && now-waitAt_>=pause);
  }
  void releaseLinkedPass(uint32_t token,uint32_t now) {
    linkedGate_.grant(token,linkedWaitToken(now));
  }
  void stop(uint32_t now,const char* reason,bool recordIdle=false) {
    // A held button cannot re-arm a stopped local jog.
    if(localManualJog()&&strcmp(reason,"operator stop: DShot 0")&&strcmp(reason,"replaced"))
      jogNeedsRelease_=true;
    if(recordIdle||mode!=Mode::Idle||applied) {
      if(endpoint_.active())logEndpoint(now,reason);
      outputCause_=reportedFault()==MotorFault::TrackOverrun?"emergency_track":
          !strncmp(reason,"emergency",9)?"emergency_operator":faulted()?"fault":
          !strncmp(reason,"link:",5)?"link_stop":"stop";
      stopPoint=tracePoint(now); ++stopSequence;
      lastStopReason = reason; lastStopAt = now;
      log("STOP", "%s", reason);
      if(mode!=Mode::Idle&&!waiting_)logMoveEnd(now,reason);
      if(mode==Mode::Program)log("PROGRAM","id=%u segment=%lu stopped: %s",unsigned(program),(unsigned long)programSegment_,reason);
    }
    if (positionCommand() && !waiting_) {
      stoppedTarget_ = target;
      stoppedOrigin_ = segmentStartM_;
      stoppedDirection_ = int8_t(direction_);
      stopAt_ = now;
      stopPending_ = true;
    }
    if (applied) lastPowered_ = now;
    rampedTargetMps_=0;boundarySafetyCutStarted_=false;startupOutputSeen_=false;speedCapGuard_.reset();
    mode = Mode::Idle;
    targetCentiKmh = 0;
    waiting_ = false;
    linkedGate_.reset();
    reversalWaiting_ = false;
    segment_=TravelSegment{};
    endpoint_.reset();
    finalPhase_ = FinalPhase::Drive;
    integral_=0;
    write(0,now);
    centreFeedback_.reset();
    if(needsReference(fault)&&fault!=MotorFault::TrackOverrun&&centered) {
      centered=surveyed_=false;stopPending_=false;
      log("ENCODER","position untrusted; establish physical centre before automatic motion");
    }
  }
  void tick(uint32_t now, bool permit, float speedCapMps = INFINITY,float trackingCapMps=INFINITY) {
    permitted_ = permit;
    esc_.supervise(now);
    speedCapMps=std::min(speedCapMps,selectedSpeedCapMps());
    applied=esc_.applied();
    if(applied)lastDriveSign_=applied>0?1:-1;
    if(mode==Mode::Jog && !jogOutputStarted_ && applied && ((applied>0)==(direction_==Direction::Right))) {
      jogFirstOutputAt_=now; jogOutputStarted_=true;
    }
    if (side_) speedCapMps=min(speedCapMps,SharedMaxKmh/3.6f);
    if (pairCorridor_) speedCapMps=min(speedCapMps,PairTestMaxMps);
    if (mode==Mode::Jog && calibrationJog_) speedCapMps=min(speedCapMps,CalibrationJogMps);
    if (!refreshEncoder(now)) { stop(now, "encoder read error"); return; }
    const bool overrun=checkPhysicalBoundary(now);
    speedSample_.update(rawTicks_,now);
    centreFeedback_.update(applied,rawTicks_,now);
    const uint8_t limit=esc_.limitMask();
    if(limit){
      if(!limitLogged_){
        log("LIMIT","NC open mask=%u; outputs locked",unsigned(limit));
        limitLogged_=true;
      }
      stop(now,limit==3?"both limit switches open":limit==1?"left limit switch open":"right limit switch open");
      stopPending_=false;
      return;
    }
    limitLogged_=false;
    const bool positionKnown = centered && calibrated();
    if(overrun||esc_.trackStopActive())return;
    if(!esc_.healthy()){
      latch(MotorFault::PwmOutput);
      stop(now,esc_.fault()==DshotFault::None?"DShot: вихід недоступний":dshotFaultText(esc_.fault()));
      return;
    }
    if(positionKnown&&stopPending_&&now-stopAt_>=BrakeQuietMs&&now-lastEncoderChange_>=BrakeQuietMs) {
      saveStop(stoppedTarget_,stoppedOrigin_,stoppedDirection_);
      stopPending_=false;
    }
    const bool manualCalibration=mode==Mode::Jog&&calibrationJog_&&(!side_||runtimeShared_);
    if(runtimeShared_&&mode==Mode::Idle&&positionKnown&&!pairCorridor_) {
      const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};
      if(surveyed_&&(!g.contains(side_,position))) {
        surveyed_=false;low_=-g.outer();high_=g.outer();
      }
    }
    if (runtimeShared_ && !surveyed_) updateRuntimeZone(now);
    const float overrunM = side_ && !runtimeShared_ ? SharedOverrunM : 0.0f;
    if(positionKnown&&endpointWarnActive_&&!faulted()&&!referenceInsideLimits()) {
      latch(MotorFault::TrackOverrun);
      endpointWarnActive_=false;stop(now,"endpoint position outside safe geometry");return;
    }
    if (positionKnown && !faulted() && !manualCalibration &&
        (mode!=Mode::Idle || (side_&&!runtimeShared_)) &&
        (position < low_ - overrunM || position > high_ + overrunM)) {
      surveyed_ = false;
      latch(MotorFault::TrackOverrun);
      stop(now, "track boundary overrun");
      return;
    }
    if (!permit || faulted()) { stop(now, "interlock"); return; }
    if (mode == Mode::Idle) return;
    if(mode==Mode::Program && linkedGate_.initialHold()) {
      if(!linkedGate_.consumeInitial()) return;
      started_=lastUpdate_=now;
      if(waiting_)waitAt_=now;
      log("SYNC","linked initial pass released");
    }
    if (reversalWaiting_) {
      if ((mode==Mode::Jog&&now-jogAt_>=ManualJogKeepaliveMs)||now-reversalAt_>=2000U) {
        stop(now,mode==Mode::Jog&&now-jogAt_>=ManualJogKeepaliveMs?
             "link: jog keepalive timeout during reversal":"timeout: reversal did not settle");
        return;
      }
      // Zero output for 500 ms, then at least 200 ms of encoder quiet.
      if (esc_.applied() || now-reversalAt_<700U || !encoderQuiet(now,200U) || fabsf(centreMps())>.02f) return;
      reversalWaiting_ = false;
      started_ = now;
      lastUpdate_ = now;
      if(segment_.active()) {
        const float room=int8_t(direction_)*(target-position);
        if(room<=stopLeadM()+MetresPerTick) {
          if(fabsf(target-position)<=(!BLDC_ENABLE_RADIO&&independentPrecision()?.03f:MetresPerTick))
            stop(now,"already at target after reversal");
          else failEndpoint(now,"target not reached: no safe segment after reversal");
          return;
        }
        segmentStartM_=position;segmentLength_=room;
        configureAdaptiveSegment();
      }
      log("MOVE", "reversal: central encoder quiet, starting");
    }
    const uint32_t elapsed = now - started_;
    if(mode==Mode::Jog&&now-jogAt_>=ManualJogKeepaliveMs) {
      stop(now,"link: jog keepalive timeout");return;
    }
    if(mode==Mode::Jog&&!localManualJog()&&now-jogPressAt_>=ManualJogDurationMs) {
      jogNeedsRelease_=true;
      stop(now,"timeout: maximum manual jog duration");return;
    }
    if(segment_.active())speedCapMps=std::min(speedCapMps,segmentSpeedCeilingMps_);
    if (positionCommand()&&!waiting_&&elapsed>=((mode==Mode::Survey||mode==Mode::Park)?65000U:
          pairCorridor_?PairPhaseTimeoutMs:segmentTimeoutMs(segmentLength_,segment_.active()?segment_.model.peak:presetKmh(speed)/3.6f))) {
      stop(now,"timeout: segment");return;
    }
    const int sign = int8_t(direction_);
    const float physicalLimit=runtimeShared_?runtimeLength_*.5f-HalfWheelbaseM-CalibrationEndReserveM:high_;
    const float boundaryLeft = manualCalibration&&positionKnown?
        physicalLimit-sign*position:
        (sign > 0 ? high_ - position : position - low_);
    if (positionKnown && boundaryLeft <= stopLeadM() &&
        mode == Mode::Jog) { stop(now, "track limit"); return; }

    const bool positioning = positionCommand();
    const bool tickPositioning = positionKnown && ordinaryPositionCommand();
    const double geometricError=sign*(double(target)-position);
    const auto error=tickPositioning?targetTickError(sign):PositionTickError{geometricError,geometricError};
    const float remaining = float(error.actualM);
    const float controlRemaining = float(error.controlM);
    if (positioning) {
      if (!waiting_ && positionKnown && ordinaryPositionCommand() && !endpoint_.active()) {
        const float request=std::min(presetKmh(speed)/3.6f,std::min(speedCapMps,trackingCapMps));
        float plannedBrake;
        if(segment_.active()) {
          plannedBrake=std::max(segment_.model.brakeZone,segment_.model.stoppingRoom(std::max(0.f,sign*centreMps())));
        } else {
          const float startV=startSpeedDkmh/36.f,finishV=finishSpeedDkmh/36.f;
          const auto zones=pairCorridor_?
              adaptiveMotionZones(segmentLength_,decelDm/10.f,tuning,request,startV,finishV,stopLeadM()):
              travelPlan(segmentLength_,decelDm/10.f,request,startV,finishV,tuning,stopLeadM()).zones;
          plannedBrake=zones.brake;
        }
        const float zone=independentPrecision()?std::max(plannedBrake,PrecisionApproach::ZoneM):plannedBrake;
        if(std::min(remaining,boundaryLeft)<=std::max(zone,stopLeadM())) {
          endpoint_.begin(rawTicks_);
          log("ENDPOINT","start x=%+.3f goal=%+.3f",position,target);
        }
      }
      if (waiting_) {
        if (now - waitAt_ >= (program == 2 ? 350U : program == 3 ? 150U : 500U)) {
          if(linkedGate_.active() && !linkedGate_.released(programSegment_+1U)) return;
          const float next = program==1?oppositePendulumEnd(target,automaticLow(),automaticHigh()):nextTarget();
          if (!beginTarget(next, Mode::Program, now)) stop(now, "program ended");
        }
        return;
      }

      const bool precision=precisionActive(sign);
      const float toward=std::max(0.f,sign*centreMps());
      const bool linked=linkedFineApproach();
      // Separate local working points use planned C-D, not a predictive hard cut.
      const bool plannedWorkingMove=!BLDC_ENABLE_RADIO&&independentPrecision()&&segment_.active()&&ordinaryPositionCommand();
      const bool boundarySafetyCut=!plannedWorkingMove&&(linked?
          PrecisionApproach::boundaryBrake(boundaryLeft,toward,stopLeadM()):
          (precision||segment_.active())&&PrecisionApproach::boundaryBrake(boundaryLeft,toward,stopLeadM(),tuning));
      if(boundarySafetyCut&&finalPhase_==FinalPhase::Drive) {
        boundarySafetyCutStarted_=true;
        log("BRAKE","physical boundary safety cut x=%+.3f goal=%+.3f room=%.3f speed=%.2f",
            position,target,boundaryLeft,toward*3.6f);
      }
      const bool requestFinalCut=boundarySafetyCut || (linked?
          controlRemaining<=linkedStopLead(toward,stopLeadM(),tuning.finalCm/100.f):
          !plannedWorkingMove&&precision&&PrecisionApproach::targetBrake(remaining,toward,positionSettleTolerance(),stopLeadM()));
      if(serviceFinalStop(remaining,controlRemaining,now,requestFinalCut))return;
      if (positionKnown && boundaryLeft <= 0) {
        stop(now, "track limit");
        return;
      }
    }
    const bool creeping = finalPhase_ == FinalPhase::RadioCorrection;
    int64_t progress;
    if(centreFeedback_.sample(rawTicks_,now,progress)&&progress<=0){
      latch(progress<0?MotorFault::Reversed:MotorFault::NoFeedback);
      stop(now,progress<0?"feedback: encoder direction reversed":"feedback: no encoder progress");
      return;
    }
    if (now - lastPowered_ < 100) return;
    if (now - lastUpdate_ < 20) return;
    const float updateSeconds = min<uint32_t>(now - lastUpdate_, 50) / 1000.0f;
    lastUpdate_ = now;
    const float liveCap=std::min(speedCapMps,trackingCapMps);
    if(localManualJog()) {
      driveLocalManualJog(sign,liveCap,positionKnown,boundaryLeft,updateSeconds,now);
      return;
    }
    const auto previousPhase=segment_.phase();
    const float targetMps=segment_.active()?
        std::min(liveCap,segment_.update(controlRemaining,elapsed/1000.f,boundaryLeft-(independentPrecision()?.04f:0.f))):
        computeTargetSpeed(sign,positioning,controlRemaining,positionKnown,boundaryLeft,elapsed,creeping,liveCap);
    if(segment_.phase()!=previousPhase)
      log("PLAN","phase=%u x=%+.3f demand=%.2f",unsigned(segment_.phase()),position,targetMps*3.6f);
    if(segment_.active()&&targetMps<=0.f&&elapsed>=100) {
      if(!BLDC_ENABLE_RADIO&&independentPrecision()&&ordinaryPositionCommand()) {
        serviceFinalStop(remaining,controlRemaining,now,true);
      } else failEndpoint(now,"target not reached: speed envelope exhausted");
      return;
    }
    targetCentiKmh=int16_t(std::clamp(std::lround(sign*targetMps*360.f),-32767L,32767L));
    if(!driveCommonDshot(sign,targetMps,updateSeconds,now,speedCapMps))return;
    reportDrive(now,fabsf(targetCentiKmh)/360.f);
  }
 private:
  void applySpeedProfile(const MotionProfile& profile) {
    startSpeedDkmh=profile.start;
    finishSpeedDkmh=profile.finish;
    decelDm=profile.decel;
    tuning=profile.tuning;
  }
  void loadSpeedProfile() {
    const uint32_t began=micros();
    Preferences prefs;
    if(prefs.begin("bldc-motion",true)) {
      if(prefs.isKey("profile_v2")) {
        MotionProfileRecord record{};
        if(prefs.getBytesLength("profile_v2")==sizeof(record)&&
            prefs.getBytes("profile_v2",&record,sizeof(record))==sizeof(record)&&record.valid()) {
          applySpeedProfile(record.profile);
          profileStatus_="Профіль відновлено з NVS.";
        } else profileStatus_="Профіль NVS пошкоджений або несумісний. Діють типові значення.";
      } else if(prefs.isKey("profile_v1")) {
        MotionProfile profile{};
        if(prefs.getBytesLength("profile_v1")==sizeof(profile)&&
            prefs.getBytes("profile_v1",&profile,sizeof(profile))==sizeof(profile)&&profile.valid()) {
          applySpeedProfile(profile);
          profileStatus_="Попередній профіль відновлено з NVS.";
        } else profileStatus_="Попередній профіль NVS пошкоджено. Діють типові значення.";
      }
      prefs.end();
    }
    maxNvsUs_=std::max(maxNvsUs_,uint32_t(micros()-began));
  }
  float computeTargetSpeed(int sign,bool positioning,float remaining,bool positionKnown,float boundaryLeft,
                           uint32_t elapsed,bool creeping,float speedCapMps) const {
    const bool manual = mode == Mode::Jog;
    const bool slowMode = mode == Mode::Survey || mode == Mode::Park;
    float limitMps = min(presetKmh(speed) / 3.6f, speedCapMps);
    if(mode==Mode::Program && linkedGate_.active()) {
      limitMps=std::min(limitMps,presetKmh(speed)/3.6f*linkedScale_);
      if(segmentLength_<=.15f) return linkedFineSpeed(remaining,limitMps,
          PrecisionApproach::boundarySpeed(boundaryLeft,stopLeadM()),finishSpeedDkmh/36.f);
    }
    if (manual) limitMps=min(limitMps,!positionKnown||calibrationJog_||(side_&&!surveyed_)?UnreferencedJogMaxMps:(side_?SharedJogMaxMps:ManualJogMaxMps));
    else if (slowMode) limitMps = min(limitMps, SharedSurveyMps);
    // Short pair corrections may have no feasible cruise zone.
    if(pairCorridor_ && positioning && segmentLength_<=.15f) {
      const float distance=std::min(remaining,boundaryLeft);
      return std::min({limitMps,.10f,std::sqrt(2.f*PairBrakeMps2*std::max(0.f,distance-stopLeadM()))});
    }
    const float startMps = startSpeedDkmh / 36.0f, finishMps = finishSpeedDkmh / 36.0f;
    const float travelled = positioning ? max(0.0f, segmentLength_ - remaining) :
        max(0.0f, sign * (position - segmentStartM_));
    const bool travel=ordinaryPositionCommand()&&!pairCorridor_;
    const TravelPlan plan=travel?travelPlan(segmentLength_,decelDm/10.f,limitMps,startMps,finishMps,tuning,stopLeadM()):TravelPlan{};
    const MotionZones zones=travel?plan.zones:positioning && !slowMode ?
        adaptiveMotionZones(segmentLength_,decelDm/10.f,tuning,limitMps,startMps,finishMps,stopLeadM()) :
        motionZones(positioning ? segmentLength_ : INFINITY,decelDm/10.f,tuning);
    if (travel) limitMps=linkedFineApproach()?std::min(limitMps,std::max(plan.peak,std::max(1.f/3.6f,finishMps))):plan.peak;
    else if (positioning) limitMps=plannedCruise(limitMps,startMps,finishMps,zones,tuning,stopLeadM());
    const float startEnvelope=manual?jogStart(limitMps,elapsed):travel?travelStart(limitMps,startMps,travelled,elapsed/1000.f,zones,tuning):
        tunedStart(limitMps,startMps,travelled,elapsed/1000.f,zones,tuning);
    if(linkedFineApproach()) {
      // Preserve the final speed until the single stop command.
      const float approach=linkedTravelEnd(limitMps,finishMps,remaining,zones,tuning);
      const float end=std::min(limitMps,std::max(1.f/3.6f,finishMps));
      const float demand=remaining<=zones.final?end:std::min(startEnvelope,approach);
      return std::min(demand,PrecisionApproach::boundarySpeed(boundaryLeft,stopLeadM()));
    }
    float targetMps=startEnvelope;
    float distanceLeft = positioning ? remaining : INFINITY;
    if (positionKnown) distanceLeft = min(distanceLeft, boundaryLeft);
    if (isfinite(distanceLeft)) {
      const float approach=travel?travelEnd(limitMps,finishMps,distanceLeft,zones,tuning,stopLeadM()):tunedEnd(limitMps,finishMps,distanceLeft,zones,tuning,stopLeadM());
      targetMps=min(targetMps,approach);
    }
    if (creeping) targetMps = min(limitMps, FinalCreepMps);
    // Keep a small feasible speed on the final slope, outside the stop margin.
    if(endpoint_.active()&&ordinaryPositionCommand()&&distanceLeft>stopLeadM()) {
      const float feasible=std::sqrt(2.f*(tuning.decelDkmh/36.f)*std::max(0.f,distanceLeft-stopLeadM()));
      targetMps=std::max(targetMps,std::min({speedCapMps,presetKmh(speed)/3.6f,FinalCreepMps,feasible}));
    }
    // Avoid creeping below a sustainable speed outside the final stop band.
    if(independentPrecision()&&ordinaryPositionCommand()&&positionKnown) {
      if(precisionActive(sign)) {
        targetMps=std::min(startEnvelope,PrecisionApproach::movingTarget(targetMps,limitMps,distanceLeft,positionSettleTolerance()));
      }
      // Apply the same safety envelope from the first drive tick.
      targetMps=std::min(targetMps,PrecisionApproach::travelCap(remaining,boundaryLeft,stopLeadM(),tuning));
    }
    return targetMps;
  }
  bool localManualJog() const {
    return !BLDC_ENABLE_RADIO&&independentPrecision()&&mode==Mode::Jog&&calibrationJog_;
  }
  void driveLocalManualJog(int sign,float cap,bool positionKnown,float boundaryRoom,
                           float updateSeconds,uint32_t now) {
    cap=std::min(cap,UnreferencedJogMaxMps);
    const float measured=centreMps();
    const float dt=speedSample_.takePeriod();
    if(dt>0)filteredMps_+=dt/(.08f+dt)*(measured-filteredMps_);
    // The physical stopping envelope overrides manual throttle.
    if(positionKnown) {
      if(PrecisionApproach::boundaryBrake(boundaryRoom,std::max(0.f,sign*measured),stopLeadM(),tuning)) {
        stop(now,"manual jog: physical boundary safety cut");return;
      }
      cap=std::min(cap,PrecisionApproach::boundarySpeed(boundaryRoom,stopLeadM(),tuning));
    }
    if(!std::isfinite(measured)||!std::isfinite(cap)||cap<=0.f||
       fabsf(measured)>2.f*UnreferencedJogMaxMps) {
      stop(now,"manual jog: unsafe speed");return;
    }
    const uint32_t poweredMs=jogOutputStarted_?now-jogFirstOutputAt_:0U;
    const unsigned duty=std::min(bldcDutyForDshotCap(localJogRaw(poweredMs)),
                                  bldcDutyCeiling(maxPwm));
    const float scale=std::clamp(1.f-(fabsf(filteredMps_)-cap)/std::max(.05f,cap),.15f,1.f);
    const float desired=duty*scale;
    const unsigned allowed=unsigned(std::clamp(desired,std::max(0.f,float(abs(applied))-200.f*updateSeconds),float(abs(applied))+200.f*updateSeconds));
    if(!duty) {stop(now,"manual jog: no safe output; release button");return;}
    targetCentiKmh=0; // Raw throttle mode has no velocity setpoint.
    outputCause_="manual_jog_raw";
    write(sign*int(allowed),now);
    if(faulted()){stop(now,"DShot output fault");return;}
    if(now-telemetryAt_>=500) {
      telemetryAt_=now;
      log("JOG","raw request=%u applied=%u centre=%.2f cap=%.2f km/h",
          unsigned(localJogRaw(poweredMs)),unsigned(dshotOutput()),measured*3.6f,cap*3.6f);
    }
  }
  bool driveCommonDshot(int sign,float targetMps,float updateSeconds,uint32_t now,float speedCapMps){
    const float dt=speedSample_.takePeriod();
    // Only the central measuring wheel is physical feedback.
    const float measured=centreMps();
    targetMps=std::min(targetMps,speedCapMps);
    if(dt>0)filteredMps_+=dt/(.08f+dt)*(measured-filteredMps_);
    const bool wasHeld=speedCapGuard_.held();
    const bool soloSegment=segment_.active()&&independentPrecision()&&!BLDC_ENABLE_RADIO&&!runtimeShared_&&!pairCorridor_;
    const float guardCap=soloSegment?speedCapMps+2.f/3.6f:speedCapMps;
    const float scale=speedCapGuard_.update(fabsf(measured),fabsf(filteredMps_),guardCap,updateSeconds,
        soloSegment?1.f/3.6f:INFINITY);
    if(soloSegment&&std::max(fabsf(measured),fabsf(filteredMps_))>=speedCapMps+1.f/3.6f)
      targetMps=std::min(targetMps,speedCapMps*.25f);
    if(wasHeld!=speedCapGuard_.held())
      log("SPEED_CAP","%s raw=%.2f filtered=%.2f cap=%.2f km/h",
          wasHeld?"resume":"cut",fabsf(measured)*3.6f,fabsf(filteredMps_)*3.6f,speedCapMps*3.6f);
    if(pairCorridor_|| (!soloSegment&&std::isfinite(speedCapMps)&&speedCapMps<=.60f))targetMps=std::min(targetMps,speedCapMps*.65f);
    if(runtimeShared_&&std::isfinite(speedCapMps))targetMps=std::min(targetMps,speedCapMps*.78f);
    targetMps*=speedCapGuard_.targetScale();
    if(speedCapGuard_.held()||scale<=0){
      rampedTargetMps_=0;integral_=0;
      outputCause_="speed_cut";
      targetCentiKmh=0;write(0,now);return !faulted();
    }
    // Every increase remains rate-limited and bounded by the current distance envelope.
    rampedTargetMps_=std::min(targetMps,rampedTargetMps_+(tuning.accelDkmh/36.f)*updateSeconds);
    targetMps=rampedTargetMps_;
    targetCentiKmh=int16_t(std::lround(sign*targetMps*360.f));
    const float speedError=sign*filteredMps_-targetMps;
    const bool protectiveReduction=scale<1.f||speedError>.5f/3.6f||
        (segment_.active()&&sign*measured>targetMps+.5f/3.6f);
    const float fallRate=segment_.active()&&!protectiveReduction?1.f:INFINITY;
    outputCause_=scale<1.f?"speed_limit":protectiveReduction?"speed_correction":
        segment_.phase()==SegmentPhase::CD?"profile_brake":segment_.active()?"profile_drive":"drive";
    float cap=pwmCeiling(0)*scale;
    if(mode==Mode::Jog)cap=std::min(cap,float(ManualJogHighDuty)/1023.f);
    // Encoder-only PI; no estimated full-throttle speed or feed-forward.
    float duty=encoderSpeedDuty(targetMps,sign*filteredMps_,cap,
      applied?dt:0.f,fabsf(applied)/1023.f,updateSeconds,integral_,
      mode==Mode::Jog?ManualJogDutyRisePerSecond:TravelDutyRisePerSecond,fallRate);
    // Manual starts at 120 when permitted; travel starts at 80.
    if(targetMps>0.f && cap>=1.f/1023.f && !startupOutputSeen_) {
      if(!applied)duty=mode==Mode::Jog?std::min(cap,float(ManualJogStartDuty)/1023.f):1.f/1023.f;
      else startupOutputSeen_=true;
    }
    write(sign*int(std::lround(duty*1023.f)),now);
    if(faulted()){stop(now,"DShot output fault");return false;}
    return true;
  }
  void reportDrive(uint32_t now,float targetMps){
    if(now-telemetryAt_>=500){telemetryAt_=now;
      log("BLDC","DShot=%u goal=%.2f centre=%.2f %s",
          unsigned(dshotOutput()),targetMps*3.6f,centreMps()*3.6f,outputCause_);}
  }
  bool independentPrecision() const { return !side_&&!runtimeShared_&&!pairCorridor_; }
  AdaptiveTravel adaptivePlan(float requested) const {
    // Shared travel retains the coordinator's conservative brake model.
    const float b=std::min(tuning.decelDkmh/36.f,
        runtimeShared_?SharedBrakeEstimateMps2:tuning.brakeEstimate());
    const float reaction=runtimeShared_?SharedReactionSeconds:tuning.reactionMs()/1000.f;
    const float factor=runtimeShared_?std::min(.8f,tuning.boundaryFactor()):tuning.boundaryFactor();
    return planAdaptiveTravel(segmentLength_,requested,startSpeedDkmh/36.f,tuning.startDs/10.f,
        tuning.accelDkmh/36.f,b,reaction,factor,tuning.brakeShare/100.f,stopLeadM(),tuning.accelShare/100.f);
  }
  void configureAdaptiveSegment() {
    segmentRequestedMps_=presetKmh(speed)/3.6f;
    const float distanceCap=independentPrecision()&&!BLDC_ENABLE_RADIO?distanceSpeedCeilingMps(segmentLength_):
        sharedDistanceSpeedCeilingMps(segmentLength_);
    segmentSpeedCeilingMps_=std::min(segmentRequestedMps_,distanceCap);
    if(endpointCorrections_&&!BLDC_ENABLE_RADIO&&independentPrecision()&&mode==Mode::Target)
      segmentSpeedCeilingMps_=std::min(segmentSpeedCeilingMps_,1.f/3.6f);
    const auto plan=adaptivePlan(segmentSpeedCeilingMps_);
    segment_=TravelSegment(segmentStartM_,target,plan,startSpeedDkmh/36.f,tuning.startDs/10.f);
    log("PLAN","A=%+.4f B=%+.4f C=%+.4f D=%+.4f",segment_.a,segment_.b(),segment_.c(),segment_.d);
    log("PLAN","requested=%.2f ceiling=%.2f peak=%.2f brake=%.3f",
        segmentRequestedMps_*3.6f,segmentSpeedCeilingKmh(),plan.peak*3.6f,plan.brakeZone);
  }
  bool linkedMirrored() const {return runtimeShared_&&side_<0&&linkedGate_.active()&&(linkedGate_.seed()&0x80000000U);}
  bool explicitWorkingSpan() const {
    return !BLDC_ENABLE_RADIO&&independentPrecision()&&!linkedGate_.active()&&workingHalfM_>0.f;
  }
  float automaticLow() const {
    if(explicitWorkingSpan())return -workingHalfM_;
    return low_+((independentPrecision()||(runtimeShared_&&linkedGate_.active()))?PrecisionApproach::reserve(low_,high_):0.f);
  }
  float automaticHigh() const {
    if(explicitWorkingSpan())return workingHalfM_;
    return high_-((independentPrecision()||(runtimeShared_&&linkedGate_.active()))?PrecisionApproach::reserve(low_,high_):0.f);
  }
  bool lowGoal(float metres) const { return metres==low_||metres==automaticLow(); }
  bool highGoal(float metres) const { return metres==high_||metres==automaticHigh(); }
  bool precisionActive(int sign) const {
    return independentPrecision()&&ordinaryPositionCommand()&&endpoint_.active()&&!waiting_&&
        finalPhase_==FinalPhase::Drive&&sign*(target-position)<=PrecisionApproach::ZoneM;
  }
  bool ordinaryPositionCommand() const { return mode == Mode::Target || mode == Mode::Program; }
  PositionTickError targetTickError(int sign) const {
    return centralTargetError(double(target)-calibrationM_,sign,rawTicks_,MetresPerTick);
  }
  // Accept a quiet short stop, not an overshoot or a stall away from the target.
  static constexpr float PositionSettleToleranceM = .03f;
  static constexpr float PositionNumericToleranceM = .000001f;
  float positionSettleTolerance() const {
    return mode==Mode::Program && linkedGate_.active()?LinkedPositionToleranceM:PositionSettleToleranceM;
  }
  bool linkedFineApproach() const {
    return mode==Mode::Program && linkedGate_.active();
  }
  float stopLeadM() const { return tuning.stopMm/1000.f; }
  float pwmCeiling(unsigned) const { return maxPwm / 100.0f; }
  void logEndpoint(uint32_t now,const char* why) {
    auto& r=endpointReport_;r=EndpointReport{};
    r.valid=true;r.at=now;r.position=position;r.target=target;
    r.remaining=target-position;
    r.boundaryBrake=boundarySafetyCutStarted_;
    r.brakeAt=brakeAt_;r.brakePosition=brakePosition_;r.brakeKmh=brakeKmh_;
    r.fault=uint8_t(fault);
    log("ENDPOINT","result fault=%u",unsigned(r.fault));
    r.ticks=endpoint_.travel(rawTicks_);r.speedKmh=centreMps()*3.6f;
    log("ENDPOINT","centre ticks=%lld speed=%+.2f remain=%+.3f (%s)",
        (long long)r.ticks,r.speedKmh,r.remaining,why);
  }
  void failEndpoint(uint32_t now,const char* reason) {
    const bool known=encoderReady&&hardwareReady_&&!faulted()&&referenceInsideLimits();
    if(known&&(!pairCorridor_||!BLDC_ENABLE_RADIO)) {
      if(BLDC_ENABLE_RADIO){endpointWarnSerial_=nextRecoverySerial(endpointWarnSerial_);endpointWarnActive_=true;}
      else endpointWarnActive_=false;
      log("WARN","endpoint stopped short; reference retained; new command required");
    } else latch(MotorFault::TargetNotReached);
    stop(now,reason);
  }
  enum class FinalPhase : uint8_t { Drive, Brake, RadioCorrection };
  bool serviceFinalStop(float remaining, float controlRemaining, uint32_t now,bool requestFinalCut=false) {
    const bool ordinary = ordinaryPositionCommand();
    const bool fine=linkedFineApproach();
    const float tolerance=ordinary?(segment_.active()?std::min(positionSettleTolerance(),segmentLength_*.25f):
        positionSettleTolerance()):mode==Mode::Park?ParkToleranceM:TargetToleranceM;
    const bool localTolerance=!BLDC_ENABLE_RADIO&&independentPrecision()&&!runtimeShared_&&!pairCorridor_&&!fine;
    const bool quietNearTarget = ordinary && (localTolerance?fabsf(remaining)<=tolerance:remaining>=0&&remaining<=tolerance) && now - started_ >= 100U &&
        now - lastEncoderChange_ >= 100U &&
        fabsf(centreMps()) <= .02f;
    if (finalPhase_ == FinalPhase::Drive && !BLDC_ENABLE_RADIO && independentPrecision() && segment_.active() && ordinary && remaining > MetresPerTick && !requestFinalCut && !quietNearTarget) return false;
    if (finalPhase_ == FinalPhase::Drive && (fine || controlRemaining > stopLeadM()) &&
        !quietNearTarget && !requestFinalCut) return false;
    if (finalPhase_ == FinalPhase::Drive) finalStartedAt_ = now;
    if (now - finalStartedAt_ >= FinalApproachTimeoutMs) {
      if(ordinary)failEndpoint(now,"target not reached: braking timeout");
      else stop(now, "braking or creep timed out");
      return true;
    }
    if (finalPhase_ == FinalPhase::Drive ||
        (finalPhase_ == FinalPhase::RadioCorrection && (remaining <= tolerance || (fine&&requestFinalCut)))) {
      targetCentiKmh = 0;
      outputCause_=boundarySafetyCutStarted_?"boundary_brake":"target_brake";
      finalPhase_ = FinalPhase::Brake;
      if(linkedGate_.active())rampedTargetMps_=0.f;
      lastPowered_ = brakeAt_ = now;
      brakePosition_=position;brakeKmh_=centreMps()*3.6f;
      integral_=0;
      write(0,now);
      log("BRAKE", "DShot 0 (%s) remaining=%.3f m",
           boundarySafetyCutStarted_?"physical boundary safety cut":"final target stop",remaining);
      if (faulted()) stop(now, "DShot output error");
      return true;
    }
    if (finalPhase_ == FinalPhase::RadioCorrection) return false;
    if (now - brakeAt_ < BrakeQuietMs || now - lastEncoderChange_ < BrakeQuietMs) return true;
    if (BLDC_ENABLE_RADIO && mode == Mode::Park && fabsf(remaining) > tolerance) {
      if (parkCorrections_ >= ParkCorrectionLimit) {
        stop(now, "park correction limit");
        return true;
      }
      ++parkCorrections_;
      direction_ = target > position ? Direction::Right : Direction::Left;
      finalPhase_ = FinalPhase::RadioCorrection;
      brakeAt_ = now;
      log("PARK", "correction=%u remaining=%+.3f m", parkCorrections_, target - position);
      return true;
    }
    if (BLDC_ENABLE_RADIO && remaining > tolerance && (mode == Mode::Park || mode == Mode::Survey)) {
      finalPhase_ = FinalPhase::RadioCorrection;
      brakeAt_ = now;
      log("BRAKE", "wheels stopped short; creep remaining=%.3f m", remaining);
      return true;
    }
    if (mode == Mode::Survey && fabsf(remaining) <= TargetToleranceM) {
      surveyed_ = true;
      log("ENCODER", "shared cable survey complete at %.3f m", position);
    }
    if (ordinary) {
      // Only working-range program endpoints accept tolerance on either side.
      const bool workingRangeEnd=mode==Mode::Program&&independentPrecision()&&
          (target==automaticLow()||target==automaticHigh());
      const bool localEnd=!BLDC_ENABLE_RADIO&&workingRangeEnd&&referenceInsideLimits()&&!boundarySafetyCutStarted_;
      const float settledTolerance=linkedFineApproach()?LinkedStopAcceptanceM:localTolerance?.03f:localEnd?std::max(tolerance,.05f):tolerance;
      const float overshootTolerance=linkedFineApproach()?settledTolerance:(workingRangeEnd||localTolerance)&&referenceInsideLimits()?settledTolerance:PositionNumericToleranceM;
      if(linkedFineApproach()) {
        if(!linkedStopAccepted(remaining,referenceInsideLimits())) {
          failEndpoint(now,"linked target outside settled tolerance");
          return true;
        }
        if(fabsf(remaining)>tolerance)
          log("SYNC","settled offset=%+.3f m (outside 2 mm target)",remaining);
      }
      if(localTolerance&&mode==Mode::Target&&fabsf(remaining)>settledTolerance&&
          endpointCorrections_<2&&referenceInsideLimits()&&!boundarySafetyCutStarted_&&
          !faulted()&&fabsf(centreMps())<=.02f&&fabsf(remaining)<=.20f) {
        const float goal=target;
        ++endpointCorrections_;
        if(beginTarget(goal,Mode::Target,now)) {
          log("ENDPOINT","correction %u goal=%+.3f",unsigned(endpointCorrections_),goal);
          return true;
        }
      }
      const bool pendulumOvershoot=localEnd&&localTolerance&&program==1&&!faulted()&&
          !linkedGate_.active()&&remaining < -overshootTolerance&&remaining>=-.50f;
      if(pendulumOvershoot)log("WARN","pendulum overshoot=%+.3f m; continuing",-remaining);
      if ((!pendulumOvershoot&&remaining < -overshootTolerance) || remaining > settledTolerance || mode == Mode::Target) {
        if(remaining>settledTolerance)failEndpoint(now,boundarySafetyCutStarted_?
            "target not reached after physical boundary safety cut":"target not reached after final target stop");
        else if(remaining < -overshootTolerance)failEndpoint(now,"target not reached: overshot");
        else stop(now,"at target, wheels stopped");
        return true;
      }
    } else {
      stop(now, remaining < -TargetToleranceM ? "target overshot" : remaining > tolerance ? "stopped short; no automatic restart" : "at target, wheels stopped");
      return true;
    }
    if(endpoint_.active())logEndpoint(now,"segment complete");
    endpoint_.reset();
    saveStop(target, segmentStartM_, int8_t(direction_));
    logMoveEnd(now,"segment complete");
    log("PROGRAM","id=%u segment=%lu reached D",unsigned(program),(unsigned long)programSegment_);
    waiting_ = true;
    waitAt_ = now;
    return true;
  }
  const char *directionName() const { return direction_ == Direction::Right ? "RIGHT" : "LEFT"; }
  void logMoveEnd(uint32_t now, const char *reason) {
    log("MOVE", "END at=%+.3f m %lu ms (%s)", position, (unsigned long)(now - started_), reason);
  }
  bool positionCommand() const { return mode == Mode::Target || mode == Mode::Program || mode == Mode::Survey || mode == Mode::Park; }
  void saveStop(float commanded, float origin, int8_t direction) {
    log("POSITION", "target=%.3f m measured=%.3f m error=%+.1f cm travel=%+.3f m",
        commanded, position, direction * (position - commanded) * 100.0f, position - origin);
    if (lowGoal(commanded) || highGoal(commanded)) {
      const bool right = highGoal(commanded);
      const float axleTarget = commanded + (right ? HalfWheelbaseM : -HalfWheelbaseM);
      const float axlePosition = wheelPosition(right);
      log("AXLE", "%s target=%+.3f m measured=%+.3f m error=%+.1f cm",
          right ? "RIGHT" : "LEFT", axleTarget, axlePosition, (axlePosition - axleTarget) * 100.0f);
    }
  }
  bool validDirection(Direction d) const { return d == Direction::Left || d == Direction::Right; }
  bool refreshEncoder(uint32_t now){
    const uint32_t began=micros();
    int64_t current;
    const bool read=encoder_.read(current)||encoder_.read(current);
    maxEncoderUs_=std::max(maxEncoderUs_,uint32_t(micros()-began));
    if(!read){
      encoderReady=false;
      centered=surveyed_=stopPending_=false;
      lastEncoderChange_=now;
      latch(MotorFault::EncoderRead);
      return false;
    }
    if(!encoderReady||rawTicks_!=current)lastEncoderChange_=now;
    rawTicks_=current;
    encoderReady=true;
    if(centered)position=float(centralPositionM(calibrationM_,rawTicks_,MetresPerTick));
    return true;
  }
  void resetCentreSample(uint32_t now) {
    encoder_.zero();
    rawTicks_=0;
    speedSample_.reset(0,now);
    lastEncoderChange_=now;
    integral_=filteredMps_=0;
    centreFeedback_.reset();
  }
  bool checkPhysicalBoundary(uint32_t now) {
    if(!centered||(!BLDC_ENABLE_RADIO&&independentPrecision()?fabsf(position)<=physicalCentreLimit():withinTrackCentre(position,trackLength(),HalfWheelbaseM)))return false;
    const bool first=esc_.latchTrackStop();
    surveyed_=false;
    if(first)log("LIMIT","TrackOverrun: centre=%+.4f m limit=%.4f m raw=%lld mode=%u",
        position,physicalCentreLimit(),(long long)rawTicks_,unsigned(mode));
    stop(now,"emergency STOP: TrackOverrun",first);
    return true;
  }
  void latch(MotorFault reason) {
    if (fault!=MotorFault::None) return;
    fault = reason;
    faultAt_ = millis();
    log("FAULT", "%s", motorFaultMessage(reason));
  }
  bool start(Mode modeWanted, Direction direction, uint32_t now, bool calibration=false) {
    if (esc_.limitMask()) return false;
    if (!refreshEncoder(now)) { stop(now, "encoder read error before start"); return false; }
    if(checkPhysicalBoundary(now)||esc_.trackStopActive())return false;
    const bool manual=modeWanted==Mode::Jog && calibration && (!side_ || runtimeShared_);
    if(!manual&&centered&&(!side_||runtimeShared_)&&
       (position<low_||position>high_))return false;
    // The coordinator grants a calibration permit before the next motor tick.
    if (!ready() || (!permitted_ && !manual) ||
        (!manual && ((!side_ && !centered) || (runtimeShared_ && (!centered || !surveyed_))))) return false;
    const bool reversing = lastDriveSign_ != 0 && int8_t(direction) != lastDriveSign_;
    if (mode != Mode::Idle && !waiting_) stop(now, "replaced");
    reversalWaiting_ = reversing;
    if(reversing) write(0,now);
    reversalAt_ = now;
    if (reversalWaiting_) log("MOVE", "reversal: waiting for quiet wheels");
    stopPending_ = false;
    mode = modeWanted;
    targetCentiKmh = 0;
    segment_=TravelSegment{};
    targetRejectReason_=nullptr;
    direction_ = direction;
    started_ = now;
    segmentStartM_ = position;
    rampedTargetMps_=0;boundarySafetyCutStarted_=false;startupOutputSeen_=false;speedCapGuard_.reset();
    waiting_ = false;
    finalPhase_ = FinalPhase::Drive;
    
    endpoint_.reset();endpointReport_=EndpointReport{};endpointWarnActive_=false;
    brakeAt_=0;brakePosition_=brakeKmh_=0;
    integral_=0;filteredMps_=centreMps();
    centreFeedback_.reset();
    return true;
  }
  bool beginTarget(float metres, Mode m, uint32_t now) {
    if(!refreshEncoder(now)||checkPhysicalBoundary(now)||faulted()||
        !centered||(!BLDC_ENABLE_RADIO&&independentPrecision()?fabsf(metres)>physicalCentreLimit():!withinTrackCentre(metres,trackLength(),HalfWheelbaseM))||
        (side_&&!surveyed_&&m!=Mode::Survey)||
        !isfinite(metres) || metres < low_ - RailCommandToleranceM || metres > high_ + RailCommandToleranceM) return false;
    if (metres <= low_ + RailCommandToleranceM) metres = low_;
    else if (metres >= high_ - RailCommandToleranceM) metres = high_;
    if(independentPrecision()&&(m==Mode::Target||m==Mode::Program)) {
      const float safe=std::clamp(metres,automaticLow(),automaticHigh());
      if(safe!=metres)log("MOVE","working range clamp: requested=%+.3f goal=%+.3f",metres,safe);
      metres=safe;
    }
    const float current = position;
    const bool linked=m==Mode::Program&&linkedGate_.active();
    const bool adaptive=(m==Mode::Target||m==Mode::Program)&&!linked&&!pairCorridor_&&
        (independentPrecision()||runtimeShared_);
    const float distance=fabsf(metres-current);
    const float atTolerance=adaptive?(!BLDC_ENABLE_RADIO&&independentPrecision()?.03f:MetresPerTick*.5f):linked?LinkedPositionToleranceM:
        m==Mode::Park?ParkToleranceM:TargetToleranceM;
    if(distance<=atTolerance) {
      if(m==Mode::Program) {
        if(!start(m,metres>=current?Direction::Right:Direction::Left,now))return false;
        target=metres;segmentLength_=0.f;waiting_=true;waitAt_=now;
        ++programSegment_;
        log("PROGRAM","id=%u segment=%lu already at D",unsigned(program),(unsigned long)programSegment_);
        return true;
      }
      stop(now,"already at target");
      target=metres;
      return true;
    }
    if(adaptive&&distance<=stopLeadM()+MetresPerTick) {
      targetRejectReason_="Відрізок коротший за запас зупинки й один відлік енкодера.";
      log("CMD_REJECT","short move %.4f m; minimum %.4f m",distance,stopLeadM()+MetresPerTick);
      return false;
    }
    if (!start(m, metres > current ? Direction::Right : Direction::Left, now)) return false;
    segmentStartM_ = position;
    segmentLength_ = fabsf(metres - current);
    target = metres;
    if(m==Mode::Program)log("MOVE","program=%u segment=%lu",unsigned(program),(unsigned long)++programSegment_);
    log("MOVE", "START %s from=%+.3f m target=%+.3f m distance=%.3f m",
        directionName(), segmentStartM_, target, segmentLength_);
    if (m == Mode::Target || m == Mode::Program) {
      const float request=presetKmh(speed)/3.6f;
      if(adaptive) {
        configureAdaptiveSegment();
      } else {
        const float startV=startSpeedDkmh/36.f,finishV=finishSpeedDkmh/36.f;
        const auto plan=travelPlan(segmentLength_,decelDm/10.f,request,startV,finishV,tuning,stopLeadM());
        const auto zones=pairCorridor_?adaptiveMotionZones(segmentLength_,decelDm/10.f,tuning,request,startV,finishV,stopLeadM()):plan.zones;
        const float cap=pairCorridor_?plannedCruise(request,startV,finishV,zones,tuning,stopLeadM()):plan.peak;
        log("MOVE","COORDINATED req=%.1f goal=%.2f brake=%.2fm",request*3.6f,cap*3.6f,zones.brake);
      }
    }
    return true;
  }
  float nextTarget() {
    if(program!=2 && linkedGate_.active()) {
      linkedNormTarget_=linkedRandomTarget(program,linkedGate_.seed(),programSegment_,linkedNormTarget_,LimitM);
      const float low=automaticLow(),high=automaticHigh();
      return (low+high)*.5f+(linkedMirrored()?-linkedNormTarget_:linkedNormTarget_)*(high-low)*.5f;
    }
    if (program != 2) return nextProgramTarget(program, position, automaticLow(), automaticHigh(), distanceScale());
    if (ladderCentering_) {
      ladderCentering_ = false;
      if(runtimeShared_&&linkedGate_.active())return ladderCenterM_;
    }
    return ladderStepState_.next(ladderCenterM_,ladderStepM_,ladderMaxRadiusM_,linkedMirrored());
  }
  float distanceScale() const { return max(0.05f, (high_ - low_) / (2.0f * LimitM)); }
  void write(int val,uint32_t now){
    if(faulted()||esc_.limitMask())val=0;
    int ceiling=int(bldcDutyCeiling(maxPwm));
    if(mode==Mode::Jog)ceiling=std::min(ceiling,int(ManualJogHighDuty));
    val=std::clamp(val,-ceiling,ceiling);
    if(!esc_.command(val,mode==Mode::Jog)){
      if(!esc_.limitMask()&&!esc_.trackStopActive()&&!esc_.shutdownLatched())latch(MotorFault::PwmOutput);
      esc_.command(0);
    }
    if(!val||faulted()){
      applied=0;
      centreFeedback_.update(0,rawTicks_,now);
    }
  }
  uint8_t parkCorrections_ = 0, endpointCorrections_ = 0;
  uint32_t faultAt_ = 0, reversalAt_ = 0;
  bool reversalWaiting_ = false;
  int8_t lastDriveSign_=0;
  bool stopPending_ = false;
  uint32_t stopAt_ = 0;
  float stoppedTarget_ = 0, stoppedOrigin_ = 0;
  int8_t stoppedDirection_ = 0;
  int side_ = 0;
  bool runtimeShared_=false, pairCorridor_=false, calibrationJog_=false;
  float runtimeLength_=SharedCableM, separateLength_=2*TrackHalfLengthM;
  float workingHalfM_=0.f;
  bool surveyed_ = false;
  float low_ = -LimitM, high_ = LimitM, calibrationM_ = 0;
  float ladderCenterM_ = 0, ladderMaxRadiusM_ = 0, ladderStepM_ = 2.0f;
  LadderStep ladderStepState_;
  bool ladderCentering_ = false;
  float segmentStartM_ = 0, segmentLength_ = 0;
  static constexpr float MetresPerTick=1.f/CentreCountsPerM;
  Encoder encoder_;
  bool encoderReverse_=BLDC_ENCODER_REVERSE;
  DshotPair esc_;
  const uint8_t hardPwmCeiling_;
  uint16_t rawCeiling_=1000;
  bool limitLogged_=false;
  MotorFeedbackCheck centreFeedback_;
  EndpointProgress endpoint_;
  EndpointReport endpointReport_;
  uint32_t endpointWarnSerial_=0;
  bool endpointWarnActive_=false;
  SpeedCapGuard speedCapGuard_;
  int64_t rawTicks_=0;
  CentreSpeedSample speedSample_;
  float integral_=0,filteredMps_=0,rampedTargetMps_=0;
  bool boundarySafetyCutStarted_=false, startupOutputSeen_=false;
  bool hardwareReady_ = false, permitted_ = false, waiting_ = false;
  Direction direction_ = Direction::Right;
  FinalPhase finalPhase_ = FinalPhase::Drive;
  TravelSegment segment_;
  float segmentRequestedMps_=0,segmentSpeedCeilingMps_=0;
  const char* outputCause_="idle";
  const char* targetRejectReason_=nullptr;
  const char* profileStatus_="Діє типовий профіль.";
  uint32_t maxEncoderUs_=0,maxNvsUs_=0;
  uint32_t programSegment_=0;
  IndependentProgramGate linkedGate_;
  float linkedScale_=1.f,linkedNormTarget_=0.f;
  static constexpr uint32_t ManualJogKeepaliveMs=500,ManualJogDurationMs=30000;
  bool jogNeedsRelease_=false;
  uint32_t started_ = 0, lastEncoderChange_ = 0, jogAt_ = 0;
  uint32_t jogPressAt_=0, jogFirstOutputAt_=0;
  bool jogOutputStarted_=false;
  uint32_t lastPowered_ = 0, lastUpdate_ = 0, waitAt_ = 0, telemetryAt_ = 0;
  uint32_t finalStartedAt_ = 0, brakeAt_ = 0;
  float brakePosition_=0,brakeKmh_=0;
};

}
