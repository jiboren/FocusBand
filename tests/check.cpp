#include <cassert>
#include <iostream>
#include "../FocusLink/Communication.cpp"
// Desktop fixtures only. The firmware build uses Sensors.cpp instead.
#include "../FocusLink/EcgHistory.h"
static focuslink::EcgHistory<512> history;
static SensorSnapshot fixture;
static uint32_t last=0;
void initSensors(){}
void updateSensors(){
  last=clockMs;
  history.append({0,clockMs,2048,20,true,false});
}
SensorSnapshot getSensorSnapshot(){
  return clockMs-last > 150 ? SensorSnapshot{} : fixture;
}
size_t readEcgSamples(uint32_t &cursor,EcgSample *out,size_t size){
  return history.read(cursor,out,size>64?64:size);
}
DeviceState deviceState{};
uint32_t clockMs=0;
void step(unsigned ms){clockMs+=ms;updateSensors();updateStudyState();updateCommunication();}
void version(){
 http.args["boot"]=String(bootId);
 http.args["rev"]=String(studyState.rev);
}
int main(int argc,char** argv){
 if(argc==2 && std::string(argv[1])=="--guard"){
   // Test-only state stream. Exercise the production touch actions and web handlers.
   initCommunication();
   auto emit=[](){sendState();std::cout<<http.response<<std::endl;};
   auto web=[](const char* action){
     http.args.clear();version();http.args["cmd"]=action;
     http.handlers.at("/control")();assert(http.status==200);
   };
   emit();studyPrimaryAction();step(1000);emit();
   web("pause");emit();studyPrimaryAction();step(1000);emit();
   step(18000);emit();web("later");emit();
   studyToggleRest();emit();step(10000);emit();
   web("end");emit();studyPrimaryAction();emit();
   return 0;
 }
 initSensors();WiFi.available=false;initCommunication();
 studyPrimaryAction();step(4999);assert(!ready&&WiFi.attempts==1);
 WiFi.available=true;step(1);assert(ready&&WiFi.attempts==2&&studyState.studyElapsedSec==5);
 studyReset();step(10);
 auto req=[](const char* path,const char* cmd,int status=200){
   http.args.clear();version();if(cmd)http.args["cmd"]=cmd;
   http.handlers.at(path)();assert(http.status==status);
 };
 req("/state",nullptr);assert(studyMode()==0);
 std::cout<<http.response<<std::endl;
 fixture.ppgValid=fixture.pulseValid=fixture.ppgOnline=true;
 fixture.pulseRate=73; fixture.spo2=96; // spo2Valid intentionally false
 req("/state",nullptr);std::cout<<http.response<<std::endl;
 http.args["task"]="Math \"Q\"";http.args["memo"]="Step 8";
 http.handlers.at("/settings")();assert(http.status==200);
 req("/control","start");step(1200);assert(studyState.studyElapsedSec==1);
 req("/control","start",400);
 studyPrimaryAction();step(5000);assert(studyMode()==2 && studyState.studyElapsedSec==1);
 req("/control","resume");step(18800);assert(studyMode()==3);
 req("/control","later");assert(studyState.ignoredCount==1 && studyMode()==1);
 step(8000);assert(studyMode()==3);
 req("/control","rest");step(5000);assert(studyMode()==4&&studyState.restRemainingSec==5);
 step(5000);assert(studyMode()==1&&studyState.completedRests==1&&studyState.restElapsedSec==10);
 req("/control","end");req("/report",nullptr);assert(studyMode()==5);
 std::cout<<http.response<<std::endl;
 auto oldSession=studySession();
 req("/control","reset");assert(studyMode()==0&&oldSession!=studySession());
 http.args.clear();http.args["cmd"]="start";http.handlers.at("/control")();assert(http.status==409);
 version();http.args["session"]=String(oldSession);http.handlers.at("/control")();
 assert(http.status==409&&studyMode()==0);
 http.args["session"]=String(studySession());http.args["cmd"]="save";http.handlers.at("/control")();assert(http.status==200);
 req("/control","long");req("/control","start");step(21000);assert(studyMode()==1);
 for(int i=0;i<600;i++)step(5);
 req("/ecg",nullptr);auto batch=http.response;req("/ecg",nullptr);assert(http.response==batch);
 std::cout<<batch<<std::endl;
 history=focuslink::EcgHistory<512>{};
 unsigned cursor=0;
 for(unsigned k=0;k<20;k++){
   const unsigned n=k%2 ? 187:188;
   for(unsigned i=0;i<n;i++)step(4);
   http.args.clear();http.args["after"]=String(cursor);
   http.handlers.at("/ecg")();assert(http.status==200);
   std::cout<<http.response<<std::endl;cursor+=n;
 }
 http.args.clear();http.args["after"]="4294967296";
 http.handlers.at("/ecg")();assert(http.status==400);
 clockMs+=6000;req("/state",nullptr);std::cout<<http.response<<std::endl;
 http.args.clear();version();http.args["rev"]="99999";http.args["cmd"]="pause";http.handlers.at("/control")();assert(http.status==409);
 clockMs=UINT32_MAX-1000;studyBegin();studyPrimaryAction();step(2500);assert(studyState.studyElapsedSec==2);
 std::cerr<<"PASS: timer, pause, rest, snooze, settings, report, waveform, conflicts, millis wrap\n";
}