#include "BenchDrive.h"
#include "SharedUiState.h"
#include "SpeedController.h"
#include "WheelBalance.h"
#include <cassert>
#include <iostream>
using namespace bk370;
int main(){
 CalibrationUiState ui;
 assert(ui.values[CalibrationUiState::Bench]==0);
 assert(ui.values[CalibrationUiState::BenchBalance]==1);
 assert(ui.values[CalibrationUiState::BenchMismatch]==1);
 assert(ui.values[CalibrationUiState::BenchOpenLoop]==0);
 assert(ui.set(CalibrationUiState::Speed,25,false));
 assert(ui.set(CalibrationUiState::Bench,1,false));
 assert(ui.set(CalibrationUiState::BenchMismatch,0,false));
 assert(!ui.set(CalibrationUiState::BenchMismatch,1,true));
 assert(!ui.set(CalibrationUiState::Speed,26,false));
 assert(benchMismatch(true,true,2,1.49f));
 assert(!benchMismatch(false,true,2,1.49f));
 assert(!benchMismatch(true,false,2,0));
 assert(benchOpenDuty(0)==0 && benchOpenDuty(1)==.5f && benchOpenDuty(2)==1);
 assert(benchOpenDuty(9)==1 && benchOpenDuty(-1)==0);
 assert(benchTargetMps(25,1)==2 && benchTargetMps(25,5)==25.f/3.6f);
 assert(benchSpeedStop(true,15,14,15));
 assert(!benchSpeedStop(true,25,17.75f,18.85f));
 assert(!benchSpeedStop(false,15,15,15.1f));
 assert(benchSpeedStop(false,15,16.5f,15));
 float i1=0,i2=0;
 float a=wheelDuty(25.f/3.6f,17.75f/3.6f,.219911f,25.f/19.158f,1,0,.05f,1,.05f,i1);
 float b=wheelDuty(25.f/3.6f,18.85f/3.6f,.219911f,25.f/19.158f,1,.4f,.05f,1,.05f,i2);
 assert(a>.99f && b>.99f);
 std::cout<<"PASS bench defaults, locked controls, optional mismatch, ramp, speed stops, PI example both channels can reach 100%\n";
}
