#pragma once
static const char FOCUS_PAGE[] PROGMEM = R"flpage(<!doctype html>
<html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>FocusLink · 智学环</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#f3f5f1;color:#193632;font:15px/1.6 "Microsoft YaHei",sans-serif}main{width:min(1080px,94%);margin:24px auto}
header,.row,.tools{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}header{margin-bottom:22px}
.logo{font:bold 25px Arial;letter-spacing:-1px}.logo span{display:inline-block;width:21px;height:21px;border:5px solid #169572;border-radius:50%;vertical-align:-1px;margin-right:9px}
small,.muted{color:#58716a;font-size:13px}.pill{background:#d8eee1;color:#165f4d;padding:5px 12px;border-radius:18px;font-size:13px}.sim{background:#ffedc8;color:#855210}.off{background:#ffe3db;color:#ad3624}
.grid{display:grid;grid-template-columns:1.26fr 1fr;gap:16px}section{background:white;border:1px solid #dfe6de;border-radius:21px;padding:24px;min-width:0}
h2{font-size:17px;margin:0}button,input,select{font:inherit;padding:10px 14px;border-radius:12px;border:1px solid #d5ded9;background:white;color:#193632}input{font-size:19px;font-weight:bold;min-width:100px;flex:1}button,select{cursor:pointer}button{font-weight:bold}button:hover{filter:brightness(.94)}button:disabled{opacity:.45;cursor:default}
button.primary{background:#aff493;color:#123b31;border-color:transparent;min-width:124px}.tools{justify-content:center;gap:9px}
.hero{background:#103c37;color:#eef9f1;border:0;text-align:center}.hero small{color:#bbd8cc}.hero input,.hero select{background:#23504a;color:white;border-color:#38645e}.hero .row{margin-bottom:10px}
#clock{font:600 clamp(46px,6vw,76px) Arial;letter-spacing:-2px;font-variant-numeric:tabular-nums}
#arc{display:grid;place-items:center;width:264px;height:264px;margin:22px auto;border-radius:100%;background:conic-gradient(var(--ring,#b6fa91) var(--p,0%),#33615a 0)}
#arc>div{background:#103c37;width:248px;height:248px;border-radius:100%;display:flex;flex-direction:column;align-items:center;justify-content:center}
#clock{font-size:52px}#caption{font-size:14px;color:#b8d5c9}#mode{color:#ccf5ae;font-weight:bold}
#notice{margin:14px 0 0;color:#ccdfd5;font-size:14px}.metrics{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin:14px 0}.metric{background:#f3f6f2;padding:13px;border-radius:14px}.metric b{font:bold 29px Arial;display:block;margin-top:6px}
svg{display:block;width:100%;height:86px;margin-top:12px;background:repeating-linear-gradient(#fff 0 20px,#e5ede9 20px 21px)}
#source{margin-top:10px}.bottom{margin-top:16px}#band{border-top:1px solid #d5ded9;margin-top:14px;padding-top:14px}
#band button{padding:7px 11px}#stats{display:flex;flex-wrap:wrap;gap:15px 32px;margin-top:14px}#stats b{display:block;font-size:20px}
[hidden]{display:none!important}footer{margin:16px 3px;color:#59716b;font-size:13px}
@media(max-width:760px){.grid{grid-template-columns:1fr}section{padding:16px}#arc{width:228px;height:228px}#arc>div{width:213px;height:213px}#clock{font-size:45px}main{margin:14px auto}.hero select{max-width:44%}}
#resume{font-weight:400;font-size:15px;width:100%;margin:12px 0 4px}#memoText{min-height:22px;overflow-wrap:anywhere}#signalPlot{height:104px;background:repeating-linear-gradient(0deg,#f9fcfa 0 15px,#deece7 15px 16px),#f9fcfa}#activity{font:600 20px "Microsoft YaHei",sans-serif}.metric{min-width:0;overflow-wrap:anywhere}.hero{display:flex;flex-direction:column;justify-content:center}#report{overflow-wrap:anywhere}#save{font-size:14px;padding:6px 12px}#task{width:48%}#arc{max-width:100%}#arc>div{max-width:94%}#ecgTitle{margin-top:14px}.metric b{font-size:25px}.metrics{margin:10px 0}.metric{padding:10px 13px}#caption,#source,#waveStatus{display:block}#source,#waveStatus{margin:6px 0}
#plan{display:flex;gap:7px;align-items:end;flex-wrap:wrap;text-align:left;margin:9px 0}#plan label{flex:1;font-size:12px;color:#cce2db}#plan input{width:100%;min-width:55px;font:16px Arial;padding:7px;margin-top:4px}#plan button{font-size:14px;padding:7px 12px}summary{cursor:pointer;color:#caebdf;font-size:14px}#bar{background:#e3ede6;height:7px;border-radius:6px;overflow:hidden;margin:15px 0 8px}#fill{height:100%;background:#198567}#status{max-width:100%}#tone{accent-color:#109572}#notice{min-height:24px}#level{font-weight:bold}#arc{margin:13px auto}#battery{margin-right:8px}#stats{gap:12px 24px}#breath{font-size:14px;color:#bbf59c}
#insights{border-top:1px solid #dce9e5;margin-top:20px;padding-top:18px}
#insights p,#contact,#quality{font-size:13px;line-height:1.7;color:#47675d;overflow-wrap:anywhere}
#insights svg,#optPlot{height:62px;width:100%;display:block}
#coach{color:#16594a;font-weight:600}
#contact{padding:8px 12px;background:#eff7f5;border-radius:10px}
#adaptive{color:#ffda79;display:block;margin-top:10px}
@media(max-width:600px){.row{flex-wrap:wrap}#stats{grid-template-columns:repeat(2,minmax(0,1fr))}select,input,button{max-width:100%}#task{flex-basis:100%}section{padding:15px}}
#arc[data-rest=yes]>div{animation:breathe 8s ease-in-out infinite}
@keyframes breathe{0%,100%{transform:scale(.92)}50%{transform:scale(1)}}
@media(prefers-reduced-motion:reduce){#arc[data-rest=yes]>div{animation:none}}
#ecgReadout{font-size:13px;color:#42635f}
#band .tools{flex-wrap:wrap}
#stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(104px,1fr))}
#stats>div{padding:12px;border-radius:12px;background:#f1f6f3;font-size:13px;color:#47675d}
#stats b{color:#183d36;margin-top:5px;font-variant-numeric:tabular-nums}
#insights button{font-size:13px;padding:7px 12px}
</style>
<main>
<header><div class="logo"><span></span>FocusLink　<small>智学环</small></div><div><small id="battery"></small><span id="net" class="pill">正在连接…</span></div></header>
<div class="grid">
<section class="hero">
<div class="row"><input id="task" maxlength="28" aria-label="学习任务" value="线性代数复习" placeholder="填写本轮任务"><select id="goal" aria-label="提醒间隔"><option value="short">演示 20 秒 / 10 秒</option><option value="long">日常 45 分 / 10 分</option><option value="custom" disabled>自定义时长</option></select></div>
<details id="options"><summary>调整专注、休息与总目标</summary><div id="plan">
<label>专注 / 秒<input type="number" min="5" max="86400" id="f" value="20"></label>
<label>休息 / 秒<input type="number" min="4" max="86400" id="r" value="10"></label>
<label>总目标 / 秒<input type="number" min="5" max="86400" id="t" value="60"></label>
<button id="apply">应用</button></div><small>开始前可设置，总目标仅用于展示进度。</small></details>
<div id="arc"><div><span id="mode">准备就绪</span><div id="clock">00:00</div><div id="caption">累计专注</div><div id="breath"></div></div></div>
<div class="tools"><button class="primary" id="action" disabled>开始学习</button><button id="rest" hidden>去休息</button><button id="later" hidden>稍后提醒</button><button id="end" hidden>结束</button></div>
<input id="resume" aria-label="进度备注" maxlength="120" placeholder="休息前，记下下一步要做什么">
<div class="tools"><button id="saveTask">保存任务和备注</button><small id="status"></small></div><small id="memoText"></small><div id="notice" role="status">等待设备状态</div><div class="row"><small id="adaptive" role="status"></small><small id="level"></small><label><input id="tone" type="checkbox" style="min-width:0"> 到点提示音</label></div></section>
<section><div class="row"><h2>传感器读数</h2><small id="label"></small></div>
<div class="metrics">
<div class="metric"><small>心电心率 · BPM</small><b id="bpm">—</b></div><div class="metric"><small>光学脉率 · BPM</small><b id="pulseRate">—</b></div>
<div class="metric"><small>血氧估算 · %</small><b id="spo2">—</b></div>
<div class="metric"><small>RMSSD · ms</small><b id="hrv">—</b></div><div class="metric"><small>相对光学变化 · %</small><b id="env">—</b></div>
<div class="metric"><small>腕部活动</small><b id="activity">—</b></div>
</div>
<div class="row"><h2>心率趋势</h2><small>最近 60 个采样点</small></div>
<svg viewBox="0 0 360 86" preserveAspectRatio="none" role="img" aria-label="心率趋势图"><path id="chart" stroke="#128465" stroke-width="2.5" fill="none"/></svg>
<small id="source">等待数据</small>
<div class="row" id="ecgTitle"><h2>心电波形</h2><small>ADC 原值 · 最近 500 点</small></div>
<svg id="signalPlot" role="img" aria-label="心电原值曲线" viewBox="0 0 500 100" preserveAspectRatio="none"><path id="wavePath" stroke="#087e77" stroke-width="1.6" vector-effect="non-scaling-stroke" fill="none"/></svg>
<small id="waveStatus">等待采样</small>
<div id="quality"></div><div id="ecgReadout"></div><p id="contact"></p>
<div class="row"><h2>相对光学变化</h2><small id="range"></small></div>
<svg id="optPlot" viewBox="0 0 360 60" preserveAspectRatio="none" aria-label="相对光学变化百分比"><path id="opt" stroke="#3878ba" stroke-width="2" fill="none"/></svg>
<div id="band" hidden><div class="row"><b>模拟手环</b><small>点击下方按钮测试反向控制</small></div>
<div class="tools" style="margin-top:9px"><button id="bandKey">手环开始</button><button id="jump">快进 20 秒</button><button id="lost">模拟断线</button><button id="movement">活动 · 自动</button><button id="missing">模拟无信号</button></div></div>
</section></div>
<section class="bottom"><div class="row"><h2 id="report">本次记录</h2><small id="sync"></small><div class="tools"><button id="csv">导出趋势 CSV</button><button id="save">导出学习记录</button></div></div><div id="bar"><div id="fill"></div></div><div class="row"><small id="progress"></small><small id="suggest"></small></div><div id="stats"><div>最长连续专注<b id="longest">00:00</b></div>
<div>累计专注<b id="study">00:00</b></div><div>累计休息<b id="breaks">00:00</b></div><div>完成休息<b id="times">0 次</b></div><div>推迟提醒<b id="skips">0 次</b></div></div>
<div id="insights"><div class="row"><h2>学习节奏</h2><small>绿色 · 学习　蓝色 · 休息　空白 · 未观测</small></div>
<svg viewBox="0 0 360 60" preserveAspectRatio="none" aria-label="每个时段内学习和休息时长占比"><path id="workLine" fill="#14856b"/><path id="restLine" fill="#508cd1"/></svg>
<small id="span"></small><p id="averages"></p><p id="motion"></p><div id="coach"></div><p id="retention"></p><button id="forget">清除网页统计</button>
<p>计时来自手环或本机演练。趋势、均值与活动仅统计本页在线观测时段，同一标签页刷新可恢复已保存的设备汇总。腕部活动不代表步数，生理趋势仅供参考。</p></div></section>
<footer id="note"></footer>
</main>
<script>
const $=id=>document.getElementById(id), demo=location.protocol==='file:';
const modes=['准备就绪','专注中','已暂停','该休息了','休息中','已结束'], commands=['start','pause','start','rest','start','reset'];
const names=['开始学习','暂停','继续学习','开始休息','返回学习','新一轮'];
let s={longestFocusSec:0,totalTargetSec:60,level:0,mode:0,ms:0,since:0,goal:20000,restTargetSec:10,snoozeRemainingSec:0,rests:0,skips:0,restMs:0,rev:0,from:'boot'},last=performance.now(),away=false,busy=false,online=false,points=[],tPlot=-1000;
const time=ms=>String(Math.floor(ms/60000)).padStart(2,'0')+':'+String(Math.floor(ms/1000)%60).padStart(2,'0');
$('band').hidden=!demo;
$('note').textContent=demo?'本机演练 · 所有读数均为模拟。先点击开始，再用模拟手环暂停或继续。快进可触发提醒。':'手环端计时 · 仅供学习演示 · 读数缺失时显示 — 。任务和备注随控制操作保存至手环，刷新前可点保存，设备重启会清空计时。';
let pending=false,posting=false,dirty=false,warning='',waveDemo=false,missing=false,wave=[],cursor=0,received=0,linkEpoch=0,reading=false;
function plot(batch,gap=false){
 if(gap)wave=[];
 for(const p of batch)wave.push(p);
 wave=wave.slice(-500);
 const raw=wave.map(p=>p[2]).filter(Number.isFinite),low=Math.min(...raw),span=Math.max(1,Math.max(...raw)-low);
 const path=wave.map(([seq,ms,v,breakBefore],i)=>{
  if(!Number.isFinite(v))return '';
  const prev=wave[i-1];
  const split=breakBefore||!prev||!Number.isFinite(prev[2])||((prev[0]+1)>>>0)!==seq||((ms-prev[1])>>>0)>100;
  return (split?'M':'L')+(500-wave.length+i)+' '+(92-84*(v-low)/span).toFixed(1);
 }).join(' ');
 $('wavePath').setAttribute('d',path);
 $('waveStatus').textContent=!online?'已断开，停止显示波形':!raw.length?'暂无有效心电数据':((demo||waveDemo)?'合成演练波形':'实测采样')+' · '+raw.length+' 点'+(gap||wave.some(p=>p[3]||p[2]==null)?' · 缺样处已断开':'');
}
function clearWave(){wave=[];plot([])}
async function collect(){
 if(!online||reading)return;
 if(!demo&&(s.ecgEnabled===false||s.leadsOff===true)){linkEpoch++;clearWave();return}
 if(demo){
  if(missing){clearWave();return}
  const batch=[];
  for(let i=0;i<100;i++){
   const t=++cursor%100;
   batch.push([cursor,cursor*8,Math.round(1500+40*Math.sin(t/15)+700*Math.exp(-(((t-28)/1.6)**2))-230*Math.exp(-(((t-31)/2)**2))+120*Math.exp(-(((t-53)/7)**2))),0]);
  }
  plot(batch);return;
 }
 const epoch=linkEpoch;
 reading=true;
 const ac=new AbortController(),timer=setTimeout(()=>ac.abort(),1400);
 try{
  const r=await fetch('/ecg?after='+cursor,{cache:'no-store',signal:ac.signal});
  if(!r.ok)throw Error();
  const d=await r.json();
  if(epoch!==linkEpoch||!online)return;
  if(!Number.isInteger(d.after)||d.after<0||!Array.isArray(d.samples)||d.samples.length>256||
     d.samples.some(p=>!Array.isArray(p)||p.length<4||!Number.isInteger(p[0])||!Number.isInteger(p[1])||
     (p[2]!==null&&!Number.isFinite(p[2]))))throw Error();
  if(waveDemo!==!!d.demo)clearWave();
  waveDemo=!!d.demo;cursor=d.after;
  if(d.samples.length){received=performance.now();plot(d.samples,d.lost)}
  else if(performance.now()-received>1700||d.lost||!wave.length)clearWave();
 }catch{if(epoch===linkEpoch)clearWave()}finally{clearTimeout(timer);reading=false}
}
let edits=false, audio=null, previousMode=-1, snooze=0;
$('tone').onchange=()=>{if($('tone').checked){try{audio=audio||new AudioContext();audio.resume()}catch{$('tone').checked=false}}};
function sound(){
 if(!$('tone').checked||!audio)return;
 const o=audio.createOscillator(),g=audio.createGain();o.frequency.value=660;g.gain.value=.09;
 g.gain.exponentialRampToValueAtTime(.001,audio.currentTime+.45);o.connect(g);g.connect(audio.destination);o.start();o.stop(audio.currentTime+.5);
}
let movement=0,skipped=0;
$('movement').onclick=()=>{
 movement=(movement+1)%3;
 $('movement').textContent=['活动 · 自动','活动 · 静止','活动 · 走动'][movement];
 return sync()
};
function mock(cmd,band){
 let now=performance.now(),dt=now-last;last=now;
 if(cmd==='jump'){skipped=20000;dt+=skipped;cmd=''}
 if([1,3].includes(s.mode)){s.ms+=dt;s.since+=dt;snooze=Math.max(0,snooze-dt)}
 if(s.mode===4){
   const piece=Math.min(dt,s.remaining);s.restMs+=piece;s.remaining-=piece;s.restRemainingSec=Math.ceil(s.remaining/1000);
   if(!s.remaining){s.mode=1;s.rests++;s.ms+=dt-piece;s.since=dt-piece;s.rev++;s.from='timer'}
 }
 if(s.mode===1 && s.since>=s.goal&&!snooze){s.mode=3;s.from='timer';s.rev++}
 if(cmd){
  if(cmd==='reset'){movement=0;$('movement').textContent='活动 · 自动'}
  if(cmd==='reset') Object.assign(s,{totalTargetSec:60,longestFocusSec:0,goal:20000,restTargetSec:10,mode:0,ms:0,restMs:0,since:0,rests:0,skips:0});
  if(cmd==='start'){if(s.mode===4)s.since=0;s.mode=1}
  if(cmd==='pause')s.mode=2;
  if(cmd==='end')s.mode=5;
  if(cmd==='rest'){s.mode=4;s.since=0;s.remaining=s.restTargetSec*1000;s.restRemainingSec=s.restTargetSec}
  if(cmd==='later'){s.mode=1;snooze=s.goal<=60000?8000:300000;s.skips++}
  if(cmd==='short'||cmd==='long'){s.totalTargetSec=cmd==='long'?7200:60;s.goal=cmd==='long'?2700000:20000;s.restTargetSec=cmd==='long'?600:10}
  s.rev++;s.from=band?'band':'web'
 }
 if(['reset','end','rest'].includes(cmd))snooze=0;
 s.snoozeRemainingSec=Math.ceil(snooze/1000);s.level=s.mode===3?(s.skips>=2?2:1):0;
 s.longestFocusSec=Math.max(s.longestFocusSec,Math.floor(s.since/1000));
 s.bpm=Math.round(74+5*Math.sin(now/2200)+2*Math.sin(now/510));s.spo2=98;s.hrv=Math.round(41+5*Math.sin(now/2700));s.env=Math.round(10*Math.sin(now/2000));s.pulseRate=s.bpm+1;s.moving=Math.floor(now/9000)%2===1;
 if(movement)s.moving=movement===2;
 if(missing)for(const id of ['bpm','pulseRate','spo2','hrv','env','moving'])s[id]=null;
}
function fresh(){
 return {low:0,run:0,active:0,observed:0,restSeen:0,bins:[],opt:[],samples:[],hr:0,pulse:0,nh:0,np:0,at:-Infinity}
}
let log=fresh(),prev=null;
const cacheKey='focuslink.stats.v1';
let restored=false,storageOK=true,lastWrite=-Infinity;
function restore(d){
 if(demo||d.demo||d.mode===0)return;
 try{
  const x=JSON.parse(sessionStorage.getItem(cacheKey));
  if(!x||x.boot!==d.boot||x.session!==d.session||x.rev>d.rev||x.ms>d.ms||x.restMs>d.restMs||
     x.rests>d.rests||x.skips>d.skips||x.goal!==d.goal||!Array.isArray(x.bins))return;
  const keys=['hr','pulse','nh','np','low','observed','active','restSeen'];
  const valid=n=>Number.isFinite(n)&&n>=0;
  if(!keys.every(k=>valid(x[k]))||x.bins.length>20000||
    x.bins.some(b=>b!==null&&(!valid(b.w)||!valid(b.r))))return;
  for(const k of keys)log[k]=x[k];
  log.bins=x.bins;restored=true
 }catch{storageOK=false}
}
function persist(force=false){
 if(demo||!online||!Number.isInteger(s.boot))return;
 try{
  if(s.demo||s.mode===0){sessionStorage.removeItem(cacheKey);return}
  if(!force&&performance.now()-lastWrite<3000)return;
  const {boot,session,rev,ms,restMs,rests,skips,goal}=s;
  const {hr,pulse,nh,np,low,observed,active,restSeen,bins}=log;
  sessionStorage.setItem(cacheKey,JSON.stringify({boot,session,rev,ms,restMs,rests,skips,goal,hr,pulse,nh,np,low,observed,active,restSeen,bins}));
  lastWrite=performance.now();storageOK=true
 }catch{storageOK=false}
}
if(typeof window!=='undefined')window.addEventListener('pagehide',()=>persist(true));
$('forget').onclick=()=>{
 if(typeof confirm==='function'&&!confirm('清除网页观测统计？手环计时和休息记录将保留。'))return;
 log=fresh();prev=null;restored=false;points=[];clearWave();
 try{sessionStorage.removeItem(cacheKey)}catch{storageOK=false}
 render()
};
function analyse(){
 const now=performance.now(), focus=[1,3].includes(s.mode), a=log;
 const step=s.goal<=60000?5000:60000;
 const dt=prev?now-prev.now:Infinity;
 if(!online||dt>3000||dt<0){prev=null;a.run=0;a.opt=[];a.samples=[]}
 if(online&&prev){
  const w=s.ms-prev.ms,r=s.restMs-prev.restMs;
  if(w>=0&&r>=0&&w+r<=dt+skipped+1500){
   if(!skipped&&prev.focus&&focus&&prev.moving!=null&&s.moving!=null){
    a.observed+=w;
    if(!prev.moving&&!s.moving){a.low+=w;a.run+=w}
   }
   if(prev.rest&&s.moving!=null&&prev.moving!=null){
    a.restSeen+=r;if(prev.moving&&s.moving)a.active+=r
   }
   // Split elapsed device time at bucket boundaries.
   let pos=prev.ms+prev.restMs;
   for(const [k,amt] of [['w',w],['r',r]]){
    let left=amt;
    while(left>0){
     const i=Math.floor(pos/step),part=Math.min(left,(i+1)*step-pos);
     if(part<=0)break;
     const bin=a.bins[i]??={w:0,r:0};bin[k]+=part;pos+=part;left-=part
    }
   }
  }else a.run=0
 }
 if(skipped||!focus||s.moving!==false)a.run=0;
 skipped=0;
 prev=online?{now,ms:s.ms,restMs:s.restMs,focus,rest:s.mode===4,moving:s.moving}:null;
 if(online&&now-a.at>=700){
  a.at=now;a.opt.push(s.env);a.opt=a.opt.slice(-60);
  if(focus){
   if(s.bpm>0){a.hr+=s.bpm;a.nh++}
   if(s.pulseRate>0){a.pulse+=s.pulseRate;a.np++}
   a.samples.push([s.bpm,s.hrv]);a.samples=a.samples.slice(-12)
  }else a.samples=[]
 }
 const values=a.opt.filter(Number.isFinite),lo=Math.min(...values),hi=Math.max(...values);
 $('range').textContent=!online||s.env==null?'—':lo+' 至 '+hi+' %';
 $('opt').setAttribute('d',online&&s.env!=null?a.opt.map((v,i)=>v==null?'':(a.opt[i-1]==null?'M':'L')+(i*6+3)+' '+(54-48*(v-lo)/Math.max(1,hi-lo))).join(' '):'');
 const end=Math.ceil((s.ms+s.restMs)/step),start=Math.max(0,end-60);
 for(const [id,k] of [['workLine','w'],['restLine','r']]){
  let path='';
  for(let i=start;i<end;i++){
   const bin=a.bins[i];if(!bin||!bin[k])continue;
   const y=58-(k==='r'?bin.w:0)*56/step;
   path+='M'+(6*(i-start)+1)+' '+y+'v-'+(bin[k]*56/step)+'h5V'+y+'Z'
  }
  $(id).setAttribute('d',path)
 }
 $('span').textContent='每格 '+step/1000+' 秒 · '+time(start*step)+' 至 '+time(s.ms+s.restMs)+'（不含暂停）';
 const mean=(v,n)=>n?(v/n).toFixed(1)+' bpm（'+n+' 次）':'—';
 $('averages').textContent='专注期平均心电心率 '+mean(a.hr,a.nh)+'　平均光学脉率 '+mean(a.pulse,a.np);
 $('motion').textContent='累计低活动 '+(a.observed?time(a.low):'—')+'　休息期腕部活动 '+(a.restSeen?time(a.active):'—');
 const trend=j=>{
  const v=a.samples.map(x=>x[j]);
  if(v.length<12||!v.every(Number.isFinite))return null;
  return (v.slice(6).reduce((x,y)=>x+y,0)-v.slice(0,6).reduce((x,y)=>x+y,0))/6
 };
 const rising=trend(0)>=5&&trend(1)<=-3;
 const slow=a.run>=(s.goal<=60000?6000:1200000);
 const prompt=online&&s.mode===1&&slow&&!s.snoozeRemainingSec;
 $('adaptive').textContent=prompt?'黄色 · 连续低活动 '+time(a.run)+'，建议活动手腕'+(rising?'，心率上升且 HRV 下降，仅作参考':''):'';
 $('coach').textContent=s.skips>=2?'已多次推迟，下轮可缩短专注间隔。':a.observed&&a.low/a.observed>.8?'观测期间腕部活动较少，休息时可适当活动。':a.active?'休息期间记录到腕部活动，保持规律休息。':'按计划休息，记录下一步任务。';
 $('contact').textContent=!online?'离线 · 暂停采集':demo||s.demo?(missing?'模拟无信号':'模拟读数'):s.ppgOnline===false?'光学模块离线，请检查连接':s.fingerPresent===false?'未检测到手指，请重新放置':s.pulseRate==null?'等待有效光学脉率，请保持稳定':'光学脉率有效';
 $('ecgReadout').textContent=online&&!demo&&!s.demo&&s.ecgValid&&Number.isFinite(s.ecg)?'当前 ADC '+s.ecg:'';
 $('quality').textContent=!online?'—':demo||s.demo?'模拟心电':s.ecgEnabled===false?'心电未开启':(s.leadsOff?'电极脱落，请重新测量':s.ecgValid?'心电有效':'等待有效心电')+' · 采样 '+(s.ecgSamples??'—')+' · 漏采 '+(s.missedSamples??'—')+' · ADC 错误 '+(s.adcErrors??'—')+' · 最大间隔 '+(s.maxIntervalMs??'—')+' ms';
}
function render(){
 let m=s.mode;analyse();persist(m===5&&previousMode!==5);
 $('retention').textContent=demo||s.demo?'模拟统计仅保留在本页':!storageOK?'本地存储不可用，请及时导出':restored?'已恢复同一设备的汇总，离线时间留空':'仅在当前标签页暂存统计，不存储原始心电';
 $('csv').disabled=!log.bins.some(b=>b);
 $('save').disabled=!demo&&s.boot==null;
  $('arc').style.setProperty('--ring',!online?'#97aaa8':m===4?'#83cfff':m===3&&s.level===2?'#ff948c':m===3||$('adaptive').textContent?'#ffda79':'#b6fa91');
 $('arc').setAttribute('data-rest',online&&m===4?'yes':'no');
 if(online&&previousMode!==m&&(m===3||(previousMode===4&&m===1)))sound();
 if(online)previousMode=m;
 const target=s.totalTargetSec||60, pct=Math.floor(s.ms/(10*target));
 $('battery').textContent=online&&!demo&&Number.isFinite(s.batteryPercent)?'电量 '+s.batteryPercent+'%':'';
 $('fill').style.width=Math.min(100,pct)+'%';
 $('progress').textContent='专注目标 '+time(target*1000)+' · '+pct+'%';
 $('longest').textContent=time((s.longestFocusSec||0)*1000);
 $('suggest').textContent=pct>=100?'已达目标，可以结束并导出记录。':s.skips>=2?'已多次推迟，可以先休息一轮。':'还需专注 '+time(Math.max(0,target*1000-s.ms));
 $('level').textContent=!online?'等待重连':m===4?'休息中':m===3?(s.level===2?'红色 · 多次推迟':'黄色 · 建议休息'):m===1&&!$('adaptive').textContent?'绿色 · 专注中':'';
 $('level').style.color=m===3?(s.level===2?'#ff948c':'#ffda79'):'#c5efbd';
 $('breath').textContent=online&&m===4?((s.restTargetSec-s.restRemainingSec)%8<4?'吸气 · 自然呼吸':'呼气 · 放松'):'';
 $('apply').disabled=!online||m!==0;
 for(const [key,v] of [['f',s.goal/1000],['r',s.restTargetSec],['t',target]]){
   $(key).disabled=!online||m!==0;if(!edits&&document.activeElement!==$(key))$(key).value=v
 }
 if(m!==0)$('options').open=false;
 $('saveTask').disabled=!online||m===5;
 $('task').disabled=$('resume').disabled=m===5;
 $('status').textContent=warning||(dirty?'有未保存的修改':demo?'本机演练':'');
 if(!demo&&!dirty&&online){$('task').value=s.task||'';$('resume').value=s.memo||''}
 $('net').textContent=!online?'已断开 · 等待重连':demo?'本机模拟 · 未接真机':s.demo?'手环已连接 · 模拟读数':'手环已连接';
 $('net').className='pill '+(!online?'off':(demo||s.demo)?'sim':'');
 $('goal').value=s.goal===20000&&target===60&&s.restTargetSec===10?'short':s.goal===2700000&&target===7200&&s.restTargetSec===600?'long':'custom';$('goal').disabled=!online||m!==0;
 $('mode').textContent=modes[m];$('mode').style.color=m===3?(s.level===2?'#ff948c':'#ffda79'):'#ccf5ae';
 $('clock').textContent=time(m===4?s.restRemainingSec*1000:s.ms);$('caption').textContent=m===4?'休息倒计时':'累计专注';
 $('arc').style.setProperty('--p',Math.min(100,m===4?100*(1-s.restRemainingSec/s.restTargetSec):100*s.since/s.goal)+'%');
 $('action').textContent=names[m];$('rest').hidden=![1,2].includes(m);$('later').hidden=m!==3;$('end').hidden=m===0||m===5;
 $('bandKey').textContent='手环'+names[m];$('jump').disabled=!online||m!==1;
 $('lost').textContent=away?'重新连接':'模拟断线';
 for(let id of ['action','rest','later','end','bandKey'])$(id).disabled=!online;
 $('notice').textContent=!online?'当前为最后同步记录，连接恢复后自动更新。':['选择提醒间隔后开始学习','距离提醒 '+time(s.snoozeRemainingSec?s.snoozeRemainingSec*1000:Math.max(0,s.goal-s.since)),'学习计时已暂停','起身活动一下吧。可以休息或稍后提醒。','放松一下，准备好后再继续。','本轮记录已汇总，开启新一轮会清空记录。'][m];
 $('label').textContent=!online?'数据不可用':(demo||s.demo)?'模拟数据':'设备数据';
 for(let id of ['bpm','hrv','spo2','env','pulseRate'])$(id).textContent=online?(s[id]??'—'):'—';
 $('activity').textContent=!online||s.moving==null?'—':s.moving?'活动中':'低活动';
 $('movement').disabled=!online;
 $('missing').disabled=!online;$('missing').textContent=missing?'恢复信号':'模拟无信号';
 $('memoText').textContent=[1,4].includes(m)&&$('resume').value?'接下来 · '+$('resume').value:'';
 if(!online)points=[];
 if(!online){linkEpoch++;clearWave();points=[]}
 if(performance.now()-tPlot>=950){tPlot=performance.now();points.push(online?s.bpm:null);points=points.slice(-60)}
 let valid=points.filter(x=>x!=null),low=Math.min(65,...valid),high=Math.max(85,...valid);
 $('chart').setAttribute('d',points.map((v,i)=>v==null?'':(points[i-1]==null?'M':'L')+(i*6+3)+' '+(78-70*(v-low)/(high-low))).join(' '));
 $('source').textContent=!online?'已停止接收数据':s.bpm==null?'等待有效心率信号':'图表范围 '+low+' – '+high+' BPM';
 $('sync').textContent='最近操作 · '+({web:'电脑',band:'手环',timer:'计时提醒',boot:'初始化'}[s.from]||'设备')+'　#'+s.rev+(s.session==null?'':' · 第 '+s.session+' 轮');
 $('report').textContent=m===5?'学习报告 · '+$('task').value:'本次记录';
 $('study').textContent=time(s.ms);$('breaks').textContent=time(s.restMs);$('times').textContent=s.rests+' 次';$('skips').textContent=s.skips+' 次';
}
async function sync(cmd='',band=false,settings={}){
 if(cmd&&!online)return;
 if(busy){
  if(cmd&&!pending&&!posting){
   pending=true;const rev=s.rev,boot=s.boot;
   const retry=()=>{if(busy){setTimeout(retry,80);return}
    pending=false;if(online&&s.rev===rev&&s.boot===boot)sync(cmd,band,settings);
    else {warning='状态已变化，请重新操作';render()}
   };setTimeout(retry,80)
  }return
 }
 if(cmd&&pending)return;
 posting=!!cmd;
 const task=$('task').value,memo=$('resume').value;
 const sendText=dirty&&(cmd==='save'||cmd==='start');
 busy=true;
 try{
  if(demo){mock(cmd,band);if(settings.focusSec)Object.assign(s,{goal:settings.focusSec*1000,restTargetSec:settings.restSec,totalTargetSec:settings.totalSec});online=!away;if(away){busy=false;return}}
  else {
   const ac=new AbortController(),timer=setTimeout(()=>ac.abort(),2400);
   try{
    const r=await fetch(cmd?(cmd==='save'?'/settings':'/control'):'/state',{cache:'no-store',signal:ac.signal,...(cmd?{method:'POST',body:new URLSearchParams({cmd,...(sendText?{task,memo}:{}),rev:s.rev,boot:s.boot,...(s.session==null?{}:{session:s.session}),...settings})}:{})});
    if(r.status===409){warning='状态有变化，请核对后重试';render();setTimeout(()=>sync(),0);return}
    if(r.status===400){warning='请核对操作、设置和文本长度';render();return}
    if(!r.ok)throw Error();
    const data=await r.json();if(!Number.isInteger(data.mode)||data.mode<0||data.mode>5)throw Error();
    if(!['ms','restMs','goal','since','rests','skips','rev'].every(k=>Number.isFinite(data[k])&&data[k]>=0)||!data.goal)throw Error();
    if(data.ms>4294967295||data.restMs>4294967295||!Number.isInteger(data.boot)||!Number.isInteger(data.rev))throw Error();
    const uint=v=>Number.isInteger(v)&&v>=0&&v<=4294967295;
    if(!uint(data.boot)||!uint(data.rev)||('session' in data&&!uint(data.session))||
       data.goal<5000||data.goal>86400000||data.since>data.ms||typeof data.demo!=='boolean'||
       typeof data.task!=='string'||typeof data.memo!=='string')throw Error();
    const changed=data.boot!==s.boot||data.session!==s.session||data.demo!==s.demo;
    if(!changed&&data.rev<s.rev)throw Error();
    if(changed||data.ms<s.ms||data.restMs<s.restMs||(data.mode===0&&s.mode!==0)){log=fresh();prev=null;restored=false;lastWrite=-Infinity;cursor=0;points=[];linkEpoch++;clearWave()}
    for(const [key,flag] of Object.entries({heartRate:'heartRateValid',pulseRate:'pulseValid',spo2:'spo2Valid',hrv:'hrvValid',environment:'environmentValid',moving:'motionValid'})){
      if(data[flag]!==true||(key==='moving'?typeof data[key]!=='boolean':!Number.isFinite(data[key])))data[key]=null;
    }
    if(data.ppgOnline===false||data.fingerPresent===false||data.ppgValid===false)data.pulseRate=data.spo2=null;
    if(data.pulseRate<=0)data.pulseRate=null;
    if(data.spo2<=0||data.spo2>100)data.spo2=null;
    if((data.heartRate!=null&&data.heartRate<=0)||data.ecgEnabled===false||data.leadsOff===true)data.heartRate=data.hrv=null;
    if(data.ecgValid===false)data.ecg=null;
    if(data.environmentEnabled===false)data.environment=null;
    data.bpm=data.heartRate;data.env=data.environment;
    if(changed&&s.boot!=null){
      if(dirty||edits)warning='轮次已切换，已载入手环当前设置';
      dirty=edits=false;
    }
    if(data.mode===5)dirty=false;
    if(s.boot==null)restore(data);
    s=data;online=true;
   }finally{clearTimeout(timer)}
  }
  if(settings.focusSec||['reset','long','short'].includes(cmd)){edits=false;$('options').open=false}
  if(cmd && (demo||sendText||!dirty) && task===$('task').value && memo===$('resume').value){dirty=false;warning=''}
  if(cmd==='reset'){log=fresh();prev=null;dirty=false;warning='';points=[];$('resume').value='';linkEpoch++;clearWave()}
 }catch(e){
   online=false;
   if(cmd)warning='未收到操作结果，重连后请核对手环状态，操作不会自动重发';
  }finally{busy=false;posting=false}
 render();if(online&&!cmd)collect()
}
$('task').oninput=$('resume').oninput=()=>{dirty=true;warning='';$('status').textContent='有未保存的修改'};
for(const id of ['f','r','t'])$(id).oninput=()=>{edits=true};
$('apply').onclick=()=>{
 const [focusSec,restSec,totalSec]=['f','r','t'].map(k=>Number($(k).value));
 if(![focusSec,restSec,totalSec].every(v=>Number.isInteger(v)&&v<=86400)||focusSec<5||restSec<4||totalSec<focusSec){
  warning='专注至少 5 秒，休息至少 4 秒，总目标不小于专注时长，最多 86400 秒。';render();return
 }
 return sync('save',false,{focusSec,restSec,totalSec});
};
$('saveTask').onclick=()=>sync('save');
$('goal').onchange=()=>sync($('goal').value);
$('action').onclick=()=>sync(commands[s.mode]);$('bandKey').onclick=()=>sync(commands[s.mode],true);
for(const id of ['end','rest','later','jump'])$(id).onclick=()=>sync(id);
$('lost').onclick=()=>{away=!away;if(away){online=false;render()}else sync()};
$('missing').onclick=()=>{missing=!missing;sync()};
$('csv').onclick=()=>{
 const step=s.goal<=60000?5:60;
 const rows=['数据来源,起始秒,区间秒,观测学习秒,观测休息秒,未观测秒'];
 const source=demo||s.demo?'模拟':'设备';
 const elapsed=(s.ms+s.restMs)/1000;
 for(let i=0;i<Math.ceil(elapsed/step);i++){
  const b=log.bins[i],span=Math.min(step,elapsed-i*step);
  rows.push([source,i*step,span.toFixed(2),b?(b.w/1000).toFixed(2):'',b?(b.r/1000).toFixed(2):'',Math.max(0,span-(b?(b.w+b.r)/1000:0)).toFixed(2)].join(','))
 }
 const a=document.createElement('a');
 a.href=URL.createObjectURL(new Blob(['\ufeff',rows.join('\r\n')],{type:'text/csv;charset=utf-8'}));
 a.download='FocusLink-trend-'+Date.now()+'.csv';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),2500)
};
$('save').onclick=()=>{
 const summary=['FocusLink · 学习记录',(demo||s.demo)?'模拟演练 · 非实测':'设备记录'+(online?'':' · 最后同步值'),new Date().toLocaleString(),$('task').value,'下一步　'+$('resume').value,'状态　'+modes[s.mode],'累计专注　'+time(s.ms),'最长连续专注　'+time((s.longestFocusSec||0)*1000),'总目标　'+time((s.totalTargetSec||0)*1000),'累计休息　'+time(s.restMs),'完成休息　'+s.rests+' 次','推迟　'+s.skips+' 次'];
 summary.push('本标签页在线观测，不含离线时段',...['averages','motion','coach','quality','span'].map(k=>$(k).textContent),'时段序号,专注秒,休息秒');
 log.bins.forEach((b,i)=>b&&summary.push([i+1,(b.w/1000).toFixed(1),(b.r/1000).toFixed(1)].join(',')));
 const a=document.createElement('a');a.href=URL.createObjectURL(new Blob(['\ufeff',summary.join('\r\n')],{type:'text/plain;charset=utf-8'}));a.download='FocusLink-'+Date.now()+'.txt';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),2500)
};
render();sync();setInterval(()=>sync(),750);
</script></html>)flpage";
