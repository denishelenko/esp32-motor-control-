#pragma once
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <cstring>

namespace bk370 {
// K1 transport adapter. No hardware is constructed on MAIN.
template<class Packet>
class DedicatedRemote {
 public:
  static constexpr uint32_t TimeoutMs=600, AckTimeoutMs=500, SendPeriodMs=45;
  struct Ack {bool present=false,accepted=false;Op op=Op::Idle;};
  void begin(int,bool) {}
  bool online(uint32_t now) const {return boot_&&armed_&&now-rxAt_<TimeoutMs;}
  bool busy() const {return pending_.op!=Op::Idle;}
  Op pendingOp() const {return pending_.op;}
  bool lightPending() const {return lightPending_;}
  int8_t rssi() const {return rssi_;}
  uint32_t age(uint32_t now) const {return boot_?now-rxAt_:UINT32_MAX;}
  uint32_t boot() const {return boot_;}
  Status status(uint32_t now) const {return online(now)?state_:Status{};}
  float trackLength() const {return track_;}
  bool pairQuiet(uint32_t now) const {return online(now)&&quiet_&&!busy();}
  bool pairCorridor() const {return corridor_;}
  bool pairServoMoving(uint32_t now) const {return !online(now)||servoMoving_;}
  bool wheelTestReady(uint32_t now) const {
    return pairQuiet(now)&&state_.ready&&state_.calibrated&&!state_.servo;
  }
  uint16_t currentConfirmMs() const {return confirm_;}
  SharedPowerTrace sharedPower(uint32_t now) const {
    auto p=power_;
    if(!online(now)){p.reason=5;p.age=UINT32_MAX;return p;}
    const uint32_t elapsed=now-rxAt_;
    p.age=p.age>UINT32_MAX-elapsed?UINT32_MAX:p.age+elapsed;
    return p;
  }
  uint8_t lightState() const {return uint8_t(state_.lightTest);}
  bool setLights(uint8_t preference,uint32_t now) {
    if(!online(now)||!validLight(preference)||lightPending_)return false;
    desired_=preference;
    if(++lightRevision_==0)++lightRevision_;
    lightAt_=now;lightPending_=true;dirty_=true;return true;
  }
  bool execute(const Command& cmd,uint32_t now) {
    const bool stop=cmd.op==Op::Abort||cmd.op==Op::Stop||cmd.op==Op::MotorStop;
    if(!online(now)){if(stop)resetSession();return false;}
    if(cmd.op==Op::Idle||dedicatedCommonCommand(cmd))return false;
    if(busy()&&!stop) {
      // Do not renew an unconfirmed jog's ACK deadline.
      return cmd.op==Op::Jog&&pending_.op==Op::Jog&&cmd.direction==pending_.direction;
    }
    queue(cmd,now);return true;
  }
  void stop(uint32_t now,const char* reason) {
    lastStop_=reason;lastStopAt_=now;grant_=0;
    Command c;c.op=Op::Abort;
    if(online(now))queue(c,now);else resetSession();
  }
  void releaseLinkedPass(uint32_t token,uint32_t) {grant_=token;dirty_=true;}
  void tick(uint32_t now,bool permit,float cap=INFINITY,bool=false,float tracking=INFINITY) {
    service(now);
    permit_=permit;cap_=cap;tracking_=tracking;
    if(online(now)&&!permit&&
        (state_.mode!=Mode::Idle||state_.servo||state_.pwm[0]||state_.pwm[1]||dedicatedMotionCommand(pending_))&&
        pending_.op!=Op::Abort&&pending_.op!=Op::Stop&&pending_.op!=Op::MotorStop)
      stop(now,"K1 permit withdrawn");
  }
  void service(uint32_t now) {
    if(armed_&&now-rxAt_>=TimeoutMs){lost_=true;resetSession();}
    if(armed_&&busy()&&now-pendingAt_>=AckTimeoutMs) {
      ack_={true,false,pending_.op};
      if(pending_.op==Op::Abort){lost_=true;resetSession();}
      else stop(now,"K1 ACK timeout");
    }
    if(lightPending_&&now-lightAt_>=1500U){lightPending_=false;lightFailed_=true;}
  }
  bool takeLoss(){const bool v=lost_;lost_=false;return v;}
  bool takeLightFailure(){const bool v=lightFailed_;lightFailed_=false;return v;}
  Ack takeAck(){const auto a=ack_;ack_={};return a;}
  bool accept(const Packet& p,uint32_t mainBoot,uint32_t receivedAt,int8_t rssi) {
    if(!p.statusPacket||!p.sender||(p.receiver!=0&&p.receiver!=mainBoot))return false;
    if(boot_!=p.sender) {
      if(boot_)lost_=true;
      boot_=p.sender;logSeq_=0;track_=2*TrackHalfLengthM;
      state_={};corridor_=quiet_=servoMoving_=false;
      lightRevision_=0;resetSession();
    }
    if(!p.receiver&&armed_){lost_=true;resetSession();}
    rxAt_=receivedAt;rssi_=rssi;state_=p.status;
    if(std::isfinite(p.command.metres)&&p.command.metres>=MinTrackLengthM&&p.command.metres<=MaxTrackLengthM)
      track_=p.command.metres;
    corridor_=bool(p.command.value&2);quiet_=bool(p.command.value&4);servoMoving_=bool(p.command.value&8);
    power_.age=p.command.duration;power_.reason=uint8_t(p.command.direction);power_.lowSamples=p.command.speed;
    power_.minimumMv=uint16_t(p.command.servoClosed)|(uint16_t(p.command.servoOpen)<<8);
    power_.tripMv=uint16_t(p.command.servoOpenTicks)|(uint16_t(p.command.servoClosedTicks)<<8);
    uint16_t confirm=0;uint32_t lightAck=0;
    memcpy(&lightAck,&p.command.tuning,sizeof(lightAck));
    memcpy(&confirm,reinterpret_cast<const uint8_t*>(&p.command.tuning)+4,sizeof(confirm));
    if(confirm>=MinOverCurrentConfirmMs&&confirm<=MaxOverCurrentConfirmMs)confirm_=confirm;
    if(p.receiver==mainBoot&&p.sequence==seq_) {
      if(!armed_)armed_=bool(p.accepted);
      else if(busy()) {
        ack_={true,bool(p.accepted),pending_.op};
        pending_=Command{};nextSequence();dirty_=true;
      }
    }
    if(lightPending_&&p.receiver==mainBoot&&lightAck==lightRevision_&&
        lightPreference(uint8_t(state_.lightTest))==desired_)lightPending_=false;
    if(p.logSequence>logSeq_) {
      logSeq_=p.logSequence;
      char line[sizeof(p.logLine)+1]{};
      memcpy(line,p.logLine,sizeof(p.logLine));
      eventLog.append(line);
    }
    return true;
  }
  bool makePacket(Packet& p,uint32_t mainBoot,uint32_t now,bool force=false) {
    if(!boot_||(!force&&!dirty_&&now-sentAt_<SendPeriodMs))return false;
    sentAt_=now;dirty_=false;
    p.sender=mainBoot;p.receiver=boot_;p.sequence=seq_;
    p.command=online(now)?pending_:Command{};
    p.logSequence=logSeq_;p.pairPermit=online(now)&&permit_;
    p.status.ready=pairQuiet(now);p.status.maxMps=cap_;p.status.target=tracking_;
    p.status.count[0]=p.pairPermit?int32_t(grant_):0;
    if(lightPending_&&online(now)){p.status.lightTest=static_cast<LightTest>(desired_);p.status.remainingMs=lightRevision_;}
    return true;
  }
  void setStandby(bool){}
  bool standbyReady(uint32_t now) const {return !online(now)||pairQuiet(now);}
  bool batteryShutdown() const {return false;}
  bool batteryRestartReady(uint32_t) const {return false;}
  bool batterySag() const {return false;}
  uint16_t batteryTripMv() const {return 0;}
  uint16_t batteryMaxBatchMv() const {return 0;}
  void enterBatteryStandby(){}
  const LastRunTrace* runTrace() const {return nullptr;}
  const char* lastStopReason() const {return lastStop_;}
  uint32_t lastStopAt() const {return lastStopAt_;}
 private:
  void nextSequence(){if(++seq_==0)++seq_;}
  void queue(const Command& c,uint32_t now){pending_=c;pendingAt_=now;nextSequence();dirty_=true;if(c.op==Op::Abort||c.op==Op::Stop||c.op==Op::MotorStop)grant_=0;}
  void resetSession(){armed_=false;permit_=false;pending_=Command{};grant_=0;lightPending_=false;nextSequence();dirty_=true;}
  Status state_{};Command pending_{};SharedPowerTrace power_{};Ack ack_{};
  uint32_t boot_=0,seq_=1,rxAt_=0,sentAt_=0,pendingAt_=0,logSeq_=0,grant_=0;
  uint32_t lightRevision_=0,lightAt_=0,lastStopAt_=0;
  uint16_t confirm_=OverCurrentConfirmMs;
  float track_=2*TrackHalfLengthM,cap_=INFINITY,tracking_=INFINITY;
  int8_t rssi_=-127;uint8_t desired_=DefaultLight;
  bool armed_=false,permit_=false,dirty_=true,lost_=false,quiet_=false,corridor_=false,servoMoving_=false;
  bool lightPending_=false,lightFailed_=false;
  const char* lastStop_="";
};
}
