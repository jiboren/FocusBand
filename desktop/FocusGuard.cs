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
 public string from=null;
 public string task;
 public bool Focus { get {return mode==1||mode==3;} }
 public static Band Parse(string json){
  var d=new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(json);
  if(d==null||!d.ContainsKey("demo")||!object.Equals(d["demo"],false)||!(d["task"] is string))throw new FormatException();
  foreach(string k in "boot rev ms since goal mode snoozeRemainingSec".Split(' ')){
   if(!(d[k] is int||d[k] is long)||Convert.ToInt64(d[k])<0)throw new FormatException();
   Convert.ToUInt32(d[k]);
  }
  object round;
  if(d.TryGetValue("session",out round)&&!(round is int||round is long))throw new FormatException();
  var s=new JavaScriptSerializer().Deserialize<Band>(json);
  if(s.since>s.ms||s.snoozeRemainingSec>86400)throw new FormatException();
  if(s.mode>5||s.mode<0||s.goal<5000||s.goal>86400000||s.task.Length>128)throw new FormatException();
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
 public long seen,progress;
 public bool Cover {get{return armed&&last!=null&&last.Focus;}}
 public bool Expired(long now){return last!=null&&(now-seen>=5000||(last.Focus&&now-progress>=5000));}
 public string reason="";
 public bool CanArm(long now){return last!=null&&!waiting&&!Expired(now)&&last.mode!=5;}
 public void Protect(long now){
  if(!Expired(now))return;
  armed=false;waiting=true;
  reason=now-seen>=5000?"失联满 5 秒":"专注计时停滞";
 }
 public void Accept(Band next,long now){
  Protect(now);
  bool changed=last!=null&&(last.boot!=next.boot||last.session!=next.session);
  string stop=null;
  if(changed)stop=last.boot!=next.boot?"设备已重启或切换":"已切换学习轮次";
  else if(last!=null&&(next.rev<last.rev||next.ms<last.ms))stop="计时或版本回退";
  else if(next.mode==5)stop="本轮已结束";
  else if(last!=null&&last.mode!=0&&next.mode==0)stop="手环计时已重置";
  if(stop!=null){armed=false;reason=stop;}
  if(last==null||changed||!last.Focus||last.ms!=next.ms)progress=now;
  last=next;seen=now;waiting=last.Focus&&now-progress>3000;
 }
 public void Stop(){armed=false;waiting=false;last=null;reason="";}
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
  string hint=stale?"信号中断，失联满 5 秒后自动解除":demo?"演练 20 秒后自动解除":s.mode==3?"请在手环上进入休息或选择稍后提醒":"距离提醒  "+Desk.Clock(s.snoozeRemainingSec>0?s.snoozeRemainingSec*1000:s.goal> s.since?s.goal-s.since:0);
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
 Button connect,arm,demo,open;
 Label detail,feedback;
 string failure="";
 long latency;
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
  Text="FocusLink   ·   强制专注";AutoScaleMode=AutoScaleMode.None;ClientSize=new Size(520,476);StartPosition=FormStartPosition.CenterScreen;
  FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;BackColor=Color.FromArgb(12,44,45);KeyPreview=true;
  Caption("FOCUSLINK     /     智学环",23,14,24);
  Caption("强制专注",52,30,51).ForeColor=Color.White;
  Caption("连接 FocusLink-Study 热点，填入手环串口显示的 IP 地址。",112,15,32);
  ip.Text="192.168.4.1";ip.Font=new Font("Segoe UI",21,GraphicsUnit.Pixel);ip.SetBounds(28,148,260,38);Controls.Add(ip);
  connect=ButtonFor("连接手环",Connect);connect.SetBounds(300,147,190,38);Controls.Add(connect);
  status.SetBounds(28,205,465,32);status.Font=new Font("Microsoft YaHei UI",17,FontStyle.Bold,GraphicsUnit.Pixel);status.ForeColor=Color.White;status.UseMnemonic=false;Controls.Add(status);
  detail=Caption("",239,14,26);feedback=Caption("",266,14,30);
  feedback.ForeColor=Color.FromArgb(255,211,123);
  arm=ButtonFor("启用强制专注",Toggle);arm.SetBounds(28,308,225,48);Controls.Add(arm);
  open=ButtonFor("打开手环网页",OpenDashboard);open.SetBounds(265,308,225,48);Controls.Add(open);
  demo=ButtonFor("全屏演练 20 秒",Demo);demo.SetBounds(265,308,225,48);Controls.Add(demo);
  Caption("启用后，手环开始专注就会遮住所有屏幕。\nEsc 或紧急退出可立即停用联动。失联满 5 秒自动解除。",384,15,65);
  KeyDown+=delegate(object o,KeyEventArgs e){if(e.KeyCode==Keys.Escape)Release();};
  timer.Interval=200;timer.Tick+=delegate{TickNow();};timer.Start();
  FormClosed+=delegate{generation++;timer.Stop();Clear();};UpdateUI();
 }
 void OpenDashboard(){
  if(!connected||gate.last==null||gate.waiting)return;
  try{Process.Start(new ProcessStartInfo("http://"+ip.Text+"/"){UseShellExecute=true});}
  catch{failure="请在浏览器打开 http://"+ip.Text+"/";}
 }
 void Connect(){
  if(connected){Disconnect();return;}
  IPAddress addr;
  if(!IPAddress.TryParse(ip.Text.Trim(),out addr)||addr.AddressFamily!=System.Net.Sockets.AddressFamily.InterNetwork){status.Text="请输入手环的 IPv4 地址";return;}
  var a=addr.GetAddressBytes();
  if(!(a[0]==10||a[0]==192&&a[1]==168||a[0]==172&&a[1]>=16&&a[1]<=31)){status.Text="请使用手环热点的局域网 IP 地址";return;}
  ip.Text=addr.ToString();connected=true;failure="";failures=0;next=0;TickNow();
 }
 void Disconnect(){generation++;connected=sim=polling=false;gate.Stop();failure="";failures=0;Clear();UpdateUI();}
 void Release(){if(sim){Disconnect();return;}gate.armed=false;gate.reason="已手动停用";Clear();UpdateUI();}
 void Toggle(){if(gate.armed){Release();return;}if(gate.CanArm(clock.ElapsedMilliseconds)){gate.reason="";gate.armed=true;UpdateUI();}}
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
    gate.waiting=true;failures++;
    var web=ex as WebException;
    if(web!=null&&web.Response!=null)web.Response.Dispose();
    failure=web!=null||ex is IOException||ex is TimeoutException?"请检查热点和 IP 地址":"请确认已运行 ABC 固件且 demo=false";
   }
  }
  finally{if(token==generation){polling=false;UpdateUI();}}
 }
 void TickNow(){
  long now=clock.ElapsedMilliseconds;
  if(sim){
   if(now-started>=20000){Disconnect();return;}
   gate.Accept(new Band{mode=1,goal=20000,since=(uint)(now-started),ms=(uint)(now-started),task="专注演练"},now);
  }else if(connected){
   gate.Protect(now);
   if(gate.last!=null&&(now-gate.seen>2300||(gate.last.Focus&&now-gate.progress>3000)))gate.waiting=true;
   if(!polling&&now>=next)Poll();
  }
  UpdateUI();
 }
 void UpdateUI(){
  ip.Enabled=!connected&&!sim;connect.Enabled=!sim;connect.Text=connected?"断开连接":"连接手环";
  long now=clock.ElapsedMilliseconds;
  demo.Visible=!connected;demo.Enabled=!sim;
  open.Visible=connected;open.Enabled=gate.last!=null&&!gate.waiting;
  arm.Enabled=!sim&&(gate.armed||gate.CanArm(now));
  arm.Text=gate.armed?"停用强制专注":gate.last!=null&&gate.last.Focus?"启用并立即遮屏":"启用强制专注";
  arm.BackColor=arm.Enabled?Color.FromArgb(174,239,201):Color.FromArgb(158,182,178);
  var s=gate.last;
  if(connected||sim)status.Text=gate.waiting?(gate.reason=="专注计时停滞"?"计时停滞 · 已解除遮罩":"手环未响应 · 正在重试"):s==null?"正在读取 /state …":(sim?"本机演练":"手环在线")+"   ·   "+new[]{"待机","专注","暂停","提醒","休息","已结束"}[s.mode]+"   "+Clock(s.ms)+(gate.armed?"   ·   联动已启用":"   ·   联动未启用");
  else if(!status.Text.StartsWith("请"))status.Text="未连接   ·   可先体验全屏演练";
  detail.Text=!connected?"连接后可打开手环网页，先观察联动状态。":gate.waiting?
   (failures>0?"正在重试  ·  连续失败 "+failures+" 次":"正在等待新的计时数据") :
   s==null?"正在确认设备和数据来源":("响应 "+latency+" ms    ·    版本 #"+s.rev+
    (s.session.HasValue?"    ·    第 "+s.session+" 轮":"    ·    旧版协议")+
    "    ·    "+(s.from=="web"?"网页":s.from=="band"?"手环":s.from=="timer"?"计时器":"初始化"));
  feedback.Text=!connected?"演练使用模拟计时，20 秒后自动恢复桌面。":gate.armed&&gate.waiting?"信号中断，满 5 秒自动解除":
   failure!=""?failure:gate.reason!=""?gate.reason+"  ·  联动已停用":s==null||gate.waiting?"":gate.armed?"联动已启用，等待手环状态":
   s.Focus?"仅查看状态  ·  现在启用将立即遮屏":"仅查看状态  ·  当前无需遮屏";
  if(!gate.Cover){Clear();return;}
  try{
   var screens=Screen.AllScreens;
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
