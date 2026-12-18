#pragma once
#include <Arduino.h>
#include <atomic>
#include <functional>
#include <new>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

namespace bldc {
// Only POD values cross FreeRTOS queues by value.
enum class UiEventKind : uint8_t { Text, Connected, Disconnected, Stop, MotorStop, Abort, Overflow, Ota };
struct UiEvent {
  UiEventKind kind=UiEventKind::Text;
  uint8_t client=0;
  uint16_t length=0;
  uint32_t at=0, epoch=0;
  uint8_t data[384]{};
};
struct SocketReply {
  String body;
  uint32_t at=0;
  int client=-1;
  bool state=false;
};
struct HttpCall {
  std::atomic<unsigned> refs{1};
  SemaphoreHandle_t done=xSemaphoreCreateBinary();
  std::function<void()> handler;
  String args[7], body, contentType, cacheControl, location;
  uint32_t at=0;
  int code=503;
  bool criticalAllowed=false;
  ~HttpCall(){if(done)vSemaphoreDelete(done);}
  void release(){if(refs.fetch_sub(1)==1)delete this;}
  static const char* argName(unsigned i){
    static const char* names[]={"boot","run","after","network","networkAfter","powerAfter","pwmAfter"};
    return i<7?names[i]:"";
  }
  String kind;
  String arg(const String& name) const {
    if(name=="kind")return kind;
    for(unsigned i=0;i<7;++i)if(name==argName(i))return args[i];
    return String();
  }
};
struct ControlQueue {
  QueueHandle_t ui=nullptr,urgent=nullptr,http=nullptr,replies=nullptr;
  std::atomic<int> start{0};
  std::atomic<uint32_t> epoch{0},dropped{0},stale{0},replyDrops{0},clients{0};
  std::atomic<uint32_t> httpMs{0},wsMs{0},sendMs{0},wifiMs{0},otaMs{0},motionGapMs{0};
  std::atomic<int> rssi{-127},wifiChannel{0};
  std::atomic<uint32_t> wifiIp{0};
  std::atomic<bool> wifiUp{false},otaActive{false},networkShutdown{false};
  bool begin(){
    ui=xQueueCreate(16,sizeof(UiEvent));
    urgent=xQueueCreate(1,sizeof(UiEvent));
    http=xQueueCreate(1,sizeof(HttpCall*));
    replies=xQueueCreate(8,sizeof(SocketReply*));
    return ui&&urgent&&http&&replies;
  }
  static void maximum(std::atomic<uint32_t>& target,uint32_t value){
    uint32_t old=target.load();
    while(value>old&&!target.compare_exchange_weak(old,value)){}
  }
  void reply(const String& body,int client,bool state){
    auto* p=new(std::nothrow) SocketReply{body,millis(),client,state};
    if(!p){++replyDrops;return;}
    if(p->body.length()!=body.length()||xQueueSend(replies,&p,0)!=pdPASS){delete p;++replyDrops;}
  }
};
}
