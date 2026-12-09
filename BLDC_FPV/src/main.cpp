#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include "web_ui.h"

#if CONFIG_IDF_TARGET_ESP32S3
static const int MOTOR_PINS[] = {4,5,6,7};
static const int CUR_PIN=1, VB_PIN=2, SDA_PIN=8, SCL_PIN=9;
#else
static const int MOTOR_PINS[] = {25,26,27,14};
static const int CUR_PIN=34, VB_PIN=35, SDA_PIN=21, SCL_PIN=22;
#endif
static const char* AP_NAME="ESC-Bench";
static const char* AP_PASSWORD="escbench2026";
static const uint32_t LEASE_MS=1200, ARM_MS=2500;
static const uint16_t CAP=800;
static const uint32_t RMT_HZ=40000000;
static WebServer server(80);
static portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
static uint16_t target[4]={}, actual[4]={};
static bool armed=false, hwReady=false;
static uint32_t lastBeat=0, armedAt=0, txFail=0;
static char owner[65]={};
static const char* reason="BOOT";
static rmt_data_t symbols[4][16];
static bool rmtOK[4]={}, pending[4]={};

// Sensor settings belong to the HTTP task.
static int mode=0;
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
static void stopLocked(const char* why){
  armed=false; owner[0]=0; reason=why;
  for(int i=0;i<4;i++) target[i]=actual[i]=0;
}
static void stop(const char* why){
  portENTER_CRITICAL(&mux);stopLocked(why);portEXIT_CRITICAL(&mux);
}
static uint16_t frame(uint16_t val){
  uint16_t p=val<<1;
  return (p<<4)|((p^(p>>4)^(p>>8))&15);
}
static bool sendFrame(int m,uint16_t val){
  if(pending[m]&&!rmtTransmitCompleted(MOTOR_PINS[m]))return false;
  uint16_t f=frame(val);
  const uint16_t bit=RMT_HZ/300000;
  for(int i=0;i<16;i++){
    uint16_t hi=(f&(0x8000>>i))?bit*3/4:bit*3/8;
    symbols[m][i].level0=1; symbols[m][i].duration0=hi;
    symbols[m][i].level1=0; symbols[m][i].duration1=bit-hi;
  }
  pending[m]=rmtWriteAsync(MOTOR_PINS[m],symbols[m],16);
  return pending[m];
}
static void motorTask(void*){
  uint32_t prev=micros(); float ramp[4]={}; unsigned badBatches=0;
  for(;;){
    uint32_t now=micros(); float dt=min((now-prev)/1e6f,.02f); prev=now;
    uint16_t values[4]; bool active;
    portENTER_CRITICAL(&mux);
    if(armed && millis()-lastBeat>LEASE_MS)stopLocked("LINK_TIMEOUT");
    active=armed;
    for(int i=0;i<4;i++){
      uint16_t t=(active && millis()-armedAt>=ARM_MS)?target[i]:0;
      if(!t)ramp[i]=0;
      else {
        if(ramp[i]<48)ramp[i]=48;
        float step=1000*dt;
        ramp[i]=ramp[i]<t?min((float)t,ramp[i]+step):max((float)t,ramp[i]-step);
      }
      values[i]=(uint16_t)ramp[i];
    }
    portEXIT_CRITICAL(&mux);
    unsigned failures=0;
    for(int i=0;i<4;i++){
      if(!rmtOK[i])continue;
      portENTER_CRITICAL(&mux);
      uint16_t v=armed?values[i]:0;
      portEXIT_CRITICAL(&mux);
      if(sendFrame(i,v)){
        portENTER_CRITICAL(&mux);actual[i]=armed?v:0;portEXIT_CRITICAL(&mux);
      }else failures++;
    }
    portENTER_CRITICAL(&mux);
    txFail+=failures;
    badBatches=failures?badBatches+1:0;
    if(badBatches>=5 && armed)stopLocked("RMT_TX_ERROR");
    portEXIT_CRITICAL(&mux);
    // Independent of HTTP.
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
    uint16_t s,b;
    if(readReg(1,s)&&readReg(2,b)){
      int16_t signedS=(int16_t)s;volts=b*.00125f;
      saturated=(signedS>=32760||signedS<=-32760);
      if(!saturated)amps=signedS*.0000025f/shunt;
    }
  }
  if(saturated)stop("SENSOR_RANGE");
  if(mode==2&&!isfinite(amps))stop("INA226_INVALID");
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
  uint16_t t[4],a[4];bool en,ready;uint32_t fails,age;const char* why;
  portENTER_CRITICAL(&mux);
  en=armed;ready=hwReady;fails=txFail;age=millis()-armedAt;why=reason;
  for(int i=0;i<4;i++){t[i]=target[i];a[i]=actual[i];}
  portEXIT_CRITICAL(&mux);
  String j="{\"armed\":";j+=en?"true":"false";
  j+=",\"ready\":";j+=(en&&age>=ARM_MS&&ready)?"true":"false";
  j+=",\"hardware\":";j+=ready?"true":"false";
  j+=",\"reason\":\"";j+=why;j+="\",\"target\":[";
  for(int i=0;i<4;i++){if(i)j+=",";j+=t[i];}j+="],\"actual\":[";
  for(int i=0;i<4;i++){if(i)j+=",";j+=a[i];}
  j+="],\"v\":";j+=num(volts);j+=",\"a\":";j+=num(amps);j+=",\"w\":";j+=num(watts);
  j+=",\"peak\":";j+=num(peak);j+=",\"avg\":";j+=num(samples?sum/samples:NAN);
  j+=",\"wh\":";j+=num(energy,5);j+=",\"mode\":";j+=mode;
  j+=",\"saturated\":";j+=saturated?"true":"false";
  j+=",\"txFail\":";j+=fails;j+=",\"ms\":";j+=sampleAt;j+="}";
  server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",j);
}
static bool token(String& s){
  s=server.arg("id");return s.length()>=16&&s.length()<=64;
}
static void arm(){
  String s;if(!token(s)){reply(400,"Invalid client");return;}
  bool ok=false;portENTER_CRITICAL(&mux);
  if(!armed&&hwReady&&!saturated&&(mode!=2||isfinite(amps))){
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
static void throttle(){
  String s;float m,v;
  if(!token(s)||!argNum("m",m)||!argNum("v",v)||m<0||m>4||
     m!=int(m)||v<0||v>CAP||v!=int(v)||(v>0&&v<48)){
    reply(400,"Invalid throttle");return;
  }
  bool ok;portENTER_CRITICAL(&mux);
  ok=armed&&s.equals(owner)&&millis()-armedAt>=ARM_MS;
  if(ok){
    for(int i=0;i<4;i++)if(m==0||m==i+1)target[i]=(uint16_t)v;
    lastBeat=millis();
  }
  portEXIT_CRITICAL(&mux);reply(ok?200:409,ok?"OK":"Not armed / owner");
}
static void config(){
  bool en;portENTER_CRITICAL(&mux);en=armed;portEXIT_CRITICAL(&mux);
  if(en){reply(409,"Disarm first");return;}
  float md,sc,of,ra,sh;
  if(!argNum("mode",md)||md<0||md>2||md!=int(md)||
     !argNum("scale",sc)||sc<0||sc>10000||!argNum("offset",of)||of<0||of>3000||
     !argNum("ratio",ra)||ra<0||(ra>0&&ra<1)||ra>50||
     !argNum("shunt",sh)||sh<.0005||sh>.1){
    reply(400,"Invalid sensor config");return;
  }
  if(md==2&&!initINA()){reply(409,"INA226 not found at 0x40");return;}
  mode=(int)md;scale=sc;offset=of;ratio=ra;shunt=sh;
  volts=amps=watts=NAN;saturated=false;resetStats();reply(200,"OK");
}
void setup(){
  Serial.begin(115200);
  analogSetPinAttenuation(CUR_PIN,ADC_11db);analogSetPinAttenuation(VB_PIN,ADC_11db);
  Wire.begin(SDA_PIN,SCL_PIN);Wire.setTimeOut(20);
  hwReady=true;
  for(int i=0;i<4;i++){
    pinMode(MOTOR_PINS[i],OUTPUT);digitalWrite(MOTOR_PINS[i],LOW);
    rmtOK[i]=rmtInit(MOTOR_PINS[i],RMT_TX_MODE,RMT_MEM_NUM_BLOCKS_1,RMT_HZ);
    if(rmtOK[i])rmtOK[i]=rmtSetEOT(MOTOR_PINS[i],LOW);
    if(!rmtOK[i])hwReady=false;
  }
  if(xTaskCreatePinnedToCore(motorTask,"dshot",4096,nullptr,3,nullptr,1)!=pdPASS)hwReady=false;
  WiFi.mode(WIFI_AP);WiFi.softAP(AP_NAME,AP_PASSWORD);
  server.on("/",HTTP_GET,[]{
    server.sendHeader("Cache-Control","no-store");server.send_P(200,"text/html; charset=utf-8",WEB_UI);
  });
  server.on("/api/state",HTTP_GET,state);
  server.on("/api/arm",HTTP_POST,arm);
  server.on("/api/heartbeat",HTTP_POST,heartbeat);
  server.on("/api/throttle",HTTP_POST,throttle);
  server.on("/api/stop",HTTP_POST,[]{stop("STOP");reply(200,"OK");});
  server.on("/api/config",HTTP_POST,config);
  server.on("/api/reset",HTTP_POST,[]{resetStats();reply(200,"OK");});
  server.begin();Serial.printf("ESC Bench: %s\n",WiFi.softAPIP().toString().c_str());
}
void loop(){
  server.handleClient();sample();
  while(Serial.available()){if(Serial.read()=='s')stop("SERIAL_STOP");}
  delay(1);
}
