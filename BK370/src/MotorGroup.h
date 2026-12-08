#pragma once
#include "MotionTypes.h"
#include "WheelBalance.h"
#include "MotorOutput.h"
#include "SpeedProfile.h"
#include "AdaptiveTravel.h"
#include "SpeedController.h"
#include "DriveDiagnostics.h"
#include "SyncMetrics.h"
#include "LastRunTrace.h"
#include "PositionTicks.h"
#include "SharedPairSequence.h"
#include "EndpointProgress.h"
#include "RecoveryPolicy.h"
#include "PrecisionApproach.h"
#include "IndependentProgramSync.h"

namespace bk370 {
class MotorGroup {
 public:
  int64_t count[2]{};
  float countsPerSecond[2]{};
  uint8_t speed = DefaultSpeedPreset, program = 1;
  explicit MotorGroup(uint8_t ceiling = DriverPwmCeilingPercent) : maxPwm(ceiling) {}
  const uint8_t maxPwm;
  const char* lastStopReason = "";
  uint32_t lastStopAt = 0;
  Mode mode = Mode::Idle;
  float position = 0, target = 0;
  int16_t targetCentiKmh = 0;
  int16_t applied[2]{};
  bool centered = false, encodersReady = false;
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
  float traceReferenceCps(unsigned i) const {return referenceCountsPerSecond_[i];}
  int traceDirection() const {return int8_t(direction_);}
  DriveTracePoint tracePoint(uint32_t now) const {
    DriveTracePoint p{}; p.at=now; p.speedAgeMs=now-sampledAt_;
    p.position=position;p.target=target;p.positionValid=centered&&calibrated();p.encoderValid=encodersReady;
    p.wheel[0]=wheelPosition(false);p.wheel[1]=wheelPosition(true);
    p.mode=uint8_t(mode);p.program=program;p.direction=int8_t(direction_);
    p.phase=softStopping_?5:reversalWaiting_?3:waiting_?4:uint8_t(finalPhase_);
    p.fault=uint8_t(fault);p.faultMotor=faultMotor;
    p.requestedKmh=mode==Mode::WheelTest?1.f:presetKmh(speed);p.profileKmh=targetCentiKmh/100.f;
    p.saturationRef=wheelBalance_.saturationReference();
    for(unsigned i=0;i<2;++i){p.raw[i]=count[i];p.relative[i]=countFromReference(i);p.speedKmh[i]=wheelMps(i)*3.6f;
      const float ticks=traceTicksPerTurn(i);p.rpm[i]=ticks>0?countsPerSecond[i]*60.f/ticks:0;
      p.effectiveKmh[i]=effectiveTargetKmh_[i];p.trimKmh[i]=wheelBalance_.trim(i)*3.6f;
      p.pi[i]=integral_[i];p.pwm[i]=applied[i];}
    return p;
  }

