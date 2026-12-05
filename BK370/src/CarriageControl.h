#pragma once
#include "MotorGroup.h"
#include "SharedRunTrace.h"
#include <new>
#ifdef ARDUINO
#include <esp_heap_caps.h>
#endif

namespace bk370 {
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
    }
    if constexpr (UseIna226) battery.begin();
    servo.begin();
    lastActivityAt_ = millis();
    for (uint8_t pin : {RedPin, GreenPin, StrobePin}) {
      pinMode(pin, OUTPUT);
      digitalWrite(pin, LOW);
    }
  }
  void stop(uint32_t now, const char *reason) {
    traceServoBeforeStop_ = servo.enabled;
    motors.stop(now, reason);
    servo.off();
    test_ = LightTest::Off;
    traceService(now);
  }
  // Repeated jog heartbeats do not replace the report.
  bool execute(const Command &cmd, uint32_t now) {
    traceServoBeforeStop_ = servo.enabled;
    const bool newMotion=cmd.op==Op::Target || cmd.op==Op::PairMove || cmd.op==Op::Timed || cmd.op==Op::Program ||
      cmd.op==Op::Start || cmd.op==Op::Survey || cmd.op==Op::Park || cmd.op==Op::WheelTest ||
      (cmd.op==Op::Jog && (motors.mode!=Mode::Jog || motors.traceDirection()!=cmd.direction));
    const bool ok=executeImpl(cmd,now);
    if(ok && newMotion && motors.mode!=Mode::Idle && trace_) {
      const float cpm[2]={motors.traceCountsPerM(0),motors.traceCountsPerM(1)};
      const float cpt[2]={motors.traceTicksPerTurn(0),motors.traceTicksPerTurn(1)};
      const float ref[2]={motors.traceReferenceCps(0),motors.traceReferenceCps(1)};
      traceStopSequence_=motors.stopSequence;
      trace_->begin(now,cmd,tracePoint(now),motors.trackLength(),cpm,cpt,ref);
    }
    traceService(now);
    return ok;
  }
  const LastRunTrace *runTrace() const {return trace_;}
  bool wheelTestReady(uint32_t now) const {
    return powerReady(now) && !servo.enabled && !servo.moving(now) && motors.wheelTestReady(now);
  }
 private:
  bool executeImpl(const Command &cmd, uint32_t now) {
    if constexpr (UseIna226) {
      if (battery.batteryCritical() && cmd.op != Op::Abort && cmd.op != Op::Stop &&
          cmd.op != Op::MotorStop) return false;
    }
    if (motors.softStopActive() && cmd.op != Op::Abort && cmd.op != Op::Stop && cmd.op != Op::MotorStop) return false;
    if (motors.mode == Mode::WheelTest && cmd.op != Op::Abort && cmd.op != Op::Stop &&
        cmd.op != Op::MotorStop) return false;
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
      return cmd.op==Op::PairDisarm || servo.close(now);
    }
    if (cmd.op==Op::PairMove || cmd.op==Op::PairServo) {
      if (!motors.pairCorridor() || !motors.pairQuiet(now) || !powerReady(now) || motors.faulted()) return false;
      if (cmd.op==Op::PairMove)
        return !servo.enabled && !servo.moving(now) && motors.moveTo(cmd.metres,now);
      if (cmd.value==1) return servo.openPreset(servo.selected,false,now);
      if (cmd.value==0) return servo.close(now);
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
      return motors.zero(now);
    }
    if (cmd.op == Op::ClearReference) return motors.clearReference(now);
    if (motors.mode == Mode::Park && cmd.op != Op::Park) motors.stop(now, "park interrupted");
    if (cmd.op == Op::Abort) { stop(now, "safety stop"); return true; }
    if (cmd.op == Op::Stop || cmd.op == Op::MotorStop) {
      const bool wheelTest = motors.mode == Mode::WheelTest;
#ifndef BK_MIXED_GAN
      if (cmd.op == Op::Stop && !cmd.value && powerAllowed(now)) motors.requestSoftStop(now);
      else
#endif
        motors.stop(now, "command · brake LOW/LOW");
      test_ = LightTest::Off;
      if (cmd.op == Op::Stop && !wheelTest) {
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
      if constexpr (UseIna226) {
        if ((battery.locked || battery.overCurrent) && !battery.reset(now)) return false;
      }
      return motors.resetFault(now);
    }
    if (cmd.op == Op::PwmLimit) return false; // Reserved radio command.
    if (cmd.op == Op::SpeedProfile) return motors.setSpeedProfile(cmd.value, cmd.duration, cmd.metres, cmd.tuning);
    if (cmd.op == Op::TrackLength) return motors.setTrackLength(cmd.metres);
    if (cmd.op == Op::CurrentLimit) {
      if constexpr (UseIna226) return motors.mode == Mode::Idle && !servo.enabled &&
          battery.setOverCurrentLimit(cmd.metres);
      return false;
    }
    if (cmd.op == Op::ServoTiming) return servo.setCycleTiming(uint16_t(cmd.servoOpenTicks) * 100,
        uint16_t(cmd.servoClosedTicks) * 100);
    if (cmd.op == Op::Speed) { if (!speedPreset(cmd.speed)) return false; motors.setSpeed(cmd.speed); return true; }
    if (cmd.op == Op::Servo || cmd.op == Op::Start || cmd.op == Op::Program) {
      if (!servo.configure(cmd.servoClosed, cmd.servoOpen)) return false;
    }
    if (cmd.op == Op::Servo && !cmd.direction) {
      if (powerAllowed(now)) servo.close(now);
      else servo.off();
      return true;
    }
    if (!powerReady(now) || motors.faulted()) return false;
    if (cmd.op == Op::LightTest) {
      if (motors.mode != Mode::Idle || servo.enabled || servo.moving(now) ||
          cmd.value < uint8_t(LightTest::Red) || cmd.value > uint8_t(LightTest::Strobe)) return false;
      test_ = static_cast<LightTest>(cmd.value);
      testAt_ = now;
      return true;
    }
    test_ = LightTest::Off;
    switch (cmd.op) {
      case Op::Servo:
        return cmd.duration ? servo.hold(cmd.servoOpen, cmd.duration, now) :
            servo.openPreset(cmd.servoOpen, motors.mode == Mode::Program, now);
      case Op::WheelTest:
        return cmd.value >= 1 && cmd.value <= 2 && wheelTestReady(now) &&
            motors.startWheelTest(cmd.value - 1, now);
      case Op::Target: motors.setSpeed(cmd.speed); return motors.moveTo(cmd.metres, now);
      case Op::Jog:
        if(cmd.value==1) return !servo.enabled && !servo.moving(now) && motors.jog(direction,now,true);
        motors.setSpeed(cmd.speed); return motors.jog(direction, now);
      case Op::Timed: motors.setSpeed(cmd.speed); return motors.moveFor(direction, cmd.duration, now);
      case Op::Survey: return motors.survey(now);
      case Op::Park:
        if (!motors.park(now)) return false;
        servo.close(now);
        return true;
      case Op::Start: motors.setSpeed(cmd.speed); return startProgram(motors.program, now);
      case Op::Program: motors.setSpeed(cmd.speed); return startProgram(cmd.value, now);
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
  bool pairCorridor() const {return motors.pairCorridor();}
  bool pairQuiet(uint32_t now) const {return motors.pairQuiet(now);}
  bool pairServoMoving(uint32_t now) const {return servo.moving(now);}
  void tick(uint32_t now, bool linkOk, float externalCapMps=INFINITY, bool sharedLightLink=false,float trackingCapMps=INFINITY) {
    traceServoBeforeStop_ = servo.enabled;
    traceLinkOk_=linkOk;
    if constexpr (UseIna226) battery.tick(now);
    const bool strictPower=powerAllowed(now);
    bool power=strictPower;
    if constexpr(UseIna226) {
      // Only a running independent position command may bridge a bus-only gap.
      power=linkOk&&battery.runningAllowed(now,motors.voltageGraceEligible());
      const bool grace=power&&!strictPower;
      if(grace!=inaGrace_)log("INA226","voltage gap %s busAge=%lu currentAge=%lu",
          grace?"grace":"ended",(unsigned long)battery.busAge(now),(unsigned long)battery.currentAge(now));
      inaGrace_=grace;
    }
    const bool permit = linkOk && power;
    if (!permit) {
      const bool active = motors.mode != Mode::Idle || motors.applied[0] || motors.applied[1];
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
        motors.stop(now, battery.overCurrent ? "INA226 overcurrent; motors and servo stopped" :
            !linkOk ? "radio/shared interlock" : "INA226/power interlock");
      }
    }
    motors.tick(now, permit, std::min(externalCapMps,UseIna226 && battery.batteryLow() ? LowBatteryMaxKmh / 3.6f : INFINITY),trackingCapMps);
    if constexpr (UseIna226) battery.motorPwm(now, motors.applied[0] || motors.applied[1]);
    if (motors.faulted()) servo.off();
    servo.tick(now);
    traceService(now);
    // Lights describe local hardware, not the coordinator's permission to drive.
    const bool operational = (linkOk || sharedLightLink) && power && !motors.faulted();
    if (!operational || now - testAt_ >= 3000) test_ = LightTest::Off;
    const bool strobing = servo.enabled && servo.angle >= 90 && servo.angle <= 180 &&
        servo.angle != servo.closedAngle;
    const bool moving = motors.applied[0] || motors.applied[1] || servo.moving(now) || strobing;
    if (moving && !moving_) blinkAt_ = now;
    if (moving || moving_) lastActivityAt_ = now;
    moving_ = moving;
    constexpr uint32_t GreenQuietMs = 500;
    const bool greenReady = !moving && now - lastActivityAt_ >= GreenQuietMs && motors.wheelsQuiet(now, GreenQuietMs);
    if (strobing && !strobing_) strobeAt_ = now;
    strobing_ = strobing;
    const bool testing = test_ != LightTest::Off;
    const bool testBlink = (now - testAt_) / 125 % 2 == 0;
    led(RedPin, operational && (testing ? test_ == LightTest::Red && testBlink : moving && (now - blinkAt_) / 125 % 2 == 0), red_);
    led(GreenPin, operational && (testing ? test_ == LightTest::Green && testBlink : greenReady && !standby_), green_);
    led(StrobePin, operational && (testing ? test_ == LightTest::Strobe && testBlink : strobing && (now - strobeAt_) / 125 % 2 == 0), strobe_);
  }
  bool standbyReady(uint32_t now) const {
    return motors.mode == Mode::Idle && !motors.applied[0] && !motors.applied[1] &&
        motors.wheelsQuiet(now, 500) && !servo.enabled && !servo.moving(now) && test_ == LightTest::Off;
  }
  void setStandby(bool enabled) { standby_ = enabled; }
  bool batteryShutdown() const { return UseIna226 && battery.batteryShutdown(); }
  uint16_t batteryTripMv() const { return UseIna226 ? battery.voltageTripMv() : 0; }
  uint16_t batteryMaxBatchMv() const { return UseIna226 ? battery.maxBatchMv() : 0; }
  bool batterySag() const { return UseIna226 && battery.voltageSag(); }
  bool batteryRestartReady(uint32_t now) const {return UseIna226 && battery.restartReady(now) && standbyReady(now);}
  void enterBatteryStandby() {
    standby_ = true;
    led(RedPin, false, red_); led(GreenPin, false, green_); led(StrobePin, false, strobe_);
    if constexpr (UseIna226) battery.reduceSampling();
  }
  Status status(uint32_t now) const {
    Status s;
    s.position = motors.position; s.target = motors.target;
    s.fromReference = motors.fromReference();
    s.wheelPosition[0] = motors.wheelPosition(false);
    s.wheelPosition[1] = motors.wheelPosition(true);
    for (unsigned i = 0; i < 2; ++i) {
      s.count[i] = motors.countFromReference(i); s.pwm[i] = motors.applied[i];
      s.countsPerSecond[i] = motors.countsPerSecond[i];
      s.wheelMps[i] = motors.wheelMps(i);
    }
    s.maxMps = motors.maxSpeedMps();
    s.targetCentiKmh = motors.targetCentiKmh;
    s.maxPwm = motors.maxPwm;
    s.startSpeedDkmh = motors.startSpeedDkmh;
    s.finishSpeedDkmh = motors.finishSpeedDkmh;
    s.decelDm = motors.decelDm;
    s.tuning = motors.tuning;
    s.lightTest = test_;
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
    s.remainingMs = motors.remainingMs(now);
    s.servo = servo.enabled; s.servoTarget = servo.angle; s.servoSelected = servo.selected;
    s.servoClosed = servo.closedAngle;
    s.servoOpenTicks = servo.openDwellMs / 100; s.servoClosedTicks = servo.closedDwellMs / 100;
    s.ready = powerReady(now) && motors.ready() && !motors.softStopActive();
    s.canZero = referenceResetReady(now);
    s.powered = powerAllowed(now) && !motors.faulted();
    s.fault = motors.fault;
    s.faultMotor = motors.faultMotor;
    s.surveyed = motors.surveyed(); s.atOuterMark = motors.atOuterMark(); s.parked = motors.parked(now);
    s.centered = motors.centered; s.calibrated = motors.calibrated();
    return s;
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
  void traceService(uint32_t now) {
    if(!trace_ || !trace_->collecting)return;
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
      const bool quiet=elapsed>=350U && motors.wheelsQuiet(now,350U);
      if(quiet || elapsed>=LastRunTrace::SettleTimeoutMs)trace_->finish(tracePoint(now),quiet);
    }
  }
  bool referenceResetReady(uint32_t now) const {
    if constexpr (UseIna226) if (battery.batteryCritical()) return false;
    return motors.canZero(now) && !motors.softStopActive() &&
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
    if (!motors.startProgram(id, now)) return false;
    if (!servo.cycling() && !servo.cycle(servo.selected, now)) {
      motors.stop(now, "servo PWM error");
      return false;
    }
    return true;
  }
  void led(uint8_t pin, bool on, bool &old) {
    if (old == on) return;
    old = on;
    digitalWrite(pin, on);
  }
  LastRunTrace *trace_=nullptr;
  uint32_t traceStopSequence_=0;
  bool traceLinkOk_=false, traceServoBeforeStop_=false, inaGrace_=false;
  MotorGroup motors{UseIna226 ? DriverPwmCeilingPercent : UnmonitoredPwmCeilingPercent};
  BatteryMonitor battery;
  ServoOutput servo;
  LightTest test_ = LightTest::Off;
  uint32_t testAt_ = 0, blinkAt_ = 0, strobeAt_ = 0;
  uint32_t lastActivityAt_ = 0;
  bool red_ = false, green_ = false, strobe_ = false, moving_ = false, strobing_ = false;
  bool standby_ = false;
};
}
