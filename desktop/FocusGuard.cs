using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.Net;
using System.IO;
using System.Text;
using System.Diagnostics;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

class Band {
 public uint boot=0, rev=0, ms, since, goal, snoozeRemainingSec=0;
 public int mode;
 public uint? session=null;
 public uint? timestampMs=null, restMs=null, restRemainingSec=null, restTargetSec=null;
 public string from=null;
 public string task;
 public bool Focus { get {return mode==1||mode==3;} }
 public bool CurrentContract {get{return session.HasValue&&timestampMs.HasValue;}}
 static uint Number(Dictionary<string,object> d,string key){
  object v;if(!d.TryGetValue(key,out v)||!(v is int||v is long))throw new FormatException(key);
  long n=Convert.ToInt64(v);if(n<0||n>uint.MaxValue)throw new FormatException(key);return (uint)n;
 }
 static uint? Optional(Dictionary<string,object> d,string key){return d.ContainsKey(key)?(uint?)Number(d,key):null;}
 public static bool PrivateAddress(string text,out string canonical){
  canonical=null;IPAddress addr; if(string.IsNullOrWhiteSpace(text)||!IPAddress.TryParse(text.Trim(),out addr)||addr.AddressFamily!=System.Net.Sockets.AddressFamily.InterNetwork)return false;
  var a=addr.GetAddressBytes();if(!(a[0]==10||a[0]==192&&a[1]==168||a[0]==172&&a[1]>=16&&a[1]<=31))return false;
  canonical=addr.ToString();return true;
 }
 public static Band Parse(string json){
  var d=new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(json);
  object name,source;
  if(d==null||!d.ContainsKey("demo")||!object.Equals(d["demo"],false)||!d.TryGetValue("task",out name)||!(name is string))throw new FormatException("device state");
  if(d.TryGetValue("from",out source)&&!(source is string))throw new FormatException("from");
  uint mode=Number(d,"mode");if(mode>5)throw new FormatException("mode");
  var s=new Band{mode=(int)mode,boot=Number(d,"boot"),rev=Number(d,"rev"),ms=Number(d,"ms"),since=Number(d,"since"),goal=Number(d,"goal"),snoozeRemainingSec=Number(d,"snoozeRemainingSec"),
   task=(string)name,from=source as string,session=Optional(d,"session"),timestampMs=Optional(d,"timestampMs"),restMs=Optional(d,"restMs"),restRemainingSec=Optional(d,"restRemainingSec"),restTargetSec=Optional(d,"restTargetSec")};
  if(s.since>s.ms||s.snoozeRemainingSec>86400)throw new FormatException();
  if(s.mode>5||s.mode<0||s.goal<5000||s.goal>86400000||s.task.Length>128)throw new FormatException();
  if(s.restRemainingSec.HasValue&&s.restRemainingSec.Value>86400||s.restTargetSec.HasValue&&(s.restTargetSec.Value<4||s.restTargetSec.Value>86400)||
     s.restRemainingSec.HasValue&&s.restTargetSec.HasValue&&s.restRemainingSec.Value>s.restTargetSec.Value)throw new FormatException("rest countdown");
  return s;
 }
 public static Band Read(string ip){
  var r=(HttpWebRequest)WebRequest.Create("http://"+ip+"/state");
  r.Proxy=null;r.AllowAutoRedirect=false;r.Timeout=1400;r.ReadWriteTimeout=1200;
  r.KeepAlive=false;r.Headers[HttpRequestHeader.CacheControl]="no-cache";
  // Bound the entire read, including a response that trickles in slowly.
  using(var timeout=new System.Threading.Timer(_=>r.Abort(),null,2200,-1))
  using(var response=(HttpWebResponse)r.GetResponse()){
   if(response.StatusCode!=HttpStatusCode.OK)throw new FormatException();
   if(!string.IsNullOrEmpty(response.ContentType)&&!response.ContentType.StartsWith("application/json",StringComparison.OrdinalIgnoreCase))throw new FormatException("content type");
   using(var stream=response.GetResponseStream()){
    byte[] bytes=new byte[8193];int length=0,n;
    while((n=stream.Read(bytes,length,bytes.Length-length))>0){
     length+=n;if(length>=bytes.Length)throw new FormatException();
    }
    return Parse(new UTF8Encoding(false,true).GetString(bytes,0,length));
   }
  }
 }
}
class Gate {
 public Band last;
 public bool armed,waiting;
 public long seen,progress,packetProgress;
 public bool Cover {get{return armed&&last!=null&&last.CurrentContract&&last.Focus;}}
 public bool Expired(long now){return last!=null&&(now-seen>=5000||(last.Focus&&now-progress>=5000)||(last.CurrentContract&&now-packetProgress>=5000));}
 public string reason="";
 public bool CanArm(long now){return last!=null&&last.CurrentContract&&!waiting&&!Expired(now)&&now-seen<=2300&&now-packetProgress<=3000&&(!last.Focus||now-progress<=3000)&&last.mode!=5;}
 public bool TryArm(long now){if(!CanArm(now))return false;armed=true;reason="";return true;}
 public void Warn(long now){if(last!=null&&(now-seen>2300||(last.Focus&&now-progress>3000)||(last.CurrentContract&&now-packetProgress>3000)))waiting=true;}
 public void Protect(long now){
  if(!Expired(now))return;
  armed=false;waiting=true;
  reason=now-seen>=5000?"失联满 5 秒":last.Focus&&now-progress>=5000?"专注计时停滞":"设备状态重复超过 5 秒";
 }
 public void Reject(string why){armed=false;waiting=true;reason=why;}
 public void Disarm(string why){armed=false;reason=why;}
 static bool RolledBack(uint oldValue,uint newValue){return unchecked(newValue-oldValue)>0x7fffffffU;}
 public void Accept(Band next,long now){
  Protect(now);
  bool sameBoot=last!=null&&last.boot==next.boot;
  bool changed=last!=null&&(!sameBoot||last.session!=next.session);
  string stop=null;
  if(sameBoot){
   if(last.CurrentContract&&!next.CurrentContract){Reject("设备接口字段突然缺失");return;}
   if(last.session.HasValue&&next.session.HasValue&&RolledBack(last.session.Value,next.session.Value)){Reject("拒绝回退的学习轮次");return;}
   if(last.timestampMs.HasValue&&next.timestampMs.HasValue&&RolledBack(last.timestampMs.Value,next.timestampMs.Value)){Reject("拒绝回退的设备时间戳");return;}
   if(RolledBack(last.rev,next.rev)){Reject("拒绝回退的计时或版本");return;}
  }
  if(changed)stop=last.boot!=next.boot?"设备已重启或切换":"已切换学习轮次";
  else if(last!=null&&(RolledBack(last.rev,next.rev)||next.ms<last.ms||(next.restMs.HasValue&&last.restMs.HasValue&&next.restMs.Value<last.restMs.Value))){
   // Legacy firmware may reset to idle without a separate session identifier.
   if(!next.session.HasValue&&next.mode==0&&last.mode!=0&&next.rev>=last.rev)stop="手环计时已重置";
   else{Reject("拒绝回退的计时或版本");return;}
  }
  else if(next.mode==5)stop="本轮已结束";
  else if(last!=null&&last.mode!=0&&next.mode==0)stop="手环计时已重置";
  if(!next.CurrentContract)stop="旧版接口：仅查看，不能启用遮屏";
  if(stop!=null){armed=false;reason=stop;}
  if(last==null||changed||!last.Focus||last.ms!=next.ms)progress=now;
  if(last==null||changed||last.timestampMs!=next.timestampMs||last.rev!=next.rev||last.mode!=next.mode||last.ms!=next.ms||last.restMs!=next.restMs||last.restRemainingSec!=next.restRemainingSec)packetProgress=now;
  last=next;seen=now;waiting=false;Protect(now);Warn(now);
 }
 public void Stop(){armed=false;waiting=false;last=null;reason="";seen=progress=packetProgress=0;}
}
class Sheet:Form{
 public Band s;public bool demo,stale;
 public Action exit;
 Button leave;
 public Sheet(Rectangle bounds,Action stop){
  exit=stop;DoubleBuffered=true;StartPosition=FormStartPosition.Manual;AutoScaleMode=AutoScaleMode.None;
  FormBorderStyle=FormBorderStyle.None;ShowInTaskbar=false;TopMost=true;Bounds=bounds;
  BackColor=Color.FromArgb(9,35,37);KeyPreview=true;
  leave=Desk.ButtonFor("紧急退出   Esc",stop);leave.BackColor=Color.FromArgb(37,70,72);leave.ForeColor=Color.White;
  Controls.Add(leave);Place();Resize+=delegate{Place();};
  KeyDown+=delegate(object o,KeyEventArgs e){if(e.KeyCode==Keys.Escape)exit();};
  FormClosing+=delegate(object o,FormClosingEventArgs e){if(e.CloseReason==CloseReason.UserClosing&&!Disposing){e.Cancel=true;BeginInvoke(exit);}};
 }
 void Place(){leave.SetBounds((Width-180)/2,Math.Max(0,Height-68),180,42);}
 static void TextAt(Graphics g,string t,float y,float size,Color c,float width){
  using(var f=new Font("Microsoft YaHei UI",size,FontStyle.Bold,GraphicsUnit.Pixel))
  using(var brush=new SolidBrush(c))
  using(var fmt=new StringFormat{Alignment=StringAlignment.Center,LineAlignment=StringAlignment.Center,Trimming=StringTrimming.EllipsisCharacter,FormatFlags=StringFormatFlags.NoWrap})
  g.DrawString(t,f,brush,new RectangleF(10,y-size,width-20,size*2),fmt);
 }
 protected override void OnPaint(PaintEventArgs e){
  base.OnPaint(e);if(s==null)return;
  var g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;
  float w=ClientSize.Width,h=ClientSize.Height,k=Math.Min(1.5f,Math.Min(w/560f,h/680f)),cx=w/2,cy=h*.46f,r=146*k;
  Color mint=Color.FromArgb(165,244,194),muted=Color.FromArgb(162,196,190);
  Color accent=stale||s.mode==3?Color.FromArgb(255,211,123):mint;
  TextAt(g,demo?"FOCUSLINK   /   本机演练":"FOCUSLINK   /   智学环",cy-247*k,16*k,mint,w);
  TextAt(g,string.IsNullOrWhiteSpace(s.task)?"专注学习":s.task,cy-193*k,27*k,Color.White,w);
  using(var p=new Pen(Color.FromArgb(36,73,73),8*k)){
   g.DrawEllipse(p,cx-r,cy-r,2*r,2*r);p.Color=accent;p.StartCap=p.EndCap=LineCap.Round;
   g.DrawArc(p,cx-r,cy-r,2*r,2*r,-90,Math.Min(360f,360f*s.since/s.goal));
  }
  TextAt(g,stale?"正在重连":s.mode==3?"到点提醒":"正在专注",cy-65*k,17*k,accent,w);
  TextAt(g,Desk.Clock(s.ms),cy,49*k,Color.White,w);
  TextAt(g,"累计学习",cy+61*k,15*k,muted,w);
  string hint=stale?"等待新状态，异常持续约 5 秒自动解除":demo?"演练 20 秒后自动解除":s.mode==3?"请在手环上进入休息或选择稍后提醒":"距离提醒  "+Desk.Clock(s.snoozeRemainingSec>0?s.snoozeRemainingSec*1000:s.goal> s.since?s.goal-s.since:0);
  TextAt(g,hint,cy+193*k,19*k,accent,w);
  TextAt(g,"手环暂停、休息或结束时，电脑恢复使用",cy+232*k,14*k,muted,w);
 }
}
class Desk:Form{
 readonly Gate gate=new Gate();
 readonly Stopwatch clock=Stopwatch.StartNew();
 readonly List<Sheet> sheets=new List<Sheet>();
 readonly TextBox ip=new TextBox();
 readonly Label status=new Label();
 readonly Timer timer=new Timer();
 Button connect,arm,demo,stop,copy;
 Label taskLabel,timeLabel,detail,feedback;
 string failure="";
 long latency,copyUntil;
 int failures;
 bool sim,connected,polling;
 int generation;long next,started;
 public static string Clock(uint ms){return (ms/60000).ToString("00")+":"+(ms/1000%60).ToString("00");}
 public static Button ButtonFor(string text,Action fn){
  Button b=new Button{Text=text,Font=new Font("Microsoft YaHei UI",15,GraphicsUnit.Pixel),FlatStyle=FlatStyle.Flat,BackColor=Color.FromArgb(174,239,201),ForeColor=Color.FromArgb(12,58,50),Cursor=Cursors.Hand};
  b.FlatAppearance.BorderSize=0;b.Click+=delegate{fn();};return b;
 }
 Label Caption(string t,int y,int size,int height){
  var l=new Label{Text=t,Font=new Font("Microsoft YaHei UI",size,FontStyle.Regular,GraphicsUnit.Pixel),ForeColor=Color.FromArgb(197,224,217),UseMnemonic=false};
  l.SetBounds(28,y,464,height);Controls.Add(l);return l;
 }
 public Desk(){
  Text="FocusLink   ·   电脑联动";AutoScaleMode=AutoScaleMode.None;ClientSize=new Size(520,554);StartPosition=FormStartPosition.CenterScreen;
  FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;BackColor=Color.FromArgb(12,44,45);KeyPreview=true;
  Caption("FOCUSLINK     /     智学环",23,14,24);
  Caption("电脑联动",52,30,51).ForeColor=Color.White;
  Caption("连接 FocusLink-Study 热点，填入手环串口显示的 IP 地址。",112,15,32);
  ip.Text="192.168.4.1";ip.Font=new Font("Segoe UI",21,GraphicsUnit.Pixel);ip.SetBounds(28,148,260,38);Controls.Add(ip);
  connect=ButtonFor("连接手环",Connect);connect.SetBounds(300,147,190,38);Controls.Add(connect);
  status.SetBounds(28,202,465,32);status.Font=new Font("Microsoft YaHei UI",17,FontStyle.Bold,GraphicsUnit.Pixel);status.ForeColor=Color.White;status.UseMnemonic=false;Controls.Add(status);
  taskLabel=Caption("",236,16,30);taskLabel.AutoEllipsis=true;taskLabel.ForeColor=Color.White;
  timeLabel=Caption("",266,15,28);
  detail=Caption("",297,13,38);feedback=Caption("",335,13,42);
  feedback.ForeColor=Color.FromArgb(255,211,123);
  arm=ButtonFor("启用强制专注",Toggle);arm.SetBounds(28,378,225,48);Controls.Add(arm);
  stop=ButtonFor("紧急解除   Esc",Release);stop.SetBounds(265,378,225,48);stop.BackColor=Color.FromArgb(255,224,191);Controls.Add(stop);
  demo=ButtonFor("全屏演练 20 秒",Demo);demo.SetBounds(265,378,225,48);Controls.Add(demo);
  copy=ButtonFor("复制联调信息",CopyInfo);copy.SetBounds(28,437,464,37);copy.BackColor=Color.FromArgb(37,70,72);copy.ForeColor=Color.White;Controls.Add(copy);
  Caption("启用后，仅专注与到点提醒遮住所有屏幕。暂停、休息、结束时解除。\nEsc 或紧急解除立即停用；失联约 5 秒自动解除。",487,14,58);
  KeyDown+=delegate(object o,KeyEventArgs e){if(e.KeyCode==Keys.Escape)Release();};
  timer.Interval=200;timer.Tick+=delegate{TickNow();};timer.Start();
  FormClosed+=delegate{generation++;timer.Stop();Clear();};UpdateUI();
 }
 void CopyInfo(){
  var s=gate.last;
  var info=new StringBuilder("FocusLink 电脑联动\r\nIP: "+ip.Text+"\r\n");
  info.AppendLine(status.Text).AppendLine(detail.Text).AppendLine(feedback.Text);
  if(s!=null)info.AppendLine("mode="+s.mode+" boot="+s.boot+" session="+(s.session.HasValue?s.session.ToString():"缺失")+" rev="+s.rev+" timestampMs="+(s.timestampMs.HasValue?s.timestampMs.ToString():"缺失")+" ms="+s.ms+" restMs="+(s.restMs.HasValue?s.restMs.ToString():"缺失"));
  try{Clipboard.SetText(info.ToString());copy.Text="已复制连接和协议状态";}
  catch{copy.Text="复制失败，可截图当前窗口";}
  copyUntil=clock.ElapsedMilliseconds+2500;
 }
 void Connect(){
  if(connected){Disconnect();return;}
  string canonical;
  if(!Band.PrivateAddress(ip.Text,out canonical)){status.Text="请输入手环热点的局域网 IPv4 地址";return;}
  ip.Text=canonical;connected=true;failure="";failures=0;next=0;TickNow();
 }
 void Disconnect(){generation++;connected=sim=polling=false;gate.Stop();failure="";failures=0;Clear();UpdateUI();}
 void Release(){if(sim){Disconnect();return;}gate.Disarm("已手动停用");Clear();UpdateUI();}
 void Toggle(){if(gate.armed){Release();return;}if(gate.TryArm(clock.ElapsedMilliseconds))UpdateUI();}
 void Demo(){if(connected)return;sim=true;started=clock.ElapsedMilliseconds;gate.armed=true;TickNow();}
 void Clear(){foreach(var f in sheets)f.Dispose();sheets.Clear();}
 async void Poll(){
  int token=generation;string address=ip.Text;polling=true;long sent=clock.ElapsedMilliseconds;next=sent+1000;
  try{
   var data=await Task.Run(()=>Band.Read(address));
   if(token!=generation)return;
   if(clock.ElapsedMilliseconds-sent>2400)throw new TimeoutException();
   latency=clock.ElapsedMilliseconds-sent;failure="";failures=0;
   gate.Accept(data,clock.ElapsedMilliseconds);
  }catch(Exception ex){
   if(token==generation){
    failures++;
    var web=ex as WebException;
    bool protocolError=web!=null&&web.Status==WebExceptionStatus.ProtocolError;
    var response=web==null?null:web.Response as HttpWebResponse;
    // 4xx and redirects indicate a wrong endpoint/firmware. Temporary 5xx can retry.
    bool incompatible=protocolError&&(response==null||(int)response.StatusCode<500);
    bool transport=!incompatible&&(web!=null||ex is IOException||ex is TimeoutException);
    if(web!=null&&web.Response!=null)web.Response.Dispose();
    if(transport){gate.waiting=true;failure="请检查热点和 IP 地址";}
    else{gate.Reject("状态数据不可信，已解除遮罩");failure="请确认已运行 ABC 固件且 demo=false";}
   }
  }
  finally{if(token==generation){polling=false;UpdateUI();}}
 }
 void TickNow(){
  long now=clock.ElapsedMilliseconds;
  if(sim){
   if(now-started>=20000){Disconnect();return;}
   gate.Accept(new Band{mode=1,goal=20000,since=(uint)(now-started),ms=(uint)(now-started),session=1,timestampMs=(uint)(now-started),task="专注演练"},now);
  }else if(connected){
   gate.Protect(now);
   gate.Warn(now);
   if(!polling&&now>=next)Poll();
  }
  UpdateUI();
 }
 void UpdateUI(){
  ip.Enabled=!connected&&!sim;connect.Enabled=!sim;connect.Text=connected?"断开连接":"连接手环";
  long now=clock.ElapsedMilliseconds;
  demo.Visible=!connected&&!sim;demo.Enabled=!sim;
  stop.Visible=connected||sim;stop.Enabled=gate.armed||sim;copy.Enabled=connected&&!sim;
  if(now>=copyUntil)copy.Text="复制联调信息";
  arm.Enabled=!sim&&(gate.armed||gate.CanArm(now));
  arm.Text=gate.armed?"停用强制专注":gate.last!=null&&gate.last.Focus?"启用并立即遮屏":"启用强制专注";
  arm.BackColor=arm.Enabled?Color.FromArgb(174,239,201):Color.FromArgb(158,182,178);
  var s=gate.last;
  if(connected||sim)status.Text=gate.waiting?(!gate.armed&&gate.reason!=""?"联动已停用 · 正在重试":"等待新状态 · 正在重试"):s==null?"正在读取 /state …":(sim?"本机演练":"手环在线")+"   ·   "+new[]{"待机","专注","暂停","提醒","休息","已结束"}[s.mode]+(gate.armed?"   ·   联动启用":"   ·   未启用");
  else if(!status.Text.StartsWith("请"))status.Text="未连接   ·   可先体验全屏演练";
  taskLabel.Text=s==null?"任务：—":"任务："+(string.IsNullOrWhiteSpace(s.task)?"专注学习":s.task);
  timeLabel.Text=s==null?"累计专注  —   ·   休息  —":"累计专注  "+Clock(s.ms)+(s.mode==4?"   ·   休息剩余  "+(s.restRemainingSec.HasValue?Clock(s.restRemainingSec.Value*1000):"—"):"   ·   累计休息  "+(s.restMs.HasValue?Clock(s.restMs.Value):"—"));
  detail.Text=!connected?(sim?"正在进行独立演练，不接入手环。":"连接后先检查手环状态，无需打开网页。"):
   s==null?"正在确认设备和数据来源":("最近响应 "+latency+" ms    ·    "+Math.Max(0,(now-gate.seen)/1000)+" 秒前    ·    版本 #"+s.rev+"\n"+
    (s.session.HasValue?"第 "+s.session+" 轮":"旧版协议")+"    ·    来源："+(s.from=="web"?"网页":s.from=="band"?"手环":s.from=="timer"?"计时器":"初始化")+(failures>0?"    ·    失败 "+failures+" 次":""));
  feedback.Text=!connected?"演练使用模拟计时，20 秒后自动恢复桌面。":gate.armed&&gate.waiting?"等待新状态，异常持续约 5 秒自动解除。":
   failure!=""?failure+(gate.reason!=""?" · "+gate.reason:""):gate.reason!=""?gate.reason:s==null||gate.waiting?"等待手环状态…":gate.armed?"联动已启用；由手环控制占屏和释放。":
   s.Focus?"仅查看状态 · 启用将立即遮屏。":"仅查看状态 · 启用后手环开始学习才遮屏。";
  if(!gate.Cover){Clear();return;}
  try{
   var screens=Screen.AllScreens;
   if(screens.Length==0)throw new InvalidOperationException("No screen detected");
   if(sheets.Count!=screens.Length)Clear();
   if(sheets.Count==0)foreach(var screen in screens){
    var f=new Sheet(screen.Bounds,Release);sheets.Add(f);f.s=s;f.demo=sim;f.Show();
   }
   for(int i=0;i<sheets.Count;i++){var f=sheets[i];f.Bounds=screens[i].Bounds;f.s=s;f.stale=gate.waiting;f.Invalidate();}
  }catch{Release();status.Text="无法创建全屏窗口，已停用联动";}
 }
 [STAThread] static void Main(){
  Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
  Application.Run(new Desk());
 }
}