  void begin(int side, bool carriage2) {
    settings_ = motorSettingsFor(carriage2);
    side_ = side;
    if (side_) {
      low_ = side_ < 0 ? -SharedOuterM : SharedInnerM;
      high_ = side_ < 0 ? -SharedInnerM : SharedOuterM;
    }
    bool ready = true;
    encodersReady = true;
    for (unsigned i = 0; i < 2; ++i) {
      const auto &cfg = settings_[i];
      const float measuredCounts = cfg.effectiveCountsPerMeter();
      countsPerMeter_[i] = measuredCounts > 0 ? measuredCounts :
          (cfg.wheelCircumferenceMm > 0 ? NominalCountsPerWheel * 1000.0 / cfg.wheelCircumferenceMm : 0);
      metersPerCount_[i] = countsPerMeter_[i] > 0 ? 1.0f / countsPerMeter_[i] : 0;
      const double countsPerTurn = cfg.countsPerWheelTurn > 0 ? cfg.countsPerWheelTurn : NominalCountsPerWheel;
      referenceCountsPerSecond_[i] = cfg.maxCountsPerSecond > 0 ? cfg.maxCountsPerSecond : NominalWheelRpm * countsPerTurn / 60.0;
      wheelTurnMetres_[i] = countsPerTurn * metersPerCount_[i];
      log("MOTOR", "M%u reverseMotor=%d reverseEncoder=%d counts/m=%.1f", i + 1,
          cfg.reverseMotor, cfg.reverseEncoder, countsPerMeter_[i]);
      pinMode(cfg.pwmA, OUTPUT);
      pinMode(cfg.pwmB, OUTPUT);
      digitalWrite(cfg.pwmA, LOW);
      digitalWrite(cfg.pwmB, LOW);
      // MDD3A requires one PWM input per direction. Startup is LOW/LOW.
      const bool a = ledcAttachChannel(cfg.pwmA, 1000, 10, i * 2);
      const bool b = ledcAttachChannel(cfg.pwmB, 1000, 10, i * 2 + 1);
      pwmReady_[i] = a && b;
      if (pwmReady_[i]) pwmReady_[i] = writeDirectionalPwm(cfg, 0, [](uint8_t pin, int duty) { return ledcWrite(pin, duty); });
      if (!pwmReady_[i]) {
        if (a) ledcDetach(cfg.pwmA);
        if (b) ledcDetach(cfg.pwmB);
        pinMode(cfg.pwmA, OUTPUT);
        pinMode(cfg.pwmB, OUTPUT);
        digitalWrite(cfg.pwmA, LOW);
        digitalWrite(cfg.pwmB, LOW);
      }
      if (!pwmReady_[i]) latch(MotorFault::PwmOutput, i + 1);
      ready &= pwmReady_[i];
      const bool encoderReady = encoder_[i].begin(cfg);
      if (!encoderReady) latch(MotorFault::EncoderRead, i + 1);
      encodersReady &= encoderReady;
    }
    hardwareReady_ = encodersReady && ready;
    lastEncoderChange_ = lastPowered_ = sampledAt_ = millis();
    log("MOTOR", "output=%d encoders=%d", ready, encodersReady);
  }
  bool calibrated() const {
    return countsPerMeter_[0] > 0 && countsPerMeter_[1] > 0;
  }
  bool speedCalibrated() const { return maxSpeedMps() > 0; }
  float maxSpeedMps() const {
    return min(referenceCountsPerSecond_[0] * metersPerCount_[0],
               referenceCountsPerSecond_[1] * metersPerCount_[1]);
  }
  // Reserved legacy command cannot alter the hardware ceiling.
  bool setSpeedProfile(uint8_t start, uint32_t finish, float rampMetres, const MotionTuning& nextTuning = MotionTuning{}) {
    if (mode != Mode::Idle || applied[0] || applied[1] || !wheelsQuiet(millis(),ReferenceQuietMs) || start < MinProfileSpeedDkmh || start > MaxProfileSpeedDkmh ||
        finish < MinProfileSpeedDkmh || finish > MaxProfileSpeedDkmh || !nextTuning.valid()) return false;
    if (nextTuning.finalCm/100.f >= rampMetres) return false;
    if (!(rampMetres >= MinDecelDm / 10.0f && rampMetres <= MaxDecelDm / 10.0f)) return false;
    const uint8_t dm = uint8_t(lroundf(rampMetres * 10.0f));
    startSpeedDkmh = start;
    finishSpeedDkmh = uint8_t(finish);
    decelDm = dm;
    tuning = nextTuning;
    log("SPEED","model b=%.1f reaction=%u factor=%.2f gain=%.1f",tuning.brakeEstimate(),tuning.reactionMs(),tuning.boundaryFactor(),tuning.approachGain());
    log("SPEED", "start=%.1f km/h finish=%.1f km/h decel=%.1f m", start / 10.0f, finish / 10.0f, dm / 10.0f);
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
        wheelsQuiet(now,PairQuietMs) && fabsf(wheelMps(0))<=.02f && fabsf(wheelMps(1))<=.02f;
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
  bool ready() const { return hardwareReady_ && encodersReady && !faulted(); }
  bool wheelsQuiet(uint32_t now, uint32_t duration) const {
    return encodersReady && now - lastEncoderChange_ >= duration;
  }
  static constexpr uint32_t ReferenceQuietMs = 350;
  bool referenceInsideLimits() const {
    const float l=leftCentreEstimate(),r=rightCentreEstimate();
    return centered&&calibrated()&&encodersReady&&std::isfinite(l)&&std::isfinite(r)&&
        r-l<wheelMismatchLimit()&&l>=low_&&r<=high_;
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
    return fault==MotorFault::WheelMismatch || fault==MotorFault::NoFeedback ||
        (fault==MotorFault::TargetNotReached && faultMotor!=0);
  }
  bool referenceFault() const {
    return requiresRecenter() || fault==MotorFault::WheelMismatch || fault==MotorFault::TrackOverrun;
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
    for(auto& check:feedback_)check.reset();
    wheelBalance_.reset();feedbackSuspectMask_=0;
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
    if (mode != Mode::Idle || applied[0] || applied[1] || !refreshEncoders(now) || !canZero(now)) return false;
    log("ENCODER", "old reference: M1=%lld M2=%lld", (long long)countFromReference(0), (long long)countFromReference(1));
    for (unsigned i = 0; i < 2; ++i) {
      origin_[i] = sampledCounts_[i] = count[i];
      countsPerSecond[i] = integral_[i] = 0;
      feedback_[i].update(0, count[i], now);
    }
    sampledAt_ = now;
    speedSampleSeconds_ = 0;
    waiting_ = false;
    wheelBalance_.reset();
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
    log("ENCODER", "reference established at %.3f m; M1=0 M2=0", referenceM_);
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
      if(!std::isfinite(l)||!std::isfinite(r)||r-l>=wheelMismatchLimit()||
         l<low_||r>high_)return false;
    }
    if(!resetFault(now))return false;
    for(auto& check:feedback_)check.reset();
    feedbackSuspectMask_=0;
    log("FEEDBACK","Operator verified position; fault cleared, origins preserved; new command required");
    return true;
  }
  bool resetFault(uint32_t now) {
    if (!faulted()) return true;
    if (mode != Mode::Idle || applied[0] || applied[1] || now - faultAt_ < 500 || !hardwareReady_ ||
        !refreshEncoders(now) || !wheelsQuiet(now, ReferenceQuietMs) || now - lastPowered_ < ReferenceQuietMs) return false;
    if (!resetReady(now)) return false;
    if (fault == MotorFault::WheelMismatch && centered &&
        fabsf(float(count[0] - origin_[0]) * metersPerCount_[0] -
              float(count[1] - origin_[1]) * metersPerCount_[1]) >= wheelMismatchLimit()) return false;
    if (fault == MotorFault::TrackOverrun && centered &&
        (leftCentreEstimate() < low_ || rightCentreEstimate() > high_)) return false;
    for (unsigned i = 0; i < 2; ++i) {
      if (pwmReady_[i]) continue;
      const auto &cfg = settings_[i];
      const bool a = ledcAttachChannel(cfg.pwmA, 1000, 10, i * 2);
      const bool b = ledcAttachChannel(cfg.pwmB, 1000, 10, i * 2 + 1);
      pwmReady_[i] = a && b && writeDirectionalPwm(cfg, 0, [](uint8_t pin, int duty) { return ledcWrite(pin, duty); });
      if (!pwmReady_[i]) {
        if (a) ledcDetach(cfg.pwmA);
        if (b) ledcDetach(cfg.pwmB);
        for (uint8_t pin : {cfg.pwmA, cfg.pwmB}) { pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }
        return false;
      }
    }
    log("FAULT", "cleared %s after motor outputs and encoders became quiet", motorFaultMessage(fault));
    fault = MotorFault::None;
    faultMotor = 0;
    for(auto& check:feedback_)check.reset();
    feedbackSuspectMask_=0;
    wheelBalance_.reset();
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
  bool jog(Direction direction, uint32_t now, bool calibration=false) {
    if (!validDirection(direction) || pairCorridor_) return false;
    if (runtimeShared_ && !surveyed_ && !calibration) return false;
    if (side_ && !runtimeShared_ && !surveyed_ && (centered || int8_t(direction) != side_)) return false;
    const bool slow=calibration || (!side_ && !centered);
    if (slow && (!calibrated() || !speedCalibrated())) return false;
    if (mode != Mode::Jog || direction_ != direction || calibrationJog_!=slow) {
      if (!start(Mode::Jog, direction, now, 650, slow)) return false;
      calibrationJog_=slow;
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
  bool wheelTestReady(uint32_t now) const {
    return !runtimeShared_ && mode == Mode::Idle && permitted_ && ready() && calibrated() &&
        !applied[0] && !applied[1] && wheelsQuiet(now, ReferenceQuietMs);
  }
  bool startWheelTest(unsigned motor, uint32_t now, int sign=1, bool returnToOrigin=true) {
    if (motor >= 2 || (sign!=1&&sign!=-1) || !refreshEncoders(now) || !wheelTestReady(now)) return false;
    const auto turn = int64_t(llround(traceTicksPerTurn(motor)));
    if (turn <= 0) return false;
    if (centered) {
      const bool right = motor == (Motor1OnRight ? 0u : 1u);
      if (sign>0 ? wheelPosition(right)+1.2f*wheelTurnMetres_[motor]>high_ : wheelPosition(right)-1.2f*wheelTurnMetres_[motor]<low_) return false;
    }
    testMotor_ = motor;
    testOrigin_ = count[motor];
    testLegStart_ = testOrigin_;
    testGoal_ = testOrigin_ + sign*turn;
    testReturnToOrigin_=returnToOrigin;
    testReturning_ = testBraked_ = false;
    testCorrections_ = 0;
    testStarted_ = lastUpdate_ = now;
    testSign_ = int8_t(sign);
    direction_ = sign>0?Direction::Right:Direction::Left;
    integral_[motor] = 0;
    wheelBalance_.reset();
    mode = Mode::WheelTest;
    log("WHEEL", "M%u START encoder=%lld outbound=%lld", motor + 1,
        (long long)testOrigin_, (long long)testGoal_);
    return true;
  }
  bool softStopActive() const { return softStopping_; }
  void requestSoftStop(uint32_t now) {
    if (softStopping_) return;
    if (side_ || (mode != Mode::Target && mode != Mode::Program) ||
        waiting_ || reversalWaiting_ || !permitted_ || !ready() ||
        !centered || !calibrated() || !applied[0] || !applied[1] ||
        now-sampledAt_>120U) {
      stop(now, "command · brake LOW/LOW"); return;
    }
    const int sign=int8_t(direction_);
    const float v=max(sign*wheelMps(0),sign*wheelMps(1));
    const float room=sign>0 ? high_-wheelPosition(true)+HalfWheelbaseM :
        wheelPosition(false)+HalfWheelbaseM-low_;
    if (!isfinite(v) || v<=SoftStopEndMps || v>SoftStopMaxMps ||
        sign*wheelMps(0)<0 || sign*wheelMps(1)<0 ||
        room<=v*v/(2.f*SoftStopBoundaryDecelMps2)+SoftStopReserveM) {
      stop(now, "command · immediate brake (speed or boundary)"); return;
    }
    softStopping_=true;
    softStopAt_=now;
    softStartMps_=v;
    softTargetMps_=v;
    softRampSeconds_=SoftStopBaseSeconds+SoftStopSecondsPerMps*v;
    for (unsigned i=0;i<2;++i) softStartDuty_[i]=fabsf(applied[i])/1023.f;
    log("STOP", "soft stop requested: %.2f km/h, ramp %.3f s, nominal %.3f m, room %.2f m",
        double(v*3.6f),double(softRampSeconds_),double(v*softRampSeconds_*.5f),double(room));
  }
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
    rampedTargetMps_=0;speedCapGuard_.reset();
    mode = Mode::Idle;
    targetCentiKmh = 0;
    waiting_ = false;
    linkedGate_.reset();
    reversalWaiting_ = false;
    diagnostics_.reset();
    feedbackSuspectMask_=0;endpoint_.reset();
    finalPhase_ = FinalPhase::Drive;
    for (unsigned i = 0; i < 2; ++i) {
      integral_[i]=0;effectiveTargetKmh_[i]=0;write(i,0,now);feedback_[i].reset();
    }
    if((requiresRecenter()||fault==MotorFault::EncoderRead||fault==MotorFault::Reversed)&&centered&&(!side_||runtimeShared_)) {
      centered=surveyed_=false;stopPending_=false;
      log("ENCODER","position untrusted; establish physical centre before automatic motion");
    }
  }
  void tick(uint32_t now, bool permit, float speedCapMps = INFINITY,float trackingCapMps=INFINITY) {
    permitted_ = permit;
    if (side_) speedCapMps=min(speedCapMps,SharedMaxKmh/3.6f);
    if (pairCorridor_) speedCapMps=min(speedCapMps,PairTestMaxMps);
    if (mode==Mode::Jog && calibrationJog_) speedCapMps=min(speedCapMps,CalibrationJogMps);
    if (!refreshEncoders(now)) { stop(now, "encoder read error"); return; }
    const uint32_t sampleMs = now - sampledAt_;
    const bool freshSpeed = sampleMs >= 20;
    if (freshSpeed) {
      for (unsigned i = 0; i < 2; ++i) {
        countsPerSecond[i] = float(count[i] - sampledCounts_[i]) * 1000.0f / sampleMs;
        sampledCounts_[i] = count[i];
      }
      sampledAt_ = now;
      speedSampleSeconds_ = min<uint32_t>(sampleMs, 100) / 1000.0f;
    }
    float wheel[2]{};
    if (centered && calibrated()) {
      for (unsigned i = 0; i < 2; ++i)
        wheel[i] = referenceM_ + float(count[i] - origin_[i]) * metersPerCount_[i];
      position = (wheel[0] + wheel[1]) * 0.5f;
      if (stopPending_ && now - stopAt_ >= BrakeQuietMs && now - lastEncoderChange_ >= BrakeQuietMs) {
        saveStop(stoppedTarget_, stoppedOrigin_, stoppedDirection_);
        stopPending_ = false;
      }
    }
    const bool positionKnown = centered && calibrated();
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
      latch((rightCentreEstimate()-leftCentreEstimate()>=wheelMismatchLimit())?MotorFault::WheelMismatch:MotorFault::TrackOverrun);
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
    if(runtimeShared_&&positionKnown&&mode!=Mode::WheelTest&&
        (!std::isfinite(wheel[0]-wheel[1])||fabsf(wheel[0]-wheel[1])>=SharedWheelFaultM)) {
      if(!faulted()) {
        log("ENCODER","shared geometry M1=%+.3f M2=%+.3f delta=%+.1f cm limit=20 cm",
            double(wheel[0]),double(wheel[1]),double((wheel[0]-wheel[1])*100.f));
        log("ENCODER","M1/M2 ticks=%lld/%lld PWM=%d/%d speed=%.2f/%.2f km/h",
            (long long)count[0],(long long)count[1],applied[0],applied[1],
            double(wheelMps(0)*3.6f),double(wheelMps(1)*3.6f));
      }
      latch(MotorFault::WheelMismatch);
      stop(now,"shared wheel geometry >= 20 cm");return;
    }
    if (!permit || faulted()) { stop(now, "interlock"); return; }
    if (mode == Mode::Idle) return;
    if(mode==Mode::Program && linkedGate_.initialHold() && !softStopping_) {
      if(!linkedGate_.consumeInitial()) return;
      started_=lastUpdate_=now;
      if(waiting_)waitAt_=now;
      resetSync();
      log("SYNC","linked initial pass released");
    }
    if (softStopping_) {
      const int sign=int8_t(direction_);
      const float room=sign>0 ? high_-rightAxleCentre : leftAxleCentre-low_;
      if (!positionKnown || fabsf(wheel[0]-wheel[1])>0.5f) {
        if (positionKnown) latch(MotorFault::WheelMismatch);
        stop(now, "soft stop · encoder interlock"); return;
      }
      if (room<=SoftStopReserveM || now-softStopAt_>=SoftStopMaxMs ||
          (isfinite(speedCapMps) && max(fabsf(wheelMps(0)),fabsf(wheelMps(1)))>=speedCapMps)) {
        stop(now, "soft stop · safety limit"); return;
      }
      for (unsigned i=0;i<2;++i) {
        int64_t progress;
        if (feedback_[i].sample(count[i],now,progress) && progress<=0) {
          latch(progress<0 ? MotorFault::Reversed : MotorFault::NoFeedback,i+1);
          stop(now, "soft stop · motor feedback fault"); return;
        }
      }
      const float actual=max(sign*wheelMps(0),sign*wheelMps(1));
      if (sign*wheelMps(0)<-.10f || sign*wheelMps(1)<-.10f ||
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
      driveBalancedWheels(sign,softTargetMps_,false,dt,now,difference,speedCapMps,true);
      return;
    }
    if (mode == Mode::WheelTest) {
      if (positionKnown && fabsf(wheel[0] - wheel[1]) > 0.5f) {
        latch(MotorFault::WheelMismatch);
        stop(now, "encoders disagree");
      } else {
        serviceWheelTest(now, freshSpeed);
      }
      return;
    }
    if (reversalWaiting_) {
      if ((mode == Mode::Jog && now - jogAt_ >= 500U) || now - reversalAt_ >= 2000U) {
        stop(now, "reversal quiet timeout");
        return;
      }
      if (now - lastPowered_ < ReferenceQuietMs || !wheelsQuiet(now, ReferenceQuietMs)) return;
      reversalWaiting_ = false;
      started_ = now;
      resetSync();
      lastUpdate_ = now;
      log("MOVE", "reversal: wheels quiet, starting");
    }
    const uint32_t elapsed = now - started_;
    if ((mode == Mode::Timed && elapsed >= duration_) || (mode == Mode::Jog && now - jogAt_ >= 500U) ||
        (mode != Mode::Timed && elapsed >= ((mode == Mode::Survey || mode == Mode::Park) ? 65000U :
          (positionCommand() ? (pairCorridor_?PairPhaseTimeoutMs:
              segmentTimeoutMs(segmentLength_,presetKmh(speed)/3.6f)) : 30000U)) && !waiting_)) {
      stop(now, mode == Mode::Jog ? "jog heartbeat timeout" : mode == Mode::Timed ? "timed test completed" : "segment time limit");
      return;
    }
    const int sign = int8_t(direction_);
    const float physicalLimit=runtimeShared_?runtimeLength_*.5f-HalfWheelbaseM-CalibrationEndReserveM:high_;
    const float boundaryLeft = manualCalibration&&positionKnown?
        calibrationRoom(wheel[0],wheel[1],physicalLimit,sign):
        (sign > 0 ? high_ - rightAxleCentre : leftAxleCentre - low_);
    const bool nearEdge=positionKnown && boundaryLeft<=decelDm/10.f;
    if (centered && calibrated() && fabsf(wheel[0] - wheel[1]) >= wheelMismatchLimit()) {
      log("FAULT", "M1=%+.3f m M2=%+.3f m difference=%+.3f m PWM=%d/%d",
          wheel[0], wheel[1], wheel[0] - wheel[1], applied[0], applied[1]);
      const unsigned ahead = int8_t(direction_)*(wheel[0]-wheel[1])>0 ? 0 : 1;
      log("FAULT", "goal=%.2f preset=%.1f M1=%.2f M2=%.2f", fabsf(targetCentiKmh)/100.f,presetKmh(speed),fabsf(wheelMps(0))*3.6f,fabsf(wheelMps(1))*3.6f);
      log("SLIP", "M%u leads M%u %s%s; slip?",ahead+1,2-ahead,directionName(),nearEdge?" edge":"");
      latch(MotorFault::WheelMismatch, ahead+1);
      stop(now, "encoders disagree");
      return;
    }
    if (positionKnown && boundaryLeft <= stopLeadM() &&
        (mode == Mode::Timed || mode == Mode::Jog)) { stop(now, "track limit"); return; }

    const bool positioning = positionCommand();
    const bool tickPositioning = positionKnown && ordinaryPositionCommand();
    const auto error = tickPositioning ? targetTickError(sign) :
        PositionTickError{sign * (target - (positionKnown ? positionForTarget(target) : position)),
                          sign * (target - (positionKnown ? positionForTarget(target) : position))};
    const float remaining = float(error.actualM);
    const float controlRemaining = float(error.controlM);
    uint8_t endpointMissing=0;
    if (positioning) {
      if (!waiting_ && positionKnown && ordinaryPositionCommand() && !endpoint_.active()) {
        const float request=std::min(presetKmh(speed)/3.6f,std::min(speedCapMps,trackingCapMps));
        const auto zones=pairCorridor_?adaptiveMotionZones(segmentLength_,decelDm/10.f,tuning,request,
            startSpeedDkmh/36.f,finishSpeedDkmh/36.f,stopLeadM()):travelPlan(segmentLength_,decelDm/10.f,request,
            startSpeedDkmh/36.f,finishSpeedDkmh/36.f,tuning,stopLeadM()).zones;
        float plannedBrake=zones.brake;
        if(adaptiveOrdinaryTravel()) {
          const auto plan=adaptivePlan(request);
          const float actual=std::max({0.f,sign*wheelMps(0),sign*wheelMps(1)});
          plannedBrake=std::max(plan.brakeZone,plan.stoppingRoom(actual));
        }
        const float zone=independentPrecision()?std::max(plannedBrake,PrecisionApproach::ZoneM):plannedBrake;
        if(std::min(remaining,boundaryLeft)<=std::max(zone,stopLeadM())) {
          endpoint_.begin(now,count,sign);endpointBalance_.reset();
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

      if(endpoint_.active())endpointMissing=endpoint_.sample(now,count,applied,finalPhase_!=FinalPhase::Brake);
      const bool precision=precisionActive(sign);
      const float toward=std::max({0.f,sign*wheelMps(0),sign*wheelMps(1)});
      const bool linked=linkedFineApproach();
      const bool boundaryBrake=linked?PrecisionApproach::boundaryBrake(boundaryLeft,toward,stopLeadM()):
          precision&&PrecisionApproach::boundaryBrake(boundaryLeft,toward,stopLeadM(),tuning);
      if(boundaryBrake&&finalPhase_==FinalPhase::Drive&&remaining>positionSettleTolerance()) {
        log("ENDPOINT","predictive boundary brake room=%.3f speed=%.2f",boundaryLeft,toward*3.6f);
        failEndpoint(now,0,"target not reached: braking reserve");return;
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
    if(endpoint_.active() && ordinaryPositionCommand()) {
      const uint8_t missing=endpointMissing;
      if(missing) {
        // Read both channels before classifying a final-approach timeout.
        log("ENDPOINT","no progress mask=%u",unsigned(missing));
        // No commanded drive is a positioning failure, not lost encoder feedback.
        const uint8_t feedbackMissing=linkedGate_.active()&&missing==3&&
            !endpoint_.strong(0)&&!endpoint_.strong(1)?0:missing;
        failEndpoint(now,feedbackMissing==1?1:feedbackMissing==2?2:0,
            "target not reached: final progress timeout",feedbackMissing);
        return;
      }
    }
    const unsigned stalled=diagnostics_.update(now,sign,applied,wheelMps(0),wheelMps(1));
    if(stalled) log("WARN", "M%u slow M%u moves %s%s PWM=%d/%d",stalled,3-stalled,directionName(),nearEdge?" edge":"",applied[0],applied[1]);
    for (unsigned i = 0; i < 2; ++i) {
      int64_t progress;
      if (feedback_[i].sample(count[i], now, progress) && progress <= 0) {
        // The endpoint watchdog owns missing progress; reversal stays immediate.
        if(progress==0&&endpoint_.active()&&ordinaryPositionCommand())continue;
        latch(progress < 0 ? MotorFault::Reversed : MotorFault::NoFeedback, i + 1);
        const auto &cfg = settings_[i];
        const int physical = cfg.reverseMotor ? -applied[i] : applied[i];
        log("FAULT", "M%u dir=%d ticks=%lld PWM=%d", i + 1, sign, (long long)progress, applied[i]);
        log("FEEDBACK","M%u powered=%lu ms loaded=%lu ms motionSeen=%d",
            i+1,(unsigned long)feedback_[i].poweredMs(),(unsigned long)feedback_[i].loadedMs(),feedback_[i].motionSeen());
        log("FAULT", "goal=%.2f M1=%.2f M2=%.2f PWM=%d/%d",fabsf(targetCentiKmh)/100.f,fabsf(wheelMps(0))*3.6f,fabsf(wheelMps(1))*3.6f,applied[0],applied[1]);
        if (progress==0 && sign*wheelMps(1-i)>.05f)
          log("SLIP", "M%u stall M%u moves %s%s; load/slip/encoder?",i+1,2-i,directionName(),nearEdge?" edge":"");
        log("PWM", "M%u GPIO%u=%d GPIO%u=%d cmd", i + 1,
            cfg.pwmA, max(0, physical), cfg.pwmB, max(0, -physical));
        stop(now, "motor feedback fault");
        return;
      }
    }
    if (now - lastPowered_ < 100) return;
    if (now - lastUpdate_ < 20) return;
    const float updateSeconds = min<uint32_t>(now - lastUpdate_, 50) / 1000.0f;
    lastUpdate_ = now;
    const float targetMps=computeTargetSpeed(sign,positioning,controlRemaining,positionKnown,boundaryLeft,elapsed,creeping,std::min(speedCapMps,trackingCapMps));
    targetCentiKmh=int16_t(std::clamp(std::lround(sign*targetMps*360.f),-32767L,32767L));
    float progressDifference=0;
    if (!driveBalancedWheels(sign,targetMps,creeping,updateSeconds,now,progressDifference,speedCapMps)) return;
    reportDrive(now,fabsf(targetCentiKmh)/360.f,progressDifference);
  }
 private:
  void serviceWheelTest(uint32_t now, bool freshSpeed) {
    const unsigned i = testMotor_;
    if (now - testStarted_ >= 15000U) { stop(now, "wheel test timeout"); return; }
    const int64_t error = testGoal_ - count[i];
    if (testBraked_) {
      if (now - testBrakeAt_ < BrakeQuietMs || !wheelsQuiet(now, BrakeQuietMs)) return;
      if(!testReturnToOrigin_) {stop(now,"single wheel turn settled");return;}
      if (testReturning_ && !error) { stop(now, "wheel returned to starting count"); return; }
      if (testReturning_ && testCorrections_++ >= 3) { stop(now, "wheel did not reach starting count"); return; }
      testReturning_ = true;
      testGoal_ = testOrigin_;
      testLegStart_ = count[i];
      testSign_ = testGoal_ > count[i] ? 1 : -1;
      direction_ = testSign_ > 0 ? Direction::Right : Direction::Left;
      testBraked_ = false;
      integral_[i] = 0;
      log("WHEEL", "M%u return target=%lld", i + 1, (long long)testGoal_);
      return;
    }
    if (testSign_ * error <= 0) {
      write(i, 0, now);
      targetCentiKmh = 0;
      effectiveTargetKmh_[i] = 0;
      testBraked_ = true;
      testBrakeAt_ = now;
      return;
    }
    int64_t feedbackProgress=0;
    const int64_t signedTravel = testSign_ * (count[i] - testLegStart_);
    if (signedTravel < -6 || (feedback_[i].sample(count[i], now, feedbackProgress) && feedbackProgress <= 0)) {
      latch(signedTravel < -6 || feedbackProgress<0 ? MotorFault::Reversed : MotorFault::NoFeedback, i + 1);
      stop(now, "wheel test encoder feedback");
      return;
    }
    if (!freshSpeed) return;
    const float dt = speedSampleSeconds_;
    speedSampleSeconds_ = 0;
    const float remainingM = fabsf(float(error)) * metersPerCount_[i];
    const float targetMps = std::clamp(sqrtf(.8f * remainingM), .06f, 1.f / 3.6f);
    const float feedForward = targetMps * countsPerMeter_[i] / referenceCountsPerSecond_[i];
    const float duty = wheelDuty(targetMps, testSign_ * wheelMps(i), wheelTurnMetres_[i], feedForward,
        pwmCeiling(i), 0.f, dt, fabsf(applied[i]) / 1023.f, dt, integral_[i]);
    targetCentiKmh = int16_t(lroundf(testSign_ * targetMps * 360.f));
    effectiveTargetKmh_[i] = targetMps * 3.6f;
    write(i, testSign_ * int(lroundf(1023.f * duty)), now);
    if (faulted()) stop(now, "wheel test PWM error");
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
    if(positionKnown&&adaptiveOrdinaryTravel()) {
      const auto plan=adaptivePlan(limitMps);
      // Time-based acceleration; target and track envelopes remain independent.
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
  bool driveBalancedWheels(int sign,float targetMps,bool creeping,float updateSeconds,
                           uint32_t now,float& progressDifference,float speedCapMps,bool stopping=false) {
    const bool precision=!stopping&&precisionActive(sign);
    const float controlSeconds = speedSampleSeconds_;
    speedSampleSeconds_ = 0;
    const float filterSeconds=precision?.04f:.12f;
    if(controlSeconds>0)for(unsigned i=0;i<2;++i)
      sharedFilteredMps_[i]+=controlSeconds/(filterSeconds+controlSeconds)*(wheelMps(i)-sharedFilteredMps_[i]);
    const float measured[2]={sharedFilteredMps_[0],sharedFilteredMps_[1]};
    const float rawMax=std::max(fabsf(wheelMps(0)),fabsf(wheelMps(1)));
    const float filteredMax=std::max(fabsf(measured[0]),fabsf(measured[1]));
    const bool wasHeld=speedCapGuard_.held();
    const float capScale=speedCapGuard_.update(rawMax,filteredMax,speedCapMps,updateSeconds);
    if(wasHeld!=speedCapGuard_.held())log("LIMIT","hard speed cap %s raw=%.2f cap=%.2f km/h",
        speedCapGuard_.held()?"hold":"release",rawMax*3.6f,speedCapMps*3.6f);
    const bool slowShared=std::isfinite(speedCapMps) && speedCapMps<=.60f;
    if(pairCorridor_)targetMps=std::min(targetMps,std::max(0.f,speedCapMps)*.72f);
    else if(slowShared)targetMps=std::min(targetMps,std::max(0.f,speedCapMps)*.65f);
    // Keep tracking headroom below a moving collision-speed envelope.
    else if(runtimeShared_&&std::isfinite(speedCapMps)&&
            speedCapMps<SharedMaxKmh/3.6f)
      targetMps=std::min(targetMps,speedCapMps*.78f);
    targetMps*=speedCapGuard_.targetScale();
    if(speedCapGuard_.held())targetMps=rampedTargetMps_=0.f;
    // Ramp increases continuously, including held jog commands.
    const float acceleration=std::max(.15f,tuning.accelDkmh/36.f);
    rampedTargetMps_=std::min(targetMps,rampedTargetMps_+acceleration*updateSeconds);
    targetMps=rampedTargetMps_;
    targetCentiKmh=int16_t(std::clamp(std::lround(sign*targetMps*360.f),-32767L,32767L));
    const float trimFraction=.25f;
    progressDifference = 0;
    if (!centered && calibrated()) progressDifference = segmentLead(sign);
    if (centered && calibrated()) {
      const float first = float(count[0] - origin_[0]) * metersPerCount_[0];
      const float second = float(count[1] - origin_[1]) * metersPerCount_[1];
      progressDifference = sign * (first - second);
    }
    if(runtimeShared_&&centered) {
      if(!std::isfinite(progressDifference)||fabsf(progressDifference)>=SharedWheelFaultM) {
        latch(MotorFault::WheelMismatch);
        stop(now,"pair wheel geometry");return false;
      }
      if(pairCorridor_)targetMps=std::min(targetMps,pairWheelTargetCap(progressDifference));
      else {
        const float blend=std::clamp((fabsf(progressDifference)-PairWheelWarnM)/
            (PairWheelSlowM-PairWheelWarnM),0.f,1.f);
        targetMps+=(std::min(targetMps,.25f)-targetMps)*blend;
      }
      rampedTargetMps_=std::min(rampedTargetMps_,targetMps);
      targetCentiKmh=int16_t(std::lround(sign*targetMps*360.f));
    }
    if (controlSeconds > 0) {
      wheelBalance_.updateLinear(sign*measured[0],sign*measured[1],controlSeconds,
                                  tuning.balancePct/100.f,progressDifference,WheelBalance::PositionDeadbandM,pairCorridor_?6.f:slowShared?4.f:2.f);
      if (creeping) wheelBalance_.resetSaturation();
      else wheelBalance_.updateSaturation(sign*wheelMps(0),sign*wheelMps(1),
          fabsf(applied[0])/1023.f,fabsf(applied[1])/1023.f,
          pwmCeiling(0),pwmCeiling(1),controlSeconds);
    }
    if (controlSeconds>0)
      sync_.sample(now-started_,sign*wheelMps(0),sign*wheelMps(1),segmentLead(sign),
                   wheelBalance_.trim(0),wheelBalance_.trim(1));
    // A missing response is first handled by reducing the leading drive.
    const bool finalDrive=endpoint_.active()&&ordinaryPositionCommand()&&!stopping;
    const uint8_t oldFaster=endpointBalance_.faster();
    const uint8_t faster=endpointBalance_.update(now,sign,measured[0],measured[1],
        finalDrive&&targetMps>0&&!speedCapGuard_.held());
    if(faster&&faster!=oldFaster) {
      const unsigned front=EndpointSpeedBalance::front(sign,Motor1OnRight);
      log("ENDPOINT","speed gap %s front=M%u faster=M%u",directionName(),front+1,faster);
      log("SLIP","possible slip M%u v=%.2f/%.2f km/h",faster,sign*measured[0]*3.6f,sign*measured[1]*3.6f);
    }
    const uint8_t suspectMask=finalDrive?
        ((endpoint_.age(0,now)>=EndpointProgress::WarnMs&&applied[0]?1:0)|
         (endpoint_.age(1,now)>=EndpointProgress::WarnMs&&applied[1]?2:0)):
        ((feedback_[0].suspect()?1:0)|(feedback_[1].suspect()?2:0));
    if(suspectMask!=feedbackSuspectMask_) {
      log("FEEDBACK","suspect mask=%u PWM=%d/%d ticks=%lld/%lld",
          unsigned(suspectMask),applied[0],applied[1],(long long)count[0],(long long)count[1]);
      feedbackSuspectMask_=suspectMask;
    }
    const bool oneSuspect=suspectMask==1||suspectMask==2;
    const unsigned suspected=suspectMask==1?0:1;
    if(oneSuspect) {
      // Keep the unresponsive motor under normal PI and current protection.
      // The other motor must not pull the carriage away while feedback is absent.
      targetMps=std::min(targetMps,.25f);
      rampedTargetMps_=std::min(rampedTargetMps_,targetMps);
      targetCentiKmh=int16_t(std::lround(sign*targetMps*360.f));
    }
    const bool hardCap=speedCapGuard_.held();
    const float previousDuty[2]={fabsf(applied[0])/1023.f,fabsf(applied[1])/1023.f};
    for (unsigned i = 0; i < 2; ++i) {
      if(hardCap||capScale<=0.f) {
        if(speedCapMps<=0)integral_[i]=0;
        else if(integral_[i]>0)integral_[i]*=std::max(0.f,1.f-2.f*updateSeconds);
        effectiveTargetKmh_[i]=0;
        write(i,0,now);
        if(faulted()) {stop(now,"motor PWM error");return false;}
        continue;
      }
      const float correction=wheelBalance_.controlTrim(i);
      // Do not reduce available torque just because the speed setpoint is low.
      float ceiling = pwmCeiling(i)*capScale;
      if(runtimeShared_&&centered&&sign*measured[i]>.025f)ceiling=leadingDutyCeiling(progressDifference,i,previousDuty[1-i],
          DriverDutyRisePerSecond*updateSeconds,ceiling);
      if(oneSuspect&&i!=suspected&&(!runtimeShared_||sign*measured[i]>.025f))ceiling=std::min(ceiling,
          std::max(0.f,previousDuty[i]-1.0f*updateSeconds));
      float reachable=wheelBalance_.reachableTarget(i,targetMps);
      if(finalDrive&&faster==i+1)
        reachable=EndpointSpeedBalance::limitedTarget(reachable,sign*measured[1-i]);
      effectiveTargetKmh_[i]=sign*balancedTargetMps(reachable,correction,trimFraction)*3.6f;
      const float feedForward = reachable * countsPerMeter_[i] / referenceCountsPerSecond_[i];
      // Raw feedback catches a release from static friction before the filter.
      if(precision&&PrecisionApproach::overspeed(sign*wheelMps(i),fabsf(effectiveTargetKmh_[i])/3.6f)) {
        if(applied[i])log("ENDPOINT","M%u raw overspeed %.2f km/h; PWM cut",i+1,sign*wheelMps(i)*3.6f);
        integral_[i]=0;
        write(i,0,now);
        if(faulted()){stop(now,"motor PWM error");return false;}
        continue;
      }
      const float oldIntegral=integral_[i];
      const float riseRate=stopping||precision?DriverDutyRisePerSecond:
          mode==Mode::Jog?ManualJogDutyRisePerSecond:ordinaryPositionCommand()||mode==Mode::Timed?TravelDutyRisePerSecond:DriverDutyRisePerSecond;
      const float integralSeconds=precision?PrecisionApproach::integralSample(controlSeconds,endpoint_.age(i,now)):controlSeconds;
      float duty=wheelDuty(reachable,sign*measured[i],wheelTurnMetres_[i],feedForward,ceiling,
          correction,integralSeconds,fabsf(applied[i])/1023.f,updateSeconds,integral_[i],trimFraction,precision?3.f:pairCorridor_?2.0f:slowShared?.6f:1.2f,riseRate);
      if(capScale<1.f)integral_[i]=std::min(integral_[i],oldIntegral);
      const bool assist=endpoint_.active()&&ordinaryPositionCommand()&&!stopping&&
          endpoint_.age(i,now)>=EndpointProgress::WarnMs&&reachable>.025f&&
          fabsf(wheelMps(i))<.02f&&fabsf(measured[i])<.025f&&capScale>=.999f&&
          (!oneSuspect||i==suspected)&&
          sign*(target-positionForTarget(target))>stopLeadM()+.01f&&
          (sign>0?high_-rightCentreEstimate():leftCentreEstimate()-low_)>stopLeadM()+.01f;
      if(assist) duty=precision?PrecisionApproach::recoveryDuty(duty,previousDuty[i],ceiling,updateSeconds):
          EndpointProgress::assist(duty,previousDuty[i],ceiling,updateSeconds,true);
      if (stopping) {
        // PWM may decrease faster for PI or safety, but never rise.
        const float envelope=softStartDuty_[i]*softStopRemaining(now);
        duty=min(duty,min(fabsf(applied[i])/1023.f,envelope));
      }
      write(i,sign*int(duty*1023.f),now);
      if (faulted()) { stop(now, "motor PWM error"); return false; }
    }
    return true;
  }
  void reportDrive(uint32_t now,float targetMps,float progressDifference) {
    if (now - telemetryAt_ >= 500) {
      telemetryAt_ = now;
      log("MOTOR", "PWM=%d/%d goal=%.2f preset=%.1f M1=%.2f M2=%.2f", applied[0], applied[1], targetMps*3.6f, presetKmh(speed),
          wheelMps(0)*3.6f, wheelMps(1)*3.6f);
      const float trim0=wheelBalance_.trim(0);
      const float trim1=wheelBalance_.trim(1);
      if (trim0 > 0 || trim1 > 0)
        log("BALANCE", "offset=%.2f/%.2f km/h PI-I=%+.3f/%+.3f", 3.6f*trim0,3.6f*trim1,integral_[0],integral_[1]);
      if (wheelBalance_.saturationReference()>=0)
        log("SATURATION", "reference=M%d effective=%.2f/%.2f km/h",wheelBalance_.saturationReference()+1,
            balancedTargetMps(wheelBalance_.reachableTarget(0,targetMps),wheelBalance_.controlTrim(0))*3.6f,
            balancedTargetMps(wheelBalance_.reachableTarget(1,targetMps),wheelBalance_.controlTrim(1))*3.6f);
      if (fabsf(progressDifference) >= 0.005f)
        log("BALANCE", "travel difference=%+.1f cm from reference", progressDifference * 100.0f);
    }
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
        tuning.accelDkmh/36.f,b,reaction,factor,tuning.brakeShare/100.f,stopLeadM());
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
    int axle = lowGoal(target) ? (Motor1OnRight ? 1 : 0) :
               highGoal(target) ? (Motor1OnRight ? 0 : 1) : -1;
    if(runtimeShared_&&axle>=0) {
      const float a=float(count[0]-origin_[0])*metersPerCount_[0];
      const float b=float(count[1]-origin_[1])*metersPerCount_[1];
      axle=(target==low_?a<=b:a>=b)?0:1;
    }
    const int64_t ticks[2]{count[0] - origin_[0], count[1] - origin_[1]};
    return positionTickError(double(target) - double(referenceM_), sign, ticks, metersPerCount_, axle);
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
  float pwmCeiling(unsigned i) const {
    const float requestedCeiling = maxPwm / 100.0f;
    return min(constrain(settings_[i].dutyMultiplier, 0.0f, 1.0f), requestedCeiling);
  }
  void logEndpoint(uint32_t now,const char* why) {
    auto& r=endpointReport_;r=EndpointReport{};
    r.valid=true;r.at=now;r.position=position;r.target=target;
    r.remaining=target-positionForTarget(target);
    r.fault=uint8_t(fault);r.motor=faultMotor;
    log("ENDPOINT","result fault=%u motor=%u",unsigned(r.fault),unsigned(r.motor));
    for(unsigned i=0;i<2;++i){
      r.ticks[i]=endpoint_.travel(i,count[i]);r.travel[i]=float(r.ticks[i])*metersPerCount_[i];
      r.pwm[i]=applied[i];r.speed[i]=wheelMps(i)*3.6f;
      r.noProgress[i]=endpoint_.age(i,now);r.powered[i]=endpoint_.powered(i);
      r.strong[i]=endpoint_.strong(i);
      log("ENDPOINT","M%u ticks=%lld d=%+.3fm",i+1,(long long)r.ticks[i],r.travel[i]);
      log("ENDPOINT","M%u pwm=%d v=%.2f km/h",i+1,r.pwm[i],r.speed[i]);
      log("ENDPOINT","M%u noTicks=%lu on=%lu ms",i+1,(unsigned long)r.noProgress[i],(unsigned long)r.powered[i]);
    }
    r.fasterMask=endpointBalance_.seen();r.peakSpeedGapKmh=endpointBalance_.peak()*3.6f;
    r.frontMotor=EndpointSpeedBalance::front(int8_t(direction_),Motor1OnRight)+1;
    log("ENDPOINT","delta=%+.1fcm remain=%+.3fm",(r.travel[0]-r.travel[1])*100.f,r.remaining);
    log("ENDPOINT","front=M%u fasterMask=%u gap=%.2fkm/h",r.frontMotor,r.fasterMask,r.peakSpeedGapKmh);
    (void)why; // STOP/MOVE stores the full result.
  }
  void failEndpoint(uint32_t now,uint8_t motor,const char* reason,uint8_t missing=0) {
    const bool known=centered&&calibrated()&&encodersReady&&hardwareReady_&&!faulted();
    const float l=leftCentreEstimate(),r=rightCentreEstimate();
    const bool bounds=std::isfinite(l)&&std::isfinite(r)&&l>=low_&&r<=high_;
    const bool agree=std::isfinite(l)&&std::isfinite(r)&&r-l<wheelMismatchLimit();
    const bool bothMoved=endpoint_.active()&&int8_t(direction_)*endpoint_.travel(0,count[0])>0&&
        int8_t(direction_)*endpoint_.travel(1,count[1])>0;
    // Never turn a pair corridor failure or unilateral feedback loss into a warning.
    if(!pairCorridor_&&endpointCanWarn(missing,known,bounds,agree,bothMoved)){
      endpointWarnSerial_=nextRecoverySerial(endpointWarnSerial_);endpointWarnActive_=true;
      log("WARN","endpoint stopped short; reference retained; new command required");
    } else if(!agree&&known)latch(MotorFault::WheelMismatch,motor);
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
        fabsf(wheelMps(0)) <= .02f && fabsf(wheelMps(1)) <= .02f;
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
      for (unsigned i = 0; i < 2; ++i) { integral_[i] = 0; effectiveTargetKmh_[i]=0; write(i, 0, now); }
      log("BRAKE", "LOW/LOW remaining=%.3f m", remaining);
      if (faulted()) stop(now, "motor PWM error");
      return true;
    }
    if (finalPhase_ == FinalPhase::Creep) return false;
    if (now - brakeAt_ < BrakeQuietMs || now - lastEncoderChange_ < BrakeQuietMs) return true;
    if (mode == Mode::Park && fabsf(remaining) > tolerance) {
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
    if (remaining > tolerance && (mode == Mode::Park || mode == Mode::Survey)) {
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
        if(remaining>settledTolerance)failEndpoint(now,0,"target not reached: stopped short");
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
  float segmentLead(int sign) const {
    return sign*(float(count[0]-syncOrigin_[0])*metersPerCount_[0]-
                 float(count[1]-syncOrigin_[1])*metersPerCount_[1]);
  }
  float referenceLead() const {
    return float(count[0]-origin_[0])*metersPerCount_[0]-float(count[1]-origin_[1])*metersPerCount_[1];
  }
  void resetSync(){sync_.reset();syncOrigin_[0]=count[0];syncOrigin_[1]=count[1];syncStartReferenceLead_=referenceLead();}
  void logMoveEnd(uint32_t now, const char *reason) {
    if(sync_.samples){
      log("SYNC", "start M1=%ld M2=%ld sync=%ld ms",long(sync_.firstMotion[0]==SyncMetrics::Unseen?-1:long(sync_.firstMotion[0])),long(sync_.firstMotion[1]==SyncMetrics::Unseen?-1:long(sync_.firstMotion[1])),long(sync_.firstSync==SyncMetrics::Unseen?-1:long(sync_.firstSync)));
      log("SYNC", "start2s peak gap=%.2fkm/h lead=%.1fcm",sync_.peakStartupDelta*3.6f,sync_.peakStartupSignedLead*100.f);
      log("SYNC", "segment peak=%.1fcm end=%+.1fcm",sync_.peakLead*100.f,segmentLead(int8_t(direction_))*100.f);
      log("SYNC", "offset active=%lums",(unsigned long)sync_.correctionMs);
      if(centered && calibrated()) log("SYNC", "ref gap start=%+.1f end=%+.1f cm",syncStartReferenceLead_*100.f,referenceLead()*100.f);
    }
    log("MOVE", "END at=%+.3f m %lu ms (%s)", position, (unsigned long)(now - started_), reason);
  }
  bool positionCommand() const { return mode == Mode::Target || mode == Mode::Program || mode == Mode::Survey || mode == Mode::Park; }
  void saveStop(float commanded, float origin, int8_t direction) {
    if(centered && calibrated()) log("SYNC", "ref gap after quiet=%+.1f cm",referenceLead()*100.f);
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
  bool refreshEncoders(uint32_t now) {
    int64_t current[2];
    for (unsigned i = 0; i < 2; ++i) {
      if (!encoder_[i].read(current[i])) {
        // Retry the hardware read once, without sleeping or inventing counts.
        if(!encoder_[i].read(current[i])) {
          encodersReady=false;lastEncoderChange_=now;
          latch(MotorFault::EncoderRead,i+1);return false;
        }
        if(!encoderRetryAt_[i]||now-encoderRetryAt_[i]>=1000U) {
          encoderRetryAt_[i]=now;log("ENCODER","M%u PCNT read recovered on retry",i+1);
        }
      }
    }
    if (!encodersReady || count[0] != current[0] || count[1] != current[1]) lastEncoderChange_ = now;
    count[0] = current[0]; count[1] = current[1];
    encodersReady = true;
    return true;
  }
  void latch(MotorFault reason, uint8_t motor = 0) {
    if (faulted()) return;
    fault = reason;
    faultMotor = motor;
    faultAt_ = millis();
    log("FAULT", "motor=%u %s", motor, motorFaultMessage(reason));
  }
  bool start(Mode modeWanted, Direction direction, uint32_t now, uint32_t duration = 0, bool calibration=false) {
    if (softStopping_) return false;
    if (!refreshEncoders(now)) { stop(now, "encoder read error before start"); return false; }
    const bool manual=modeWanted==Mode::Jog && calibration && (!side_ || runtimeShared_);
    if(!manual&&centered&&(!side_||runtimeShared_)&&
       (leftCentreEstimate()<low_||rightCentreEstimate()>high_))return false;
    // The coordinator grants a calibration permit before the next motor tick.
    if (!ready() || (!permitted_ && !manual) || !speedCalibrated() ||
        (!manual && ((!side_ && !centered) || (runtimeShared_ && (!centered || !surveyed_))))) return false;
    if (centered && fabsf(float(count[0] - origin_[0]) * metersPerCount_[0] -
                          float(count[1] - origin_[1]) * metersPerCount_[1]) >= wheelMismatchLimit()) {
      latch(MotorFault::WheelMismatch);
      stop(now, "encoders disagree before start");
      return false;
    }
    const bool reversing = direction != direction_;
    if (mode != Mode::Idle && !waiting_) stop(now, "replaced");
    reversalWaiting_ = reversing && (now - lastPowered_ < ReferenceQuietMs || !wheelsQuiet(now, ReferenceQuietMs));
    reversalAt_ = now;
    if (reversalWaiting_) log("MOVE", "reversal: waiting for quiet wheels");
    stopPending_ = false;
    mode = modeWanted;
    targetCentiKmh = 0;
    direction_ = direction;
    started_ = now;
    segmentStartM_ = position;
    resetSync();
    rampedTargetMps_=0;speedCapGuard_.reset();
    duration_ = duration;
    waiting_ = false;
    finalPhase_ = FinalPhase::Drive;
    wheelBalance_.reset();
    diagnostics_.reset();
    feedbackSuspectMask_=0;endpoint_.reset();endpointReport_=EndpointReport{};endpointWarnActive_=false;
    for (unsigned i = 0; i < 2; ++i) {
      integral_[i] = 0; effectiveTargetKmh_[i]=0;sharedFilteredMps_[i]=wheelMps(i);
      feedback_[i].reset();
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
  void write(unsigned i, int val, uint32_t now) {
    if (!pwmReady_[i] || val == applied[i]) return;
    const auto &cfg = settings_[i];
    const int physical = cfg.reverseMotor ? -val : val;
    // Clear the opposite input before applying duty to the selected input.
    const bool ok = writeDirectionalPwm(cfg, val, [](uint8_t pin, int duty) { return ledcWrite(pin, duty); });
    if (!ok) {
      for (uint8_t pin : {cfg.pwmA, cfg.pwmB}) {
        ledcDetach(pin);
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
      }
      pwmReady_[i] = false;
      latch(MotorFault::PwmOutput, i + 1);
      feedback_[i].update(0, count[i], now);
      applied[i] = 0;
      return;
    }
    if ((val > 0) != (applied[i] > 0) || (val < 0) != (applied[i] < 0)) {
      log("PWM", "M%u command GPIO%u=%d GPIO%u=%d", i + 1, cfg.pwmA, max(0, physical), cfg.pwmB, max(0, -physical));
    }
    feedback_[i].update(val, count[i], now);
    applied[i] = val;
  }
  uint8_t testMotor_ = 0, testCorrections_ = 0;
  int8_t testSign_ = 1;
  bool testReturning_ = false, testBraked_ = false, testReturnToOrigin_=true;
  int64_t testOrigin_ = 0, testGoal_ = 0, testLegStart_ = 0;
  uint32_t testStarted_ = 0, testBrakeAt_ = 0;
  uint8_t parkCorrections_ = 0;
  uint32_t faultAt_ = 0, reversalAt_ = 0;
  bool reversalWaiting_ = false;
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
  float countsPerMeter_[2]{}, metersPerCount_[2]{}, referenceCountsPerSecond_[2]{}, wheelTurnMetres_[2]{};
  Encoder encoder_[2];
  uint32_t encoderRetryAt_[2]{};
  MotorFeedbackCheck feedback_[2];
  EndpointProgress endpoint_;
  EndpointSpeedBalance endpointBalance_;
  EndpointReport endpointReport_;
  uint32_t endpointWarnSerial_=0;
  bool endpointWarnActive_=false;
  uint8_t feedbackSuspectMask_=0;
  WheelBalance wheelBalance_;
  SpeedCapGuard speedCapGuard_;
  SyncMetrics sync_;
  int64_t syncOrigin_[2]{};
  float syncStartReferenceLead_=0;
  DriveDiagnostics diagnostics_;
  int64_t origin_[2]{};
  int64_t sampledCounts_[2]{};
  float integral_[2]{}, sharedFilteredMps_[2]{},rampedTargetMps_=0;
  bool hardwareReady_ = false, permitted_ = false, waiting_ = false, pwmReady_[2]{};
  Direction direction_ = Direction::Right;
  FinalPhase finalPhase_ = FinalPhase::Drive;
  uint32_t programSegment_=0;
  IndependentProgramGate linkedGate_;
  float linkedScale_=1.f,linkedNormTarget_=0.f;
  uint32_t started_ = 0, duration_ = 0, lastEncoderChange_ = 0, jogAt_ = 0;
  uint32_t lastPowered_ = 0, lastUpdate_ = 0, waitAt_ = 0, telemetryAt_ = 0;
  uint32_t sampledAt_ = 0;
  uint32_t finalStartedAt_ = 0, brakeAt_ = 0;
};

}
