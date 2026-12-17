#pragma once
#include <Arduino.h>
#include <atomic>
#include <driver/rmt_tx.h>
#include <driver/rmt_encoder.h>
#include "BldcConfig.h"
#include "DshotScale.h"
namespace bldc {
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
         rmt_enable(channels_[i])!=ESP_OK) { failed_=true; return false; }
    }
    healthy_=true;
    if(xTaskCreate(taskEntry,"dshot_pair",4096,this,4,nullptr)!=pdPASS) {
      failed_=true; healthy_=false; return false;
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
  bool healthy() const { return healthy_ && !failed_; }
  bool ready() const { return healthy() && armed_ && !shutdown_ && !limitMask(); }
  int applied() const { return actual_.load(); }
  bool command(int val,bool manual=false) {
    if(val==0) { desired_=0; return true; }
    if(!BLDC_ENABLE_MOTION || !ready() || abs(val)>1023) return false;
    // Encode mode and signed duty in one atomic command.
    stamp_=millis();
    desired_=manual?(val>0?val+2048:val-2048):val;
    return true;
  }
  static void shutdownActive() {
    if(active_) { active_->desired_=0; active_->shutdown_=true; }
  }
 private:
  static uint16_t packet(uint16_t v) {
    const uint16_t p=(v<<1)|uint16_t(v>0&&v<48);
    return (p<<4)|((p^(p>>4)^(p>>8))&15);
  }
  bool send(uint16_t a,uint16_t b) {
    rmt_symbol_word_t symbols[2][16]{};
    const uint16_t words[]={packet(a),packet(b)};
    for(unsigned i=0;i<2;++i) for(unsigned j=0;j<16;++j) {
      const bool one=words[i]&(0x8000>>j);
      symbols[i][j].level0=1;symbols[i][j].duration0=one?50:25;
      symbols[i][j].level1=0;symbols[i][j].duration1=67-symbols[i][j].duration0;
    }
    rmt_transmit_config_t t{};
    bool ok=true;
    for(unsigned i=0;i<2;++i)
      ok=(rmt_transmit(channels_[i],encoders_[i],symbols[i],sizeof(symbols[i]),&t)==ESP_OK)&&ok;
    for(unsigned i=0;i<2;++i) {
      if(rmt_tx_wait_all_done(channels_[i],10)!=ESP_OK) {
        // Release queued payload before the stack goes away.
        rmt_disable(channels_[i]); ok=false;
      }
    }
    return ok;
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
      int cmd=desired_.load();
      if(cmd&&now-stamp_.load()>DshotCommandTimeoutMs) {desired_=0;failed_=true;cmd=0;}
      const uint8_t limits=BLDC_ENABLE_LIMIT_SWITCHES?latchedLimit_.load():0;
      if(!dshotOutputPermitted(BLDC_ENABLE_MOTION,armed_,failed_,shutdown_,limits))cmd=0;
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
        const uint16_t requested=bldcDshotValue(duty);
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
      if(!send(a,b)){failed_=true;desired_=0;actual_=0;break;}
      actual_=applied;
      if(!a&&!b&&!armed_)++zeroFrames;
      if(xTaskDelayUntil(&wake,period)==pdFALSE)wake=xTaskGetTickCount();
    }
    for(unsigned i=0;i<2;++i) if(channels_[i])rmt_disable(channels_[i]);
    for(int pin:{4,5}){pinMode(pin,OUTPUT);digitalWrite(pin,LOW);}
    healthy_=false;vTaskDelete(nullptr);
  }
  inline static DshotPair* active_=nullptr;
  rmt_channel_handle_t channels_[2]{};
  rmt_encoder_handle_t encoders_[2]{};
  std::atomic<bool> healthy_{false},failed_{false},armed_{false},shutdown_{false};
  std::atomic<uint8_t> latchedLimit_{0};
  std::atomic<int> desired_{0},actual_{0};
  std::atomic<uint32_t> stamp_{0};
};
}
