#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include "web_ui.h"
#if __has_include("../secrets.local.h")
#include "../secrets.local.h"
#elif __has_include("../../secrets.local.h")
#include "../../secrets.local.h"
#endif
#ifndef MC_OTA_PASSWORD
#define MC_OTA_PASSWORD ""
#endif
#ifndef MC_HOME_SSID
#define MC_HOME_SSID ""
#endif
#ifndef MC_WIFI_PASSWORD
#define MC_WIFI_PASSWORD ""
#endif

#if CONFIG_IDF_TARGET_ESP32S3
static const int MOTOR_PINS[] = {4,5,6,7};
static const int CUR_PIN=1, VB_PIN=2, SDA_PIN=8, SCL_PIN=9;
#else
static const int MOTOR_PINS[] = {25,26,27,14};
static const int CUR_PIN=34, VB_PIN=35, SDA_PIN=21, SCL_PIN=22;
#endif
static const int RIGHT=2, LEFT=3;
static const uint32_t JOG_LEASE_MS=600;
static int jogDir=0;
static uint16_t jogValue=0;
static uint32_t jogBeat=0,jogSeq=0;
static const char* AP_NAME="ESC-Bench";
static const char* HOST_NAME="motor-fpv";
static bool otaEnabled=false, otaActive=false;
static const char* AP_PASSWORD="escbench2026";
static const uint32_t LEASE_MS=1200, ARM_MS=2500;
static const uint16_t CAP=2047;
static const uint32_t RMT_HZ=40000000;
static WebServer server(80);
static portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
static uint16_t target[4]={}, actual[4]={};
static const uint32_t REVERSE_MS=500, DIRECTION_SETTLE_MS=100;
static const uint8_t DIRECTION_FRAMES=10;
// Phase: 0 idle, 1 zero wait, 2 command, 3 settle.
static uint8_t phase[4]={}, requestedDir[4]={}, sentDir[4]={}, repeats[4]={};
static bool zeroSeen[4]={};
static uint32_t phaseAt[4]={}, revision[4]={};
static bool armed=false, hwReady=false;
static uint32_t lastBeat=0, armedAt=0, txFail=0, txBusy=0;
static uint32_t txFailMotor[4]={};
static const uint32_t RMT_STALL_MS=20;
static char owner[65]={};
static const char* reason="BOOT";
static rmt_data_t symbols[4][16];
static bool rmtOK[4]={}, pending[4]={}, stallReported[4]={};
static uint32_t pendingAt[4]={};

// Sensor settings belong to the HTTP task.
static int mode=2;
static bool inaReady=false;
static uint32_t inaAttempt=0;
static float scale=0, offset=0, ratio=0, shunt=.01f;
static float volts=NAN, amps=NAN, watts=NAN, peak=NAN, sum=0, energy=0;
static uint32_t samples=0, sampleAt=0, lastSample=0;
static bool saturated=false;

