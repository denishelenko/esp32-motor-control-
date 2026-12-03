#pragma once
#include "MotorGroup.h"

namespace bk370 {
template<bool UseIna226>
class Carriage {
 public:
  void begin(int side, bool carriage2) {
    motors.begin(side, carriage2);
    if constexpr (UseIna226) battery.begin();
    servo.begin();
    lastActivityAt_ = millis();
    for (uint8_t pin : {RedPin, GreenPin, StrobePin}) {
      pinMode(pin, OUTPUT);
      digitalWrite(pin, LOW);
    }
  }
  void stop(uint32_t now, const char *reason) {
    motors.stop(now, reason);
    servo.off();
    test_ = LightTest::Off;
  }
  bool execute(const Command &cmd, uint32_t now) {
    if constexpr (UseIna226) {
      if (battery.batteryCritical() && cmd.op != Op::Abort && cmd.op != Op::Stop &&
          cmd.op != Op::MotorStop) return false;
    }
    auto direction = static_cast<Direction>(cmd.direction);
    if (cmd.op == Op::Zero) return motors.zero(now);
    if (cmd.op == Op::ClearReference) return motors.clearReference(now);
    if (motors.mode == Mode::Park && cmd.op != Op::Park) motors.stop(now, "park interrupted");
    if (cmd.op == Op::Abort) { stop(now, "safety stop"); return true; }
    if (cmd.op == Op::Stop || cmd.op == Op::MotorStop) {
      motors.stop(now, "command · brake LOW/LOW");
      test_ = LightTest::Off;
      if (cmd.op == Op::Stop) {
        if (powerAllowed(now)) servo.close(now);
        else servo.off();
      }
      return true;
    }
    if (cmd.op == Op::Reset) {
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
      case Op::Target: motors.setSpeed(cmd.speed); return motors.moveTo(cmd.metres, now);
      case Op::Jog: motors.setSpeed(cmd.speed); return motors.jog(direction, now);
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
  void tick(uint32_t now, bool linkOk) {
    if constexpr (UseIna226) battery.tick(now);
    const bool permit = linkOk && powerAllowed(now);
    if (!permit) {
      const bool active = motors.mode != Mode::Idle || motors.applied[0] || motors.applied[1];
      servo.off();
      if (active) motors.stop(now, battery.overCurrent ? "INA226 overcurrent; motors and servo stopped" :
          !linkOk ? "radio/shared interlock" : "INA226/power interlock");
    }
    motors.tick(now, permit, UseIna226 && battery.batteryLow() ? LowBatteryMaxKmh / 3.6f : INFINITY);
    if constexpr (UseIna226) battery.motorPwm(now, motors.applied[0] || motors.applied[1]);
    if (motors.faulted()) servo.off();
    servo.tick(now);
    const bool operational = permit && !motors.faulted();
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
    led(RedPin, (UseIna226 && battery.batteryCritical()) ||
        (operational && (testing ? test_ == LightTest::Red && testBlink : moving && (now - blinkAt_) / 125 % 2 == 0)), red_);
    led(GreenPin, operational && (testing ? test_ == LightTest::Green && testBlink : greenReady && !standby_), green_);
    led(StrobePin, operational && (testing ? test_ == LightTest::Strobe && testBlink : strobing && (now - strobeAt_) / 125 % 2 == 0), strobe_);
  }
  bool standbyReady(uint32_t now) const {
    return motors.mode == Mode::Idle && !motors.applied[0] && !motors.applied[1] &&
        motors.wheelsQuiet(now, 500) && !servo.enabled && !servo.moving(now) && test_ == LightTest::Off;
  }
  void setStandby(bool enabled) { standby_ = enabled; }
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
    s.ready = powerReady(now) && motors.ready();
    s.canZero = motors.canZero(now);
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
