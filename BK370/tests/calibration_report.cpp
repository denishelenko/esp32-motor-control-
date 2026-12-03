#include "CalibrationReport.h"
#include "CalibrationSpeed.h"
#include "SharedUiState.h"
#include "SpeedController.h"
#include "WheelBalance.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace bk370;
int main(){
 CalibrationUiState ui;
 assert(ui.set(CalibrationUiState::Turns,0.01,false));
 assert(ui.set(CalibrationUiState::Turns,0.125,false));
 assert(!ui.set(CalibrationUiState::Turns,0.009,false));
 assert(!ui.set(CalibrationUiState::Turns,0.0105,false));
 assert(ui.set(CalibrationUiState::Turns,1000000,false));
 assert(!ui.set(CalibrationUiState::Turns,1000001,false));
 assert(ui.set(CalibrationUiState::Metres,100,false));
 assert(!ui.set(CalibrationUiState::Metres,100.01,false));
 assert(!ui.set(CalibrationUiState::Metres,.99,false));
 assert(ui.set(CalibrationUiState::Units,2,false));
 assert(!ui.set(CalibrationUiState::Units,2,true));
 assert(calibrationTargetMps(25,60,100,true)>5.f);
 assert(calibrationTargetMps(25,60,100,false)<=5.f/3.6f);
 assert(calibrationTargetMps(25,60,0,true)==0.f);
 CalibrationReport report; CalibrationSample v{};
 v.valid=true;v.amps=2;v.volts=12;report.add(v);
 v.amps=4;v.volts=11;report.add(v);
 v.valid=false;report.add(v);assert(report.meanAmps()==3&&report.minVolts()==11);
 report.reset();assert(report.size()==0&&report.validCount()==0);
 for(unsigned n=0;n<CalibrationReport::Capacity;++n)report.add(v);
 v.ms=120000;report.add(v,true);assert(report.size()==CalibrationReport::Capacity&&report.dropped()==1&&report.at(report.size()-1).ms==120000);
 WheelBalance b;
 for(int n=0;n<50;++n)b.updateLinear(2,1,.02f,.5f);
 assert(b.trim(0)>.4f);
 for(int n=0;n<100;++n){float before=b.trim(0)-b.trim(1);b.updateLinear(1,2,.02f,.5f);float after=b.trim(0)-b.trim(1);assert(std::abs(after-before)<=.03001f);}
 assert(b.trim(1)>.4f);
 float duty=0,integral=0;
 for(int n=0;n<200;++n)duty=wheelDuty(25.f/3.6f,17.f/3.6f,.219911f,25.f/19.158f,1,0,.02f,duty,.02f,integral);
 assert(duty>.99f);
 std::cout<<"PASS units, distance/turn bounds, bench ramp, trace reset/cap/final snapshot, smooth trim reversal, full PI output\n";
}
