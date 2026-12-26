const {chromium}=require('playwright'),assert=require('node:assert/strict'),fs=require('node:fs');
(async()=>{
 const browser=await chromium.launch({headless:true,executablePath:process.env.CHROMIUM});
 try{
 const page=await browser.newPage({acceptDownloads:true});
 const errors=[];page.on('pageerror',e=>errors.push(e.message));
 await page.goto(require('node:url').pathToFileURL(require('node:path').resolve(__dirname,'../FocusLink-Demo.html')).href);
 for(const width of [320,390,820,1366]){
 await page.setViewportSize({width,height:840});
 const overflow=await page.evaluate(()=>document.documentElement.scrollWidth-innerWidth);
 console.log(width,overflow);assert.equal(overflow,0)
 }
 await page.click('#movement');assert.equal(await page.innerText('#activity'),'低活动');
 await page.click('#action');await page.click('#jump');await page.click('#action');
 await page.click('#movement');assert.equal(await page.innerText('#activity'),'活动中');
 await page.waitForFunction(()=>document.getElementById('mode').textContent==='专注中',null,{timeout:14500});
 for(const id of ['csv','save']){
 const [download]=await Promise.all([page.waitForEvent('download'),page.click('#'+id)]);
 const out=fs.readFileSync(await download.path(),'utf8');
 assert(out.includes('模拟'));assert(out.includes(id==='csv'?'未观测秒':'平均光学脉率'));console.log(id,out.length)
 }
 const html=fs.readFileSync(require('node:path').resolve(__dirname,'../FocusLink/WebPage.h'),'utf8').split('R"flpage(')[1].split(')flpage"')[0];
 const state={demo:false,mode:1,boot:7,rev:1,task:'联调',memo:'',goal:20000,ms:5000,since:5000,restMs:0,rests:0,skips:0,from:'band',ecgEnabled:false,pulseRate:75,pulseValid:true,ppgValid:true,ppgOnline:true,fingerPresent:true,moving:false,motionValid:true};
 let offline=false,posts=0;
 await page.route('http://focus.test/**',route=>{
  const path=new URL(route.request().url()).pathname;
  if(path==='/')return route.fulfill({contentType:'text/html; charset=utf-8',body:html});
  if(offline)return route.abort();
  if(path==='/control'){
   posts++;
   const cmd=new URLSearchParams(route.request().postData());
   if(posts===1){state.rev++;state.mode=2;return route.fulfill({status:409,body:'stale'})}
   assert.equal(cmd.get('rev'),String(state.rev));assert.equal(cmd.get('boot'),'7');
   state.mode=1;state.from='web';state.rev++;
  }
  return route.fulfill({json:state});
 });
 await page.goto('http://focus.test/');
 const waitText=(id,txt)=>page.waitForFunction(([id,txt])=>document.getElementById(id).textContent.includes(txt),[id,txt],{timeout:5000});
 await waitText('averages','75.0');await page.click('#action');await waitText('mode','已暂停');
 assert.equal(posts,1);await page.click('#action');await waitText('mode','专注中');
 state.pulseValid=false;await page.reload();await waitText('retention','已恢复');await waitText('averages','75.0');
 offline=true;await waitText('net','已断开');assert(await page.isDisabled('#action'));
 state.ms=state.since=17000;offline=false;await waitText('clock','00:17');
 assert.equal(posts,2);console.log('HTTP simulation: conflict, resume, reload, outage, resync passed');
 assert.deepEqual(errors,[]);
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})


