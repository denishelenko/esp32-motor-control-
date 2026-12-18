#pragma once
#include <Arduino.h>
#include <atomic>

namespace bldc {
constexpr size_t EventLineSize = 104;
constexpr size_t EventLogCapacity = 192;

class EventLog {
 public:
  void begin(uint8_t carriage) {
    carriage_ = carriage;
    Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
    Serial0.begin(115200);
#if ARDUINO_USB_MODE
    Serial.setTxTimeoutMs(0);
#endif
#endif
  }

  uint8_t carriage() const { return carriage_; }
  uint32_t latest() const { return last_.load(); }
  uint32_t maxAppendUs() const { return maxAppendUs_.load(); }

  void append(const char *line) {
    const uint32_t began=micros();
    portENTER_CRITICAL(&mux_);
    const uint32_t next=last_.load();
    snprintf(lines_[next % EventLogCapacity], EventLineSize, "%s", line);
    last_.store(next+1);
    portEXIT_CRITICAL(&mux_);
    print(line);
    const uint32_t elapsed=micros()-began;
    uint32_t old=maxAppendUs_.load();
    while(elapsed>old&&!maxAppendUs_.compare_exchange_weak(old,elapsed)){}
  }

  void print(const char *line) {
    // Do not block motion behind network serial output.
    if(printBusy_.test_and_set())return;
    const auto len = strlen(line);
    writeSerial(Serial, line, len);
#if ARDUINO_USB_CDC_ON_BOOT
    writeSerial(Serial0, line, len);
#endif
    printBusy_.clear();
  }

  uint32_t next(uint32_t after, char (&line)[EventLineSize]) const {
    portENTER_CRITICAL(&mux_);
    const uint32_t last=last_.load();
    if (!last || after>=last){portEXIT_CRITICAL(&mux_);return 0;}
    const uint32_t oldest=last>=EventLogCapacity?last-EventLogCapacity+1:1;
    const uint32_t id=max(after+1,oldest);
    memcpy(line,lines_[(id-1)%EventLogCapacity],EventLineSize);
    portEXIT_CRITICAL(&mux_);
    return id;
  }

 private:
  template<class Port>
  static void writeSerial(Port &port, const char *line, size_t len) {
    if (port.availableForWrite() >= int(len + 1)) {
      port.write(reinterpret_cast<const uint8_t *>(line), len);
      port.write(static_cast<uint8_t>('\n'));
    }
  }
  uint8_t carriage_ = 1;
  std::atomic<uint32_t> last_{0},maxAppendUs_{0};
  mutable portMUX_TYPE mux_=portMUX_INITIALIZER_UNLOCKED;
  std::atomic_flag printBusy_=ATOMIC_FLAG_INIT;
  char lines_[EventLogCapacity][EventLineSize]{};
};

inline EventLog eventLog;

// Called on the firmware loop. Radio callbacks only enqueue packets.
inline void log(const char *event, const char *format = "", ...) {
  char line[EventLineSize];
  const int n = snprintf(line, sizeof(line), "[%010lu] BK%u %s ", (unsigned long)millis(), eventLog.carriage(), event);
  if (n < 0 || n >= int(sizeof(line))) return;
  va_list args;
  va_start(args, format);
  vsnprintf(line + n, sizeof(line) - n, format, args);
  va_end(args);
  if (!strcmp(event, "MOVE") || !strcmp(event, "SERVO") ||
      !strcmp(event, "FAULT") || !strcmp(event, "PWM") || !strcmp(event, "SLIP") ||
      !strcmp(event,"STOP") || !strcmp(event,"BOOT") || !strcmp(event,"NOTICE") ||
      !strcmp(event,"POWER") || !strcmp(event,"WIFI") || !strcmp(event,"RADIO") || !strcmp(event,"NET") || !strcmp(event,"WARN") ||
      !strcmp(event,"SHARED") || !strcmp(event,"PAIR") || !strcmp(event,"ENCODER") ||
      !strcmp(event,"TRACK") || !strcmp(event,"UI") || !strcmp(event,"LED") ||
      !strcmp(event,"ENDPOINT") || !strcmp(event,"FEEDBACK") || !strcmp(event,"PLAN") ||
      !strcmp(event,"PROGRAM") || !strcmp(event,"BRAKE") || !strcmp(event,"SPEED_CAP") ||
      !strcmp(event,"CMD_REJECT") || !strcmp(event,"LIMIT") || !strcmp(event,"RESET")) eventLog.append(line);
  else eventLog.print(line);
}
}
