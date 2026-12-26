#include <Arduino.h>
#include <string.h>
#include "StudyManager.h"

StudyState studyState;
static bool initialized=false;
static uint32_t sessionNumber=0;
uint32_t studySession(){return sessionNumber;}
static uint32_t lastMs=0, fraction=0, restFraction=0, snoozeMs=0;
static void change(const char *source){
  ++studyState.rev;
  studyState.origin=source;
}
uint8_t studyMode(){
  auto &s=studyState;
  if(s.phase==STUDY_IDLE)return s.ended?5:0;
  if(s.phase==STUDY_REST)return 4;
  if(!s.running)return 2;
  return s.level==LEVEL_GREEN?1:3;
}
void studyBegin(){
  ++sessionNumber;
  auto &s=studyState;
  uint32_t rev=s.rev;
  s=StudyState{};
  s.rev=rev;s.origin="boot";
  s.focusTargetSec=FOCUSLINK_DEMO_MODE?20:2700;
  s.restTargetSec=FOCUSLINK_DEMO_MODE?10:600;
  s.totalTargetSec=FOCUSLINK_DEMO_MODE?60:7200;
  strcpy(s.taskName,"Math Review");
  lastMs=millis();fraction=restFraction=snoozeMs=0;initialized=true;
}
void studyReset(){studyBegin();change("band");}
void studySetTargets(uint32_t focus,uint32_t rest,uint32_t total){
  if(!initialized)studyBegin();
  auto &s=studyState;
  s.focusTargetSec=focus<5?5:focus;
  s.restTargetSec=rest<4?4:rest;
  s.totalTargetSec=total<s.focusTargetSec?s.focusTargetSec:total;
}
void studySetTaskName(const char *name){
  if(!initialized)studyBegin();
  if(name && strlen(name)<sizeof(studyState.taskName))strcpy(studyState.taskName,name);
}
static void returnFromRest(){
  auto &s=studyState;s.phase=STUDY_FOCUS;s.running=true;s.currentFocusSec=0;
  s.restRemainingSec=0;s.level=LEVEL_GREEN;restFraction=0;
}
void updateStudyState(){
  if(!initialized)studyBegin();
  auto &s=studyState;
  const uint32_t now=millis();
  uint32_t dt=now-lastMs;lastMs=now;
  if(s.phase==STUDY_REST){
    uint32_t left=s.restRemainingSec*1000UL-restFraction;
    uint32_t part=dt<left?dt:left;
    restFraction+=part;dt-=part;
    s.restElapsedSec+=restFraction/1000;
    s.restRemainingSec-=restFraction/1000;restFraction%=1000;
    if(s.restRemainingSec==0){++s.completedRests;returnFromRest();change("timer");}
  }
  if(s.phase!=STUDY_FOCUS||!s.running)return;
  fraction+=dt;
  s.studyElapsedSec+=fraction/1000;s.currentFocusSec+=fraction/1000;fraction%=1000;
  if(s.currentFocusSec>s.longestFocusSec)s.longestFocusSec=s.currentFocusSec;
  snoozeMs=dt>=snoozeMs?0:snoozeMs-dt;
  s.snoozeRemainingSec=(snoozeMs+999)/1000;
  ReminderLevel level=(s.currentFocusSec<s.focusTargetSec||snoozeMs)?LEVEL_GREEN:
      (s.ignoredCount>=2?LEVEL_RED:LEVEL_YELLOW);
  if(level!=s.level){s.level=level;change("timer");}
}
void studyToggleRest(){
  updateStudyState();auto &s=studyState;
  if(s.phase==STUDY_IDLE)return;
  if(s.phase==STUDY_REST)returnFromRest();
  else{
    s.phase=STUDY_REST;s.running=false;s.currentFocusSec=0;
    s.restRemainingSec=s.restTargetSec;s.level=LEVEL_GREEN;
    restFraction=snoozeMs=s.snoozeRemainingSec=0;
  }
  change("band");
}
void studyPrimaryAction(){
  updateStudyState();auto &s=studyState;
  if(s.phase==STUDY_REST)returnFromRest();
  else if(s.phase==STUDY_IDLE){
    if(s.ended)studyBegin();
    s.phase=STUDY_FOCUS;s.running=true;
  }else s.running=!s.running;
  change("band");
}
void studySnooze(){
  updateStudyState();auto &s=studyState;
  if(studyMode()!=3)return;
  ++s.ignoredCount;s.level=LEVEL_GREEN;
  s.snoozeRemainingSec=s.focusTargetSec<=60?8:300;
  snoozeMs=s.snoozeRemainingSec*1000UL;change("band");
}
void studyEndSession(){
  updateStudyState();auto &s=studyState;
  if(s.phase==STUDY_IDLE)return;
  s.ended=true;s.phase=STUDY_IDLE;s.running=false;s.level=LEVEL_GREEN;
  snoozeMs=s.snoozeRemainingSec=s.restRemainingSec=0;s.currentFocusSec=0;
  change("band");
}
bool studyWebCommand(const char *cmd,const char *task,const char *memo){
  updateStudyState();auto &s=studyState;
  const uint8_t m=studyMode();const uint32_t before=s.rev;
  if(!cmd||(task&&strlen(task)>=sizeof(s.taskName))||(memo&&strlen(memo)>=sizeof(s.memo)))return false;
  if(!strcmp(cmd,"reset")){studyReset();task=memo=nullptr;}
  else if(!strcmp(cmd,"save")&&m!=5){}
  else if(!strcmp(cmd,"short")&&m==0)studySetTargets(20,10,60);
  else if(!strcmp(cmd,"long")&&m==0)studySetTargets(2700,600,7200);
  else if((!strcmp(cmd,"start")&&(m==0||m==2||m==4))||(!strcmp(cmd,"resume")&&(m==2||m==4)))studyPrimaryAction();
  else if(!strcmp(cmd,"pause")&&(m==1||m==3))studyPrimaryAction();
  else if(!strcmp(cmd,"rest")&&(m==1||m==2||m==3))studyToggleRest();
  else if(!strcmp(cmd,"later")&&m==3)studySnooze();
  else if(!strcmp(cmd,"end")&&m>0&&m<5)studyEndSession();
  else return false;
  if(task)studySetTaskName(task);
  if(memo)strcpy(s.memo,memo);
  if(s.rev==before)++s.rev;
  s.origin="web";
  return true;
}