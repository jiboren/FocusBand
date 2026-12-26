async function run(html){
 const script=html.split('<script>')[1].split('</script>')[0];
 let passed=[],checks=0,now=0,drop=false,saved='',requests=[];
 function check(ok,name){if(!ok)throw Error(name);passed.push(name);checks++}
 let state={mode:0,rev:0,boot:3,goal:60000,task:'示例任务',memo:'第 8 题',restMs:0,since:0,ms:0,rests:0,skips:0,from:'boot',heartRate:82,heartRateValid:true,pulseRate:77,ppgValid:true,pulseValid:true,moving:false,motionValid:true,spo2:98,spo2Valid:false,hrv:0,hrvValid:true,environment:0,environmentValid:true};
 function create(protocol){
  const nodes={};
  for(const m of html.matchAll(/id="([^"]+)"/g))nodes[m[1]]={value:'',style:{setProperty(){}},setAttribute(k,v){this[k]=v}};
  const document={getElementById(id){if(!nodes[id])throw Error(id);return nodes[id]},createElement(){return {click(){}}}};
  const fetch=async (path,opt)=>{
   if(drop)throw Error('offline');
   if(path.startsWith('/ecg'))return {ok:true,json:async()=>({after:4,lost:true,demo:true,samples:[[1,100,1000,0],[2,104,null,0],[3,108,90,1],[4,112,102,0]]})};
   if(path==='/control'||path==='/settings'){
     const q=opt.body.obj;requests.push(q.cmd);state.task=q.task;state.memo=q.memo;
     state.mode=({start:1,pause:2,rest:4,end:5,reset:0,save:state.mode})[q.cmd];state.rev++;
   }
   return {ok:true,json:async()=>({...state})};
  };
  const fn=new Function('document','location','performance','setInterval','setTimeout','clearTimeout','URLSearchParams','AbortController','fetch','URL','Blob',script+';return {sync,collect}');
  const noop=()=>{};
  let api=fn(document,{protocol},{now:()=>now},noop,noop,noop,class {constructor(obj){this.obj=obj}},class {abort(){}},fetch,{createObjectURL:()=>''},class {constructor(chunks){saved=chunks.join('')}});
  return {n:nodes,...api};
 }
 const settle=async()=>{for(let i=0;i<16;i++)await Promise.resolve()};
 let a=create('file:'),n=a.n;
 await settle();check(n.net.textContent.includes('本机模拟'),'demo label');
 await n.action.onclick();now+=4000;await n.bandKey.onclick();check(n.mode.textContent==='已暂停'&&n.clock.textContent==='00:04','reverse pause');
 now+=3000;await a.sync();check(n.clock.textContent==='00:04','pause freeze');
 await n.bandKey.onclick();await n.lost.onclick();check(n.action.disabled,'disconnect locks buttons');now+=3000;await n.lost.onclick();check(n.clock.textContent==='00:07','offline elapsed');
 await n.jump.onclick();check(n.mode.textContent==='该休息了','reminder');await n.later.onclick();await n.jump.onclick();await n.action.onclick();check(n.mode.textContent==='休息中','rest');
 now+=10000;await a.sync();await n.end.onclick();check(n.times.textContent==='1 次'&&n.skips.textContent==='1 次','report counts');
 n.save.onclick();check(saved.includes('模拟演练')&&saved.includes('00:10'),'report export');
 await n.action.onclick();n.goal.value='long';await n.goal.onchange();await n.action.onclick();await n.jump.onclick();check(n.mode.textContent==='专注中','long interval');
 n.missing.onclick();await settle();check(n.bpm.textContent==='—'&&n.wavePath.d==='','no signal');
 n.missing.onclick();await settle();check(n.wavePath.d.includes('L'),'wave recovery');
 a=create('http:');n=a.n;await settle();
 check(n.task.value===state.task&&n.resume.value===state.memo,'device task');
 check(n.bpm.textContent===82&&n.pulseRate.textContent===77&&n.spo2.textContent==='—'&&n.hrv.textContent===0&&n.env.textContent===0&&n.activity.textContent==='低活动','validity flags');
 check(n.wavePath.d.split('M').length===3&&n.waveStatus.textContent.includes('合成'),'wave breaks');
 n.task.value='高数';n.task.oninput();await a.sync();check(n.task.value==='高数','editing preserved');await n.saveTask.onclick();check(state.task==='高数','task save');
 await n.action.onclick();await n.action.onclick();await n.action.onclick();check(requests.join(',')==='save,start,pause,start','commands');
 drop=true;await a.sync();check(n.net.textContent.includes('断开')&&n.pulseRate.textContent==='—'&&!n.wavePath.d,'offline clearing');
 drop=false;Object.assign(state,{ms:45000,since:45000,heartRateValid:false,mode:1,from:'band'});await a.sync();
 check(n.bpm.textContent==='—'&&n.clock.textContent==='00:45'&&n.sync.textContent.includes('手环'),'resync');
 a=create('http:');n=a.n;await settle();check(n.task.value==='高数'&&n.clock.textContent==='00:45','reload');
 await n.rest.onclick();await n.action.onclick();await n.end.onclick();check(n.mode.textContent==='已结束','end');
 a=create('file:');n=a.n;now=18000;await a.sync();await n.action.onclick();
 for(let i=0;i<7;i++){now+=1000;await a.sync()}
 check(n.adaptive.textContent.includes('黄色')&&n.motion.textContent.includes('00:07'),'low activity');
 check(n.opt.d.includes('L')&&n.workLine.d.includes('M'),'optical and session plots');
 await n.jump.onclick();await n.later.onclick();await n.jump.onclick();await n.later.onclick();await n.jump.onclick();
 check(n.level.textContent.includes('红色'),'third reminder');
 await n.action.onclick();for(let i=0;i<10;i++){now+=1000;await a.sync()}
 check(n.restLine.d&&n.times.textContent==='1 次','rest timeline');
 n.save.onclick();check(saved.includes('平均光学脉率')&&saved.includes('累计低活动')&&saved.includes('时段序号'),'extended report');
 Object.assign(state,{mode:1,ms:0,since:0,fingerPresent:false,ppgOnline:true,ecgEnabled:false,pulseRate:155,spo2Valid:true});
 a=create('http:');n=a.n;await settle();
 check(n.pulseRate.textContent==='—'&&n.spo2.textContent==='—'&&n.contact.textContent.includes('手指'),'finger absent');
 check(!n.wavePath.d&&n.quality.textContent.includes('未开启'),'disabled ECG');
 now+=1000;Object.assign(state,{fingerPresent:true,ms:1000,pulseRate:71});await a.sync();
 check(n.averages.textContent.includes('71.0 bpm'),'valid only average');
 now+=1000;state.ppgOnline=false;state.ms+=1000;await a.sync();
 check(n.pulseRate.textContent==='—'&&n.contact.textContent.includes('离线'),'ppg offline');
 now+=1000;state.boot++;state.ms=0;await a.sync();
 check(!n.averages.textContent.includes('71.0'),'new boot clears session');
 return {checks,passed};
}
run(require("fs").readFileSync(require("path").join(__dirname,"../FocusLink-Demo.html"),"utf8")).then(console.log).catch(e=>{console.error(e);process.exitCode=1})
