#pragma once
#include <Arduino.h>
#include <driver/gpio.h>
#include "Settings.h"
#include "MotorFeedback.h"
#include "EventLog.h"

namespace bldc {
enum class MotorFault : uint8_t {
  None=0, EncoderRead=1, PwmOutput=2, NoFeedback=3, Reversed=4,
  TrackOverrun=6, TargetNotReached=7 // 5 retired on the wire.
};
constexpr bool needsReference(MotorFault fault) {
  return fault==MotorFault::EncoderRead||fault==MotorFault::NoFeedback||
         fault==MotorFault::Reversed||fault==MotorFault::TrackOverrun;
}
inline const char *motorFaultMessage(MotorFault fault) {
  switch (fault) {
    case MotorFault::EncoderRead: return "Помилка читання енкодера";
    case MotorFault::PwmOutput: return "Помилка формування сигналу DShot для ESC";
    case MotorFault::NoFeedback: return "Команда DShot активна, немає приросту центрального енкодера. Можливі перевантаження на підйомі, заклинювання, несправність привода або енкодера. Рух зупинено";
    case MotorFault::Reversed: return "Енкодер рахує в протилежний бік";
    case MotorFault::TrackOverrun: return "TrackOverrun · аварійний STOP: вихід за межі троса";
    case MotorFault::TargetNotReached: return "Не досягнуто кінцевої точки. Перевірте навантаження, ESC і центральний енкодер; деталі в журналі ENDPOINT";
    default: return "";
  }
}


class Encoder {
 public:
  bool begin(const EncoderSettings &cfg) {
    if (ready_) return true;
    if (!GPIO_IS_VALID_GPIO(cfg.encoderA) || !GPIO_IS_VALID_GPIO(cfg.encoderB) ||
        cfg.encoderA == cfg.encoderB) return false;
    a_ = static_cast<gpio_num_t>(cfg.encoderA);
    b_ = static_cast<gpio_num_t>(cfg.encoderB);
    sign_ = cfg.reverseEncoder ? -1 : 1;
    gpio_config_t input{};
    input.pin_bit_mask = (1ULL << cfg.encoderA) | (1ULL << cfg.encoderB);
    input.mode = GPIO_MODE_INPUT;
    input.pull_up_en = GPIO_PULLUP_ENABLE;
    input.pull_down_en = GPIO_PULLDOWN_DISABLE;
    input.intr_type = GPIO_INTR_DISABLE;
    if (gpio_config(&input) != ESP_OK) return false;
    const esp_err_t service = gpio_install_isr_service(0);
    if (service != ESP_OK && service != ESP_ERR_INVALID_STATE) return false;
    if (gpio_isr_handler_add(a_, onA, this) != ESP_OK) return false;
    if constexpr (BLDC_ENCODER_DECODE_X4) {
      if (gpio_isr_handler_add(b_, onB, this) != ESP_OK) {
        gpio_isr_handler_remove(a_);
        return false;
      }
    }
    if (gpio_set_intr_type(a_, BLDC_ENCODER_DECODE_X4 ? GPIO_INTR_ANYEDGE : GPIO_INTR_POSEDGE) != ESP_OK ||
        (BLDC_ENCODER_DECODE_X4 && gpio_set_intr_type(b_, GPIO_INTR_ANYEDGE) != ESP_OK)) {
      gpio_isr_handler_remove(a_);
      if constexpr (BLDC_ENCODER_DECODE_X4) gpio_isr_handler_remove(b_);
      return false;
    }
    ready_ = true;
    return true;
  }
  void setReverse(bool reverse) {
    portENTER_CRITICAL(&mux_);
    const int8_t next = reverse ? -1 : 1;
    if (sign_ != next) { sign_ = next; count_ = 0; }
    portEXIT_CRITICAL(&mux_);
  }
  void zero() {
    portENTER_CRITICAL(&mux_);
    count_=0;
    portEXIT_CRITICAL(&mux_);
  }
  bool read(int64_t &result) const {
    if (!ready_) return false;
    portENTER_CRITICAL(&mux_);
    result = count_;
    portEXIT_CRITICAL(&mux_);
    return true;
  }
 private:
  // Non-IRAM GPIO ISR service.
  static void onA(void *arg) {
    auto *self = static_cast<Encoder *>(arg);
    const bool b = gpio_get_level(self->b_);
    const bool a = BLDC_ENCODER_DECODE_X4 ? gpio_get_level(self->a_) : true;
    self->add(a == b ? -1 : 1);
  }
  static void onB(void *arg) {
    auto *self = static_cast<Encoder *>(arg);
    const bool a = gpio_get_level(self->a_);
    const bool b = gpio_get_level(self->b_);
    self->add(a == b ? 1 : -1);
  }
  void add(int delta) {
    portENTER_CRITICAL_ISR(&mux_);
    count_ += delta * sign_;
    portEXIT_CRITICAL_ISR(&mux_);
  }
  gpio_num_t a_ = GPIO_NUM_NC, b_ = GPIO_NUM_NC;
  mutable portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
  volatile int64_t count_ = 0;
  int8_t sign_ = 1;
  bool ready_ = false;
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
