#include "reference_host_stubs.h"
#include "LastRunTrace.h"
#include <cassert>
#include <string>
#include <iostream>
using namespace bk370;
int main(){
  LastRunTrace r; Command cmd{}; cmd.op=Op::Target; cmd.speed=10;
  DriveTracePoint p{}; p.at=100; p.voltageValid=p.currentValid=true; p.mv=10000;
  p.voltageMin=9700; p.positionValid=p.encoderValid=true;
  float cpm[2]={2000,2000},cpt[2]={400,400},ref[2]={10000,10000};
  r.begin(p.at,cmd,p,20,cpm,cpt,ref);
  assert(r.collecting&&r.id==1&&r.samples==1);
  for(unsigned i=1;i<=3600;++i){p.at=100+i*20;p.raw[0]+=20;p.raw[1]+=20;p.pwm[0]=1023;p.pwm[1]=1000;r.sample(p);}
  p.raw[1]+=100; p.fault=5;p.faultMotor=2; p.amps=3;p.peakA=4;p.powerFlags=1;
  r.sample(p,true); auto pre=p; p.pwm[0]=p.pwm[1]=0;
  r.markStop(pre,p,"mismatch"); p.at+=350; r.finish(p,true);
  assert(r.complete&&!r.collecting&&r.settled&&r.finalFault==5&&r.finalFaultMotor==2);
  assert(r.peakGapM>.049f&&r.minVoltage>9.69f&&r.minVoltage<9.71f&&r.peakCurrent==4);
  assert(r.droppedBody()>0&&r.rowCount()<=324&&r.firstTickMs[0]==20);
  std::string header=LastRunTrace::CsvHeader; auto fields=std::count(header.begin(),header.end(),',');
  for(size_t i=0;i<r.rowCount();++i){char row[512];auto n=r.csvRow(row,sizeof(row),i);assert(n>0&&n<(int)sizeof(row));std::string s(row);assert(std::count(s.begin(),s.end(),',')==fields);}
  assert(r.beforeStop.pwm[0]==1023&&r.afterStop.pwm[0]==0);
  r.begin(p.at,cmd,p,20,cpm,cpt,ref);assert(r.id==2&&r.samples==1&&!r.complete&&!r.haveBeforeStop);
  std::cout<<"PASS last-run sampling, ring rollover, pre/post stop, CSV and reset\n";
}
