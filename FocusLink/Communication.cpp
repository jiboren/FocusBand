#include <Arduino.h>
#include <math.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_system.h>
#include "Communication.h"
#include "WebPage.h"
#include "StudyManager.h"
#if FOCUSLINK_USE_A
#include "Sensors.h"
#if __has_include("BoardConfig.h")
#include "BoardConfig.h"
#endif
#else
#include "C_EcgHistory.h"
#endif

static WebServer http(80);
static bool ready=false;
static uint32_t bootId=0, lastSeq=0, sampleTime=0;
static bool hasSample=false;
#if !FOCUSLINK_USE_A
static focuslink::EcgHistory<512> history;
#endif
static String quoted(const char *s){
  String out="\"";
  for(;*s;++s){
    if(*s=='"'||*s=='\\')out+='\\';
    out+=((uint8_t)*s<32?' ':*s);
  }
  out+='"';return out;
}
static void sendJson(const String &body){
  http.sendHeader("Cache-Control","no-store");
  http.send(200,"application/json; charset=utf-8",body);
}
static void sendState(){
  updateStudyState();
  const StudyState &s=studyState;
#if FOCUSLINK_USE_A
  SensorSnapshot d=getSensorSnapshot();
  const uint32_t now=millis();
  if(now-d.timestampMs>5000)d=SensorSnapshot{};
  if(now-d.ecgMs>5000)d.ecgValid=d.heartRateValid=d.hrvValid=false;
  if(now-d.ppgMs>5000)d.ppgValid=d.pulseValid=d.spo2Valid=false;
  if(now-d.environmentMs>5000)d.environmentValid=false;
#else
  const uint32_t now=millis();
  SensorSnapshot d;
  if(hasSample && now-sampleTime<=5000){
    d.timestampMs=sampleTime;d.heartRate=sensorData.heartRate;d.spo2=sensorData.spo2;
    d.ecg=sensorData.ecg;d.hrv=sensorData.hrv;d.environment=sensorData.environment;
    d.moving=sensorData.moving;d.motionValid=sensorData.motionValid;
    d.ecgValid=sensorData.ecgValid;d.heartRateValid=sensorData.ecgValid;
    d.ppgValid=sensorData.ppgValid;d.spo2Valid=sensorData.ppgValid;
    d.hrvValid=sensorData.hrvValid;d.environmentValid=sensorData.environmentValid;
  }
#endif
  String j;
  if(!j.reserve(2450)){http.send(503,"text/plain","busy");return;}
  j="{\"mode\":";j+=String((int)studyMode());
  auto put=[&](const char *k,const String &v){j+=",\"";j+=k;j+="\":";j+=v;};
  put("boot",String(bootId));put("ms",String(s.studyElapsedSec*1000UL));put("restMs",String(s.restElapsedSec*1000UL));
  put("since",String(s.currentFocusSec*1000UL));put("goal",String(s.focusTargetSec*1000UL));put("rev",String(s.rev));
  put("rests",String(s.completedRests));put("skips",String(s.ignoredCount));put("from",quoted(s.origin));
  put("task",quoted(s.taskName));put("memo",quoted(s.memo));put("timestampMs",String(d.timestampMs));
  put("demo",FOCUSLINK_USE_A?"false":"true");
#if FOCUSLINK_USE_A
#ifdef FOCUSLINK_ENABLE_ECG
  put("ecgEnabled",FOCUSLINK_ENABLE_ECG?"true":"false");
#endif
#ifdef FOCUSLINK_ENABLE_ENV
  put("environmentEnabled",FOCUSLINK_ENABLE_ENV?"true":"false");
#endif
  put("ppgOnline",d.ppgOnline?"true":"false");
  put("fingerPresent",d.fingerPresent?"true":"false");
  put("ppgSamples",String(d.ppgSamples));
  put("ppgErrors",String(d.ppgErrors));
  put("adcOk",d.adcOk?"true":"false");
  put("leadsOff",d.adcOk?(d.leadsOff?"true":"false"):"null");
  put("ecgSamples",String(d.ecgSamples));
  put("adcErrors",String(d.adcErrors));
  put("missedSamples",String(d.missedSamples));
  put("maxIntervalMs",String(d.maxIntervalMs));
  put("rrMs",d.ecgValid && d.rrMs?String(d.rrMs):String("null"));
  put("environmentAlert",d.environmentValid?(d.environmentAlert?"true":"false"):"null");
#endif
  put("restRemainingSec",String(s.restRemainingSec));put("snoozeRemainingSec",String(s.snoozeRemainingSec));
  put("restTargetSec",String(s.restTargetSec));put("totalTargetSec",String(s.totalTargetSec));
  put("longestFocusSec",String(s.longestFocusSec));put("level",String((int)s.level));
  put("batteryPercent",deviceState.batteryVolts>0?String(deviceState.batteryPercent):String("null"));
  auto metric=[&](const char *k,float v,const char *flag,bool ok){
    ok=ok&&isfinite(v);put(k,ok?String(v,1):String("null"));put(flag,ok?"true":"false");
  };
  metric("heartRate",d.heartRate,"heartRateValid",d.heartRateValid);
  put("ppgValid",d.ppgValid?"true":"false");
  metric("pulseRate",d.pulseRate,"pulseValid",d.pulseValid && d.ppgValid && d.pulseRate>0);
  metric("spo2",d.spo2,"spo2Valid",d.spo2Valid && d.spo2>0 && d.spo2<=100);
  metric("hrv",d.hrv,"hrvValid",d.hrvValid);
  metric("ecg",d.ecg,"ecgValid",d.ecgValid);
  metric("environment",d.environment,"environmentValid",d.environmentValid);
  put("moving",!d.motionValid?"null":d.moving?"true":"false");
  put("motionValid",d.motionValid?"true":"false");
  j+='}';sendJson(j);
}
static bool setting(const char *key,uint32_t &out,uint32_t lo){
  if(!http.hasArg(key))return true;
  String str=http.arg(key); if(!str.length()||str.length()>5)return false;
  uint32_t n=0;
  for(size_t i=0;i<str.length();i++){if(str[i]<'0'||str[i]>'9')return false;n=n*10+str[i]-'0';}
  if(n<lo||n>86400)return false;
  out=n;return true;
}
static void control(bool settings){
  updateStudyState();
  const StudyState &s=studyState;
  String cmd=settings?String("save"):http.arg("cmd"),task=http.arg("task"),memo=http.arg("memo");
  if(task.length()>=sizeof(s.taskName)||memo.length()>=sizeof(s.memo)){
    http.send(400,"text/plain","text too long");return;
  }
  if((http.arg("rev")!=String(s.rev))||
     (http.arg("boot")!=String(bootId))){
    http.send(409,"text/plain","stale state");return;
  }
  bool configure=settings&&(http.hasArg("focusSec")||http.hasArg("restSec")||http.hasArg("totalSec"));
  uint32_t focus=s.focusTargetSec,rest=s.restTargetSec,total=s.totalTargetSec;
  if(configure && (studyMode()!=0||!setting("focusSec",focus,5)||!setting("restSec",rest,4)||
     !setting("totalSec",total,5)||total<focus)){http.send(400,"text/plain","invalid settings");return;}
  if(!studyWebCommand(cmd.c_str(),http.hasArg("task")?task.c_str():nullptr,http.hasArg("memo")?memo.c_str():nullptr)){
    http.send(400,"text/plain","invalid transition");return;
  }
  if(configure)studySetTargets(focus,rest,total);
  Serial.printf("web: %s\\n",cmd.c_str());sendState();
}
static void sendEcg(){
  String arg=http.arg("after");
  uint64_t a=0;
  for(size_t i=0;i<arg.length();++i){
    if(arg[i]<'0'||arg[i]>'9'||(a=a*10+(arg[i]-'0'))>UINT32_MAX){
      http.send(400,"text/plain","bad cursor");return;
    }
  }
  uint32_t after=(uint32_t)a;
  static EcgSample batch[256];
  #if FOCUSLINK_USE_A
  // At 250 Hz, the web UI consumes about 188 samples every 750 ms.
  // Each lock is limited to 64 samples. Never spin waiting for future samples.
  size_t n=0;
  for (unsigned page=0; page<4; ++page) {
    const size_t copied=readEcgSamples(after,batch+n,64);
    n+=copied;
    if(copied<64)break;
  }
#else
  size_t n=history.read(after,batch,256);
#endif
  bool lost=n && batch[0].gap,sim=!FOCUSLINK_USE_A;
  const uint32_t now=millis();
  String j;
  if(!j.reserve(96+42*n)){http.send(503,"text/plain","busy");return;}
  j="{\"samples\":[";
  for(size_t i=0;i<n;++i){
    const auto &p=batch[i];
    if(i)j+=',';
    j+='[';j+=String(p.sequence);j+=',';j+=String(p.timestampMs);j+=',';
    if(p.valid && now-p.timestampMs<=2000)j+=String(p.raw);else j+="null";
    j+=(p.gap?",1]":",0]");
  }
  j+="],\"after\":";j+=String(after);j+=",\"lost\":";j+=(lost?"true":"false");
  j+=",\"demo\":";j+=(sim?"true":"false");j+='}';sendJson(j);
}
static bool startServer(){
  if(ready)return true;
  if(!WiFi.mode(WIFI_AP))return false;
  char key[17];
  bootId=esp_random();
  snprintf(key,sizeof(key),"%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random());
  if(!WiFi.softAP("FocusLink-Study",key))return false;
  http.on("/",HTTP_GET,[](){
    http.sendHeader("Cache-Control","no-store");
    http.send_P(200,"text/html; charset=utf-8",FOCUS_PAGE);
  });
  http.on("/state",HTTP_GET,sendState);
  http.on("/control",HTTP_POST,[](){control(false);});
  http.on("/settings",HTTP_POST,[](){control(true);});
  http.on("/report",HTTP_GET,sendState);
  http.on("/ecg",HTTP_GET,sendEcg);
  http.begin();ready=true;
  Serial.printf("AP FocusLink-Study | password %s\n",key);
  Serial.print("FocusLink IP: ");Serial.println(WiFi.softAPIP());
  return true;
}
void initCommunication(){
  studyBegin();
  if(!startServer())Serial.println("FocusLink AP failed");
}
void updateCommunication(){
  updateStudyState();
#if !FOCUSLINK_USE_A
  if(lastSeq!=sensorData.sampleSeq){
    uint32_t now=millis();
    bool gap=hasSample && (sensorData.sampleSeq-lastSeq!=1 || now-sampleTime>10);
    history.append({0,now,(uint16_t)sensorData.ecg,0,sensorData.ecgValid,gap});
    sampleTime=now;lastSeq=sensorData.sampleSeq;hasSample=true;
  }
#endif
  if(ready)http.handleClient();
}
