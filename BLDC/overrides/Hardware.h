#pragma once
#include <Arduino.h>
#include <driver/pulse_cnt.h>
#include "Settings.h"
#include "MotorOutput.h"
#include "MotorFeedback.h"
#include "EventLog.h"

namespace bk370 {
enum class MotorFault : uint8_t { None, EncoderRead, PwmOutput, NoFeedback, Reversed, WheelMismatch, TrackOverrun, TargetNotReached };

inline const char *motorFaultMessage(MotorFault fault) {
  switch (fault) {
    case MotorFault::EncoderRead: return "Помилка читання енкодера";
    case MotorFault::PwmOutput: return "Помилка налаштування або запису ШІМ";
    case MotorFault::NoFeedback: return "Команда DShot активна, немає приросту центрального енкодера. Можливі перевантаження на підйомі, заклинювання, несправність привода або енкодера. Рух зупинено";
    case MotorFault::Reversed: return "Енкодер рахує в протилежний бік";
    case MotorFault::WheelMismatch: return "Розбіжність енкодерів перевищила допустимий поріг";
    case MotorFault::TrackOverrun: return "Вихід за межі робочої зони троса";
    case MotorFault::TargetNotReached: return "Не досягнуто кінцевої точки. Перевірте підйом, тягу та енкодери; деталі в журналі ENDPOINT";
    default: return "";
  }
}


class Encoder {
 public:
  bool begin(const MotorSettings &cfg) {
    pinMode(cfg.encoderA, INPUT);
    pinMode(cfg.encoderB, INPUT);
    pcnt_unit_config_t unit{};
    unit.low_limit = -30000;
    unit.high_limit = 30000;
    unit.flags.accum_count = true;
    if (pcnt_new_unit(&unit, &unit_) != ESP_OK) return false;
    pcnt_glitch_filter_config_t filter{};
    filter.max_glitch_ns = 1000;
    if (pcnt_unit_set_glitch_filter(unit_, &filter) != ESP_OK) return false;
    if constexpr (BLDC_ENCODER_DECODE_X4) {
      if (!channel(cfg.encoderA,cfg.encoderB,false) || !channel(cfg.encoderB,cfg.encoderA,true)) return false;
    } else {
      pcnt_chan_config_t c{};
      c.edge_gpio_num=cfg.encoderA; c.level_gpio_num=cfg.encoderB;
      pcnt_channel_handle_t h=nullptr;
      if(pcnt_new_channel(unit_,&c,&h)!=ESP_OK ||
         pcnt_channel_set_edge_action(h,PCNT_CHANNEL_EDGE_ACTION_DECREASE,PCNT_CHANNEL_EDGE_ACTION_HOLD)!=ESP_OK ||
         pcnt_channel_set_level_action(h,PCNT_CHANNEL_LEVEL_ACTION_KEEP,PCNT_CHANNEL_LEVEL_ACTION_INVERSE)!=ESP_OK) return false;
    }
    if (pcnt_unit_add_watch_point(unit_, unit.low_limit) != ESP_OK ||
        pcnt_unit_add_watch_point(unit_, unit.high_limit) != ESP_OK ||
        pcnt_unit_enable(unit_) != ESP_OK ||
        pcnt_unit_clear_count(unit_) != ESP_OK ||
        pcnt_unit_start(unit_) != ESP_OK) return false;
    sign_ = cfg.reverseEncoder ? -1 : 1;
    return true;
  }
  bool read(int64_t &result) const {
    int value;
    if (!unit_ || pcnt_unit_get_count(unit_, &value) != ESP_OK) return false;
    result = int64_t(value) * sign_;
    return true;
  }
 private:
  bool channel(int edge, int level, bool swap) {
    pcnt_chan_config_t cfg{};
    cfg.edge_gpio_num = edge;
    cfg.level_gpio_num = level;
    pcnt_channel_handle_t handle;
    return pcnt_new_channel(unit_, &cfg, &handle) == ESP_OK &&
      pcnt_channel_set_edge_action(handle,
        swap ? PCNT_CHANNEL_EDGE_ACTION_INCREASE : PCNT_CHANNEL_EDGE_ACTION_DECREASE,
        swap ? PCNT_CHANNEL_EDGE_ACTION_DECREASE : PCNT_CHANNEL_EDGE_ACTION_INCREASE) == ESP_OK &&
      pcnt_channel_set_level_action(handle, PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE) == ESP_OK;
  }
  pcnt_unit_handle_t unit_ = nullptr;
  int8_t sign_ = 1;
};

class ServoOutput {
 public:
  uint8_t angle = 0, selected = 90, closedAngle = 0;
  uint16_t openDwellMs = ServoOpenDwellMs, closedDwellMs = ServoClosedDwellMs;
  bool enabled = false;
  void begin() { pinMode(ServoPin, OUTPUT); digitalWrite(ServoPin, LOW); }
  void off() {
    finishTravel(millis(), "PWM disabled");
    if (attached_) {
      ledcDetach(ServoPin);
      pinMode(ServoPin, OUTPUT);
      digitalWrite(ServoPin, LOW);
    }
    enabled = attached_ = cycling_ = false;
    travelMs_ = 0;
    angle = 0;
  }
  bool close(uint32_t now) {
    if (!write(closedAngle, now)) { off(); return false; }
    enabled = cycling_ = false;
    return true;
  }
  bool configure(uint8_t closeDegrees, uint8_t openDegrees) {
    if (closeDegrees >= openDegrees || openDegrees > 180) return false;
    closedAngle = closeDegrees;
    selected = openDegrees;
    return true;
  }
  bool setCycleTiming(uint16_t openMs, uint16_t closedMs) {
    if (openMs < MinServoDwellMs || openMs > MaxServoDwellMs ||
        closedMs < MinServoDwellMs || closedMs > MaxServoDwellMs) return false;
    if (openDwellMs != openMs || closedDwellMs != closedMs)
      log("SERVO", "cycle timing open=%u ms closed=%u ms", unsigned(openMs), unsigned(closedMs));
    openDwellMs = openMs;
    closedDwellMs = closedMs;
    return true;
  }
  bool moving(uint32_t now) const { return travelMs_ && now - travelAt_ < travelMs_; }
  bool cycling() const { return cycling_; }
  bool hold(uint8_t degrees, uint32_t durationMs, uint32_t now) {
    if (!write(degrees, now)) return false;
    cycling_ = false;
    holdMs_ = durationMs;
    changedAt_ = now;
    return true;
  }
  bool openPreset(uint8_t degrees, bool repeat, uint32_t now) {
    if (degrees <= closedAngle || degrees > 180 || !hold(degrees, 0, now)) return false;
    selected = degrees;
    cycling_ = repeat;
    return true;
  }
  bool cycle(uint8_t degrees, uint32_t now) {
    if (degrees <= closedAngle || degrees > 180) return false;
    if (!write(enabled && angle != closedAngle ? degrees : closedAngle, now)) return false;
    selected = degrees;
    cycling_ = true;
    changedAt_ = now;
    return true;
  }
  void tick(uint32_t now) {
    if (travelMs_ && now - travelAt_ >= travelMs_) finishTravel(now, "");
    if (!enabled) return;
    if (!cycling_) {
      if (holdMs_ && now - changedAt_ >= holdMs_) off();
      return;
    }
    const uint32_t phaseMs = angle == closedAngle ? closedDwellMs : openDwellMs;
    if (now - changedAt_ >= phaseMs) {
      const auto next = angle == closedAngle ? selected : closedAngle;
      if (!write(next, now)) { off(); return; }
      changedAt_ = now;
    }
  }
 private:
  void finishTravel(uint32_t now, const char *interruption) {
    if (!travelMs_) return;
    if (now - travelAt_ >= travelMs_)
      log("SERVO", "END %u deg, estimated travel time elapsed", angle);
    else
      log("SERVO", "END interrupted, target=%u deg (%s)", angle, interruption);
    travelMs_ = 0;
  }

  bool write(uint8_t degrees, uint32_t now) {
    if (degrees > 180) return false;
    constexpr uint32_t Hz = 50;
    if (!attached_) attached_ = ledcAttachChannel(ServoPin, Hz, 14, 4);
    if (!attached_) return false;
    const uint32_t us = 520 + (2000 * uint32_t(degrees)) / 180;
    if (!ledcWrite(ServoPin, (uint64_t(us) * Hz * 16384 + 500000) / 1000000)) return false;
    if (angle != degrees) {
      finishTravel(now, "new command");
      log("SERVO", "START %s %u -> %u deg", degrees == closedAngle ? "close" : "open", angle, degrees);
      travelAt_ = now;
      travelMs_ = (abs(int(degrees) - int(angle)) * ServoTravel90Ms + 89) / 90;
    }
    enabled = true;
    angle = degrees;
    return true;
  }
  bool attached_ = false, cycling_ = false;
  uint32_t changedAt_ = 0, holdMs_ = 0;
  uint32_t travelAt_ = 0, travelMs_ = 0;
};
}