static bool readReg(uint8_t reg,uint16_t& val){
  Wire.beginTransmission(0x40); Wire.write(reg);
  if(Wire.endTransmission(false)!=0 || Wire.requestFrom((uint8_t)0x40,(uint8_t)2)!=2) return false;
  val=(uint16_t)Wire.read()<<8; val|=Wire.read(); return true;
}
static bool initINA(){
  uint16_t id=0; if(!readReg(0xff,id)||(id&0xfff0)!=0x2260) return false;
  Wire.beginTransmission(0x40); Wire.write(0); Wire.write(0x45); Wire.write(0x27);
  return Wire.endTransmission()==0;
}
static void stopJogLocked(){
  jogDir=0;jogValue=0;
  for(int i=RIGHT;i<=LEFT;i++){
    revision[i]++;target[i]=actual[i]=0;
    if(phase[i])sentDir[i]=0;
    phase[i]=requestedDir[i]=repeats[i]=0;zeroSeen[i]=false;
  }
}
static void stopLocked(const char* why){
  stopJogLocked();jogSeq=0;
  armed=false; owner[0]=0; reason=why;
  for(int i=0;i<4;i++){
    revision[i]++;
    target[i]=actual[i]=0;
    if(phase[i])sentDir[i]=0;
    phase[i]=requestedDir[i]=repeats[i]=0;zeroSeen[i]=false;
  }
}
static void stop(const char* why){
  portENTER_CRITICAL(&mux);stopLocked(why);portEXIT_CRITICAL(&mux);
}
static uint16_t frame(uint16_t val){
  uint16_t p=(val<<1)|((val>0&&val<48)?1:0);
  return (p<<4)|((p^(p>>4)^(p>>8))&15);
}
enum class TxResult { Sent, Busy, Error, Stalled };
static TxResult sendFrame(int m,uint16_t val){
  if(pending[m]){
    if(!rmtTransmitCompleted(MOTOR_PINS[m])){
      if(millis()-pendingAt[m]>=RMT_STALL_MS&&!stallReported[m]){
        stallReported[m]=true;
        return TxResult::Stalled;
      }
      return TxResult::Busy;
    }
    pending[m]=false;
    stallReported[m]=false;
  }
  uint16_t f=frame(val);
  const uint16_t bit=RMT_HZ/300000;
  for(int i=0;i<16;i++){
    uint16_t hi=(f&(0x8000>>i))?bit*3/4:bit*3/8;
    symbols[m][i].level0=1; symbols[m][i].duration0=hi;
    symbols[m][i].level1=0; symbols[m][i].duration1=bit-hi;
  }
  pending[m]=rmtWriteAsync(MOTOR_PINS[m],symbols[m],16);
  if(!pending[m])return TxResult::Error;
  pendingAt[m]=millis();
  return TxResult::Sent;
}
static void motorTask(void*){
  uint32_t prev=micros(); float ramp[4]={}; unsigned badFrames[4]={};
  for(;;){
    uint32_t now=micros(); float dt=min((now-prev)/1e6f,.02f); prev=now;
    portENTER_CRITICAL(&mux);
    const uint32_t clock=millis();
    if(armed&&clock-lastBeat>LEASE_MS)stopLocked("LINK_TIMEOUT");
    if(armed&&jogDir&&clock-jogBeat>JOG_LEASE_MS)stopJogLocked();
    if(armed&&jogDir&&!phase[RIGHT]&&!phase[LEFT]){
      for(int i=RIGHT;i<=LEFT;i++)if(target[i]!=jogValue){target[i]=jogValue;revision[i]++;}
    }
    portEXIT_CRITICAL(&mux);
    for(int i=RIGHT;i<=LEFT;i++){
      if(!rmtOK[i])continue;
      uint16_t v=0;uint8_t p;uint32_t rev;
      portENTER_CRITICAL(&mux);
      uint32_t ms=millis();
      if(armed && ms-lastBeat>LEASE_MS)stopLocked("LINK_TIMEOUT");
      if(armed && ms-armedAt>=ARM_MS){
        if(phase[i]==1 && zeroSeen[i] && ms-phaseAt[i]>=REVERSE_MS){
          phase[i]=2;repeats[i]=DIRECTION_FRAMES;
        }
        if(phase[i]==3 && ms-phaseAt[i]>=DIRECTION_SETTLE_MS){
          sentDir[i]=requestedDir[i];phase[i]=0;
        }
        if(phase[i]){
          ramp[i]=0;
          if(phase[i]==2)v=requestedDir[i]==1?20:21;
        }else if(target[i]){
          if(ramp[i]<48)ramp[i]=48;
          float step=1000*dt;
          ramp[i]=ramp[i]<target[i]?min((float)target[i],ramp[i]+step):max((float)target[i],ramp[i]-step);
          v=(uint16_t)ramp[i];
        }else ramp[i]=0;
      }else ramp[i]=0;
      p=phase[i];rev=revision[i];
      portEXIT_CRITICAL(&mux);
      // Recheck state before queueing.
      portENTER_CRITICAL(&mux);
      if(!armed||revision[i]!=rev||phase[i]!=p){v=0;p=255;}
      portEXIT_CRITICAL(&mux);
      const TxResult result=sendFrame(i,v);
      if(result==TxResult::Sent){
        badFrames[i]=0;
        portENTER_CRITICAL(&mux);
        if(armed&&revision[i]==rev&&phase[i]==p){
          actual[i]=v>=48?v:0;
          if(p==1 && v==0 && !zeroSeen[i]){
            zeroSeen[i]=true;phaseAt[i]=millis();
          }
          if(p==2 && (v==20||v==21) && repeats[i] && --repeats[i]==0){
            phase[i]=3;phaseAt[i]=millis();
          }
        }
        portEXIT_CRITICAL(&mux);
      }else{
        portENTER_CRITICAL(&mux);
        if(result==TxResult::Busy){
          txBusy++;
          // A pending frame is not an error, but a stalled channel cannot arm.
          if(stallReported[i]&&armed)stopLocked("RMT_TX_STALL");
        }else{
          txFail++;txFailMotor[i]++;
          if(badFrames[i]<5)badFrames[i]++;
          if(armed&&(result==TxResult::Stalled||badFrames[i]>=5))
            stopLocked(result==TxResult::Stalled?"RMT_TX_STALL":"RMT_TX_ERROR");
        }
        portEXIT_CRITICAL(&mux);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(1)>0?pdMS_TO_TICKS(1):1);
  }
}
static float adcMv(int pin){
  uint32_t s=0;for(int i=0;i<8;i++)s+=analogReadMilliVolts(pin);return s/8.f;
}
static void resetStats(){
  peak=NAN;sum=0;energy=0;samples=0;lastSample=0;
}
static void sample(){
  uint32_t now=millis(); if(now-sampleAt<100)return; sampleAt=now;
  volts=amps=watts=NAN;saturated=false;
  if(mode==1){
    if(ratio>0){
      float v=adcMv(VB_PIN);
      if(v<3000)volts=v*ratio/1000.f;
      else saturated=true;
    }
    if(scale>0){
      float c=adcMv(CUR_PIN);
      if(c<3000)amps=(c-offset)*10.f/scale;
      else saturated=true;
    }
  }else if(mode==2){
    if(!inaReady&&now-inaAttempt>=1000){inaAttempt=now;inaReady=initINA();}
    if(inaReady){
      uint16_t s,b;
      const bool busOK=readReg(2,b), shuntOK=readReg(1,s);
      if(busOK)volts=b*.00125f;
      if(shuntOK){
        const int16_t signedS=(int16_t)s;
        saturated=(signedS>=32760||signedS<=-32760);
        if(!saturated)amps=signedS*.0000025f/shunt;
      }
      if(!busOK||!shuntOK){inaReady=false;inaAttempt=now;}
    }
  }
  if(saturated)stop("SENSOR_RANGE");
  if(mode==2&&(!inaReady||!isfinite(amps)||!isfinite(volts))&&!saturated)stop("INA226_INVALID");
  if(isfinite(amps)){
    peak=isfinite(peak)?max(peak,amps):amps;sum+=amps;samples++;
  }
  if(isfinite(amps)&&isfinite(volts)){
    watts=amps*volts;
    if(lastSample&&now-lastSample<=500)energy+=watts*(now-lastSample)/3600000.f;
    lastSample=now;
  }else lastSample=0;
}
static String num(float v,int digits=3){
  return isfinite(v)?String(v,digits):String("null");
}
static bool argNum(const char* key,float& value){
  if(!server.hasArg(key))return false;
  String s=server.arg(key);char* end=nullptr;
  const char* p=s.c_str();value=strtof(p,&end);
  return end!=p&&*end==0&&isfinite(value);
}
static void reply(int status,const char* msg){server.send(status,"text/plain",msg);}
static void state(){
  uint16_t t[4],a[4];uint8_t d[4],p[4];bool en,ready;uint32_t fails,busies,perMotor[4],age;int moving;bool owns;const char* why;
  const String id=server.arg("id");
  portENTER_CRITICAL(&mux);
  en=armed;ready=hwReady;fails=txFail;busies=txBusy;age=millis()-armedAt;why=reason;
  moving=jogDir;
  owns=en&&id.length()>=16&&id.equals(owner);
  if(owns)lastBeat=millis();
  for(int i=0;i<4;i++){t[i]=target[i];a[i]=actual[i];d[i]=sentDir[i];p[i]=phase[i];perMotor[i]=txFailMotor[i];}
  portEXIT_CRITICAL(&mux);
  String j="{\"armed\":";j+=en?"true":"false";
  j+=",\"mine\":";j+=owns?"true":"false";
  j+=",\"ready\":";j+=(en&&age>=ARM_MS&&ready)?"true":"false";
  j+=",\"hardware\":";j+=ready?"true":"false";
  j+=",\"reason\":\"";j+=why;j+="\",\"target\":[";
  for(int i=0;i<4;i++){if(i)j+=",";j+=t[i];}j+="],\"actual\":[";
  for(int i=0;i<4;i++){if(i)j+=",";j+=a[i];}
  j+="],\"direction\":[";
  for(int i=0;i<4;i++){if(i)j+=",";j+=d[i];}
  j+="],\"reversePhase\":[";
  for(int i=0;i<4;i++){if(i)j+=",";j+=p[i];}
  j+="],\"v\":";j+=num(volts);j+=",\"a\":";j+=num(amps);j+=",\"w\":";j+=num(watts);
  j+=",\"peak\":";j+=num(peak);j+=",\"avg\":";j+=num(samples?sum/samples:NAN);
  j+=",\"wh\":";j+=num(energy,5);j+=",\"mode\":";j+=mode;
  j+=",\"inaReady\":";j+=inaReady?"true":"false";
  j+=",\"jog\":";j+=moving;
  j+=",\"saturated\":";j+=saturated?"true":"false";
  j+=",\"txFail\":";j+=fails;j+=",\"txBusy\":";j+=busies;j+=",\"txFailMotor\":[";
  for(int i=0;i<4;i++){if(i)j+=",";j+=perMotor[i];}
  j+="],\"ms\":";j+=sampleAt;j+="}";
  server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",j);
}
static bool token(String& s){
  s=server.arg("id");return s.length()>=16&&s.length()<=64;
}
static void arm(){
  String s;if(!token(s)){reply(400,"Invalid client");return;}
  bool ok=false;portENTER_CRITICAL(&mux);
  if(!otaActive&&!armed&&hwReady&&!saturated&&(inaReady&&isfinite(amps)&&isfinite(volts))){
    stopLocked("ARMING");strlcpy(owner,s.c_str(),sizeof(owner));
    armed=true;armedAt=lastBeat=millis();ok=true;
  }
  portEXIT_CRITICAL(&mux);reply(ok?200:409,ok?"OK":"Cannot arm");
}
static void heartbeat(){
  String s;if(!token(s)){reply(400,"Invalid client");return;}
  bool ok;portENTER_CRITICAL(&mux);ok=armed&&s.equals(owner);
  if(ok)lastBeat=millis();
  portEXIT_CRITICAL(&mux);reply(ok?200:409,ok?"OK":"Not owner");
}
// Direction mapping is a bench assumption; verify unloaded.
static void jog(){
  String id;float d,p,s;
  if(!token(id)||!argNum("d",d)||!argNum("p",p)||!argNum("seq",s)||
     (d!=-1&&d!=0&&d!=1)||p<0||p>100||p!=int(p)||
     s<1||s>16000000||s!=int(s)){reply(400,"Invalid jog");return;}
  bool ok=false;
  portENTER_CRITICAL(&mux);
  if(armed&&id.equals(owner)&&(uint32_t)s>jogSeq){
    jogSeq=(uint32_t)s;
    if(d==0||p==0){stopJogLocked();ok=true;}
    else if(millis()-armedAt>=ARM_MS&&(jogDir==0||jogDir==(int)d)){
      const uint16_t value=48+((CAP-48)*((int)p-1))/99;
      if(!jogDir){
        const uint8_t dirs[2]={(uint8_t)(d>0?1:2),(uint8_t)(d>0?2:1)};
        for(int i=RIGHT;i<=LEFT;i++){
          target[i]=0;revision[i]++;
          if(sentDir[i]!=dirs[i-RIGHT]){
            requestedDir[i]=dirs[i-RIGHT];phase[i]=1;
            zeroSeen[i]=false;repeats[i]=0;sentDir[i]=0;
          }
        }
      }
      jogDir=(int)d;jogValue=value;jogBeat=millis();ok=true;
    }
  }
  portEXIT_CRITICAL(&mux);
  reply(ok?200:409,ok?"OK":"Release, stop and check before changing direction");
}
static bool staConnected=false;
static void setupNetwork(){
  WiFi.setHostname(HOST_NAME);
  if(strlen(MC_HOME_SSID)){
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(MC_HOME_SSID,MC_WIFI_PASSWORD);
    Serial.println("Connecting to home Wi-Fi...");
    const uint32_t start=millis();
    while(WiFi.status()!=WL_CONNECTED && millis()-start<15000)delay(100);
    staConnected=WiFi.status()==WL_CONNECTED;
    if(staConnected){
      Serial.printf("Home Wi-Fi IP: %s\n",WiFi.localIP().toString().c_str());
      return;
    }
  }
  WiFi.mode(strlen(MC_HOME_SSID)?WIFI_AP_STA:WIFI_AP);
  if(WiFi.softAP(AP_NAME,AP_PASSWORD))
    Serial.printf("Fallback AP: %s (%s)\n",AP_NAME,WiFi.softAPIP().toString().c_str());
  else Serial.println("Fallback AP failed");
}
static void checkNetwork(){
  if(!strlen(MC_HOME_SSID))return;
  bool connected=WiFi.status()==WL_CONNECTED;
  if(connected!=staConnected){
    staConnected=connected;
    if(connected)Serial.printf("Home Wi-Fi IP: %s\n",WiFi.localIP().toString().c_str());
    else{
      stop("WIFI_LOST");
      Serial.println("Home Wi-Fi disconnected");
    }
  }
}
static bool validOtaPassword(const char* p){
  size_t n=strlen(p);
  if(n<12||n>64)return false;
  for(size_t i=0;i<n;i++){
    char c=p[i];
    if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||
         (c>='0'&&c<='9')||c=='.'||c=='_'||c=='-'))return false;
  }
  return true;
}
static void setupOTA(){
  otaEnabled=validOtaPassword(MC_OTA_PASSWORD);
  if(!otaEnabled){
    if(MDNS.begin(HOST_NAME))MDNS.addService("http","tcp",80);
    Serial.println("OTA disabled: set MC_OTA_PASSWORD and upload by UART");
    return;
  }
  ArduinoOTA.setHostname(HOST_NAME);
  ArduinoOTA.setPort(3232);
  ArduinoOTA.setPassword(MC_OTA_PASSWORD);
  ArduinoOTA.onStart([](){
    otaActive=true;
    stop("OTA_UPDATE");
    // Give the independent motor task time to send zero frames.
    delay(500);
    Serial.println("OTA start");
  });
  ArduinoOTA.onEnd([](){Serial.println("OTA complete; rebooting");});
  ArduinoOTA.onError([](ota_error_t error){
    if(otaActive){stop("OTA_ERROR");otaActive=false;}
    Serial.printf("OTA error: %u\n",(unsigned)error);
  });
  ArduinoOTA.begin();
  MDNS.addService("http","tcp",80);
  Serial.println("OTA: motor-fpv.local:3232");
}
void setup(){
  Serial.begin(115200);
  analogSetPinAttenuation(CUR_PIN,ADC_11db);analogSetPinAttenuation(VB_PIN,ADC_11db);
  Wire.begin(SDA_PIN,SCL_PIN);Wire.setTimeOut(20);
  inaReady=initINA();inaAttempt=millis();
  Serial.println(inaReady?"INA226 ready at 0x40":"INA226 not found at 0x40; retrying");
  hwReady=true;
  for(int i=0;i<4;i++){
    pinMode(MOTOR_PINS[i],OUTPUT);digitalWrite(MOTOR_PINS[i],LOW);
    if(i<RIGHT)continue;
    rmtOK[i]=rmtInit(MOTOR_PINS[i],RMT_TX_MODE,RMT_MEM_NUM_BLOCKS_1,RMT_HZ);
    if(rmtOK[i])rmtOK[i]=rmtSetEOT(MOTOR_PINS[i],LOW);
    if(!rmtOK[i])hwReady=false;
  }
  if(xTaskCreatePinnedToCore(motorTask,"dshot",4096,nullptr,3,nullptr,1)!=pdPASS)hwReady=false;
  setupNetwork();
  setupOTA();
  server.on("/",HTTP_GET,[]{
    server.sendHeader("Cache-Control","no-store");server.send_P(200,"text/html; charset=utf-8",WEB_UI);
  });
  server.on("/api/state",HTTP_GET,state);
  server.on("/api/arm",HTTP_POST,arm);
  server.on("/api/heartbeat",HTTP_POST,heartbeat);
  server.on("/api/jog",HTTP_POST,jog);
  server.on("/api/stop",HTTP_POST,[]{stop("STOP");reply(200,"OK");});
  server.on("/api/reset",HTTP_POST,[]{resetStats();reply(200,"OK");});
  server.begin();Serial.println("Web: http://motor-fpv.local");
}
void loop(){
  checkNetwork();server.handleClient();sample();
  bool canUpdate;
  portENTER_CRITICAL(&mux);canUpdate=!armed;portEXIT_CRITICAL(&mux);
  if(otaEnabled&&canUpdate)ArduinoOTA.handle();
  while(Serial.available()){if(Serial.read()=='s')stop("SERIAL_STOP");}
  delay(1);
}
