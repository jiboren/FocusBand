#ifndef FOCUSLINK_WEBPAGE_H
#define FOCUSLINK_WEBPAGE_H

#include <Arduino.h>

// Generated from web/index.html by tools/embed_webpage.py. Do not edit here.
static const char FOCUSLINK_WEB_PAGE[] PROGMEM = R"FOCUSLINKHTML(
<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>FocusLink · 智学环</title>
<style>
:root{
  --bg:#f3f1e9; --panel:#fffdf8; --ink:#152722; --muted:#66766f;
  --line:#dde4df; --green:#0e7a63; --green2:#0b5f4e; --mint:#dff5ea;
  --yellow:#b7791f; --yellow-bg:#fff3d6; --red:#b42318; --red-bg:#ffe4e0;
  --blue:#0b6e99; --blue-bg:#e2f3fb; --shadow:0 16px 40px rgba(21,39,34,.08);
}
*{box-sizing:border-box}
html{scroll-behavior:smooth}
body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.65 "Microsoft YaHei","PingFang SC",system-ui,sans-serif}
button,input,textarea{font:inherit;color:inherit}
button{border:0;border-radius:10px;padding:10px 14px;font-weight:700;cursor:pointer;background:#e7eeea;transition:.15s}
button:hover{filter:brightness(.96)}
button:disabled{opacity:.45;cursor:not-allowed}
button.primary{background:var(--green);color:#fff}
button.danger{background:var(--red-bg);color:var(--red)}
button.ghost{background:transparent;border:1px solid var(--line)}
button.small{padding:6px 10px;font-size:13px}
.cap{font:700 11px/1.2 Arial,sans-serif;letter-spacing:.16em;text-transform:uppercase;color:var(--green)}
header{max-width:1180px;margin:auto;padding:22px 22px 0;display:flex;align-items:center;justify-content:space-between;gap:14px;flex-wrap:wrap}
.brand{display:flex;align-items:center;gap:11px;font:700 22px/1 Arial,sans-serif;letter-spacing:-.03em}
.brand svg{width:38px;height:38px;flex:none}
.sub{font:500 12px/1.4 "Microsoft YaHei",sans-serif;color:var(--muted);letter-spacing:0;margin-top:4px}
.conn{display:flex;align-items:center;gap:8px;font-size:13px;color:var(--muted);flex-wrap:wrap;justify-content:flex-end}
.dot{width:9px;height:9px;border-radius:50%;background:#9aa7a1;display:inline-block}
.dot.on{background:#17a673;box-shadow:0 0 0 4px #d5f4e6}
.dot.off{background:#c05a4f}
.badge{border:1px solid var(--line);border-radius:999px;padding:3px 10px;font-size:12px;background:#fffaf0}
main{max-width:1180px;margin:18px auto 40px;padding:0 22px}
section{margin:18px 0}
.card{background:var(--panel);border:1px solid var(--line);border-radius:22px;padding:22px;box-shadow:var(--shadow)}
.card h2{font-size:18px;margin:0 0 4px}
.card .hint{font-size:13px;color:var(--muted);margin:4px 0 0}
.grid2{display:grid;grid-template-columns:1.06fr .94fr;gap:18px}
.hero{display:grid;grid-template-columns:.98fr 1.02fr;gap:18px}
.hero .card{min-height:100%}
.row{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}
.tag{display:inline-flex;align-items:center;gap:6px;border-radius:999px;padding:4px 11px;font-size:12px;font-weight:700;background:var(--mint);color:var(--green);border:1px solid #c4ecda}
.tag.yellow{background:var(--yellow-bg);color:var(--yellow);border-color:#f1d79a}
.tag.red{background:var(--red-bg);color:var(--red);border-color:#f5c2bb}
.tag.blue{background:var(--blue-bg);color:var(--blue);border-color:#b9e0f0}
.tag.gray{background:#eef1ee;color:var(--muted);border-color:var(--line)}
.timer{font:700 68px/1 Arial,sans-serif;letter-spacing:-.04em;margin:16px 0 4px;font-variant-numeric:tabular-nums}
.timer.yellow{color:var(--yellow)}
.timer.red{color:var(--red)}
.timer.blue{color:var(--blue)}
.timer.gray{color:var(--muted)}
.progress{height:10px;border-radius:999px;background:#e7eee9;overflow:hidden;margin:10px 0 16px}
.progress i{display:block;height:100%;width:0;border-radius:999px;background:var(--green);transition:width .25s}
.progress.yellow i{background:var(--yellow)}
.progress.red i{background:var(--red)}
.progress.blue i{background:var(--blue)}
label{display:block;font-size:13px;font-weight:700;color:#344a43;margin-top:12px}
input,textarea{width:100%;border:1px solid var(--line);border-radius:10px;background:#f9fbf9;padding:10px 12px;margin-top:5px;font-weight:400;outline:none}
input:focus,textarea:focus{border-color:#9fc7b8;box-shadow:0 0 0 3px #e3f3ec}
textarea{min-height:68px;resize:vertical}
.grid3{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
.buttons{display:flex;gap:8px;flex-wrap:wrap;margin-top:16px}
.buttons button{flex:1 1 120px}
.vitals{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:12px}
.vital{background:#f6faf7;border:1px solid #e2ebe5;border-radius:14px;padding:13px 14px}
.vital small{display:block;font-size:12px;color:var(--muted);margin-bottom:2px}
.vital strong{font:700 30px/1.15 Arial,sans-serif;letter-spacing:-.02em}
.vital span{font-size:12px;color:var(--muted);margin-left:3px}
.badges{display:flex;gap:6px;flex-wrap:wrap;margin-top:12px}
.badges span{font-size:11px;border-radius:999px;padding:3px 8px;border:1px solid var(--line);color:var(--muted);background:#fafcfb}
.badges span.bad{color:var(--red);background:var(--red-bg);border-color:#f3c5bf}
canvas{display:block;width:100%;height:190px;margin-top:10px;background:#f7faf8;border:1px solid #e3ebe6;border-radius:12px}
#reportHrCanvas{height:140px}
#ecgNote{margin-top:6px;display:block}
.alert-list{list-style:none;padding:0;margin:10px 0 0;display:grid;gap:7px}
.alert-list li{padding:10px 12px;border-radius:11px;background:#f5faf7;border:1px solid #e1ebe5;font-size:13px}
.alert-list li.warn{background:var(--yellow-bg);border-color:#f0d99f;color:#7c5510}
.alert-list li.danger{background:var(--red-bg);border-color:#f1c1bb;color:#8f1d15}
.alert-list li.ok{color:var(--green)}
.alert-list li.info{background:var(--blue-bg);border-color:#b9e0f0;color:#155a75}
.thresholds{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:12px}
.thresholds label{font-size:11px;margin-top:0}
.thresholds input{padding:7px 8px;margin-top:3px}
.breath-wrap{display:flex;gap:18px;align-items:center;margin-top:14px;flex-wrap:wrap}
.breath{width:150px;height:150px;border-radius:50%;border:1px solid #cde7dc;display:grid;place-items:center;flex:none;background:radial-gradient(circle,#e9fbf3 0 38%,#f6fbf8 39% 100%)}
.breath i{display:block;width:78px;height:78px;border-radius:50%;background:linear-gradient(135deg,#0b6e5a,#52c9a1);box-shadow:0 8px 22px rgba(14,122,99,.28);animation:breathe 8s ease-in-out infinite}
@keyframes breathe{0%,100%{transform:scale(.62);opacity:.72}50%{transform:scale(1);opacity:1}}
.breath-label{text-align:center;font-size:12px;color:var(--muted);margin-top:7px}
.rest-info small{display:block;color:var(--muted);font-size:12px}
.rest-info strong{font:700 34px/1.2 Arial,sans-serif}
.rest-meta{display:flex;gap:18px;flex-wrap:wrap;font-size:13px;color:var(--muted);margin-top:8px}
.rest-meta b{color:var(--ink)}
.stats{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin-top:14px}
.stat{background:#f7faf8;border:1px solid #e2ebe5;border-radius:14px;padding:12px}
.stat small{display:block;font-size:11px;color:var(--muted)}
.stat strong{font:700 24px/1.2 Arial,sans-serif}
.suggest{margin-top:14px;padding:12px 14px;border-radius:12px;background:var(--mint);color:#0b5f4e;font-size:13px}
.suggest ul{margin:4px 0 0;padding-left:18px}
.history{margin-top:14px;display:grid;gap:8px}
.history details{border:1px solid var(--line);border-radius:11px;padding:9px 12px;background:#fbfdfb;font-size:13px}
.history summary{cursor:pointer;font-weight:700}
.history .mini{display:flex;gap:12px;flex-wrap:wrap;color:var(--muted);font-size:12px;margin-top:5px}
.foot{font-size:12px;color:var(--muted);margin-top:24px;text-align:center}
.modal{position:fixed;inset:0;background:rgba(11,31,25,.55);display:grid;place-items:center;z-index:50;padding:20px}
.modal[hidden]{display:none}
.modal-box{max-width:430px;width:100%;background:var(--panel);border-radius:22px;padding:26px;box-shadow:0 30px 80px rgba(0,0,0,.28);text-align:center}
.modal-icon{font-size:40px;line-height:1}
.modal-box h2{margin:8px 0 4px}
.modal-box p{color:var(--muted);margin:0 0 16px}
.modal-actions{display:flex;gap:8px;flex-wrap:wrap;justify-content:center}
.modal-actions button{flex:1 1 120px}
.toast{position:fixed;left:50%;bottom:22px;transform:translateX(-50%);background:#153a30;color:#fff;border-radius:10px;padding:10px 16px;font-size:13px;z-index:60;box-shadow:0 12px 30px rgba(0,0,0,.2)}
.toast[hidden]{display:none}
@media(max-width:900px){.hero,.grid2{grid-template-columns:1fr}.timer{font-size:54px}.stats{grid-template-columns:1fr 1fr}}
@media(max-width:560px){header,main{padding-left:14px;padding-right:14px}.card{padding:17px;border-radius:18px}.grid3,.thresholds{grid-template-columns:1fr}.vitals{grid-template-columns:1fr 1fr}.buttons button{flex-basis:100%}}
</style>
</head>
<body>
<header>
  <div class="brand">
    <svg viewBox="0 0 40 40" aria-hidden="true"><rect width="40" height="40" rx="12" fill="#0e7a63"/><path d="M6 21h7l4-10 6 18 4-8h7" stroke="#d9ffec" stroke-width="3" stroke-linejoin="round" fill="none"/></svg>
    <div>FocusLink<div class="sub">基于多模态生理感知与电脑协同的智能学习管理系统</div></div>
  </div>
  <div class="conn">
    <span class="dot" id="connDot"></span><span id="connText">连接中…</span>
    <span class="badge" id="apInfo">热点 FocusLink</span>
    <span class="badge" id="mockBadge" hidden>演示数据 · 无硬件</span>
  </div>
</header>
<main>
  <section class="hero">
    <div class="card">
      <div class="row"><div><span class="cap">CONTROL</span><h2>学习控制中心</h2></div><span class="tag gray" id="phaseTag">准备开始</span></div>
      <div class="timer" id="timer">00:00</div>
      <div class="hint" id="timerLabel">本轮目标</div>
      <div class="progress" id="progress"><i></i></div>
      <label>学习任务<input id="task" maxlength="30" placeholder="例如：高等数学期末复习"></label>
      <div class="grid3">
        <label>单次专注（分钟）<input id="focusMin" type="number" step="0.1" min="0.1"></label>
        <label>休息（分钟）<input id="restMin" type="number" step="0.1" min="0.1"></label>
        <label>计划总时长（分钟）<input id="totalMin" type="number" step="0.1" min="0.1"></label>
      </div>
      <label>下次从哪里继续<textarea id="memo" maxlength="280" placeholder="离开前写一句，例如第 8 题已换元，回来核对积分上下限。"></textarea></label>
      <div class="buttons">
        <button class="primary" id="btnPrimary">开始学习</button>
        <button id="btnPause">暂停</button>
        <button id="btnRest">开始休息</button>
        <button class="danger" id="btnEnd">结束学习</button>
        <button class="ghost" id="btnApply">应用设置</button>
      </div>
      <div class="hint" id="hint">先把任务和时长填好，再开始一轮学习。</div>
    </div>
    <div class="card">
      <div class="row"><div><span class="cap">LIVE</span><h2>实时生理与环境</h2></div><span class="tag" id="levelTag">正常</span></div>
      <div class="vitals">
        <div class="vital"><small>心率</small><strong id="hr">--</strong><span>BPM</span></div>
        <div class="vital"><small>血氧</small><strong id="spo2">--</strong><span>%</span></div>
        <div class="vital"><small>HRV（RMSSD）</small><strong id="hrv">--</strong><span>ms</span></div>
        <div class="vital"><small>环境光学</small><strong id="env">--</strong><span>相对值</span></div>
      </div>
      <div class="badges" id="validity"></div>
      <div class="hint" style="margin-top:12px" id="deviceLine">电池 -- · 手环独立计时</div>
    </div>
  </section>

  <section class="grid2">
    <div class="card"><div class="row"><div><span class="cap">ECG</span><h2>实时心电波形</h2></div><span class="tag gray" id="ecgTag">等待数据</span></div><canvas id="ecgCanvas"></canvas><small class="hint" id="ecgNote">导联脱落或信号无效时会显示提示。</small></div>
    <div class="card"><div class="row"><div><span class="cap">TREND</span><h2>心率趋势</h2></div><span class="hint" id="hrTrendNote">最近 60 秒</span></div><canvas id="hrCanvas"></canvas></div>
  </section>

  <section class="grid2">
    <div class="card">
      <div class="row"><div><span class="cap">ALERT</span><h2>智能提醒</h2></div><span class="tag gray" id="ignoredTag">忽略 0 次</span></div>
      <ul class="alert-list" id="alertList"></ul>
      <div class="buttons"><button id="btnSnooze">稍后提醒</button><button class="ghost" id="btnApplyThresholds">应用阈值</button></div>
      <div class="thresholds">
        <label>心率上限 BPM<input id="hrMax" type="number" step="1" min="80" max="200"></label>
        <label>HRV 低值 ms<input id="hrvLow" type="number" step="1" min="10" max="100"></label>
        <label>久坐（分钟）<input id="sedentaryMin" type="number" step="1" min="1" max="120"></label>
      </div>
      <div class="hint" style="margin-top:10px">阈值会同步到手环；HRV / 心率 / 久坐判定由手环端 StudyManager 完成并驱动三色提示。腕部低活动不能直接证明起身或行走。</div>
    </div>
    <div class="card">
      <div class="row"><div><span class="cap">REST</span><h2>休息管理</h2></div><span class="tag blue" id="restTag">未在休息</span></div>
      <div class="breath-wrap">
        <div><div class="breath"><i></i></div><div class="breath-label">吸气 · 呼气 · 4 秒 / 4 秒</div></div>
        <div class="rest-info"><small>休息倒计时</small><strong id="restTimer">00:00</strong><div class="rest-meta"><span>休息前心率 <b id="restBefore">--</b></span><span>休息后心率 <b id="restAfter">--</b></span><span>实际休息 <b id="lastRest">--</b></span></div></div>
      </div>
      <div class="hint" style="margin-top:10px">进入休息后手环会切到呼吸页；电脑断开也仍由手环独立计时。</div>
    </div>
  </section>

  <section class="card">
    <div class="row"><div><span class="cap">REPORT</span><h2>学习报告</h2></div><span class="hint" id="reportState">本次报告</span></div>
    <div class="stats">
      <div class="stat"><small>有效计时</small><strong id="rActive">--</strong></div>
      <div class="stat"><small>最长连续专注</small><strong id="rLongest">--</strong></div>
      <div class="stat"><small>完成休息</small><strong id="rRests">--</strong></div>
      <div class="stat"><small>忽略提醒</small><strong id="rIgnored">--</strong></div>
      <div class="stat"><small>平均心率</small><strong id="rHr">--</strong></div>
      <div class="stat"><small>休息前心率</small><strong id="rBefore">--</strong></div>
      <div class="stat"><small>休息后心率</small><strong id="rAfter">--</strong></div>
      <div class="stat"><small>平均 HRV</small><strong id="rHrv">--</strong></div>
    </div>
    <div class="suggest" id="suggest"><ul><li>结束一段学习后，报告会在这里生成。</li></ul></div>
    <canvas id="reportHrCanvas"></canvas>
    <div class="buttons"><button class="primary" id="btnReport">生成本次报告</button><button id="btnSave">保存到历史</button><button class="ghost" id="btnExport">导出当前记录</button></div>
    <div class="history" id="history"></div>
    <div class="hint" style="margin-top:10px">报告是规则统计结果，用于学习管理，不作为医学诊断或真实疲劳判定。</div>
  </section>
  <div class="foot">FocusLink 智学环 · 手环独立计时 · 电脑负责展示、提醒与报告</div>
</main>

<div class="modal" id="modal" hidden>
  <div class="modal-box">
    <div class="modal-icon">☕</div>
    <h2 id="modalTitle">该休息一下了</h2>
    <p id="modalText">手环检测到连续学习时间或提醒次数已达到阈值。</p>
    <div class="modal-actions"><button class="primary" id="modalRest">开始休息</button><button id="modalSnooze">稍后提醒</button><button class="ghost" id="modalClose">关闭</button></div>
  </div>
</div>
<div class="toast" id="toast" hidden></div>

<script>
'use strict';
const $ = id => document.getElementById(id);
const MOCK = new URLSearchParams(location.search).has('mock');
const API = { state:'/state', ecg:'/ecg', report:'/report', control:'/control', settings:'/settings' };
let state = null, report = null, connected = false, ecg = [], hrHistory = [], sessionHr = [], tick = 0;
let lastModalLevel = 0, lastModalAt = 0, lastBeepAt = 0, audio = null;
let hrMax = 120, hrvLow = 30, sedentaryMin = 20;
let sedentaryMs = 0, hrHighMs = 0, hrvLowMs = 0, envBadMs = 0, envBase = null, envBaseAt = 0;
let lastPollAt = performance.now(), settingsLoaded = false, pcSnoozeUntil = 0;
let reportSnapshot = null;
const DPR = Math.max(1, Math.min(2, window.devicePixelRatio || 1));

function clamp(v,a,b){return Math.max(a,Math.min(b,v));}
function fmtSec(sec){sec=Math.max(0,Math.round(sec||0));return String(Math.floor(sec/60)).padStart(2,'0')+':'+String(sec%60).padStart(2,'0');}
function fmtMin(sec){const m=(sec||0)/60;return (Math.round(m*10)/10).toString();}
function num(v,d=1){return (v===null||v===undefined||Number.isNaN(Number(v)))?'--':Number(v).toFixed(d);}
function toast(msg){const el=$('toast');el.textContent=msg;el.hidden=false;clearTimeout(toast._t);toast._t=setTimeout(()=>el.hidden=true,2200);}
function ago(ts){const d=Math.max(0,(performance.now()-ts)/1000);return d<60?Math.round(d)+' 秒前':Math.round(d/60)+' 分钟前';}

/* ---------------- 本地演示模式（没有手环时也能看页面） ---------------- */
const mock = {
  phase:0, running:false, studyElapsedSec:0, currentFocusSec:0, longestFocusSec:0,
  focusTargetSec:20, restRemainingSec:0, restTargetSec:10, totalTargetSec:60,
  level:0, ignoredCount:0, completedRests:0, snoozeRemainingSec:0, taskName:'高数复习 · 定积分',
  alertMask:0, hrMaxBpm:120, hrvLowMs:30, sedentarySec:30,
  lastMs:performance.now(), restBefore:0, restAfter:0, lastRestDuration:0,
  hrSum:0, hrCount:0, hrvSum:0, hrvCount:0, lastSample:0, snoozeEnd:0, restStartedAt:0
};
function mockTick(){
  const now=performance.now(), dt=Math.min(0.5,(now-mock.lastMs)/1000); mock.lastMs=now;
  const t=now/1000;
  if(mock.phase===1 && mock.running){
    mock.studyElapsedSec+=dt; mock.currentFocusSec+=dt;
    if(mock.currentFocusSec>mock.longestFocusSec) mock.longestFocusSec=mock.currentFocusSec;
  }
  if(mock.phase===2){
    mock.restRemainingSec=Math.max(0,mock.restRemainingSec-dt);
    if(mock.restRemainingSec<=0){
      mock.completedRests++; mock.lastRestDuration=mock.restTargetSec;
      mock.phase=1; mock.running=true; mock.currentFocusSec=0; mock.level=0;
    }
  }
  if(mock.snoozeEnd && now>=mock.snoozeEnd){
    mock.snoozeEnd=0; mock.snoozeRemainingSec=0;
    if(mock.phase===1 && mock.currentFocusSec>=mock.focusTargetSec) mock.level=mock.ignoredCount>=2?2:1;
  }
  if(mock.snoozeEnd && now<mock.snoozeEnd) mock.snoozeRemainingSec=Math.ceil((mock.snoozeEnd-now)/1000);
  if(mock.phase===1 && mock.currentFocusSec>=mock.focusTargetSec && !mock.snoozeEnd && mock.level===0) mock.level=mock.ignoredCount>=2?2:1;
  const hr=72+5*Math.sin(t*.15)+2*Math.sin(t*.7);
  if(now-mock.lastSample>=1000){
    mock.lastSample=now;
    mock.hrSum+=hr; mock.hrCount++;
    mock.hrvSum+=(42+8*Math.sin(t*.09)); mock.hrvCount++;
  }
}
function mockSensor(){
  const t=performance.now()/1000;
  return {
    heartRate:72+5*Math.sin(t*.15)+2*Math.sin(t*.7),
    spo2:97+0.8*Math.sin(t*.1),
    hrv:42+8*Math.sin(t*.09)+2*Math.sin(t*.47),
    ecg:2048, environment:1000+150*Math.sin(t*.2)+80*Math.sin(t*.7),
    moving:false, motionValid:true, ecgValid:true, ppgValid:true,
    hrvValid:true, environmentValid:true, sampleSeq:Math.floor(t*200)
  };
}
function mockState(){
  mockTick();
  return {
    sensor:mockSensor(),
    study:{
      phase:mock.phase, running:mock.running,
      studyElapsedSec:Math.floor(mock.studyElapsedSec), currentFocusSec:Math.floor(mock.currentFocusSec),
      longestFocusSec:Math.floor(mock.longestFocusSec), focusTargetSec:Math.round(mock.focusTargetSec),
      restRemainingSec:Math.round(mock.restRemainingSec), restTargetSec:Math.round(mock.restTargetSec),
      totalTargetSec:Math.round(mock.totalTargetSec), level:mock.level, ignoredCount:mock.ignoredCount,
      completedRests:mock.completedRests, snoozeRemainingSec:mock.snoozeRemainingSec, taskName:mock.taskName,
      alertMask:mock.alertMask || 0, hrMaxBpm:mock.hrMaxBpm, hrvLowMs:mock.hrvLowMs, sedentarySec:mock.sedentarySec
    },
    device:{batteryVolts:3.95,batteryPercent:86,charging:false},
    wifi:{ssid:'FocusLink',ip:'192.168.4.1',clients:1}
  };
}
function mockControl(action){
  const now=performance.now();
  if(action==='start'){
    if(mock.phase===0){mock.studyElapsedSec=0;mock.currentFocusSec=0;mock.longestFocusSec=0;mock.ignoredCount=0;mock.completedRests=0;mock.hrSum=0;mock.hrCount=0;mock.hrvSum=0;mock.hrvCount=0;mock.phase=1;mock.running=true;mock.level=0;mock.snoozeEnd=0;mock.snoozeRemainingSec=0;}
    else if(mock.phase===1) mock.running=true;
    else if(mock.phase===2){mock.phase=1;mock.running=true;mock.currentFocusSec=0;mock.level=0;mock.restRemainingSec=0;}
  } else if(action==='pause'){ if(mock.phase===1) mock.running=false; }
  else if(action==='resume'){
    if(mock.phase===1) mock.running=true;
    else if(mock.phase===2){mock.phase=1;mock.running=true;mock.currentFocusSec=0;mock.level=0;mock.restRemainingSec=0;}
    else if(mock.phase===0){mock.studyElapsedSec=0;mock.currentFocusSec=0;mock.longestFocusSec=0;mock.ignoredCount=0;mock.completedRests=0;mock.hrSum=0;mock.hrCount=0;mock.hrvSum=0;mock.hrvCount=0;mock.phase=1;mock.running=true;mock.level=0;mock.snoozeEnd=0;mock.snoozeRemainingSec=0;}
  } else if(action==='rest'){
    if(mock.phase!==2){mock.phase=2;mock.running=false;mock.currentFocusSec=0;mock.restRemainingSec=mock.restTargetSec;mock.level=0;mock.snoozeEnd=0;mock.snoozeRemainingSec=0;mock.restBefore=mockSensor().heartRate;mock.restStartedAt=now;}
    else {mock.phase=1;mock.running=true;mock.currentFocusSec=0;mock.level=0;mock.restRemainingSec=0;mock.lastRestDuration=Math.round((now-mock.restStartedAt)/1000);mock.restAfter=mockSensor().heartRate;}
  } else if(action==='end'){
    if(mock.phase===1 && mock.currentFocusSec>mock.longestFocusSec) mock.longestFocusSec=mock.currentFocusSec;
    mock.phase=0;mock.running=false;mock.currentFocusSec=0;mock.restRemainingSec=0;mock.level=0;mock.snoozeEnd=0;mock.snoozeRemainingSec=0;
  } else if(action==='reset'){
    mock.phase=0;mock.running=false;mock.studyElapsedSec=0;mock.currentFocusSec=0;mock.longestFocusSec=0;mock.ignoredCount=0;mock.completedRests=0;mock.level=0;mock.restRemainingSec=0;mock.snoozeEnd=0;mock.snoozeRemainingSec=0;mock.hrSum=0;mock.hrCount=0;mock.hrvSum=0;mock.hrvCount=0;mock.restBefore=0;mock.restAfter=0;mock.lastRestDuration=0;
  } else if(action==='snooze'){
    if(mock.phase===1 && mock.level>0){mock.ignoredCount++;mock.level=0;mock.snoozeEnd=now+8000;mock.snoozeRemainingSec=8;}
  } else if(action==='end_rest'){
    if(mock.phase===2){mock.phase=1;mock.running=true;mock.currentFocusSec=0;mock.level=0;mock.restRemainingSec=0;mock.lastRestDuration=Math.round((now-mock.restStartedAt)/1000);mock.restAfter=mockSensor().heartRate;}
  }
}
function mockSettings(body){
  if(body.task) mock.taskName=String(body.task).slice(0,30);
  if(body.focusMin>0) mock.focusTargetSec=Math.max(5,Math.round(body.focusMin*60));
  if(body.restMin>0) mock.restTargetSec=Math.max(4,Math.round(body.restMin*60));
  if(body.totalMin>0) mock.totalTargetSec=Math.max(mock.focusTargetSec,Math.round(body.totalMin*60));
  if(body.hrMax>0){ mock.hrMaxBpm=clamp(Number(body.hrMax),80,200); hrMax=mock.hrMaxBpm; }
  if(body.hrvLow>0){ mock.hrvLowMs=clamp(Number(body.hrvLow),10,100); hrvLow=mock.hrvLowMs; }
  if(body.sedentaryMin>0){ mock.sedentarySec=Math.max(10,Math.round(Number(body.sedentaryMin)*60)); sedentaryMin=mock.sedentarySec/60; }
}
function mockEcg(){
  const n=200, out=[], now=performance.now()/1000, hr=72+5*Math.sin(now*.15);
  for(let i=n-1;i>=0;i--){
    const t=now-i*.005, ph=((t*hr/60)%1+1)%1;
    const g=(x,m,s)=>Math.exp(-.5*Math.pow((x-m)/s,2));
    const v=.12*g(ph,.18,.035)-.16*g(ph,.285,.010)+1.0*g(ph,.315,.008)-.25*g(ph,.345,.012)+.22*g(ph,.53,.055);
    out.push(Math.round(2048+v*900+(Math.random()-.5)*16));
  }
  return out;
}
function mockReport(){
  return {
    studyElapsedSec:Math.floor(mock.studyElapsedSec), longestFocusSec:Math.floor(mock.longestFocusSec),
    completedRests:mock.completedRests, ignoredCount:mock.ignoredCount,
    averageHeartRate:mock.hrCount?mock.hrSum/mock.hrCount:0,
    averageHrv:mock.hrvCount?mock.hrvSum/mock.hrvCount:0,
    restBeforeHr:mock.restBefore||0, restAfterHr:mock.restAfter||0,
    lastRestDurationSec:mock.lastRestDuration||0,
    taskName:mock.taskName, focusTargetSec:Math.round(mock.focusTargetSec), totalTargetSec:Math.round(mock.totalTargetSec),
    phase:mock.phase
  };
}

/* ---------------- API ---------------- */
async function apiState(){
  if(MOCK) return mockState();
  const r=await fetch(API.state,{cache:'no-store'}); if(!r.ok) throw new Error('state '+r.status); return r.json();
}
async function apiEcg(){
  if(MOCK) return {samples:mockEcg()};
  const r=await fetch(API.ecg,{cache:'no-store'}); if(!r.ok) throw new Error('ecg '+r.status); const j=await r.json(); return j;
}
async function apiReport(){
  if(MOCK) return mockReport();
  const r=await fetch(API.report,{cache:'no-store'}); if(!r.ok) throw new Error('report '+r.status); return r.json();
}
async function control(action){
  if(MOCK){mockControl(action); return;}
  await fetch(API.control,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action})});
}
async function saveSettings(body){
  if(MOCK){mockSettings(body); return;}
  await fetch(API.settings,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});
}

/* ---------------- 绘图 ---------------- */
function prep(canvas){
  const r=canvas.getBoundingClientRect(); if(r.width<10) return null;
  const w=Math.floor(r.width*DPR), h=Math.floor(r.height*DPR);
  if(canvas.width!==w || canvas.height!==h){canvas.width=w;canvas.height=h;}
  const ctx=canvas.getContext('2d'); ctx.setTransform(DPR,0,0,DPR,0,0);
  ctx.clearRect(0,0,r.width,r.height);
  ctx.strokeStyle='#e1ebe5'; ctx.lineWidth=1;
  for(let i=1;i<4;i++){const y=r.height*i/4;ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(r.width,y);ctx.stroke();}
  return {ctx,w:r.width,h:r.height};
}
function drawLine(canvas,values,color,fill){
  const p=prep(canvas); if(!p||!values||values.length<2) return;
  const {ctx,w,h}=p; const v=values.map(Number).filter(Number.isFinite); if(v.length<2) return;
  let mn=Math.min(...v), mx=Math.max(...v); if(mx-mn<1){mx+=1;mn-=1;} const pad=2;
  ctx.beginPath();
  v.forEach((val,i)=>{const x=pad+(w-2*pad)*i/(v.length-1);const y=h-pad-(h-2*pad)*(val-mn)/(mx-mn);i?ctx.lineTo(x,y):ctx.moveTo(x,y);});
  ctx.strokeStyle=color; ctx.lineWidth=2; ctx.lineJoin='round'; ctx.stroke();
  if(fill){ctx.lineTo(w,h);ctx.lineTo(0,h);ctx.closePath();ctx.globalAlpha=.12;ctx.fillStyle=color;ctx.fill();ctx.globalAlpha=1;}
  ctx.fillStyle='#7d8b85';ctx.font='11px Arial';ctx.fillText(Math.round(mx)+'',6,14);ctx.fillText(Math.round(mn)+'',6,h-6);
}
function drawEcg(){
  const p=prep($('ecgCanvas')); if(!p) return;
  const {ctx,w,h}=p;
  if(!state || !state.sensor || !state.sensor.ecgValid){ctx.fillStyle='#b42318';ctx.font='14px "Microsoft YaHei"';ctx.fillText('导联脱落 / 心电无效',12,30);$('ecgTag').textContent='无效';$('ecgTag').className='tag red';return;}
  if(!ecg.length){ctx.fillStyle='#7d8b85';ctx.fillText('等待心电数据…',12,30);return;}
  const v=ecg.map(Number); const mn=Math.min(...v),mx=Math.max(...v); const range=Math.max(200,mx-mn); const mid=(mx+mn)/2; const scale=(h-22)/range;
  ctx.beginPath();
  v.forEach((val,i)=>{const x=6+(w-12)*i/(v.length-1);const y=h/2-(val-mid)*scale;i?ctx.lineTo(x,y):ctx.moveTo(x,y);});
  ctx.strokeStyle='#0e7a63';ctx.lineWidth=1.8;ctx.lineJoin='round';ctx.stroke();
  $('ecgTag').textContent='实时 · 200 Hz';$('ecgTag').className='tag';
  $('ecgNote').textContent='最近 1 秒窗口；导联脱落时显示提示。';
}
function drawHr(){
  const vals=hrHistory.map(x=>x.v);
  drawLine($('hrCanvas'),vals,'#0e7a63',true);
  $('hrTrendNote').textContent='最近 '+Math.min(60,vals.length)+' 秒';
}
function drawReportHr(){
  drawLine($('reportHrCanvas'),sessionHr.map(x=>x.v),'#0b6e99',true);
}

/* ---------------- 状态更新 ---------------- */
const LEVEL = {0:'正常',1:'该休息',2:'请立即休息'};
const PHASE = {0:'准备开始',1:'专注中',2:'休息中'};
function phaseLabel(u){
  if(u.phase===0) return '准备开始';
  if(u.phase===2) return '休息中';
  if(!u.running) return '已暂停';
  return '专注中';
}
function updateConnection(){
  const dot=$('connDot'), text=$('connText');
  if(MOCK){dot.className='dot on';text.textContent='演示模式 · 本地数据';return;}
  dot.className='dot '+(connected?'on':'off'); text.textContent=connected?'已连接手环':'未连接手环 · 重试中';
}
function setTag(el,text,cls){el.textContent=text;el.className='tag '+(cls||'');}
function updateUI(){
  if(!state) return;
  const s=state.sensor||{}, u=state.study||{}, d=state.device||{}, w=state.wifi||{};
  updateConnection();
  $('mockBadge').hidden=!MOCK;
  $('apInfo').hidden=MOCK;
  $('apInfo').textContent=MOCK?'本地演示':('热点 '+(w.ssid||'FocusLink')+' · '+(w.ip||'192.168.4.1'));

  const ph=phaseLabel(u);
  setTag($('phaseTag'),ph,u.phase===2?'blue':(!u.running&&u.phase===1?'gray':(u.level===2?'red':u.level===1?'yellow':'')));
  const timer=$('timer'), prog=$('progress');
  let sec, label, pct=0, cls='';
  if(u.phase===2){sec=u.restRemainingSec;label='休息剩余';pct=u.restTargetSec?100*Math.max(0,u.restRemainingSec)/u.restTargetSec:0;cls='blue';}
  else if(u.phase===1){const rem=Math.max(0,(u.focusTargetSec||0)-(u.currentFocusSec||0));sec=rem;label=u.running?'本轮剩余':'已暂停';pct=u.focusTargetSec?100*Math.min(1,(u.currentFocusSec||0)/u.focusTargetSec):0;cls=u.level===2?'red':u.level===1?'yellow':(u.running?'':'gray');}
  else {sec=u.focusTargetSec||0;label='本轮目标';pct=0;cls='gray';}
  timer.textContent=fmtSec(sec);timer.className='timer '+cls;prog.className='progress '+cls;prog.querySelector('i').style.width=clamp(pct,0,100)+'%';
  $('timerLabel').textContent=label;
  setTag($('levelTag'),u.phase===2?'休息中':(u.snoozeRemainingSec>0?'已稍后提醒':LEVEL[u.level]||'正常'),u.phase===2?'blue':(u.level===2?'red':u.level===1?'yellow':''));
  $('ignoredTag').textContent='忽略 '+ (u.ignoredCount||0) +' 次' + (u.snoozeRemainingSec>0?' · 稍后 '+u.snoozeRemainingSec+'s':'');

  // 设置回填：避免用户正在输入时被覆盖
  if(!settingsLoaded){
    $('task').value=u.taskName||'';
    $('focusMin').value=fmtMin(u.focusTargetSec||45*60);
    $('restMin').value=fmtMin(u.restTargetSec||10*60);
    $('totalMin').value=fmtMin(u.totalTargetSec||120*60);
    settingsLoaded=true;
  } else {
    const ae=document.activeElement;
    if(ae!==$('task') && u.taskName && $('task').value!==u.taskName) $('task').value=u.taskName;
  }

  // 阈值：真实手环由 StudyManager 计算；页面只回填/展示。演示模式用本地阈值。
  if(!MOCK){
    if(u.hrMaxBpm) hrMax=u.hrMaxBpm;
    if(u.hrvLowMs) hrvLow=u.hrvLowMs;
    if(u.sedentarySec) sedentaryMin=u.sedentarySec/60;
    const ae2=document.activeElement;
    if(ae2!==$('hrMax')) $('hrMax').value=hrMax;
    if(ae2!==$('hrvLow')) $('hrvLow').value=hrvLow;
    if(ae2!==$('sedentaryMin')) $('sedentaryMin').value=Math.round(sedentaryMin*10)/10;
  }

  // 生理数据
  const hrOk=s.ppgValid||s.ecgValid;
  $('hr').textContent=hrOk?Math.round(s.heartRate||0):'--';
  $('spo2').textContent=s.ppgValid?Math.round(s.spo2||0):'--';
  $('hrv').textContent=s.hrvValid?Math.round(s.hrv||0):'--';
  $('env').textContent=s.environmentValid?Math.round(s.environment||0):'--';
  const badges=[['ECG',s.ecgValid],['PPG',s.ppgValid],['HRV',s.hrvValid],['环境',s.environmentValid],['活动',s.motionValid]];
  $('validity').replaceChildren(...badges.map(([n,ok])=>{const el=document.createElement('span');el.textContent=n+' '+(ok?'有效':'无效');if(!ok)el.className='bad';return el;}));
  $('deviceLine').textContent=(d.batteryVolts>1?('电池 '+Math.round(d.batteryPercent||0)+'% · '+num(d.batteryVolts,2)+'V'):'电池 --')+' · '+(s.moving?'检测到活动':'低活动')+' · 手环独立计时';

  // 按钮状态
  const bPrimary=$('btnPrimary'), bPause=$('btnPause'), bRest=$('btnRest'), bEnd=$('btnEnd');
  if(u.phase===0){bPrimary.textContent='开始学习';bPrimary.disabled=false;bPause.disabled=true;bRest.textContent='开始休息';bRest.disabled=false;bEnd.disabled=true;}
  else if(u.phase===2){bPrimary.textContent='结束休息并继续';bPrimary.disabled=false;bPause.disabled=true;bRest.textContent='结束休息';bRest.disabled=false;bEnd.disabled=false;}
  else if(!u.running){bPrimary.textContent='继续学习';bPrimary.disabled=false;bPause.disabled=true;bRest.textContent='开始休息';bRest.disabled=false;bEnd.disabled=false;}
  else {bPrimary.textContent='专注中…';bPrimary.disabled=true;bPause.disabled=false;bRest.textContent='开始休息';bRest.disabled=false;bEnd.disabled=false;}
  const snoozeDisabled=!(u.phase===1 && (u.level>0 || pcSnoozeUntil>performance.now()));
  $('btnSnooze').disabled=!(u.phase===1 && u.level>0);

  // 休息信息
  $('restTag').textContent=u.phase===2?'休息中':'未在休息';
  $('restTimer').textContent=fmtSec(u.phase===2?u.restRemainingSec:0);
  $('restBefore').textContent=report && report.restBeforeHr?Math.round(report.restBeforeHr)+' BPM':'--';
  $('restAfter').textContent=report && report.restAfterHr?Math.round(report.restAfterHr)+' BPM':'--';
  $('lastRest').textContent=report && report.lastRestDurationSec?fmtSec(report.lastRestDurationSec):'--';

  // 报告统计
  if(report) updateReportUI(report);
  updateAlerts();
  drawEcg(); drawHr(); drawReportHr();
}

function updateReportUI(r){
  $('rActive').textContent=fmtSec(r.studyElapsedSec||0);
  $('rLongest').textContent=fmtSec(r.longestFocusSec||0);
  $('rRests').textContent=(r.completedRests||0)+' 次';
  $('rIgnored').textContent=(r.ignoredCount||0)+' 次';
  $('rHr').textContent=r.averageHeartRate?Math.round(r.averageHeartRate)+' BPM':'--';
  $('rBefore').textContent=r.restBeforeHr?Math.round(r.restBeforeHr)+' BPM':'--';
  $('rAfter').textContent=r.restAfterHr?Math.round(r.restAfterHr)+' BPM':'--';
  $('rHrv').textContent=r.averageHrv?Math.round(r.averageHrv)+' ms':'--';
  $('suggest').innerHTML='';
  const ul=document.createElement('ul');
  const advice=[];
  if((r.ignoredCount||0)>0) advice.push('本次有 '+r.ignoredCount+' 次推迟提醒，下一次尽量在第一次提醒时起身。');
  if((r.completedRests||0)>0) advice.push('完成了 '+r.completedRests+' 次休息，保持这个节奏。');
  else if((r.studyElapsedSec||0)>0) advice.push('本次没有完成休息；长时间连续专注会降低效率。');
  if(r.averageHeartRate>90) advice.push('平均心率偏高（'+Math.round(r.averageHeartRate)+' BPM），注意呼吸和节奏。');
  if(r.restBeforeHr && r.restAfterHr && r.restBeforeHr-r.restAfterHr>=5) advice.push('休息后心率下降 '+Math.round(r.restBeforeHr-r.restAfterHr)+' BPM，恢复有效。');
  if((r.longestFocusSec||0)>(r.focusTargetSec||0) && r.focusTargetSec) advice.push('最长连续专注已超过单次目标，下次可以更早休息。');
  if(!advice.length) advice.push('本次数据还不够，继续完成一轮学习后再看建议。');
  advice.forEach(t=>{const li=document.createElement('li');li.textContent=t;ul.appendChild(li);});
  $('suggest').appendChild(ul);
}

/* ---------------- 智能提醒（规则，PC 端计算） ---------------- */
function pushAlert(list,level,text){list.push({level,text});}
function computeAlerts(){
  const out=[]; if(!state) return out;
  const s=state.sensor||{},u=state.study||{};
  if(!s.ecgValid) pushAlert(out,'warn','心电导联脱落或信号无效，心率/HRV 仅供参考。');
  if(!s.ppgValid) pushAlert(out,'warn','未检测到手指，血氧/脉率无效。');
  if(!s.hrvValid) pushAlert(out,'info','HRV 数据不足，暂不参与判断。');
  if(!s.environmentValid) pushAlert(out,'info','环境传感器无效或未校准。');
  if(!s.motionValid) pushAlert(out,'info','活动传感器无效，久坐判断暂停。');
  if(u.phase===2) pushAlert(out,'info','正在休息，手环呼吸页引导中。');
  else if(u.phase===1 && u.running){
    if(u.snoozeRemainingSec>0) pushAlert(out,'info','已推迟提醒，剩余 '+u.snoozeRemainingSec+' 秒。');
    else if(u.level===2) pushAlert(out,'danger','已多次忽略提醒，建议立即休息。');
    else if(u.level===1 && MOCK) pushAlert(out,'warn','已达到单次专注目标，建议休息。');
  }

  if(!MOCK && u.phase===1 && u.running){
    if(u.alertMask & 1) pushAlert(out,'warn','HRV 持续偏低（'+Math.round(s.hrv)+' ms），建议放慢节奏、辅助休息。');
    if(u.alertMask & 2) pushAlert(out,'warn','心率持续高于 '+(u.hrMaxBpm||hrMax)+' BPM，请先静止后复测。');
    if(u.alertMask & 4){
      const sec=u.sedentarySec||0;
      const text=sec>=60?Math.round(sec/60)+' 分钟':sec+' 秒';
      pushAlert(out,'warn','久坐/低活动已超过 '+text+'，建议起身活动。');
    }
    if(u.level===1 && !u.alertMask) pushAlert(out,'warn','已达到单次专注目标，建议休息。');
  }

  // 演示模式没有手环端 StudyManager，用同一套本地规则模拟
  if(MOCK){
    if(u.phase===1 && u.running && s.motionValid && !s.moving){
      const demo=(u.focusTargetSec||0)<=120;
      const th=(demo?30000:sedentaryMin*60000);
      if(sedentaryMs>=th) pushAlert(out,'warn','久坐/低活动已超过 '+(demo?Math.round(th/1000)+' 秒':sedentaryMin+' 分钟')+'，建议起身活动。');
    }
    if(s.ppgValid && s.heartRate && s.heartRate>hrMax && hrHighMs>=10000) pushAlert(out,'warn','心率持续高于 '+hrMax+' BPM，请先静止后复测。');
    if(s.hrvValid && s.hrv>0 && s.hrv<hrvLow && hrvLowMs>=10000) pushAlert(out,'warn','HRV 偏低（'+Math.round(s.hrv)+' ms），建议放慢节奏、辅助休息。');
  }

  if(s.environmentValid && envBadMs>=1000) pushAlert(out,'warn','环境光学信号变化明显，检查通风/遮挡。');
  if(!out.length) pushAlert(out,'ok','当前没有异常，保持节奏。');
  return out;
}
function updateAlerts(){
  if(!state) return;
  const u=state.study||{};
  const list=computeAlerts();
  const ul=$('alertList'); ul.replaceChildren(...list.map(a=>{const li=document.createElement('li');li.className=a.level;li.textContent=a.text;return li;}));
  const now=performance.now();
  if(u.phase===1 && u.running && u.level>0){
    if(u.level!==lastModalLevel || now-lastModalAt>90000){
      lastModalLevel=u.level;lastModalAt=now;
      $('modalTitle').textContent=u.level>=2?'请立即休息':'该休息一下了';
      $('modalText').textContent=u.level>=2?'您已连续多次推迟提醒。建议现在起身活动，让手环进入呼吸引导。':'连续学习已达到单次专注目标，建议休息 10 分钟并在手环上做呼吸引导。';
      $('modal').hidden=false; beep(u.level>=2?2:1);
    }
  } else if(u.level===0){ lastModalLevel=0; }
}
function beep(times=1){
  try{
    if(!audio) audio=new (window.AudioContext||window.webkitAudioContext)();
    if(audio.state==='suspended') audio.resume();
    for(let i=0;i<times;i++){
      const o=audio.createOscillator(),g=audio.createGain();
      o.type='sine';o.frequency.value=i?880:660;g.gain.value=.0001;
      o.connect(g);g.connect(audio.destination);
      const t=audio.currentTime+i*.28;
      g.gain.exponentialRampToValueAtTime(.12,t+.02);
      g.gain.exponentialRampToValueAtTime(.0001,t+.22);
      o.start(t);o.stop(t+.24);
    }
  }catch(e){}
}

/* ---------------- 控制 ---------------- */
async function applySettings(silent){
  const body={task:$('task').value.trim(),focusMin:Number($('focusMin').value),restMin:Number($('restMin').value),totalMin:Number($('totalMin').value),
    hrMax:clamp(Number($('hrMax').value)||120,80,200),hrvLow:clamp(Number($('hrvLow').value)||30,10,100),
    sedentaryMin:clamp(Number($('sedentaryMin').value)||20,1,120)};
  if(!body.task){toast('请填入学习任务');return false;}
  if(!(body.focusMin>0&&body.restMin>0&&body.totalMin>0)){toast('时长必须大于 0');return false;}
  try{await saveSettings(body); if(MOCK){hrMax=body.hrMax;hrvLow=body.hrvLow;sedentaryMin=body.sedentaryMin;} if(!silent)toast('设置已同步到手环'); return true;}catch(e){toast(MOCK?'设置已保存（演示）':'设置同步失败：'+e.message);return false;}
}
async function refreshNow(){
  try{ const st=await apiState(); state=st; connected=true; tick++; applySample(); updateUI(); }
  catch(e){ connected=false; updateConnection(); }
}
function applySample(){
  if(!state) return;
  const s=state.sensor||{};
  if((s.ppgValid||s.ecgValid)&&s.heartRate>0){
    const now=Date.now(), last=hrHistory[hrHistory.length-1];
    if(!last||now-last.t>=900){hrHistory.push({t:now,v:s.heartRate});if(hrHistory.length>61)hrHistory.shift();sessionHr.push({t:now,v:s.heartRate});if(sessionHr.length>1000)sessionHr.shift();}
  }
  updateSmartTimers();
}
function updateSmartTimers(){
  if(!state) return;
  const s=state.sensor||{},u=state.study||{},now=performance.now(),dt=Math.min(1,(now-lastPollAt)/1000); lastPollAt=now;
  if(MOCK){
    if(u.phase===1 && u.running && s.motionValid && !s.moving) sedentaryMs+=dt*1000; else if(!s.motionValid || u.phase!==1) sedentaryMs=0;
    if(s.ppgValid && s.heartRate>hrMax) hrHighMs+=dt*1000; else hrHighMs=0;
    if(s.hrvValid && s.hrv>0 && s.hrv<hrvLow) hrvLowMs+=dt*1000; else hrvLowMs=0;
  } else {
    sedentaryMs=0; hrHighMs=0; hrvLowMs=0;
  }
  if(s.environmentValid){
    if(envBase===null||now-envBaseAt>600000){envBase=s.environment;envBaseAt=now;envBadMs=0;}
    const dev=Math.abs(s.environment-envBase)/Math.max(1,Math.abs(envBase));
    if(dev>.25) envBadMs+=dt*1000; else envBadMs=0;
  } else {envBase=null;envBadMs=0;}
}
async function refreshEcg(){
  try{const r=await apiEcg(); if(r&&Array.isArray(r.samples)){ecg=r.samples;}}
  catch(e){}
}
async function refreshReport(){
  try{const r=await apiReport(); report=r; if(r) wrapReport(r);}
  catch(e){}
}
function wrapReport(r){report=r;}
async function poll(){
  try{
    const prevPhase = state && state.study ? state.study.phase : null;
    const st=await apiState(); state=st; connected=true; applySample(); updateUI();
    await refreshEcg();
    if(tick%4===0) await refreshReport();
    if(prevPhase!==null && prevPhase!==0 && st.study && st.study.phase===0){
      await refreshReport();
      autoArchiveReport();
    }
    drawEcg();drawHr();drawReportHr();
  }catch(e){connected=false;updateConnection();}
  tick++;
}

/* ---------------- 报告历史/导出 ---------------- */
const HIST_KEY='focuslink_reports_v1';
function loadHistory(){try{return JSON.parse(localStorage.getItem(HIST_KEY)||'[]');}catch(e){return[];}}
function saveHistory(list){try{localStorage.setItem(HIST_KEY,JSON.stringify(list.slice(0,30)));}catch(e){}}
function reportWithMeta(r){
  const s=state&&state.study?state.study:{};
  return Object.assign({},r,{savedAt:new Date().toISOString(),task:$('task').value.trim()||r.taskName||'',memo:$('memo').value.trim(),focusTargetSec:r.focusTargetSec||s.focusTargetSec||0});
}
function renderHistory(){
  const list=loadHistory(), box=$('history'); box.replaceChildren();
  if(!list.length){const d=document.createElement('div');d.className='hint';d.textContent='还没有保存过历史报告。';box.appendChild(d);return;}
  list.forEach((r,i)=>{
    const d=document.createElement('details');
    const s=document.createElement('summary');s.textContent=(r.task||'未命名任务')+' · '+r.savedAt.slice(0,16).replace('T',' ');
    const m=document.createElement('div');m.className='mini';
    m.textContent='有效 '+fmtSec(r.studyElapsedSec||0)+' · 最长 '+fmtSec(r.longestFocusSec||0)+' · 休息 '+(r.completedRests||0)+' 次 · 忽略 '+(r.ignoredCount||0)+' 次 · 平均心率 '+(r.averageHeartRate?Math.round(r.averageHeartRate):'--')+' BPM';
    d.append(s,m);
    if(r.memo){const p=document.createElement('div');p.className='hint';p.textContent='备注：'+r.memo;d.appendChild(p);}
    box.appendChild(d);
  });
}
function autoArchiveReport(){
  if(!report) return;
  const list=loadHistory();
  if(list.length && list[0].savedAt && Math.abs(Date.now()-new Date(list[0].savedAt).getTime())<5000) return;
  list.unshift(reportWithMeta(report));
  saveHistory(list);
  renderHistory();
  toast('学习结束，报告已自动归档');
}
function exportCurrent(){
  const r=reportWithMeta(report||{});
  const text=JSON.stringify({exportedAt:new Date().toISOString(),device:MOCK?'mock':'FocusLink',report:r},null,2);
  const blob=new Blob([text],{type:'application/json;charset=utf-8'});
  const a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download='FocusLink-report-'+Date.now()+'.json';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),2000);
}

/* ---------------- 事件绑定 ---------------- */
$('btnApply').onclick=()=>applySettings(false);
$('btnPrimary').onclick=async()=>{
  if(!state)return;
  const u=state.study||{};
  if(u.phase===0){ if(!(await applySettings(true)))return; await control('start'); }
  else if(u.phase===2){ await control('end_rest'); }
  else if(!u.running){ await control('resume'); }
  else return;
  await poll();
};
$('btnPause').onclick=async()=>{ if(!state)return; await control('pause'); await poll(); };
$('btnRest').onclick=async()=>{
  if(!state)return; const u=state.study||{};
  if(u.phase===2) await control('end_rest'); else await control('rest');
  await poll();
};
$('btnEnd').onclick=async()=>{
  if(!state)return; await control('end'); await poll(); await refreshReport(); renderHistory(); toast('本次学习已结束，报告已更新');
};
$('btnSnooze').onclick=async()=>{
  if(!state)return; const u=state.study||{};
  pcSnoozeUntil=performance.now()+10000;
  if(u.level>0) await control('snooze');
  $('modal').hidden=true;
  await poll(); toast('已稍后提醒');
};
$('modalRest').onclick=async()=>{ await control('rest'); $('modal').hidden=true; await poll(); };
$('modalSnooze').onclick=async()=>{ await $('btnSnooze').onclick(); };
$('modalClose').onclick=()=>{$('modal').hidden=true;};
$('btnApplyThresholds').onclick=async()=>{
  const body={hrMax:clamp(Number($('hrMax').value)||120,80,200),
    hrvLow:clamp(Number($('hrvLow').value)||30,10,100),
    sedentaryMin:clamp(Number($('sedentaryMin').value)||20,1,120)};
  if(MOCK){
    mockSettings(body);
    try{localStorage.setItem('focuslink_thresholds',JSON.stringify(body));}catch(e){}
    toast('阈值已应用（演示）');
  } else {
    try{await saveSettings(body); toast('阈值已同步到手环'); await poll();}
    catch(e){toast('阈值同步失败：'+e.message);}
  }
};
$('btnReport').onclick=async()=>{ await refreshReport(); renderHistory(); toast('报告已刷新'); };
$('btnSave').onclick=()=>{ const r=reportWithMeta(report||{}); const list=loadHistory(); list.unshift(r); saveHistory(list); renderHistory(); toast('已保存到本地历史'); };
$('btnExport').onclick=exportCurrent;
window.addEventListener('resize',()=>{drawEcg();drawHr();drawReportHr();});

(function init(){
  try{const th=JSON.parse(localStorage.getItem('focuslink_thresholds')||'{}');if(th.hrMax)hrMax=th.hrMax;if(th.hrvLow)hrvLow=th.hrvLow;if(th.sedentaryMin)sedentaryMin=th.sedentaryMin;}catch(e){}
  $('hrMax').value=hrMax;$('hrvLow').value=hrvLow;$('sedentaryMin').value=sedentaryMin;
  renderHistory();
  if(MOCK){ mock.lastMs=performance.now(); }
  $('mockBadge').hidden=!MOCK;
  setInterval(poll,500);
  poll();
})();
</script>
</body>
</html>

)FOCUSLINKHTML";

#endif // FOCUSLINK_WEBPAGE_H
