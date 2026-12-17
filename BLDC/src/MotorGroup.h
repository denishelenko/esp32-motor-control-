#pragma once
#include <Preferences.h>
#include "MotionTypes.h"
#include "MotorOutput.h"
#include "DshotPair.h"
#include "SpeedProfile.h"
#include "AdaptiveTravel.h"
#include "SpeedController.h"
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
  int64_t count[2]{};
  float countsPerSecond[2]{};
  uint8_t speed = DefaultSpeedPreset, program = 1;
  explicit MotorGroup(uint8_t ceiling = DriverPwmCeilingPercent)
    : maxPwm(ceiling<BLDC_DEFAULT_DUTY_PERCENT?ceiling:BLDC_DEFAULT_DUTY_PERCENT), hardPwmCeiling_(ceiling) {}
  uint8_t maxPwm;
  uint8_t hardPwmCeiling() const {return hardPwmCeiling_;}
  uint16_t dshotLimit() const {return bldcDshotValue(bldcDutyCeiling(maxPwm));}
  uint16_t dshotOutput() const {return bldcDshotValue(unsigned(abs(esc_.applied())));}
  bool setDshotLimit(uint8_t percent,uint32_t now) {
    if(percent>hardPwmCeiling_||mode!=Mode::Idle||softStopping_||
       esc_.applied()||applied[0]||applied[1]||!wheelsQuiet(now,ReferenceQuietMs))return false;
    maxPwm=percent;
    integral_[0]=integral_[1]=0;
    log("BLDC","DShot limit %u%% = %u",unsigned(maxPwm),unsigned(dshotLimit()));
    return true;
  }
  const char* lastStopReason = "";
  uint32_t lastStopAt = 0;
  Mode mode = Mode::Idle;
  float position = 0, target = 0;
  int16_t targetCentiKmh = 0;
  int16_t applied[2]{};
  bool centered = false, encodersReady = false;
  float referencePosition() const { return referenceM_; }
  float centreDistanceFromReference() const { return float(countFromReference(0))*metersPerCount_[0]; }
  float fromReference() const { return side_ && !runtimeShared_ ? -side_ * (position - referenceM_) : position - referenceM_; }
  int64_t countFromReference(unsigned index) const { return count[index] - origin_[index]; }
  float wheelPosition(bool right) const {
    const unsigned index = right == Motor1OnRight ? 0 : 1;
    return referenceM_ + float(count[index] - origin_[index]) * metersPerCount_[index] +
        (right ? HalfWheelbaseM : -HalfWheelbaseM);
  }
  bool faulted() const { return fault != MotorFault::None; }
  bool voltageGraceEligible() const {
    return independentPrecision()&&(mode==Mode::Program||mode==Mode::Target)&&
        !waiting_&&!reversalWaiting_&&!softStopping_&&finalPhase_==FinalPhase::Drive&&
        (applied[0]||applied[1]);
  }
  MotorFault fault = MotorFault::None;
  uint8_t faultMotor = 0;
  uint32_t stopSequence=0;
  DriveTracePoint stopPoint{};
  const EndpointReport& endpointReport() const{return endpointReport_;}
  uint32_t endpointWarning() const{return endpointWarnActive_?endpointWarnSerial_:0;}
  float traceCountsPerM(unsigned i) const {return countsPerMeter_[i];}
  float traceTicksPerTurn(unsigned i) const {return wheelTurnMetres_[i]*countsPerMeter_[i];}
  float traceReferenceCps(unsigned) const {return 0.f;} // Legacy log field: not measured.
  int traceDirection() const {return int8_t(direction_);}
  DriveTracePoint tracePoint(uint32_t now) const {
    DriveTracePoint p{}; p.at=now; p.speedAgeMs=now-sampledAt_;
    p.position=position;p.target=target;p.positionValid=centered&&calibrated();p.encoderValid=encodersReady;
    p.wheel[0]=wheelPosition(false);p.wheel[1]=wheelPosition(true);
    p.mode=uint8_t(mode);p.program=program;p.direction=int8_t(direction_);
    p.phase=softStopping_?5:reversalWaiting_?3:waiting_?4:uint8_t(finalPhase_);
    p.fault=uint8_t(fault);p.faultMotor=faultMotor;
    p.requestedKmh=mode==Mode::WheelTest?1.f:presetKmh(speed);p.profileKmh=targetCentiKmh/100.f;
    p.saturationRef=0.f;
    for(unsigned i=0;i<2;++i){p.raw[i]=count[i];p.relative[i]=countFromReference(i);p.speedKmh[i]=wheelMps(i)*3.6f;
      p.rpm[i]=NAN;
      p.effectiveKmh[i]=effectiveTargetKmh_[i];p.trimKmh[i]=0.f;
      p.pi[i]=integral_[i];p.pwm[i]=applied[i];}
    return p;
  }

  void begin(int side,bool) {
    settings_=Motors; side_=side;
    if(side_){low_=side_<0?-SharedOuterM:SharedInnerM;high_=side_<0?-SharedInnerM:SharedOuterM;}
    for(unsigned i=0;i<2;++i){
      countsPerMeter_[i]=CentreCountsPerM;
      metersPerCount_[i]=1.f/CentreCountsPerM;
      wheelTurnMetres_[i]=WheelCircumferenceMm/1000.f;
    }
    encodersReady=encoder_.begin(Motors[0]);
    Preferences prefs;
    if (prefs.begin("bldc-encoder", true)) {
      encoderReverse_=prefs.getBool("reverse_v2", BLDC_ENCODER_REVERSE);
      prefs.end();
    }
    if(encodersReady) encoder_.setReverse(encoderReverse_);
    const bool output=esc_.begin();
    pwmReady_[0]=pwmReady_[1]=output; hardwareReady_=encodersReady&&output;
    if(!encodersReady)latch(MotorFault::EncoderRead);
    if(!output)latch(MotorFault::PwmOutput);
    loadSpeedProfile();
    lastEncoderChange_=lastPowered_=sampledAt_=millis();
    log("BLDC","central encoder DShot300 enable=%d diameter=%.2f ticks/turn=%.1f",
       int(BLDC_ENABLE_MOTION),double(WheelDiameterMm),double(BLDC_ENCODER_COUNTS_PER_TURN));
  }
  bool encoderReverse() const { return encoderReverse_; }
  bool setEncoderReverse(bool reverse,uint32_t now) {
    if(!encodersReady||runtimeShared_||side_||pairCorridor_||!refreshEncoders(now)||
       !pairQuiet(now)||now-lastPowered_<ReferenceQuietMs) return false;
    if(reverse==encoderReverse_) return true;
    Preferences prefs;
    if(!prefs.begin("bldc-encoder",false)) return false;
    const bool saved=prefs.putBool("reverse_v2",reverse)==1;
    prefs.end();
    if(!saved) return false;
    encoder_.setReverse(reverse);
    encoderReverse_=reverse;
    int64_t current=0;
    encoder_.read(current);
    for(unsigned i=0;i<2;++i){
      count[i]=sampledCounts_[i]=current;
      origin_[i]=0;
      countsPerSecond[i]=integral_[i]=sharedFilteredMps_[i]=0;
    }
    centered=surveyed_=stopPending_=false;
    position=target=referenceM_=0;
    sampledAt_=lastEncoderChange_=now;
    speedSampleSeconds_=0;
    centreFeedback_.reset();
    log("ENCODER","reverse=%d; reference invalidated",int(reverse));
    return true;
  }
  bool calibrated() const {
    return countsPerMeter_[0] > 0 && countsPerMeter_[1] > 0;
  }
  float selectedSpeedCapMps() const {
    return speedPreset(speed) ? presetKmh(speed)/3.6f : 0.f;
  }
  // Reserved legacy command cannot alter the hardware ceiling.
  bool setSpeedProfile(uint8_t start, uint32_t finish, float rampMetres, const MotionTuning& nextTuning = MotionTuning{}) {
    if (mode!=Mode::Idle||applied[0]||applied[1]||!wheelsQuiet(millis(),ReferenceQuietMs)||
        !(rampMetres>=MinDecelDm/10.f&&rampMetres<=MaxDecelDm/10.f)||
        finish>MaxProfileSpeedDkmh||nextTuning.finalCm/100.f>=rampMetres)return false;
    const StoredSpeedProfile profile{start,uint8_t(finish),uint8_t(lroundf(rampMetres*10.f)),nextTuning};
    if(!validSpeedProfile(profile))return false;
    Preferences prefs;
    if(!prefs.begin("bldc-motion",false))return false;
    const bool saved=prefs.putBytes("profile_v1",&profile,sizeof(profile))==sizeof(profile);
    prefs.end();
    if(!saved)return false;
    applySpeedProfile(profile);
    log("SPEED","model b=%.1f reaction=%u factor=%.2f gain=%.1f",tuning.brakeEstimate(),tuning.reactionMs(),tuning.boundaryFactor(),tuning.approachGain());
    log("SPEED", "start=%.1f km/h finish=%.1f km/h decel=%.1f m", start / 10.0f, finish / 10.0f, decelDm / 10.0f);
    return true;
  }
  bool setTrackLength(float totalMetres) {
    if (side_ || mode != Mode::Idle || !isfinite(totalMetres) ||
        totalMetres < MinTrackLengthM || totalMetres > MaxTrackLengthM) return false;
    const float centreLimit = totalMetres * 0.5f - HalfWheelbaseM;
    if (centreLimit <= 0 || (centered && (wheelPosition(false) < -totalMetres * 0.5f ||
        wheelPosition(true) > totalMetres * 0.5f))) return false;
    low_ = -centreLimit;
    high_ = centreLimit;
    separateLength_ = totalMetres;
    target = constrain(target, low_, high_);
    log("TRACK", "total=%.3f m centre limits=%+.3f..%+.3f m", totalMetres, low_, high_);
    return true;
  }
  float trackLength() const { return runtimeShared_ ? runtimeLength_ : side_ ? SharedCableM : (high_ - low_) + WheelbaseMm / 1000.0f; }
  bool configureSharedCable(bool enabled,float length,int side,uint32_t now) {
    if ((side_ && !runtimeShared_) || (side != -1 && side != 1) ||
        !refreshEncoders(now) || !canResetReference(now)) return false;
    const RuntimeSharedGeometry g{length,WheelbaseMm/1000.f};
    if (enabled && !g.valid()) return false;
    if (pairCorridor_) return false;
    if (runtimeShared_ == enabled && (!enabled || fabsf(length-runtimeLength_)<.001f)) return true;
    // Keep encoder origins and the physical centre across mode changes.
    if (centered) position=(wheelPosition(false)+wheelPosition(true))*.5f;
    if (enabled) {
      if (centered && !faulted() && (leftCentreEstimate() < -g.outer() ||
          rightCentreEstimate() > g.outer())) return false;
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
  float leftCentreEstimate() const {
    return std::min(wheelPosition(false)+HalfWheelbaseM,wheelPosition(true)-HalfWheelbaseM);
  }
  float rightCentreEstimate() const {
    return std::max(wheelPosition(false)+HalfWheelbaseM,wheelPosition(true)-HalfWheelbaseM);
  }
  float wheelMismatchLimit() const {return runtimeShared_?SharedWheelFaultM:.50f;}
  void updateRuntimeZone(uint32_t now) {
    if(!runtimeShared_ || surveyed_ || pairCorridor_ || !centered || faulted() ||
        mode!=Mode::Idle || !wheelsQuiet(now,ReferenceQuietMs)) return;
    const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};
    const float l=wheelPosition(false)+HalfWheelbaseM,r=wheelPosition(true)-HalfWheelbaseM;
    if(g.contains(side_,position)&&std::min(l,r)>=g.low(side_)&&std::max(l,r)<=g.high(side_)&&fabsf(l-r)<SharedWheelFaultM) {
      low_=g.low(side_);high_=g.high(side_);surveyed_=true;
      log("SHARED","zone ready %.3f..%.3f",low_,high_);
    }
  }
  bool recoverPairCorridor(uint32_t now) {
    if(!runtimeShared_||!refreshEncoders(now)||!pairQuiet(now))return false;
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
    return mode==Mode::Idle && !applied[0] && !applied[1] &&
        wheelsQuiet(now,PairQuietMs) && fabsf(wheelMps(0))<=.02f;
  }
  bool configurePairCorridor(bool enabled,uint32_t now,bool alignment=false) {
    if (!runtimeShared_ || !centered || (!surveyed_ && !alignment) || !ready() ||
        !refreshEncoders(now) || !pairQuiet(now)) return false;
    const PairGeometry g{runtimeLength_,WheelbaseMm/1000.f};
    if (!g.valid()) return false;
    const RuntimeSharedGeometry normal{runtimeLength_,WheelbaseMm/1000.f};
    if(enabled && alignment &&
       (leftCentreEstimate() < -g.outer() ||
        rightCentreEstimate() > g.outer())) return false;
    if (!enabled && (!normal.contains(side_,position) ||
        leftCentreEstimate()<normal.low(side_) ||
        rightCentreEstimate()>normal.high(side_))) return false;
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
  float wheelMps(unsigned i) const { return countsPerSecond[i] * metersPerCount_[i]; }
  uint8_t limitMask() const {return esc_.limitMask();}
  bool ready() const { return maxPwm>0 && !esc_.limitMask() && BLDC_ENABLE_MOTION && hardwareReady_ && encodersReady && calibrated() && selectedSpeedCapMps()>0 && esc_.ready() && !faulted(); }
  bool wheelsQuiet(uint32_t now, uint32_t duration) const {
    return encodersReady && now - lastEncoderChange_ >= duration;
  }
  static constexpr uint32_t ReferenceQuietMs = 500;
  bool referenceInsideLimits() const {
    const float l=leftCentreEstimate(),r=rightCentreEstimate();
    return centered&&calibrated()&&encodersReady&&std::isfinite(l)&&std::isfinite(r)&&
        l>=low_&&r<=high_;
  }
  bool resetEligible() const {
    if(!faulted()||!hardwareReady_||requiresRecenter())return false;
    if(fault==MotorFault::TrackOverrun)return referenceInsideLimits();
    if(fault==MotorFault::EncoderRead||fault==MotorFault::Reversed)return encodersReady;
    return !centered||referenceInsideLimits();
  }
  bool resetReady(uint32_t now) const {
    return resetEligible()&&mode==Mode::Idle&&!applied[0]&&!applied[1]&&!pairCorridor_&&
      now-faultAt_>=500U&&now-lastPowered_>=ReferenceQuietMs&&wheelsQuiet(now,ReferenceQuietMs);
  }
  bool requiresRecenter() const {
    if(side_&&!runtimeShared_)return false; // Legacy outer-mark profile.
    return false; // No independent wheel references.
  }
  bool referenceFault() const {
    return fault==MotorFault::TrackOverrun;
  }
  bool calibrationResettable() const {
    return referenceFault()||fault==MotorFault::TargetNotReached;
  }
  // Release a position/feedback fault for supervised jog, not automatic motion.
  bool prepareCalibration(uint32_t now,bool discardReference=false) {
    if((side_&&!runtimeShared_)||pairCorridor_||!canResetReference(now)||
       !refreshEncoders(now)||!canResetReference(now))return false;
    if(faulted()&&!calibrationResettable())return false;
    if(discardReference||requiresRecenter()) {centered=false;stopPending_=false;}
    surveyed_=false;
    if(runtimeShared_) {
      const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};
      low_=-g.outer();high_=g.outer();
    }
    fault=MotorFault::None;faultMotor=0;target=position;
    centreFeedback_.reset();
    log("ENCODER","calibration prepared; reference valid=%d; no automatic motion",centered);
    return true;
  }
  bool canResetReference(uint32_t now) const {
    return hardwareReady_ && pwmReady_[0] && pwmReady_[1] && calibrated() &&
        (!faulted() || calibrationResettable()) && mode == Mode::Idle && !applied[0] && !applied[1] &&
        now - lastPowered_ >= ReferenceQuietMs && wheelsQuiet(now, ReferenceQuietMs);
  }
  bool canZero(uint32_t now) const {
    return canResetReference(now) && (runtimeShared_ || !side_ || !centered || (!referenceFault() && atOuterMark()));
  }
  bool surveyed() const { return surveyed_; }
  bool clearReference(uint32_t now) {
    if (!side_ || mode != Mode::Idle || applied[0] || applied[1] || !refreshEncoders(now) || !canResetReference(now)) return false;
    centered = surveyed_ = false;
    if(runtimeShared_) {const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};low_=-g.outer();high_=g.outer();}
    stopPending_ = false;
    log("ENCODER", "shared cable reference cleared");
    return true;
  }
  bool atOuterMark() const {
    const float mark = runtimeShared_ ? (side_ < 0 ? low_ : high_) : side_ * SharedOuterM;
    return centered && mode == Mode::Idle && fabsf(positionForTarget(mark) - mark) <= TargetToleranceM;
  }
  bool parked(uint32_t now) const {
    return side_ && !runtimeShared_ && centered && mode == Mode::Idle && now - lastEncoderChange_ >= BrakeQuietMs &&
           fabsf(positionForTarget(side_ * SharedOuterM) - side_ * SharedOuterM) <= ParkToleranceM;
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
    if (!canZero(now)||!refreshEncoders(now)||!canZero(now)||!esc_.clearLimit())return false;
    log("ENCODER", "previous relative ticks=%lld raw=%lld", (long long)countFromReference(0), (long long)count[0]);
    for (unsigned i = 0; i < 2; ++i) {
      origin_[i] = sampledCounts_[i] = count[i];
      countsPerSecond[i] = integral_[i] = sharedFilteredMps_[i] = 0;
    }
    centreFeedback_.reset();
    sampledAt_ = now;
    speedSampleSeconds_ = 0;
    waiting_ = false;
    
    centered = true;
    endpointWarnActive_=false;
    surveyed_ = false;
    if(runtimeShared_) {const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};low_=-g.outer();high_=g.outer();}
    referenceM_ = runtimeShared_ ? 0.f : side_ * SharedOuterM;
    if(mark) {
      if(runtimeShared_&&zoneMark) {
        const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};
        referenceM_=mark<0?g.low(side_):g.high(side_);
      } else referenceM_=mark*(runtimeShared_?RuntimeSharedGeometry{runtimeLength_,WheelbaseMm/1000.f}.outer():trackLength()*.5f-HalfWheelbaseM);
    }
    position = target = referenceM_;
    stopPending_ = false;
    if (calibrationResettable()) {
      log("FAULT", "reference reset cleared %s", motorFaultMessage(fault));
      fault = MotorFault::None;
      faultMotor = 0;
    }
    log("ENCODER", "reference=%+.3f m raw=%lld relative=0", referenceM_, (long long)count[0]);
    return true;
  }
  // Only release the feedback latch; never rewrite encoder origins.
  bool resetFeedbackFault(uint32_t now) {
    if(requiresRecenter()||(fault!=MotorFault::None&&fault!=MotorFault::TargetNotReached&&
        !(side_&&!runtimeShared_&&fault==MotorFault::NoFeedback)))return false;
    if(!pairQuiet(now)||!hardwareReady_||!pwmReady_[0]||!pwmReady_[1]||
       !refreshEncoders(now)||!pairQuiet(now))return false;
    if(centered&&calibrated()) {
      const float l=leftCentreEstimate(),r=rightCentreEstimate();
      if(!std::isfinite(l)||!std::isfinite(r)||
         l<low_||r>high_)return false;
    }
    if(!resetFault(now))return false;
    centreFeedback_.reset();
    log("FEEDBACK","Operator verified position; fault cleared, origins preserved; new command required");
    return true;
  }
  bool resetFault(uint32_t now) {
    if (!faulted()) return true;
    if (mode != Mode::Idle || applied[0] || applied[1] || now - faultAt_ < 500 || !hardwareReady_ ||
        !refreshEncoders(now) || !wheelsQuiet(now, ReferenceQuietMs) || now - lastPowered_ < ReferenceQuietMs) return false;
    if (!resetReady(now)) return false;
    if (fault == MotorFault::TrackOverrun && centered &&
        (leftCentreEstimate() < low_ || rightCentreEstimate() > high_)) return false;
    if(!esc_.healthy())return false;
    log("FAULT", "cleared %s after motor outputs and encoders became quiet", motorFaultMessage(fault));
    fault = MotorFault::None;
    faultMotor = 0;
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
  bool moveFor(Direction direction, uint32_t ms, uint32_t now) {
    if (side_ || !ms || ms > 10000 || !validDirection(direction)) return false;
    if (!start(Mode::Timed, direction, now, ms)) return false;
    log("MOVE", "START %s timed %lu ms", directionName(), (unsigned long)ms);
    return true;
  }
  bool moveDistanceM(Direction direction, float metres, uint32_t now) {
    if (!validDirection(direction) || !isfinite(metres) || metres <= 0) return false;
    return moveTo(position + int8_t(direction) * metres, now);
  }
  bool moveDistanceCm(Direction direction, float cm, uint32_t now) {
    return moveDistanceM(direction, cm / 100.0f, now);
  }
  bool moveTo(float metres, uint32_t now) {
    return beginTarget(metres, Mode::Target, now);
  }
  bool startProgram(uint8_t id, uint32_t now, uint32_t syncSeed=0, float syncScale=1.f) {
    if (id < 1 || id > 4 || (side_ && !surveyed_)) return false;
    if(syncSeed && ((!independentPrecision() && !(runtimeShared_&&surveyed_&&!pairCorridor_)) || mode!=Mode::Idle ||
        !std::isfinite(syncScale) || syncScale<=0.f || syncScale>1.f)) return false;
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
      ladderMaxLevel_ = syncSeed ? uint16_t(max(0.f,ceilf(LimitM/2.f)-1.f)) :
          uint16_t(max(0.0f, ceilf(ladderMaxRadiusM_ / ladderStepM_) - 1.0f));
      ladderLevel_ = 0;
      ladderAscending_ = true;
      ladderNextRight_ = false;
      ladderCentering_ = syncSeed || fabsf(position - ladderCenterM_) > TargetToleranceM;
    }
    // Establish a common logical starting point before subsequent passes.
    const float first = syncSeed ? (runtimeShared_ ? (linkedMirrored()?automaticHigh():automaticLow()) :
        (id==1?automaticHigh():(automaticLow()+automaticHigh())*.5f)) :
        id == 1 ? (positionForTarget(automaticHigh()) < automaticHigh() - 0.1f ? automaticHigh() : automaticLow()) :
        ladderCentering_ ? ladderCenterM_ : nextTarget();
    if(!beginTarget(first, Mode::Program, now)) {linkedGate_.reset();return false;}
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
      if (!start(Mode::Jog, direction, now, 650, slow)) return false;
      calibrationJog_=slow;
      jogPressAt_=now; jogFirstOutputAt_=0; jogOutputStarted_=false;
      target = direction == Direction::Right ? high_ : low_;
      log("MOVE", "START %s jog from=%+.3f m calibration=%d", directionName(), position,slow);
    }
    jogAt_ = now;
    return true;
  }
  uint32_t linkedWaitToken(uint32_t now) const {
    if(mode!=Mode::Program || !linkedGate_.active() || softStopping_ || faulted() ||
        applied[0] || applied[1] || !wheelsQuiet(now,ReferenceQuietMs)) return 0;
    const uint32_t pause=program==2?350U:program==3?150U:500U;
    return linkedGate_.waitToken(programSegment_,waiting_ && now-waitAt_>=pause);
  }
  void releaseLinkedPass(uint32_t token,uint32_t now) {
    linkedGate_.grant(token,linkedWaitToken(now));
  }
  uint32_t remainingMs(uint32_t now) const {
    if(mode==Mode::Program) return linkedWaitToken(now);
    return mode == Mode::Timed && now - started_ < duration_ ? duration_ - (now - started_) : 0;
  }
  bool wheelTestReady(uint32_t) const {return false;}
  bool startWheelTest(unsigned,uint32_t){return false;}
  bool softStopActive() const { return softStopping_; }
  void requestSoftStop(uint32_t now){stop(now,"command · DShot 0");}
  void stop(uint32_t now, const char *reason) {
    if (mode != Mode::Idle || applied[0] || applied[1]) {
      if(endpoint_.active())logEndpoint(now,reason);
      stopPoint=tracePoint(now); ++stopSequence;
      lastStopReason = reason; lastStopAt = now;
      log("STOP", "%s", reason);
      if (mode == Mode::WheelTest)
        log("WHEEL", "M%u END encoder=%lld offset=%lld elapsed=%lu ms (%s)", unsigned(testMotor_) + 1,
            (long long)count[testMotor_], (long long)(count[testMotor_] - testOrigin_),
            (unsigned long)(now - testStarted_), reason);
      else if (!waiting_) logMoveEnd(now, reason);
    }
    if (positionCommand() && !waiting_) {
      stoppedTarget_ = target;
      stoppedOrigin_ = segmentStartM_;
      stoppedDirection_ = int8_t(direction_);
      stopAt_ = now;
      stopPending_ = true;
    }
    if (applied[0] || applied[1]) lastPowered_ = now;
    softStopping_ = false;
    rampedTargetMps_=0;boundaryBrakeStarted_=false;startupOutputSeen_=false;speedCapGuard_.reset();
    mode = Mode::Idle;
    targetCentiKmh = 0;
    waiting_ = false;
    linkedGate_.reset();
    reversalWaiting_ = false;
    endpoint_.reset();
    finalPhase_ = FinalPhase::Drive;
    for (unsigned i = 0; i < 2; ++i) {
      integral_[i]=0;effectiveTargetKmh_[i]=0;write(i,0,now);centreFeedback_.reset();
    }
    if((requiresRecenter()||fault==MotorFault::EncoderRead||fault==MotorFault::Reversed)&&centered&&(!side_||runtimeShared_)) {
      centered=surveyed_=false;stopPending_=false;
      log("ENCODER","position untrusted; establish physical centre before automatic motion");
    }
  }
  void tick(uint32_t now, bool permit, float speedCapMps = INFINITY,float trackingCapMps=INFINITY) {
    permitted_ = permit;
    speedCapMps=std::min(speedCapMps,selectedSpeedCapMps());
    applied[0]=applied[1]=esc_.applied();
    if(applied[0])lastDriveSign_=applied[0]>0?1:-1;
    if(mode==Mode::Jog && !jogOutputStarted_ && applied[0] && ((applied[0]>0)==(direction_==Direction::Right))) {
      jogFirstOutputAt_=now; jogOutputStarted_=true;
    }
    if (side_) speedCapMps=min(speedCapMps,SharedMaxKmh/3.6f);
    if (pairCorridor_) speedCapMps=min(speedCapMps,PairTestMaxMps);
    if (mode==Mode::Jog && calibrationJog_) speedCapMps=min(speedCapMps,CalibrationJogMps);
    if (!refreshEncoders(now)) { stop(now, "encoder read error"); return; }
    centreFeedback_.update(applied[0],count[0],now);
    const uint32_t sampleMs = now - sampledAt_;
    const bool freshSpeed = sampleMs >= 20;
    if (freshSpeed) {
      countsPerSecond[0]=countsPerSecond[1]=float(count[0]-sampledCounts_[0])*1000.f/sampleMs;
      sampledCounts_[0]=sampledCounts_[1]=count[0];
      sampledAt_ = now;
      speedSampleSeconds_ = min<uint32_t>(sampleMs, 100) / 1000.0f;
    }
    float wheel[2]{};
    if (centered && calibrated()) {
      position=float(centralPositionM(referenceM_,count[0],origin_[0],metersPerCount_[0]));
      wheel[0]=wheel[1]=position;
    }
    const uint8_t limit=esc_.limitMask();
    if(limit){
      if(!limitLogged_){
        log("LIMIT","NC open mask=%u; physical reference untrusted",unsigned(limit));
        limitLogged_=true;
      }
      stop(now,limit==3?"both limit switches open":limit==1?"left limit switch open":"right limit switch open");
      centered=surveyed_=false;stopPending_=false;
      return;
    }
    limitLogged_=false;
    const bool positionKnown = centered && calibrated();
    const bool outside=positionKnown&&!withinTrackCentre(position,trackLength(),HalfWheelbaseM);
    if(outside) {
      surveyed_=false;
      latch(esc_.healthy()?MotorFault::TrackOverrun:MotorFault::PwmOutput);
      if(!physicalOverrunLogged_)log("LIMIT","%s centre=%+.4f m cable=%.3f m raw=%lld",
          mode==Mode::Idle?"overrun after output stop":"physical boundary overrun",
          position,trackLength(),(long long)count[0]);
      physicalOverrunLogged_=true;
      stop(now,"physical track boundary overrun");
      return;
    }
    physicalOverrunLogged_=false;
    if(!esc_.healthy()){latch(MotorFault::PwmOutput);stop(now,"interlock: ESC DShot output fault");return;}
    if(positionKnown&&stopPending_&&now-stopAt_>=BrakeQuietMs&&now-lastEncoderChange_>=BrakeQuietMs) {
      saveStop(stoppedTarget_,stoppedOrigin_,stoppedDirection_);
      stopPending_=false;
    }
    const bool manualCalibration=mode==Mode::Jog&&calibrationJog_&&(!side_||runtimeShared_);
    const float leftAxleCentre = runtimeShared_?std::min(wheel[0],wheel[1]):wheel[Motor1OnRight ? 1 : 0];
    const float rightAxleCentre = runtimeShared_?std::max(wheel[0],wheel[1]):wheel[Motor1OnRight ? 0 : 1];
    if(runtimeShared_&&mode==Mode::Idle&&positionKnown&&!pairCorridor_) {
      const RuntimeSharedGeometry g{runtimeLength_,WheelbaseMm/1000.f};
      if(surveyed_&&(std::min(wheel[0],wheel[1])<g.low(side_)||std::max(wheel[0],wheel[1])>g.high(side_))) {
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
        (leftAxleCentre < low_ - overrunM || rightAxleCentre > high_ + overrunM)) {
      surveyed_ = false;
      latch(MotorFault::TrackOverrun);
      stop(now, "track boundary overrun");
      return;
    }
    if (!permit || faulted()) { stop(now, "interlock"); return; }
    if (mode == Mode::Idle) return;
    if(mode==Mode::Program && linkedGate_.initialHold() && !softStopping_) {
      if(!linkedGate_.consumeInitial()) return;
      started_=lastUpdate_=now;
      if(waiting_)waitAt_=now;
      log("SYNC","linked initial pass released");
    }
    if (softStopping_) {
      const int sign=int8_t(direction_);
      const float room=sign>0 ? high_-rightAxleCentre : leftAxleCentre-low_;
      if (!positionKnown) {
        stop(now, "soft stop · position unavailable"); return;
      }
      if (room<=SoftStopReserveM || now-softStopAt_>=SoftStopMaxMs ||
          (isfinite(speedCapMps) && fabsf(wheelMps(0))>=speedCapMps)) {
        stop(now, "soft stop · safety limit"); return;
      }
      int64_t progress;
      if (centreFeedback_.sample(count[0],now,progress) && progress<=0) {
        stop(now, "soft stop · central feedback unavailable"); return;
      }
      const float actual=sign*wheelMps(0);
      if (sign*wheelMps(0)<-.10f ||
          actual>softStartMps_+.35f) {
        stop(now, "soft stop · unexpected wheel speed"); return;
      }
      const float remaining=softStopRemaining(now);
      const float next=softStartMps_*remaining;
      // Keep the conservative edge model until validated on the cable.
      const float edge=sqrtf(2.f*SoftStopBoundaryDecelMps2*max(0.f,room-SoftStopReserveM));
      softTargetMps_=min(softTargetMps_,min(next,edge));
      if (remaining<=0.f) {
        stop(now, "command · soft stop ramp elapsed"); return;
      }
      if (actual<=SoftStopEndMps || (!applied[0] && !applied[1])) {
        stop(now, "command · soft stop completed"); return;
      }
      if (now-lastUpdate_<20U) return;
      const float dt=min<uint32_t>(now-lastUpdate_,50)/1000.f;
      lastUpdate_=now;
      targetCentiKmh=int16_t(std::clamp(std::lround(sign*softTargetMps_*360.f),-32767L,32767L));
      float difference=0;
      driveCommonDshot(sign,softTargetMps_,false,dt,now,difference,speedCapMps,true);
      return;
    }
    if (mode == Mode::WheelTest) {
      serviceWheelTest(now, freshSpeed);
      return;
    }
    if (reversalWaiting_) {
      if ((mode==Mode::Jog&&now-jogAt_>=ManualJogKeepaliveMs)||now-reversalAt_>=2000U) {
        stop(now,mode==Mode::Jog&&now-jogAt_>=ManualJogKeepaliveMs?
             "link: jog keepalive timeout during reversal":"timeout: reversal did not settle");
        return;
      }
      // Zero output for 500 ms, then at least 200 ms of encoder quiet.
      if (esc_.applied() || now-reversalAt_<700U || !wheelsQuiet(now,200U) || fabsf(wheelMps(0))>.02f) return;
      reversalWaiting_ = false;
      started_ = now;
      lastUpdate_ = now;
      log("MOVE", "reversal: central encoder quiet, starting");
    }
    const uint32_t elapsed = now - started_;
    if(mode==Mode::Jog&&now-jogAt_>=ManualJogKeepaliveMs) {
      stop(now,"link: jog keepalive timeout");return;
    }
    if(mode==Mode::Jog&&now-jogPressAt_>=ManualJogDurationMs) {
      jogNeedsRelease_=true;
      stop(now,"timeout: maximum manual jog duration");return;
    }
    if ((mode==Mode::Timed&&elapsed>=duration_) ||
        (positionCommand()&&!waiting_&&elapsed>=((mode==Mode::Survey||mode==Mode::Park)?65000U:
          pairCorridor_?PairPhaseTimeoutMs:segmentTimeoutMs(segmentLength_,presetKmh(speed)/3.6f)))) {
      stop(now,mode==Mode::Timed?"complete: timed test":"timeout: segment");return;
    }
    const int sign = int8_t(direction_);
    const float physicalLimit=runtimeShared_?runtimeLength_*.5f-HalfWheelbaseM-CalibrationEndReserveM:high_;
    const float boundaryLeft = manualCalibration&&positionKnown?
        calibrationRoom(wheel[0],wheel[1],physicalLimit,sign):
        (sign > 0 ? high_ - rightAxleCentre : leftAxleCentre - low_);
    if (positionKnown && boundaryLeft <= stopLeadM() &&
        (mode == Mode::Timed || mode == Mode::Jog)) { stop(now, "track limit"); return; }

    const bool positioning = positionCommand();
    const bool tickPositioning = positionKnown && ordinaryPositionCommand();
    const auto error = tickPositioning ? targetTickError(sign) :
        PositionTickError{sign * (target - (positionKnown ? positionForTarget(target) : position)),
                          sign * (target - (positionKnown ? positionForTarget(target) : position))};
    const float remaining = float(error.actualM);
    const float controlRemaining = float(error.controlM);
    if (positioning) {
      if (!waiting_ && positionKnown && ordinaryPositionCommand() && !endpoint_.active()) {
        const float request=std::min(presetKmh(speed)/3.6f,std::min(speedCapMps,trackingCapMps));
        const auto zones=pairCorridor_?adaptiveMotionZones(segmentLength_,decelDm/10.f,tuning,request,
            startSpeedDkmh/36.f,finishSpeedDkmh/36.f,stopLeadM()):travelPlan(segmentLength_,decelDm/10.f,request,
            startSpeedDkmh/36.f,finishSpeedDkmh/36.f,tuning,stopLeadM()).zones;
        float plannedBrake=zones.brake;
        if(adaptiveOrdinaryTravel()) {
          const auto plan=adaptivePlan(request);
          const float actual=std::max(0.f,sign*wheelMps(0));
          plannedBrake=std::max(plan.brakeZone,plan.stoppingRoom(actual));
        }
        const float zone=independentPrecision()?std::max(plannedBrake,PrecisionApproach::ZoneM):plannedBrake;
        if(std::min(remaining,boundaryLeft)<=std::max(zone,stopLeadM())) {
          endpoint_.begin(now,count,sign);
          log("ENDPOINT","start x=%+.3f goal=%+.3f",position,target);
        }
      }
      if (waiting_) {
        if (now - waitAt_ >= (program == 2 ? 350U : program == 3 ? 150U : 500U)) {
          if(linkedGate_.active() && !linkedGate_.released(programSegment_+1U)) return;
          const float next = program == 1 ? (target == automaticHigh() ? automaticLow() : automaticHigh()) : nextTarget();
          if (!beginTarget(next, Mode::Program, now)) stop(now, "program ended");
        }
        return;
      }

      const bool precision=precisionActive(sign);
      const float toward=std::max(0.f,sign*wheelMps(0));
      const bool linked=linkedFineApproach();
      const bool boundaryBrake=linked?PrecisionApproach::boundaryBrake(boundaryLeft,toward,stopLeadM()):
          precision&&PrecisionApproach::boundaryBrake(boundaryLeft,toward,stopLeadM(),tuning);
      if(boundaryBrake&&finalPhase_==FinalPhase::Drive) {
        boundaryBrakeStarted_=true;
        log("BRAKE","boundary reserve x=%+.3f goal=%+.3f room=%.3f speed=%.2f",
            position,target,boundaryLeft,toward*3.6f);
      }
      const bool earlyBrake=boundaryBrake || (linked?
          controlRemaining<=linkedStopLead(toward,stopLeadM(),tuning.finalCm/100.f):
          precision&&PrecisionApproach::targetBrake(remaining,toward,positionSettleTolerance(),stopLeadM()));
      if (serviceFinalApproach(remaining, controlRemaining, now,earlyBrake)) return;
      if (positionKnown && boundaryLeft <= 0) {
        stop(now, "track limit");
        return;
      }
    }
    const bool creeping = finalPhase_ == FinalPhase::Creep;
    int64_t progress;
    if(centreFeedback_.sample(count[0],now,progress)&&progress<=0){
      log("WARN","Central feedback: %s",progress<0?"reverse motion":"no progress");
      stop(now,progress<0?"feedback: encoder direction reversed":"feedback: no encoder progress; new command required");
      return;
    }
    if (now - lastPowered_ < 100) return;
    if (now - lastUpdate_ < 20) return;
    const float updateSeconds = min<uint32_t>(now - lastUpdate_, 50) / 1000.0f;
    lastUpdate_ = now;
    const float targetMps=computeTargetSpeed(sign,positioning,controlRemaining,positionKnown,boundaryLeft,elapsed,creeping,std::min(speedCapMps,trackingCapMps));
    targetCentiKmh=int16_t(std::clamp(std::lround(sign*targetMps*360.f),-32767L,32767L));
    float progressDifference=0;
    if (!driveCommonDshot(sign,targetMps,creeping,updateSeconds,now,progressDifference,speedCapMps)) return;
    reportDrive(now,fabsf(targetCentiKmh)/360.f,progressDifference);
  }
 private:
  struct StoredSpeedProfile {
    uint8_t start,finish,decel;
    MotionTuning tuning;
  };
  static bool validSpeedProfile(const StoredSpeedProfile& profile) {
    return profile.start>=MinProfileSpeedDkmh&&profile.start<=MaxProfileSpeedDkmh&&
        profile.finish>=MinProfileSpeedDkmh&&profile.finish<=MaxProfileSpeedDkmh&&
        profile.decel>=MinDecelDm&&profile.decel<=MaxDecelDm&&
        profile.tuning.valid()&&profile.tuning.finalCm<profile.decel*10;
  }
  void applySpeedProfile(const StoredSpeedProfile& profile) {
    startSpeedDkmh=profile.start;
    finishSpeedDkmh=profile.finish;
    decelDm=profile.decel;
    tuning=profile.tuning;
  }
  void loadSpeedProfile() {
    Preferences prefs;
    if(!prefs.begin("bldc-motion",true))return;
    StoredSpeedProfile profile{};
    const bool loaded=prefs.getBytesLength("profile_v1")==sizeof(profile)&&
        prefs.getBytes("profile_v1",&profile,sizeof(profile))==sizeof(profile);
    prefs.end();
    if(loaded&&validSpeedProfile(profile))applySpeedProfile(profile);
  }
  void serviceWheelTest(uint32_t now, bool) {
    stop(now, "independent wheel test unavailable with central encoder");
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
    if(positionKnown&&positioning&&!BLDC_ENABLE_RADIO) {
      const auto plan=adaptivePlan(limitMps);
      return std::min(plan.demand(remaining,elapsed/1000.f,startMps,tuning.startDs/10.f),
                      plan.safeSpeed(boundaryLeft-.04f));
    }
    if(positionKnown&&adaptiveOrdinaryTravel()) {
      const auto plan=adaptivePlan(limitMps);
      // Distance-based profile with independent safety envelope.
      const float demand=plan.demand(remaining,elapsed/1000.f,startMps,tuning.startDs/10.f);
      const float reserve=independentPrecision()?.04f:0.f;
      return std::min(demand,plan.safeSpeed(boundaryLeft-reserve));
    }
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
        mode==Mode::Timed?responsiveStart(limitMps,startMps,travelled,elapsed/1000.f,tuning):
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
    if (mode == Mode::Timed && RampDownMs)
      targetMps = min(targetMps, limitMps * min(1.0f, (duration_ - elapsed) / float(RampDownMs)));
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
  bool driveCommonDshot(int sign,float targetMps,bool creeping,float updateSeconds,
                           uint32_t now,float& progressDifference,float speedCapMps,bool stopping=false){
    progressDifference=0;
    const float dt=speedSampleSeconds_;
    speedSampleSeconds_=0;
    // Only the central measuring wheel is physical feedback.
    const float measured=wheelMps(0);
    targetMps=std::min(targetMps,speedCapMps);
    if(dt>0)sharedFilteredMps_[0]+=dt/(.08f+dt)*(measured-sharedFilteredMps_[0]);
    sharedFilteredMps_[1]=sharedFilteredMps_[0];
    const bool wasHeld=speedCapGuard_.held();
    const float scale=speedCapGuard_.update(fabsf(measured),fabsf(sharedFilteredMps_[0]),speedCapMps,updateSeconds);
    if(wasHeld!=speedCapGuard_.held())
      log("SPEED_CAP","%s raw=%.2f filtered=%.2f cap=%.2f km/h",
          wasHeld?"resume":"cut",fabsf(measured)*3.6f,fabsf(sharedFilteredMps_[0])*3.6f,speedCapMps*3.6f);
    if(pairCorridor_|| (std::isfinite(speedCapMps)&&speedCapMps<=.60f))targetMps=std::min(targetMps,speedCapMps*.65f);
    if(runtimeShared_&&std::isfinite(speedCapMps))targetMps=std::min(targetMps,speedCapMps*.78f);
    targetMps*=speedCapGuard_.targetScale();
    if(speedCapGuard_.held()||scale<=0){
      rampedTargetMps_=0;integral_[0]=integral_[1]=0;
      targetCentiKmh=0;effectiveTargetKmh_[0]=effectiveTargetKmh_[1]=0;write(0,0,now);return !faulted();
    }
    // Every increase remains rate-limited and bounded by the current distance envelope.
    rampedTargetMps_=std::min(targetMps,rampedTargetMps_+std::max(.15f,tuning.accelDkmh/36.f)*updateSeconds);
    targetMps=rampedTargetMps_;
    targetCentiKmh=int16_t(std::lround(sign*targetMps*360.f));
    float cap=pwmCeiling(0)*scale;
    if(mode==Mode::Jog)cap=std::min(cap,float(ManualJogHighDuty)/1023.f);
    // Encoder-only PI; no estimated full-throttle speed or feed-forward.
    float duty=encoderSpeedDuty(targetMps,sign*sharedFilteredMps_[0],cap,
      applied[0]?dt:0.f,fabsf(applied[0])/1023.f,updateSeconds,integral_[0],
      mode==Mode::Jog?ManualJogDutyRisePerSecond:TravelDutyRisePerSecond);
    // Manual starts at 120 when permitted; travel starts at 80.
    if(targetMps>0.f && cap>=1.f/1023.f && !startupOutputSeen_) {
      if(!applied[0])duty=mode==Mode::Jog?std::min(cap,float(ManualJogStartDuty)/1023.f):1.f/1023.f;
      else startupOutputSeen_=true;
    }
    integral_[1]=integral_[0];effectiveTargetKmh_[0]=effectiveTargetKmh_[1]=sign*targetMps*3.6f;
    write(0,sign*int(std::lround(duty*1023.f)),now);
    if(faulted()){stop(now,"DShot output fault");return false;}
    return true;
  }
  void reportDrive(uint32_t now,float targetMps,float){
    if(now-telemetryAt_>=500){telemetryAt_=now;
      log("BLDC","common command=%d goal=%.2f centre=%.2f",applied[0],targetMps*3.6f,wheelMps(0)*3.6f);}
  }
  bool independentPrecision() const { return !side_&&!runtimeShared_&&!pairCorridor_; }
  bool adaptiveOrdinaryTravel() const {
    return ordinaryPositionCommand()&&!pairCorridor_&&!linkedGate_.active()&&
        (independentPrecision()||runtimeShared_);
  }
  AdaptiveTravel adaptivePlan(float requested) const {
    // Shared travel retains the coordinator's conservative brake model.
    const float b=std::min(tuning.decelDkmh/36.f,
        runtimeShared_?SharedBrakeEstimateMps2:tuning.brakeEstimate());
    const float reaction=runtimeShared_?SharedReactionSeconds:tuning.reactionMs()/1000.f;
    const float factor=runtimeShared_?std::min(.8f,tuning.boundaryFactor()):tuning.boundaryFactor();
    return planAdaptiveTravel(segmentLength_,requested,startSpeedDkmh/36.f,tuning.startDs/10.f,
        tuning.accelDkmh/36.f,b,reaction,factor,tuning.brakeShare/100.f,stopLeadM(),tuning.accelShare/100.f);
  }
  bool linkedMirrored() const {return runtimeShared_&&side_<0&&linkedGate_.active()&&(linkedGate_.seed()&0x80000000U);}
  float automaticLow() const { return low_+((independentPrecision()||(runtimeShared_&&linkedGate_.active()))?PrecisionApproach::reserve(low_,high_):0.f); }
  float automaticHigh() const { return high_-((independentPrecision()||(runtimeShared_&&linkedGate_.active()))?PrecisionApproach::reserve(low_,high_):0.f); }
  bool lowGoal(float metres) const { return metres==low_||metres==automaticLow(); }
  bool highGoal(float metres) const { return metres==high_||metres==automaticHigh(); }
  bool precisionActive(int sign) const {
    return independentPrecision()&&ordinaryPositionCommand()&&endpoint_.active()&&!waiting_&&
        finalPhase_==FinalPhase::Drive&&sign*(target-positionForTarget(target))<=PrecisionApproach::ZoneM;
  }
  float positionForTarget(float metres) const {
    if (lowGoal(metres)) return runtimeShared_?leftCentreEstimate():wheelPosition(false)+HalfWheelbaseM;
    if (highGoal(metres)) return runtimeShared_?rightCentreEstimate():wheelPosition(true)-HalfWheelbaseM;
    return position;
  }
  bool ordinaryPositionCommand() const { return mode == Mode::Target || mode == Mode::Program; }
  PositionTickError targetTickError(int sign) const {
    return centralTargetError(double(target)-referenceM_,sign,countFromReference(0),metersPerCount_[0]);
  }
  // Accept a quiet short stop, not an overshoot or a stall away from the target.
  static constexpr float PositionSettleToleranceM = .025f;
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
    r.remaining=target-positionForTarget(target);
    r.boundaryBrake=boundaryBrakeStarted_;
    r.brakeAt=brakeAt_;r.brakePosition=brakePosition_;r.brakeKmh=brakeKmh_;
    r.fault=uint8_t(fault);r.motor=faultMotor;
    log("ENDPOINT","result fault=%u motor=%u",unsigned(r.fault),unsigned(r.motor));
    r.ticks[0]=endpoint_.travel(0,count[0]);r.travel[0]=float(r.ticks[0])*metersPerCount_[0];
    r.pwm[0]=applied[0];r.speed[0]=wheelMps(0)*3.6f;
    r.noProgress[0]=endpoint_.age(0,now);r.powered[0]=endpoint_.powered(0);r.strong[0]=endpoint_.strong(0);
    log("ENDPOINT","centre ticks=%lld speed=%+.2f remain=%+.3f (%s)",
        (long long)r.ticks[0],r.speed[0],r.remaining,why);
  }
  void failEndpoint(uint32_t now,uint8_t motor,const char* reason,uint8_t missing=0) {
    const bool known=centered&&calibrated()&&encodersReady&&hardwareReady_&&!faulted();
    const float l=leftCentreEstimate(),r=rightCentreEstimate();
    const bool bounds=std::isfinite(l)&&std::isfinite(r)&&l>=low_&&r<=high_;
    const bool agree=std::isfinite(l)&&std::isfinite(r);
    const bool moved=endpoint_.active()&&int8_t(direction_)*endpoint_.travel(0,count[0])>0;
    // A warning requires measured forward travel and a trusted coordinate.
    if(!pairCorridor_&&endpointCanWarn(missing,known,bounds,agree,moved)){
      endpointWarnSerial_=nextRecoverySerial(endpointWarnSerial_);endpointWarnActive_=true;
      log("WARN","endpoint stopped short; reference retained; new command required");
    } else if(!BLDC_ENABLE_RADIO && known && bounds) {
      endpointWarnSerial_=nextRecoverySerial(endpointWarnSerial_);endpointWarnActive_=true;
      log("WARN","BLDC target incomplete; new command required");
    } else if(!agree&&known)latch(MotorFault::TrackOverrun);
    else if(missing)latch(MotorFault::NoFeedback,motor);
    else latch(MotorFault::TargetNotReached,motor);
    stop(now,reason);
  }
  enum class FinalPhase : uint8_t { Drive, Brake, Creep };
  bool serviceFinalApproach(float remaining, float controlRemaining, uint32_t now,bool earlyBrake=false) {
    const bool ordinary = ordinaryPositionCommand();
    const bool fine=linkedFineApproach();
    const float tolerance = ordinary ? positionSettleTolerance() : mode == Mode::Park ? ParkToleranceM : TargetToleranceM;
    const bool quietNearTarget = ordinary && remaining >= 0 &&
        remaining <= tolerance && now - started_ >= 100U &&
        now - lastEncoderChange_ >= 100U &&
        fabsf(wheelMps(0)) <= .02f;
    if (finalPhase_ == FinalPhase::Drive && (fine || controlRemaining > stopLeadM()) &&
        !quietNearTarget && !earlyBrake) return false;
    if (finalPhase_ == FinalPhase::Drive) finalStartedAt_ = now;
    if (now - finalStartedAt_ >= FinalApproachTimeoutMs) {
      if(ordinary)failEndpoint(now,0,"target not reached: braking timeout");
      else stop(now, "braking or creep timed out");
      return true;
    }
    if (finalPhase_ == FinalPhase::Drive ||
        (finalPhase_ == FinalPhase::Creep && (remaining <= tolerance || (fine&&earlyBrake)))) {
      targetCentiKmh = 0;
      finalPhase_ = FinalPhase::Brake;
      if(linkedGate_.active())rampedTargetMps_=0.f;
      lastPowered_ = brakeAt_ = now;
      brakePosition_=position;brakeKmh_=wheelMps(0)*3.6f;
      integral_[0]=integral_[1]=effectiveTargetKmh_[0]=effectiveTargetKmh_[1]=0;
      write(0,0,now);
      log("BRAKE", "DShot 0 remaining=%.3f m", remaining);
      if (faulted()) stop(now, "motor PWM error");
      return true;
    }
    if (finalPhase_ == FinalPhase::Creep) return false;
    if (now - brakeAt_ < BrakeQuietMs || now - lastEncoderChange_ < BrakeQuietMs) return true;
    if (BLDC_ENABLE_RADIO && mode == Mode::Park && fabsf(remaining) > tolerance) {
      if (parkCorrections_ >= ParkCorrectionLimit) {
        stop(now, "park correction limit");
        return true;
      }
      ++parkCorrections_;
      direction_ = target > positionForTarget(target) ? Direction::Right : Direction::Left;
      finalPhase_ = FinalPhase::Creep;
      brakeAt_ = now;
      log("PARK", "correction=%u remaining=%+.3f m", parkCorrections_, target - position);
      return true;
    }
    if (BLDC_ENABLE_RADIO && remaining > tolerance && (mode == Mode::Park || mode == Mode::Survey)) {
      finalPhase_ = FinalPhase::Creep;
      brakeAt_ = now;
      log("BRAKE", "wheels stopped short; creep remaining=%.3f m", remaining);
      return true;
    }
    if (mode == Mode::Survey && fabsf(remaining) <= TargetToleranceM) {
      surveyed_ = true;
      log("ENCODER", "shared cable survey complete at %.3f m", position);
    }
    if (ordinary) {
      // Only reserved program endpoints accept the same tolerance on either side.
      const bool reservedEnd=mode==Mode::Program&&independentPrecision()&&
          (target==automaticLow()||target==automaticHigh());
      const float settledTolerance=linkedFineApproach()?LinkedStopAcceptanceM:tolerance;
      const float overshootTolerance=linkedFineApproach()?settledTolerance:reservedEnd?tolerance:PositionNumericToleranceM;
      if(linkedFineApproach()) {
        if(!linkedStopAccepted(remaining,referenceInsideLimits())) {
          failEndpoint(now,0,"linked target outside settled tolerance");
          return true;
        }
        if(fabsf(remaining)>tolerance)
          log("SYNC","settled offset=%+.3f m (outside 2 mm target)",remaining);
      }
      if (remaining < -overshootTolerance || remaining > settledTolerance || mode == Mode::Target) {
        if(remaining>settledTolerance)failEndpoint(now,0,boundaryBrakeStarted_?
            "target not reached after boundary brake":"target not reached after target brake");
        else stop(now, remaining < -overshootTolerance ? "target overshot" : "at target, wheels stopped");
        return true;
      }
    } else {
      stop(now, remaining < -TargetToleranceM ? "target overshot" : remaining > tolerance ? "stopped short; no automatic restart" : "at target, wheels stopped");
      return true;
    }
    if(endpoint_.active())logEndpoint(now,"segment complete");
    endpoint_.reset();
    saveStop(target, segmentStartM_, int8_t(direction_));
    logMoveEnd(now, "segment complete");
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
  bool refreshEncoders(uint32_t now){
    int64_t current;
    if(!encoder_.read(current)&&!encoder_.read(current)){
      encodersReady=false;lastEncoderChange_=now;latch(MotorFault::EncoderRead);return false;
    }
    if(!encodersReady||count[0]!=current)lastEncoderChange_=now;
    count[0]=count[1]=current;encodersReady=true;return true;
  }
  void latch(MotorFault reason, uint8_t motor = 0) {
    if(reason==MotorFault::WheelMismatch)return;
    if (faulted()) return;
    fault = reason;
    faultMotor = motor;
    faultAt_ = millis();
    log("FAULT", "motor=%u %s", motor, motorFaultMessage(reason));
  }
  bool start(Mode modeWanted, Direction direction, uint32_t now, uint32_t duration = 0, bool calibration=false) {
    if (softStopping_ || esc_.limitMask()) return false;
    if (!refreshEncoders(now)) { stop(now, "encoder read error before start"); return false; }
    if(centered&&!withinTrackCentre(centralPositionM(referenceM_,count[0],origin_[0],metersPerCount_[0]),
        trackLength(),HalfWheelbaseM)) {
      latch(MotorFault::TrackOverrun);
      stop(now,"physical track boundary overrun before start");
      return false;
    }
    const bool manual=modeWanted==Mode::Jog && calibration && (!side_ || runtimeShared_);
    if(!manual&&centered&&(!side_||runtimeShared_)&&
       (leftCentreEstimate()<low_||rightCentreEstimate()>high_))return false;
    // The coordinator grants a calibration permit before the next motor tick.
    if (!ready() || (!permitted_ && !manual) ||
        (!manual && ((!side_ && !centered) || (runtimeShared_ && (!centered || !surveyed_))))) return false;
    const bool reversing = lastDriveSign_ != 0 && int8_t(direction) != lastDriveSign_;
    if (mode != Mode::Idle && !waiting_) stop(now, "replaced");
    reversalWaiting_ = reversing;
    if(reversing) write(0,0,now);
    reversalAt_ = now;
    if (reversalWaiting_) log("MOVE", "reversal: waiting for quiet wheels");
    stopPending_ = false;
    mode = modeWanted;
    targetCentiKmh = 0;
    direction_ = direction;
    started_ = now;
    segmentStartM_ = position;
    rampedTargetMps_=0;boundaryBrakeStarted_=false;startupOutputSeen_=false;speedCapGuard_.reset();
    duration_ = duration;
    waiting_ = false;
    finalPhase_ = FinalPhase::Drive;
    
    endpoint_.reset();endpointReport_=EndpointReport{};endpointWarnActive_=false;
    brakeAt_=0;brakePosition_=brakeKmh_=0;
    for (unsigned i = 0; i < 2; ++i) {
      integral_[i] = 0; effectiveTargetKmh_[i]=0;sharedFilteredMps_[i]=wheelMps(i);
      centreFeedback_.reset();
    }
    return true;
  }
  bool beginTarget(float metres, Mode m, uint32_t now) {
    if (!centered || !calibrated() || (side_ && !surveyed_ && m != Mode::Survey) ||
        !isfinite(metres) || metres < low_ - RailCommandToleranceM || metres > high_ + RailCommandToleranceM) return false;
    if (metres <= low_ + RailCommandToleranceM) metres = low_;
    else if (metres >= high_ - RailCommandToleranceM) metres = high_;
    if(independentPrecision()&&(m==Mode::Target||m==Mode::Program)) {
      const float safe=std::clamp(metres,automaticLow(),automaticHigh());
      if(safe!=metres)log("MOVE","edge reserve: requested=%+.3f goal=%+.3f",metres,safe);
      metres=safe;
    }
    const float current = positionForTarget(metres);
    const bool linked=m==Mode::Program&&linkedGate_.active();
    if (fabsf(metres - current) <= (linked?LinkedPositionToleranceM:m == Mode::Park ? ParkToleranceM : TargetToleranceM)) {
      if(linked) {
        if(!start(m,metres>=current?Direction::Right:Direction::Left,now))return false;
        target=metres;segmentLength_=0.f;waiting_=true;waitAt_=now;
        ++programSegment_;
        log("SYNC","pass=%lu already at target",(unsigned long)programSegment_);
        return true;
      }
      stop(now, "already at target");
      return true;
    }
    if (!start(m, metres > current ? Direction::Right : Direction::Left, now)) return false;
    segmentStartM_ = position;
    segmentLength_ = fabsf(metres - current);
    target = metres;
    if(m==Mode::Program)log("MOVE","program=%u segment=%lu",unsigned(program),(unsigned long)++programSegment_);
    log("MOVE", "START %s from=%+.3f m target=%+.3f m distance=%.3f m",
        directionName(), segmentStartM_, target, segmentLength_);
    if (m == Mode::Target || m == Mode::Program) {
      const float request=presetKmh(speed)/3.6f, startV=startSpeedDkmh/36.f, finishV=finishSpeedDkmh/36.f;
      const auto plan=travelPlan(segmentLength_,decelDm/10.f,request,startV,finishV,tuning,stopLeadM());
      const auto zones=pairCorridor_?adaptiveMotionZones(segmentLength_,decelDm/10.f,tuning,request,startV,finishV,stopLeadM()):plan.zones;
      const float cap=pairCorridor_?plannedCruise(request,startV,finishV,zones,tuning,stopLeadM()):plan.peak;
      log("MOVE", "PLAN req=%.1f goal=%.2f start+acc=%.2fm brake=%.2fm",request*3.6f,cap*3.6f,zones.hold+zones.accel,zones.brake);
      if(adaptiveOrdinaryTravel()) {
        const auto adaptive=adaptivePlan(request);
        log("MOVE","ADAPTIVE req=%.1f nominal=%.2f estimate=%.2f brake=%.2f m (%u%%) guard=%.2f m",
            request*3.6f,adaptive.nominalPeak*3.6f,adaptive.peak*3.6f,
            adaptive.desiredBrakeZone,unsigned(tuning.brakeShare),adaptive.brakeZone);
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
    const float radius = min(ladderMaxRadiusM_, ladderStepM_ * (ladderLevel_ + 1));
    const float mark = ladderCenterM_ + ((ladderNextRight_!=linkedMirrored()) ? radius : -radius);
    if (ladderNextRight_) {
      if (ladderAscending_) {
        if (ladderLevel_ < ladderMaxLevel_) ++ladderLevel_;
        else { ladderAscending_ = false; if (ladderLevel_) --ladderLevel_; }
      } else if (ladderLevel_) --ladderLevel_;
      else { ladderAscending_ = true; if (ladderMaxLevel_) ++ladderLevel_; }
    }
    ladderNextRight_ = !ladderNextRight_;
    return mark;
  }
  float distanceScale() const { return max(0.05f, (high_ - low_) / (2.0f * LimitM)); }
  void write(unsigned,int val,uint32_t now){
    if(faulted()||esc_.limitMask())val=0;
    int ceiling=int(bldcDutyCeiling(maxPwm));
    if(mode==Mode::Jog)ceiling=std::min(ceiling,int(ManualJogHighDuty));
    val=std::clamp(val,-ceiling,ceiling);
    if(!esc_.command(val,mode==Mode::Jog)){latch(MotorFault::PwmOutput);esc_.command(0);}
    if(!val||faulted()){
      applied[0]=applied[1]=0;
      centreFeedback_.update(0,count[0],now);
    }
  }
  uint8_t testMotor_ = 0, testCorrections_ = 0;
  int8_t testSign_ = 1;
  bool testReturning_ = false, testBraked_ = false;
  int64_t testOrigin_ = 0, testGoal_ = 0, testLegStart_ = 0;
  uint32_t testStarted_ = 0, testBrakeAt_ = 0;
  uint8_t parkCorrections_ = 0;
  uint32_t faultAt_ = 0, reversalAt_ = 0;
  bool reversalWaiting_ = false;
  int8_t lastDriveSign_=0;
  static constexpr float SoftStopBoundaryDecelMps2=2.5f, SoftStopEndMps=.10f, SoftStopReserveM=.20f;
  static constexpr float SoftStopBaseSeconds=.18f, SoftStopSecondsPerMps=.025f;
  static constexpr float SoftStopMaxMps=25.f/3.6f;
  static constexpr uint32_t SoftStopMaxMs=500;
  float softStopRemaining(uint32_t now) const {
    return std::clamp(1.f-(now-softStopAt_)/(1000.f*softRampSeconds_),0.f,1.f);
  }
  bool softStopping_=false;
  uint32_t softStopAt_=0;
  float softStartMps_=0, softTargetMps_=0, softRampSeconds_=.18f, softStartDuty_[2]{};
  bool stopPending_ = false;
  uint32_t stopAt_ = 0;
  float stoppedTarget_ = 0, stoppedOrigin_ = 0;
  int8_t stoppedDirection_ = 0;
  int side_ = 0;
  bool runtimeShared_=false, pairCorridor_=false, calibrationJog_=false;
  float runtimeLength_=SharedCableM, separateLength_=2*TrackHalfLengthM;
  float effectiveTargetKmh_[2]{};
  bool surveyed_ = false;
  float low_ = -LimitM, high_ = LimitM, referenceM_ = 0;
  float ladderCenterM_ = 0, ladderMaxRadiusM_ = 0, ladderStepM_ = 2.0f;
  uint16_t ladderLevel_ = 0, ladderMaxLevel_ = 0;
  bool ladderCentering_ = false, ladderAscending_ = true, ladderNextRight_ = false;
  float segmentStartM_ = 0, segmentLength_ = 0, speedSampleSeconds_ = 0;
  const MotorSettings *settings_ = Motors;
  float countsPerMeter_[2]{}, metersPerCount_[2]{}, wheelTurnMetres_[2]{};
  Encoder encoder_;
  bool encoderReverse_=BLDC_ENCODER_REVERSE;
  DshotPair esc_;
  const uint8_t hardPwmCeiling_;
  bool limitLogged_=false,physicalOverrunLogged_=false;
  uint32_t encoderRetryAt_[2]{};
  MotorFeedbackCheck centreFeedback_;
  EndpointProgress endpoint_;
  EndpointReport endpointReport_;
  uint32_t endpointWarnSerial_=0;
  bool endpointWarnActive_=false;
  SpeedCapGuard speedCapGuard_;
  int64_t origin_[2]{};
  int64_t sampledCounts_[2]{};
  float integral_[2]{}, sharedFilteredMps_[2]{},rampedTargetMps_=0;
  bool boundaryBrakeStarted_=false, startupOutputSeen_=false;
  bool hardwareReady_ = false, permitted_ = false, waiting_ = false, pwmReady_[2]{};
  Direction direction_ = Direction::Right;
  FinalPhase finalPhase_ = FinalPhase::Drive;
  uint32_t programSegment_=0;
  IndependentProgramGate linkedGate_;
  float linkedScale_=1.f,linkedNormTarget_=0.f;
  static constexpr uint32_t ManualJogKeepaliveMs=500,ManualJogDurationMs=30000;
  bool jogNeedsRelease_=false;
  uint32_t started_ = 0, duration_ = 0, lastEncoderChange_ = 0, jogAt_ = 0;
  uint32_t jogPressAt_=0, jogFirstOutputAt_=0;
  bool jogOutputStarted_=false;
  uint32_t lastPowered_ = 0, lastUpdate_ = 0, waitAt_ = 0, telemetryAt_ = 0;
  uint32_t sampledAt_ = 0;
  uint32_t finalStartedAt_ = 0, brakeAt_ = 0;
  float brakePosition_=0,brakeKmh_=0;
};

}
