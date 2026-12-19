#pragma once
#include <Arduino.h>
#include <atomic>
#include <driver/rmt_tx.h>
#include <driver/rmt_encoder.h>
#include "BldcConfig.h"
#include "DshotScale.h"
namespace bldc {
enum class DshotFault : uint8_t { None, CommandTimeout, RmtInit, RmtTransmit, RmtCompletion, TaskStart, TaskStalled };

inline const char* dshotFaultText(DshotFault fault) {
  switch(fault) {
    case DshotFault::CommandTimeout:return "DShot: тайм-аут оновлення команди";
    case DshotFault::RmtInit:return "DShot: помилка ініціалізації RMT. Потрібен перезапуск або обслуговування.";
    case DshotFault::RmtTransmit:return "DShot: помилка передавання RMT. Потрібен перезапуск або обслуговування.";
    case DshotFault::RmtCompletion:return "DShot: передавання RMT не завершилося. Потрібен перезапуск або обслуговування.";
    case DshotFault::TaskStart:return "DShot: не вдалося запустити задачу. Потрібен перезапуск або обслуговування.";
    case DshotFault::TaskStalled:return "DShot: задача перестала підтверджувати кадри. Потрібен перезапуск або обслуговування.";
    default:return "";
  }
}

class DshotPair {
 public:
  bool begin() {
    active_=this;
    if constexpr(BLDC_ENABLE_LIMIT_SWITCHES){
      pinMode(BLDC_LIMIT_LEFT_PIN,INPUT_PULLUP);
      pinMode(BLDC_LIMIT_RIGHT_PIN,INPUT_PULLUP);
    }
    for(unsigned i=0;i<2;++i) {
      rmt_tx_channel_config_t c{};
      c.gpio_num=gpio_num_t(i?5:4);
      c.clk_src=RMT_CLK_SRC_DEFAULT;
      c.resolution_hz=20000000;
      c.mem_block_symbols=64;
      c.trans_queue_depth=1;
      rmt_copy_encoder_config_t e{};
      if(rmt_new_tx_channel(&c,&channels_[i])!=ESP_OK ||
         rmt_new_copy_encoder(&e,&encoders_[i])!=ESP_OK ||
         rmt_enable(channels_[i])!=ESP_OK) {
        fault_=DshotFault::RmtInit;
        return false;
      }
    }
    lastFrame_=millis();
    healthy_=true;
#if BLDC_ROLE == 0 && defined(BLDC_HOME_WIFI) && !BLDC_ENABLE_RADIO
    const BaseType_t started=xTaskCreatePinnedToCore(taskEntry,"dshot_pair",4096,this,4,nullptr,1);
#else
    const BaseType_t started=xTaskCreate(taskEntry,"dshot_pair",4096,this,4,nullptr);
#endif
    if(started!=pdPASS) {
      fault_=DshotFault::TaskStart; healthy_=false; return false;
    }
    return true;
  }
  uint8_t rawLimitMask() const {
    if constexpr(!BLDC_ENABLE_LIMIT_SWITCHES)return 0;
    return (digitalRead(BLDC_LIMIT_LEFT_PIN)==HIGH?1:0) |
           (digitalRead(BLDC_LIMIT_RIGHT_PIN)==HIGH?2:0);
  }
  uint8_t limitMask() const {
    if constexpr(!BLDC_ENABLE_LIMIT_SWITCHES)return 0;
    return rawLimitMask() | latchedLimit_.load();
  }
  bool clearLimit() {
    if(rawLimitMask())return false;
    desired_=0;latchedLimit_=0;return true;
  }
  void supervise(uint32_t now) {
    auto expected=fault();
    if(healthy_&&(expected==DshotFault::None||expected==DshotFault::CommandTimeout)&&
        dshotTaskLate(now,lastFrame_)&&fault_.compare_exchange_strong(expected,DshotFault::TaskStalled))desired_=0;
  }
  DshotFault fault() const {return fault_;}
  uint32_t maxFrameUs() const {return maxFrameUs_;}
  uint32_t maxFrameGapMs() const {return maxFrameGapMs_;}
  uint32_t maxCommandGapMs() const {return maxCommandGapMs_;}
  bool healthy() const { return healthy_&&fault()==DshotFault::None; }
  bool shutdownLatched() const {return shutdown_;}
  bool timeoutResetReady() const {
    return fault()==DshotFault::CommandTimeout&&healthy_&&!dshotTaskLate(millis(),lastFrame_)&&zeroProof_>=100&&
        !actual_.load()&&!shutdown_&&!rawLimitMask();
  }
  bool resetTimeout() {
    if(!timeoutResetReady())return false;
    desired_=0;
    DshotFault expected=DshotFault::CommandTimeout;
    return fault_.compare_exchange_strong(expected,DshotFault::None);
  }
  bool ready() const {
    return dshotOutputPermitted(BLDC_ENABLE_MOTION,armed_,!healthy(),shutdown_,limitMask(),trackStop_);
  }
  bool trackStopActive() const { return trackStop_; }
  bool latchTrackStop() {
    const bool first=!trackStop_.exchange(true);
    desired_=0;
    return first;
  }
  void clearTrackStopAfterCalibration() {
    desired_=0;
    trackStop_=false;
  }
  int applied() const { return actual_.load(); }
  uint16_t rawOutput() const {return rawOutput_.load();}
  void setRawCeiling(uint16_t cap){rawCeiling_=cap;}
  bool command(int val,bool manual=false) {
    if(val==0) { desired_=0; return true; }
    if(!BLDC_ENABLE_MOTION || !ready() || abs(val)>1023) return false;
    portENTER_CRITICAL(&commandMux_);
    if(stopEpoch_!=stopAck_||shutdown_||trackStop_||fault()!=DshotFault::None) {
      desired_=0;
      portEXIT_CRITICAL(&commandMux_);
      return true;
    }
    const uint32_t now=millis();
    if(desired_.load())recordCommandGap(now-stamp_.load());
    stamp_=now;
    desired_=manual?(val>0?val+2048:val-2048):val;
    portEXIT_CRITICAL(&commandMux_);
    return true;
  }
  static uint32_t requestOperatorStop(){
    if(!active_)return 0;
    auto* p=active_;
    portENTER_CRITICAL(&p->commandMux_);
    const uint32_t epoch=++p->stopEpoch_;
    p->desired_=0;
    portEXIT_CRITICAL(&p->commandMux_);
    return epoch;
  }
  static void acknowledgeOperatorStop(uint32_t epoch){
    if(!active_)return;
    auto* p=active_;
    portENTER_CRITICAL(&p->commandMux_);
    if(p->stopEpoch_==epoch){p->desired_=0;p->stopAck_=epoch;}
    portEXIT_CRITICAL(&p->commandMux_);
  }
  static void shutdownActive() {
    if(active_) { active_->desired_=0; active_->shutdown_=true; }
  }
 private:
  static uint16_t packet(uint16_t v) {
    const uint16_t p=(v<<1)|uint16_t(v>0&&v<48);
    return (p<<4)|((p^(p>>4)^(p>>8))&15);
  }
  DshotFault send(uint16_t a,uint16_t b) {
    rmt_symbol_word_t symbols[2][16]{};
    const uint16_t words[]={packet(a),packet(b)};
    for(unsigned i=0;i<2;++i) for(unsigned j=0;j<16;++j) {
      const bool one=words[i]&(0x8000>>j);
      symbols[i][j].level0=1;symbols[i][j].duration0=one?50:25;
      symbols[i][j].level1=0;symbols[i][j].duration1=67-symbols[i][j].duration0;
    }
    rmt_transmit_config_t t{};
    DshotFault result=DshotFault::None;
    for(unsigned i=0;i<2;++i)
      if(rmt_transmit(channels_[i],encoders_[i],symbols[i],sizeof(symbols[i]),&t)!=ESP_OK)
        result=DshotFault::RmtTransmit;
    for(unsigned i=0;i<2;++i) {
      if(rmt_tx_wait_all_done(channels_[i],10)!=ESP_OK) {
        // Release queued payload before the stack goes away.
        rmt_disable(channels_[i]);
        if(result==DshotFault::None)result=DshotFault::RmtCompletion;
      }
    }
    return result;
  }
  static void taskEntry(void* p){static_cast<DshotPair*>(p)->run();}
  void run() {
    const uint32_t boot=millis();
    uint32_t zeroAt=boot, settleAt=0, zeroFrames=0;
    int direction=0,pending=0;unsigned dirFrames=0;
    uint16_t jogRaw=0;
    uint32_t jogStepAt=boot;
    TickType_t wake=xTaskGetTickCount();
    const TickType_t period=pdMS_TO_TICKS(1)>0?pdMS_TO_TICKS(1):1;
    for(;;) {
      const uint32_t now=millis();
      if(now-boot>=2500 && zeroFrames>=1000) armed_=true;
      if constexpr(BLDC_ENABLE_LIMIT_SWITCHES){
        const uint8_t limits=rawLimitMask();
        if(limits){latchedLimit_.fetch_or(limits);desired_=0;}
      }
      portENTER_CRITICAL(&commandMux_);
      int cmd=desired_.load();
      const uint32_t commandAge=millis()-stamp_.load();
      if(stopEpoch_!=stopAck_)cmd=0;
      if(cmd&&commandAge>DshotCommandTimeoutMs) {
        recordCommandGap(commandAge);
        desired_=0;zeroProof_=0;cmd=0;
        DshotFault expected=DshotFault::None;
        fault_.compare_exchange_strong(expected,DshotFault::CommandTimeout);
      }
      portEXIT_CRITICAL(&commandMux_);
      const uint8_t limits=BLDC_ENABLE_LIMIT_SWITCHES?latchedLimit_.load():0;
      if(!dshotOutputPermitted(BLDC_ENABLE_MOTION,armed_,fault()!=DshotFault::None,shutdown_,limits,trackStop_))cmd=0;
      const bool manual=abs(cmd)>2048;
      if(manual)cmd+=cmd>0?-2048:2048;
      uint16_t a=0,b=0;int applied=0;
      const int sign=(cmd>0)-(cmd<0);
      if(!manual||!sign||sign!=direction||pending)jogRaw=0;
      if(actual_.load()!=0 && sign!=direction)zeroAt=now;
      if(!sign) {
        if(pending)direction=0;
        pending=0;dirFrames=0;
        if(actual_.load()!=0)zeroAt=now;
      } else if(sign!=direction || pending) {
        if(pending!=sign){pending=sign;dirFrames=0;direction=0;}
        if(now-zeroAt>=500 || (direction==0 && zeroAt==boot)) {
          if(dirFrames<10) {
            a=((sign>0)!=bool(BLDC_M1_REVERSE))?20:21;
            b=((sign>0)!=bool(BLDC_M2_REVERSE))?20:21;
            ++dirFrames;if(dirFrames==10)settleAt=now;
          } else if(now-settleAt>=100){direction=sign;pending=0;}
        }
      } else {
        const unsigned duty=unsigned(abs(cmd));
        const uint16_t requested=manual?bldcDshotValue(duty):bldcScaledDshot(duty,rawCeiling_.load());
        if(manual) {
          const uint16_t limit=requested<ManualJogHighRaw?requested:ManualJogHighRaw;
          if(!jogRaw) {
            jogRaw=limit<ManualJogStartRaw?limit:ManualJogStartRaw;
            jogStepAt=now;
          } else if(limit<jogRaw) {
            jogRaw=limit; jogStepAt=now; // Immediate safety/PI reduction.
          } else if(limit>jogRaw && now-jogStepAt>=manualJogStepDelay(jogRaw)) {
            ++jogRaw; jogStepAt=now; // Never skip an upward raw step.
          } else if(limit==jogRaw) {
            jogStepAt=now;
          }
          a=b=jogRaw;
          applied=sign*int(bldcDutyForDshotCap(jogRaw));
        } else {
          a=b=requested;
          applied=cmd;
        }
      }
      if(trackStop_) { a=b=0; applied=0; }
      const uint32_t began=micros();
      const auto result=send(a,b);
      const uint32_t duration=micros()-began;
      if(duration>maxFrameUs_.load())maxFrameUs_=duration;
      if(result!=DshotFault::None){fault_=result;desired_=0;actual_=0;rawOutput_=0;break;}
      const uint32_t completed=millis();
      const uint32_t gap=completed-lastFrame_.exchange(completed);
      if(gap>maxFrameGapMs_.load())maxFrameGapMs_=gap;
      if(!a&&!b&&fault()==DshotFault::CommandTimeout&&zeroProof_<100)++zeroProof_;
      rawOutput_=applied?a:0;
      actual_=applied;
      if(!a&&!b&&!armed_)++zeroFrames;
      if(xTaskDelayUntil(&wake,period)==pdFALSE)wake=xTaskGetTickCount();
    }
    for(unsigned i=0;i<2;++i) if(channels_[i])rmt_disable(channels_[i]);
    for(int pin:{4,5}){pinMode(pin,OUTPUT);digitalWrite(pin,LOW);}
    healthy_=false;vTaskDelete(nullptr);
  }
  void recordCommandGap(uint32_t age){
    uint32_t old=maxCommandGapMs_.load();
    while(age>old&&!maxCommandGapMs_.compare_exchange_weak(old,age)){}
  }
  portMUX_TYPE commandMux_=portMUX_INITIALIZER_UNLOCKED;
  uint32_t stopEpoch_=0,stopAck_=0;
  inline static DshotPair* active_=nullptr;
  rmt_channel_handle_t channels_[2]{};
  rmt_encoder_handle_t encoders_[2]{};
  std::atomic<bool> healthy_{false},armed_{false},shutdown_{false},trackStop_{false};
  std::atomic<DshotFault> fault_{DshotFault::None};
  std::atomic<unsigned> zeroProof_{0};
  std::atomic<uint8_t> latchedLimit_{0};
  std::atomic<int> desired_{0},actual_{0};
  std::atomic<uint16_t> rawCeiling_{1000},rawOutput_{0};
  std::atomic<uint32_t> stamp_{0},lastFrame_{0},maxFrameUs_{0},maxFrameGapMs_{0},maxCommandGapMs_{0};
};
}
