#pragma once
#include "MotorGroup.h"
#include "SharedRunTrace.h"
#include "LightControl.h"
#include <new>
#ifdef ARDUINO
#include <esp_heap_caps.h>
#endif

namespace bldc {
template<bool UseIna226>
class Carriage {
 public:
  void begin(int side, bool carriage2) {
    motors.begin(side, carriage2);
    if (!trace_) {
#ifdef ARDUINO
      void *mem=heap_caps_malloc(sizeof(LastRunTrace), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
      if(mem) trace_=new(mem) LastRunTrace;
#else
      trace_=new(std::nothrow) LastRunTrace;
#endif
      if(!trace_) log("WARN", "Run trace unavailable: no PSRAM allocation");
      if(trace_) {
        history_[historyCapacity_++]=trace_;
#ifdef ARDUINO
        while(historyCapacity_<HistoryMax &&
              heap_caps_get_free_size(MALLOC_CAP_SPIRAM)>sizeof(LastRunTrace)+1024U*1024U) {
          void* slot=heap_caps_malloc(sizeof(LastRunTrace),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
          if(!slot)break;
          history_[historyCapacity_++]=new(slot) LastRunTrace;
        }
#endif
        log("TRACE","history capacity=%u",unsigned(historyCapacity_));
      }
    }
    if constexpr (UseIna226) battery.begin();
    servo.begin();
    lightAt_ = millis();
    for (uint8_t pin : {RedPin, GreenPin, StrobePin}) {
      pinMode(pin, OUTPUT);
      digitalWrite(pin, LOW);
    }
    updateLights(millis());
  }
  void stop(uint32_t now, const char *reason) {
    traceServoBeforeStop_ = servo.enabled;
    motors.stop(now, reason);
    servo.off();
    pairLight_=false;
    traceService(now);
  }
  // Repeated jog heartbeats do not replace the report.
  bool execute(const Command &cmd, uint32_t now) {
    traceServoBeforeStop_ = servo.enabled;
    const bool newMotion=cmd.op==Op::Target || cmd.op==Op::PairMove || cmd.op==Op::Program ||
      cmd.op==Op::Start || cmd.op==Op::Survey || cmd.op==Op::Park ||
      (cmd.op==Op::Jog && (motors.mode!=Mode::Jog || motors.traceDirection()!=cmd.direction));
    const bool ok=executeImpl(cmd,now);
    if(!ok) {
      const auto s=status(now);
      const bool quiet=motors.pairQuiet(now);
      lastRejectAt_=now;
      lastReject_=!traceLinkOk_?"link unavailable":!powerAllowed(now)?"power interlock":
          motors.limitMask()?"limit switch open":s.fault!=MotorFault::None?motorFaultMessage(s.fault):
          cmd.op==Op::Jog&&motors.jogNeedsRelease()?"manual duration limit; release jog control":
          cmd.op==Op::Zero?"calibration precondition":newMotion&&cmd.op!=Op::Jog&&!s.centered?"position unreferenced":
          !s.calibrated?"encoder calibration invalid":s.servo?"servo active":
          (cmd.op==Op::SpeedProfile||cmd.op==Op::Zero)&&!quiet?"carriage not stationary":
          cmd.op==Op::SpeedProfile?"invalid profile or NVS write failed":
          (cmd.op==Op::Target||cmd.op==Op::Program||cmd.op==Op::Start)&&motors.targetRejectReason()?motors.targetRejectReason():
          cmd.op==Op::Target?"invalid target or motion interlock":"invalid command or incompatible mode";
      log("CMD_REJECT","reason=%s op=%u mode=%u fault=%u power=%u ready=%u center=%u cal=%u servo=%u quiet=%u",
          lastReject_,unsigned(cmd.op),unsigned(s.mode),unsigned(s.fault),unsigned(sharedPower(now).reason),
          unsigned(s.ready),unsigned(s.centered),unsigned(s.calibrated),unsigned(s.servo),unsigned(quiet));
    }
    if(ok && newMotion && motors.mode!=Mode::Idle && trace_) {
      traceStopSequence_=motors.stopSequence;
      Command traceCommand=cmd;
      if(cmd.op==Op::Program && cmd.duration) {traceCommand.duration=0;traceCommand.metres=0.f;}
      if(trace_->collecting) {
        if(!trace_->stopping)trace_->markStop(motors.stopPoint,tracePoint(now),"replaced");
        trace_->finish(tracePoint(now),false);
      }
      ++traceCommandId_;
      beginTrace(now,traceCommand);
    }
    traceService(now);
    return ok;
  }
  const LastRunTrace *runTrace(uint32_t id=0) const {
    if(!id)return trace_;
    for(size_t i=0;i<historyCapacity_;++i)
      if(history_[i]->id==id&&history_[i]->complete)return history_[i];
    return nullptr;
  }
  size_t traceCapacity() const {return historyCapacity_;}
  const LastRunTrace* historyAt(size_t i) const {
    if(i>=historyCapacity_)return nullptr;
    const auto* r=history_[(historyIndex_+historyCapacity_-i)%historyCapacity_];
    return r->complete?r:nullptr;
  }
 private:
  bool executeImpl(const Command &cmd, uint32_t now) {
    if constexpr (UseIna226) {
      if (battery.batteryCritical() && cmd.op != Op::Abort && cmd.op != Op::Stop &&
          cmd.op != Op::MotorStop) return false;
    }
    auto direction = static_cast<Direction>(cmd.direction);
    if (cmd.op == Op::SharedSetup) {
      if constexpr (!UseIna226) return false;
      return powerReady(now) && !servo.enabled && !servo.moving(now) &&
        cmd.value<=1 && motors.configureSharedCable(cmd.value==1,cmd.metres,cmd.direction,now);
    }
    if(cmd.op==Op::PairRecover) {
      if constexpr (!UseIna226) return false;
      return !servo.enabled && !servo.moving(now) && motors.recoverPairCorridor(now);
    }
    if (cmd.op==Op::PairArm || cmd.op==Op::PairDisarm) {
      if constexpr (!UseIna226) return false;
      if (!powerReady(now) || servo.enabled || servo.moving(now) ||
          !motors.configurePairCorridor(cmd.op==Op::PairArm,now,cmd.value==1)) return false;
      pairLight_=false;
      return cmd.op==Op::PairDisarm || servo.close(now);
    }
    if (cmd.op==Op::PairMove || cmd.op==Op::PairServo) {
      if (!motors.pairCorridor() || !motors.pairQuiet(now) || !powerReady(now) || motors.faulted()) return false;
      if (cmd.op==Op::PairMove)
        return !servo.enabled && !servo.moving(now) && motors.moveTo(cmd.metres,now);
      if (cmd.value==1) {
        const bool ok=servo.openPreset(servo.selected,false,now);
        pairLight_=ok;lightAt_=now;
        return ok;
      }
      if (cmd.value==0) {pairLight_=false;return servo.close(now);}
      return false;
    }
    if (motors.pairCorridor() && cmd.op!=Op::Abort && cmd.op!=Op::Stop &&
        cmd.op!=Op::MotorStop && cmd.op!=Op::Reset && cmd.op!=Op::Idle) return false;
    if (cmd.op == Op::Zero) {
      // Only coordinates change; battery protection remains active.
      if (!referenceResetReady(now)) {
        log("ENCODER", "zero rejected: motorReady=%d servo=%d moving=%d",
            motors.canZero(now),servo.enabled,servo.moving(now));
        return false;
      }
      return motors.zero(now,cmd.direction,cmd.value==1);
    }
    if (cmd.op == Op::ClearReference) return motors.clearReference(now);
    if (motors.mode == Mode::Park && cmd.op != Op::Park) motors.stop(now, "park interrupted");
    if (cmd.op == Op::Abort) { stop(now, "safety stop"); return true; }
    if (cmd.op == Op::Stop || cmd.op == Op::MotorStop) {
      motors.releaseJog();
      motors.stop(now,"operator stop: DShot 0");
      pairLight_=false;
      if (cmd.op == Op::Stop) {
        if (powerAllowed(now)) servo.close(now);
        else servo.off();
      }
      return true;
    }
    if (cmd.op == Op::Reset) {
      if(cmd.value==2) {
        return powerReady(now)&&!servo.enabled&&!servo.moving(now)&&motors.prepareCalibration(now,cmd.direction==1);
      }
      if(cmd.value==1) {
        return powerReady(now)&&!servo.enabled&&!servo.moving(now)&&motors.resetFeedbackFault(now);
      }
      if(servo.enabled||servo.moving(now)||!motors.pairQuiet(now)||motors.pairCorridor())return false;
      if constexpr (UseIna226) {
        if (battery.locked || battery.overCurrent) {
          // Power recovery must not erase a separate position fault.
          return battery.reset(now);
        }
      }
      if(!powerReady(now))return false;
      return motors.resetFault(now);
    }
    if (cmd.op == Op::SpeedProfile) return motors.setSpeedProfile(cmd.value, cmd.duration, cmd.metres, cmd.tuning);
    if (cmd.op == Op::TrackLength) return motors.setTrackLength(cmd.metres);
    if (cmd.op == Op::CurrentLimit) {
      if constexpr (UseIna226) return motors.mode==Mode::Idle && !servo.enabled &&
          !servo.moving(now)&&motors.pairQuiet(now)&&!motors.pairCorridor()&&powerReady(now)&&
          cmd.value<=1&&battery.setOverCurrentLimit(cmd.metres,cmd.value==1?cmd.duration:UINT32_MAX);
      return false;
    }
    if (cmd.op == Op::ServoTiming) return servo.setCycleTiming(uint16_t(cmd.servoOpenTicks) * 100,
        uint16_t(cmd.servoClosedTicks) * 100);
    if (cmd.op == Op::Speed) { if (!speedPreset(cmd.speed)) return false; motors.setSpeed(cmd.speed); return true; }
    if (cmd.op == Op::ServoAngles) {
      // Settings may move the servo only while motors are stationary.
      if (!powerReady(now)||motors.faulted()||motors.mode!=Mode::Idle||
          !motors.encoderQuiet(now,350)||servo.moving(now)||
          !validServoAngles(cmd.servoClosed,cmd.servoOpen)) return false;
      const bool opened=servo.enabled&&servo.angle!=servo.closedAngle;
      if (!servo.configure(cmd.servoClosed,cmd.servoOpen))return false;
      return opened?servo.openPreset(servo.selected,false,now):servo.close(now);
    }
    if (cmd.op == Op::Servo) {
      if (!servo.configure(cmd.servoClosed, cmd.servoOpen)) return false;
      pairLight_=false;
    }
    if (cmd.op == Op::Servo && !cmd.direction) {
      if (powerAllowed(now)) servo.close(now);
      else servo.off();
      return true;
    }
    if (!powerReady(now) || motors.faulted()) return false;
    switch (cmd.op) {
      case Op::Servo:
        return cmd.duration ? servo.hold(cmd.servoOpen, cmd.duration, now) :
            servo.openPreset(cmd.servoOpen, false, now);
      case Op::Target: motors.setSpeed(cmd.speed); return motors.moveTo(cmd.metres, now);
      case Op::Jog:
        if(cmd.value==1) return !servo.enabled && !servo.moving(now) && motors.jog(direction,now,true);
        motors.setSpeed(cmd.speed); return motors.jog(direction, now);
      case Op::Survey: return motors.survey(now);
      case Op::Park:
        if (!motors.park(now)) return false;
        servo.close(now);
        return true;
      case Op::Start: motors.setSpeed(cmd.speed); return startProgram(motors.program, now);
      case Op::Program: motors.setSpeed(cmd.speed); return motors.startProgram(cmd.value,now,cmd.duration,cmd.duration?cmd.metres:1.f);
      default: return false;
    }
  }
 public:
  SharedPowerTrace sharedPower(uint32_t now) const {
    SharedPowerTrace p;
    if constexpr(UseIna226) {
      p.age=battery.sampleAge(now);p.minimumMv=battery.minBatchMv();
      p.tripMv=battery.voltageTripMv();p.reason=uint8_t(battery.failure(now));p.lowSamples=battery.lowSamples();
    }
    return p;
  }
  void releaseLinkedPass(uint32_t token,uint32_t now) {motors.releaseLinkedPass(token,now);}
  bool pairCorridor() const {return motors.pairCorridor();}
  uint16_t currentConfirmMs() const {return UseIna226?battery.overCurrentConfirmMs():0;}
  bool pairQuiet(uint32_t now) const {return motors.pairQuiet(now);}
  bool pairServoMoving(uint32_t now) const {return servo.moving(now);}
  void tick(uint32_t now, bool linkOk, float externalCapMps=INFINITY, bool sharedLightLink=false,float trackingCapMps=INFINITY) {
    traceServoBeforeStop_ = servo.enabled;
    traceLinkOk_=linkOk;
    if constexpr(UseIna226) {
      const uint32_t began=micros();
      battery.tick(now);
      maxPowerUs_=std::max(maxPowerUs_,uint32_t(micros()-began));
    }
    const bool strictPower=powerAllowed(now);
    bool power=strictPower;
    if constexpr(UseIna226) {
      // Only a running independent position command may bridge a bus-only gap.
      power=linkOk&&battery.runningAllowed(now,motors.voltageGraceEligible());
      const bool grace=power&&!strictPower;
      if(grace!=inaGrace_)log("Matek","voltage gap %s busAge=%lu currentAge=%lu",
          grace?"grace":"ended",(unsigned long)battery.busAge(now),(unsigned long)battery.currentAge(now));
      inaGrace_=grace;
    }
    const bool permit = linkOk && power;
    if (!permit) {
      const bool active = motors.mode != Mode::Idle || motors.applied;
      servo.off();
      if (active) {
        if constexpr(UseIna226) {
          if(!powerAllowed(now)) {
            const auto p=sharedPower(now);
            log("POWER","stop reason=%u mv=%u min=%u A=%.2f peak=%.2f age=%lu",
                unsigned(p.reason),unsigned(battery.millivolts),unsigned(p.minimumMv),
                double(battery.amps),double(battery.peaks.interval),(unsigned long)p.age);
          }
        }
        motors.stop(now, battery.overCurrent ? "Matek overcurrent; motors and servo stopped" :
            !linkOk ? "link lost or shared interlock" : "Matek power interlock");
      }
    }
    motors.tick(now, permit, std::min(externalCapMps,UseIna226 && battery.batteryLow() ? LowBatteryMaxKmh / 3.6f : INFINITY),trackingCapMps);
    if constexpr (UseIna226) battery.motorPwm(now, motors.applied);
    if (motors.faulted()||motors.limitMask()) servo.off();
    if(!permit||motors.faulted()||!motors.pairCorridor())pairLight_=false;
    const bool cycle=permit&&!motors.faulted()&&!motors.pairCorridor()&&motors.mode==Mode::Program&&bool(light_&LightServoCycle);
    if(cycle&&!autoCycleActive_) {autoCycleActive_=servo.cycle(servo.selected,now);}
    else if(!cycle&&autoCycleActive_) {autoCycleActive_=false;if(permit&&!motors.faulted())servo.close(now);}
    servo.tick(now);
    traceService(now);
    updateLights(now);
  }
  bool setLights(uint8_t preference,uint32_t now) {
    if(!validLight(preference))return false;
    if(light_!=preference) {
      light_=preference;lightAt_=now;
      log("LED","mask=%u muted=%u",unsigned(lightMask(light_)),unsigned(bool(light_&LightMuted)));
    }
    updateLights(now);
    return true;
  }
  uint8_t lightState() const {
    return light_|(lightBlocked()?LightSuppressed:0)|(autoLight()?LightAuto:0);
  }
 private:
  bool lightBlocked() const {
    // ESC overcurrent stops motors, not the separately powered LEDs.
    if constexpr(UseIna226)return battery.batteryCritical()||battery.batteryShutdown();
    return false;
  }
  bool autoLight() const {
    return ((pairLight_&&motors.pairCorridor())||bool(light_&LightServoAuto))&&servo.enabled&&servo.angle!=servo.closedAngle;
  }
  void updateLights(uint32_t now) {
    const auto out=lightOutputs(light_,lightBlocked(),autoLight(),now-lightAt_);
    if(!out.red)led(RedPin,false,red_);
    if(!out.green)led(GreenPin,false,green_);
    if(!out.strobe)led(StrobePin,false,strobe_);
    if(out.red)led(RedPin,true,red_);
    if(out.green)led(GreenPin,true,green_);
    if(out.strobe)led(StrobePin,true,strobe_);
  }
 public:
  bool standbyReady(uint32_t now) const {
    return motors.mode == Mode::Idle && !motors.applied &&
        motors.encoderQuiet(now, 500) && !servo.enabled && !servo.moving(now);
  }
  void setStandby(bool enabled) { standby_ = enabled; }
  bool batteryShutdown() const { return UseIna226 && battery.batteryShutdown(); }
  uint16_t batteryTripMv() const { return UseIna226 ? battery.voltageTripMv() : 0; }
  uint16_t batteryMaxBatchMv() const { return UseIna226 ? battery.maxBatchMv() : 0; }
  bool batterySag() const { return UseIna226 && battery.voltageSag(); }
  bool batteryRestartReady(uint32_t now) const {return UseIna226 && battery.restartReady(now) && standbyReady(now);}
  void enterBatteryStandby() {
    standby_ = true;
    pairLight_=false;
    led(RedPin, false, red_); led(GreenPin, false, green_); led(StrobePin, false, strobe_);
    if constexpr (UseIna226) battery.reduceSampling();
  }
  Status status(uint32_t now) const {
    Status s;
    s.position = motors.position; s.target = motors.target;
    s.leftAxle = motors.wheelPosition(false);
    s.rightAxle = motors.wheelPosition(true);
    s.centreCount = int32_t(std::clamp(motors.rawTicks(),int64_t(INT32_MIN),int64_t(INT32_MAX)));
    s.centreCps = motors.countsPerSecond();
    s.centreMps = motors.centreMps();
    s.pwm[0] = s.pwm[1] = motors.applied;
    s.maxMps = motors.selectedSpeedCapMps(); // Protocol field: configured cap, not motor capability.
    s.targetCentiKmh = motors.targetCentiKmh;
    s.maxPwm = motors.maxPwm;
    s.startSpeedDkmh = motors.startSpeedDkmh;
    s.finishSpeedDkmh = motors.finishSpeedDkmh;
    s.decelDm = motors.decelDm;
    s.tuning = motors.tuning;
    s.lightState = lightState();
    s.hasIna226 = UseIna226;
    if constexpr (UseIna226) {
      s.mv = battery.valid ? battery.millivolts : 0;
      s.amps = battery.amps;
      s.inaPeaks = battery.peaks;
      s.currentValid = battery.currentValid;
      s.locked = battery.locked;
      s.overCurrent = battery.overCurrent;
      s.tripAmps = battery.tripAmps;
      s.currentLimitA = battery.overCurrentLimit();
    }
    s.mode = motors.mode; s.speed = motors.speed; s.program = motors.program;
    if(s.mode==Mode::Program)s.remainingMs = motors.linkedWaitToken(now);
    if(motors.mode==Mode::Idle){
      const bool quiet=!servo.enabled&&!servo.moving(now)&&motors.pairQuiet(now)&&!motors.pairCorridor();
      uint32_t flags=0;
      const auto warning=motors.endpointWarning();
      if(warning&&!motors.faulted())flags|=RecoveryWarning|warning;
      bool powerFault=false;
      if constexpr(UseIna226){
        powerFault=battery.locked||battery.overCurrent;
        if(powerFault&&!battery.batteryCritical()&&!battery.batteryShutdown()){
          flags|=RecoveryReset|RecoveryPower;
          if(quiet&&battery.resetReady(now))flags|=RecoveryReady;
        }
      }
      if(!powerFault&&motors.faulted()){
        if(motors.resetEligible()){
          flags|=RecoveryReset;
          if(quiet&&powerReady(now)&&motors.resetReady(now))flags|=RecoveryReady;
        }
        if(motors.calibrationResettable()){
          flags|=RecoveryCentre;
          if(quiet&&powerReady(now)&&referenceResetReady(now))flags|=RecoveryPrepare;
        }
      }
      s.remainingMs=flags;
    }
    s.servo = servo.enabled; s.servoTarget = servo.angle; s.servoSelected = servo.selected;
    s.servoClosed = servo.closedAngle;
    s.servoOpenTicks = servo.openDwellMs / 100; s.servoClosedTicks = servo.closedDwellMs / 100;
    s.ready = powerReady(now) && motors.ready();
    s.canZero = referenceResetReady(now);
    s.powered = powerAllowed(now) && !motors.faulted();
    s.fault=motors.reportedFault();
    s.surveyed = motors.surveyed(); s.atOuterMark = motors.atOuterMark(); s.parked = motors.parked(now);
    s.centered = motors.centered; s.calibrated = motors.calibrated();
    return s;
  }
  uint8_t limitMask() const {return motors.limitMask();}
  uint8_t hardDshotPercent() const {return motors.hardPwmCeiling();}
  uint16_t dshotLimit() const {return motors.dshotLimit();}
  uint16_t dshotOutput() const {return motors.dshotOutput();}
  bool encoderReverse() const {return motors.encoderReverse();}
  bool centreEncoderValid() const {return motors.encoderReady;}
  int64_t centreRawTicks() const {return motors.rawTicks();}
  float workingSpanM() const {return motors.workingSpanM();}
  float maxWorkingSpanM() const {return motors.maxWorkingSpanM();}
  bool setWorkingSpan(float metres,uint32_t now) {
    return !servo.enabled&&!servo.moving(now)&&motors.setWorkingSpan(metres,now);
  }
  float commandLowM() const {return motors.commandLowM();}
  float commandHighM() const {return motors.commandHighM();}
  DshotFault dshotFault() const {return motors.dshotFault();}
  const TravelSegment& travelSegment() const {return motors.travelSegment();}
  const char* outputCause() const {return motors.outputCause();}
  const char* profileStatus() const {return motors.profileStatus();}
  float planRequestedKmh() const {return motors.planRequestedKmh();}
  float segmentSpeedCeilingKmh() const {return motors.segmentSpeedCeilingKmh();}
  uint32_t maxEncoderUs() const {return motors.maxEncoderUs();}
  uint32_t maxNvsUs() const {return motors.maxNvsUs();}
  uint32_t maxRmtUs() const {return motors.maxRmtUs();}
  uint32_t maxDshotGapMs() const {return motors.maxDshotGapMs();}
  uint32_t maxCommandGapMs() const {return motors.maxCommandGapMs();}
  uint32_t maxPowerUs() const {return maxPowerUs_;}
  bool limitOpen() const {return motors.limitOpen();}
  bool shutdownLatched() const {return motors.shutdownLatched();}
  bool criticalDriveFault() const {return motors.criticalDriveFault();}
  bool localResetReady(uint32_t now) const {
    if(servo.enabled||servo.moving(now)||motors.pairCorridor()||!motors.localResetReady(now))return false;
    if constexpr(UseIna226) {
      if(battery.batteryShutdown()||battery.batteryCritical())return false;
      if(battery.locked||battery.overCurrent)return battery.resetReady(now);
    }
    return powerReady(now);
  }
  const char* lastFaultReset() const {return lastFaultReset_;}
  const char* lastResetDshotCause() const {return dshotFaultText(lastResetDshot_);}
  uint32_t lastFaultResetAt() const {return lastFaultResetAt_;}
  const char* faultReset(uint32_t now,bool linkOk) {
    lastResetDshot_=motors.dshotFault();
    lastFaultResetAt_=now;
    lastFaultReset_=tryFaultReset(now,linkOk);
    log("RESET","%s | %s",lastFaultReset_,lastResetDshotCause());
    return lastFaultReset_;
  }
  const char* lastReject() const {return lastReject_;}
  uint32_t lastRejectAt() const {return lastRejectAt_;}
  bool setEncoderReverse(bool reverse,uint32_t now){
    return !servo.enabled&&!servo.moving(now)&&motors.setEncoderReverse(reverse,now);
  }
  uint16_t rawCeiling() const {return motors.rawCeiling();}
  bool setDshotLimit(uint8_t percent,uint32_t now,uint16_t cap=1000){
    return !motors.pairCorridor()&&!servo.moving(now)&&motors.setDshotLimit(percent,now,cap);
  }
  float trackLength() const { return motors.trackLength(); }
  const char* lastStopReason() const { return motors.lastStopReason; }
  uint32_t lastStopAt() const { return motors.lastStopAt; }
 private:
  void fillTracePower(DriveTracePoint &p,uint32_t now) const {
    p.servo=servo.enabled; p.linkOk=traceLinkOk_;
    if constexpr (UseIna226) {
      p.voltageValid=battery.valid; p.currentValid=battery.currentValid;
      p.mv=battery.valid?battery.millivolts:0; p.voltageMin=battery.minBatchMv();
      p.amps=battery.amps; p.peakA=battery.peaks.interval; p.tripA=battery.tripAmps;
      p.currentLimit=battery.overCurrentLimit(); p.powerFlags=battery.peaks.flags;
      p.powerReason=uint8_t(battery.failure(now)); p.voltageTrip=battery.voltageTripMv(); p.powerAgeMs=battery.sampleAge(now);
    }
  }
  DriveTracePoint tracePoint(uint32_t now) const {
    auto p=motors.tracePoint(now); fillTracePower(p,now); return p;
  }
  void beginTrace(uint32_t now,const Command& cmd) {
    if(trace_->id)historyIndex_=(historyIndex_+1)%historyCapacity_;
    trace_=history_[historyIndex_];
    trace_->id=traceSerial_;
    trace_->begin(now,cmd,tracePoint(now),motors.trackLength());
    traceSerial_=trace_->id;
    trace_->commandId=traceCommandId_;
  }
  void traceService(uint32_t now) {
    if(!trace_)return;
    const auto point=tracePoint(now);
    if(!trace_->collecting) {
      if(trace_->complete&&point.mode==uint8_t(Mode::Program)&&point.phase!=4) {
        const Command cmd=trace_->command;
        beginTrace(now,cmd);
      } else return;
    }
    if(point.mode==uint8_t(Mode::Program)&&point.phase==4&&motors.endpointReport().valid) {
      trace_->endpoint=motors.endpointReport();
      const auto& e=trace_->endpoint;
      const bool overshot=point.direction*(e.position-e.target)>.03f;
      trace_->markStop(point,point,overshot?"segment complete: overshot":"segment complete");
      trace_->stoppedAt=e.brakeAt?e.brakeAt:now;
      trace_->finish(point,true);
      return;
    }
    if(motors.endpointReport().valid)trace_->endpoint=motors.endpointReport();
    if(traceStopSequence_!=motors.stopSequence) {
      traceStopSequence_=motors.stopSequence;
      if(!trace_->stopping && motors.mode==Mode::Idle) {
        auto pre=motors.stopPoint; fillTracePower(pre,now);
        pre.servo = traceServoBeforeStop_;
        trace_->sample(pre,true);
        trace_->markStop(pre,tracePoint(now),motors.lastStopReason);
      }
    }
    if(trace_->due(now))trace_->sample(tracePoint(now));
    if(trace_->stopping) {
      const uint32_t elapsed=now-trace_->stoppedAt;
      const bool quiet=elapsed>=350U && motors.encoderQuiet(now,350U);
      if(quiet || elapsed>=LastRunTrace::SettleTimeoutMs)trace_->finish(tracePoint(now),quiet);
    }
  }
  const char* tryFaultReset(uint32_t now,bool linkOk) {
    if(motors.shutdownLatched())return "Виходи ESC заблоковано. Перевірте живлення та перезапустіть контролер.";
    if(motors.criticalDriveFault())return dshotFaultText(motors.dshotFault());
    if(!linkOk)return "Скидання відхилено: відновіть зв’язок і дочекайтеся підтвердження.";
    if(servo.enabled||servo.moving(now)||motors.pairCorridor()||motors.mode!=Mode::Idle)
      return "Скидання відхилено: зупиніть каретку й сервопривід.";
    if constexpr(UseIna226) {
      if(battery.batteryCritical())return "Критична напруга. Скидання недоступне до відновлення живлення.";
      if(battery.locked||battery.overCurrent) {
        if(!motors.encoderReady)return "Matek: неможливо підтвердити зупинку, енкодер недоступний.";
        if(!motors.pairQuiet(now))return "Matek: дочекайтеся зупинки каретки.";
        if(!battery.reset(now))return "Matek: захист активний. Перевірте напругу, струм і свіжість вимірів.";
        return motors.faulted()||motors.limitMask()?
            "Захист Matek скинуто. Усуньте окрему помилку приводу або кінцевика.":
            "Захист Matek скинуто. Для руху потрібна нова команда.";
      }
    }
    if(!powerReady(now))return "Живлення ще не готове. Перевірте напругу, струм і дані Matek.";
    return motors.resetMotorFault(now);
  }
  bool referenceResetReady(uint32_t now) const {
    return powerReady(now)&&motors.canZero(now)&&
        !motors.pairCorridor() && !servo.enabled && !servo.moving(now);
  }
  bool powerAllowed(uint32_t now) const {
    if constexpr (UseIna226) return battery.allowed(now);
    return true;
  }
  bool powerReady(uint32_t now) const {
    if constexpr (UseIna226) return battery.ready(now);
    return true;
  }
  bool startProgram(uint8_t id, uint32_t now) {
    return motors.startProgram(id, now);
  }
  void led(uint8_t pin, bool on, bool &old) {
    if (old == on) return;
    old = on;
    digitalWrite(pin, on);
  }
  static constexpr size_t HistoryMax=80;
  LastRunTrace* history_[HistoryMax]{};
  size_t historyCapacity_=0,historyIndex_=0;
  uint32_t traceSerial_=0,traceCommandId_=0;
  LastRunTrace *trace_=nullptr;
  uint32_t traceStopSequence_=0,maxPowerUs_=0;
  const char* lastFaultReset_=nullptr;
  uint32_t lastFaultResetAt_=0;
  DshotFault lastResetDshot_=DshotFault::None;
  const char* lastReject_=nullptr;
  uint32_t lastRejectAt_=0;
  bool traceLinkOk_=false, traceServoBeforeStop_=false, inaGrace_=false;
  MotorGroup motors{UseIna226 ? DriverPwmCeilingPercent : UnmonitoredPwmCeilingPercent};
  BatteryMonitor battery;
  ServoOutput servo;
  uint8_t light_=DefaultLight;
  uint32_t lightAt_=0;
  bool red_=false,green_=false,strobe_=false,pairLight_=false;
  bool autoCycleActive_=false;
  bool standby_ = false;
};
}
