using System;
using System.Drawing;
using System.Windows.Forms;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading.Tasks;
using System.IO;
using System.Reflection;
class Checks {
 // Bind only to an ephemeral loopback port. Never enable the real overlay.
 static Band Fetch(string json){
  var listener=new TcpListener(IPAddress.Loopback,0);listener.Start();
  try{
   var server=Task.Run(delegate{
    using(var client=listener.AcceptTcpClient())
    using(var stream=client.GetStream()){
     stream.ReadTimeout=2500;
     var reader=new StreamReader(stream,Encoding.ASCII);
     if(reader.ReadLine()!="GET /state HTTP/1.1")throw new Exception("Unexpected GET");
     while(!string.IsNullOrEmpty(reader.ReadLine())){}
     byte[] body=Encoding.UTF8.GetBytes(json);
     var head=Encoding.ASCII.GetBytes("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: "+body.Length+"\r\n\r\n");
     stream.Write(head,0,head.Length);stream.Write(body,0,body.Length);
    }
   });
   var data=Band.Read(listener.LocalEndpoint.ToString());
   server.Wait();return data;
  }finally{listener.Stop();}
 }
 static void Replay(string path,bool http){
  var rows=File.ReadAllLines(path);
  var modes=new[]{0,1,2,1,3,1,4,1,5,1};
  var covered=new[]{false,true,false,true,true,true,false,true,false,false};
  Check(rows.Length==modes.Length);
  var gate=new Gate();
  for(int i=0;i<rows.Length;i++){
   Band state=http?Fetch(rows[i]):Band.Parse(rows[i]);gate.Accept(state,i*500);
   if(i==0)Check(gate.TryArm(i*500));
   Check(state.mode==modes[i]&&state.CurrentContract);
   Check(gate.Cover==covered[i]);
  }
  Console.WriteLine("PASS: 10 C++ /state fixtures via "+(http?"loopback":"JSON")+"");
 }
 static int n;
 static void Check(bool ok){if(!ok)throw new Exception("check "+(n+1));n++;}
 // WinForms DrawToBitmap omits children of a hidden top-level form. Compose
 // the controls directly for visual review, never Show() an overlay.
 static void RenderHidden(Form f,Bitmap bm,string skip){
  f.DrawToBitmap(bm,new Rectangle(0,0,bm.Width,bm.Height));
  int x=(f.Width-f.ClientSize.Width)/2,y=f.Height-f.ClientSize.Height-x;
  using(var g=Graphics.FromImage(bm))foreach(Control c in f.Controls){
   if(skip!=null&&c is Button&&c.Text.Contains(skip))continue;
   if(c.Width<=0||c.Height<=0)continue;
   // Native edit controls do not render to a hidden bitmap; draw their contents
   // for geometry review only, not as a substitute for actual keyboard testing.
   if(c is TextBox){using(var brush=new SolidBrush(c.Enabled?Color.White:Color.Gainsboro))g.FillRectangle(brush,x+c.Left,y+c.Top,c.Width,c.Height);TextRenderer.DrawText(g,c.Text,c.Font,new Rectangle(x+c.Left+5,y+c.Top,c.Width-10,c.Height),Color.FromArgb(23,43,38),TextFormatFlags.VerticalCenter|TextFormatFlags.Left);continue;}
   using(var b=new Bitmap(c.Width,c.Height)){c.DrawToBitmap(b,new Rectangle(0,0,b.Width,b.Height));g.DrawImageUnscaled(b,x+c.Left,y+c.Top);}
  }
 }
 [STAThread] static void Main(){
  string json="{\"mode\":1,\"boot\":4123456789,\"rev\":7,\"ms\":4000,\"since\":4000,\"goal\":20000,\"snoozeRemainingSec\":0,\"demo\":false,\"task\":\"学习\",\"session\":1,\"timestampMs\":1000,\"restMs\":0,\"restTargetSec\":10,\"restRemainingSec\":0}";
  var g=new Gate();var a=Band.Parse(json);
  Check(a.boot==4123456789&&a.rev==7&&a.task=="学习");
  g.Accept(a,0);Check(!g.Cover);g.armed=true;Check(g.Cover);
  foreach(int m in new[]{2,1,3,4,1,5,0}){
   a.mode=m;g.Accept(a,100);Check(g.Cover==(m==1||m==3));
  }
  a.mode=1;g.Stop();g.Accept(a,100);g.armed=true;Check(!g.Expired(5099));Check(g.Expired(5100));
  g.Accept(Band.Parse(json),4100);Check(g.Expired(5100));
  g.Accept(a,5200);Check(!g.armed);g.armed=true;
  var b=Band.Parse(json);b.boot++;g.Accept(b,5300);Check(!g.Cover);
  g.armed=true;g.Accept(a,5500);Check(!g.armed);g.Stop();Check(g.last==null&&!g.Cover);
  foreach(var bad in new[]{"{}",json.Replace("false","true"),json.Replace("mode\":1","mode\":6"),json.Replace("20000","0"),json.Replace("4000","-1")}){
   bool rejected=false;try{Band.Parse(bad);}catch{rejected=true;}Check(rejected);
  }
  Check(Desk.Clock(2700000)=="45:00");
  string round=json;
  var first=Band.Parse(round);Check(first.session==1);
  var second=Band.Parse(round.Replace("session\":1","session\":2"));
  g.Stop();g.Accept(first,0);g.armed=true;g.Accept(second,200);
  Check(!g.Cover&&!g.armed&&g.reason.Contains("轮次"));
  g.armed=true;g.Accept(second,3200);g.Protect(5200);
  Check(!g.Cover&&!g.CanArm(5200));
  g.Accept(second,6200);Check(!g.CanArm(6200));
  var resumed=Band.Parse(round.Replace("session\":1","session\":2").Replace("4000","5000"));
  g.Accept(resumed,7200);Check(g.CanArm(7200)&&!g.Cover);
  g.armed=true;g.Protect(12199);Check(g.Cover);
  g.Protect(12200);Check(!g.Cover&&g.waiting);
  g.Accept(Band.Parse(json),12800);Check(!g.armed);
  var end=Band.Parse(json);end.mode=5;g.armed=true;g.Accept(end,12900);
  Check(!g.CanArm(12900)&&!g.armed);
  foreach(var malformed in new[]{round.Replace("session\":1","session\":-1"),round.Replace("session\":1","session\":true"),round.Replace("since\":4000","since\":9000")}){
   bool bad=false;try{Band.Parse(malformed);}catch{bad=true;}Check(bad);
  }
  g.Stop();var stable=Band.Parse(round);g.Accept(stable,0);g.armed=true;
  var regression=Band.Parse(round.Replace("rev\":7","rev\":6"));g.Accept(regression,500);
  Check(!g.Cover&&!g.CanArm(500)&&g.waiting&&g.last.rev==7&&g.reason.Contains("回退"));
  var recover=Band.Parse(round.Replace("4000","6000"));g.Accept(recover,1000);
  Check(g.CanArm(1000)&&!g.Cover);
  g.armed=true;g.Reject("malformed");Check(!g.Cover&&!g.CanArm(1000)&&g.waiting);
  g.Accept(recover,1200);Check(g.CanArm(1200)&&!g.armed);
  var rollback=Band.Parse(round.Replace("4000","3000"));g.armed=true;g.Accept(rollback,1500);
  Check(!g.armed&&g.last.ms==6000&&g.waiting);
  foreach(var bad in new[]{round.Replace("session\":1","session\":4294967296"),round.Replace("session\":1","session\":1.5"),json.Replace("ms\":4000","ms\":4000.5")}){
   bool rejected=false;try{Band.Parse(bad);}catch{rejected=true;}Check(rejected);
  }
  // The exact B contract includes a round and millis timestamp. Older firmware can
  // be inspected without permission to cover the user's desktop.
  string legacy=json.Replace(",\"session\":1,\"timestampMs\":1000","");
  g.Stop();g.Accept(Band.Parse(legacy),0);Check(!g.last.CurrentContract&&!g.TryArm(0)&&!g.Cover&&g.reason.Contains("旧版"));
  g.Stop();g.Accept(Band.Parse(json),0);Check(g.TryArm(0)&&g.Cover);
  g.Accept(Band.Parse(legacy),500);Check(!g.Cover&&g.waiting&&g.last.CurrentContract);
  g.Accept(Band.Parse(json.Replace("timestampMs\":1000","timestampMs\":1500")),1000);Check(!g.Cover&&g.CanArm(1000));
  Check(g.TryArm(1000));g.Disarm("Esc");Check(!g.Cover&&!g.armed&&g.last!=null);g.Accept(Band.Parse(json.Replace("timestampMs\":1000","timestampMs\":1800")),1400);Check(!g.Cover&&g.CanArm(1400));
  // Repeated packets must not authorize a stale idle or rest state; in focus,
  // a fresh timestamp alone is not sufficient if the clock is stalled.
  string idle=json.Replace("mode\":1","mode\":0").Replace("4000","0");
  g.Stop();g.Accept(Band.Parse(idle),0);Check(g.TryArm(0)&&!g.Cover);
  for(int i=1;i<=4;i++)g.Accept(Band.Parse(idle),i*1000);
  Check(g.armed&&g.waiting&&!g.CanArm(4000));g.Accept(Band.Parse(idle),5000);Check(!g.armed&&!g.CanArm(5000)&&g.reason.Contains("重复"));
  g.Accept(Band.Parse(idle.Replace("timestampMs\":1000","timestampMs\":6000")),6000);Check(!g.armed&&g.CanArm(6000));
  g.Stop();g.Accept(Band.Parse(json),0);Check(g.TryArm(0));
  for(int i=1;i<=5;i++)g.Accept(Band.Parse(json.Replace("timestampMs\":1000","timestampMs\":"+(1000+i*1000))),i*1000);
  Check(!g.Cover&&g.reason.Contains("停滞")&&!g.CanArm(5000));
  string fresh=json.Replace("4000","5000").Replace("timestampMs\":1000","timestampMs\":7000");
  g.Accept(Band.Parse(fresh),6000);Check(g.CanArm(6000)&&!g.Cover);Check(g.TryArm(6000)&&g.Cover);
  // Changing round, rejecting an older timestamp or accumulating rest rollback
  // must never silently restore a previously armed overlay.
  g.Accept(Band.Parse(fresh.Replace("session\":1","session\":2").Replace("rev\":7","rev\":8")),6500);Check(!g.Cover&&g.last.session==2&&g.CanArm(6500));
  Check(g.TryArm(6500));g.Accept(Band.Parse(fresh),7000);Check(!g.Cover&&g.last.session==2&&g.reason.Contains("轮次"));
  g.Stop();g.Accept(Band.Parse(json.Replace("timestampMs\":1000","timestampMs\":3000")),0);Check(g.TryArm(0));
  g.Accept(Band.Parse(json),500);Check(!g.Cover&&g.reason.Contains("时间戳"));
  // millis() is unsigned and wraps after long uptime: accept forward wrap.
  g.Stop();g.Accept(Band.Parse(idle.Replace("timestampMs\":1000","timestampMs\":4294967000")),0);Check(g.TryArm(0));
  g.Accept(Band.Parse(idle.Replace("timestampMs\":1000","timestampMs\":200")),500);Check(g.armed&&!g.waiting);
  string rest=json.Replace("mode\":1","mode\":4").Replace("since\":4000","since\":0").Replace("restRemainingSec\":0","restRemainingSec\":8").Replace("restMs\":0","restMs\":2000");
  g.Stop();g.Accept(Band.Parse(rest),0);Check(g.TryArm(0)&&!g.Cover&&g.last.restRemainingSec==8);
  g.Accept(Band.Parse(rest.Replace("restMs\":2000","restMs\":1000")),500);Check(!g.armed&&g.reason.Contains("回退"));
  foreach(var bad in new[]{json.Replace("timestampMs\":1000","timestampMs\":null"),json.Replace("restRemainingSec\":0","restRemainingSec\":11"),json.Replace("restTargetSec\":10","restTargetSec\":3"),json.Replace("restMs\":0","restMs\":-1"),json.Replace("\"学习\"","true"),json.Replace("4123456789","4294967296"),json.Replace("\"demo\":false","\"demo\":\"false\"")}){
   bool rejected=false;try{Band.Parse(bad);}catch{rejected=true;}Check(rejected);
  }
  string canonical;
  foreach(var good in new[]{"192.168.4.1"," 10.0.0.5 ","172.16.0.1","172.31.255.254"})Check(Band.PrivateAddress(good,out canonical)&&canonical!=null);
  foreach(var bad in new[]{"8.8.8.8","172.32.0.1","127.0.0.1","http://192.168.4.1/","192.168.4.1:80","::1", "",null})Check(!Band.PrivateAddress(bad,out canonical));
  var args=Environment.GetCommandLineArgs();
  int render=Array.IndexOf(args,"--render");
  string renderDir=render>=0?args[render+1]:null;
  if(renderDir!=null)Directory.CreateDirectory(renderDir);
  int replay=Array.IndexOf(args,"--replay");
  if(replay>=0)try{Replay(args[replay+1],Array.IndexOf(args,"--http")>=0);}catch(Exception ex){for(;ex!=null;ex=ex.InnerException)Console.WriteLine(ex.GetType().Name+" "+ex.Message);Environment.Exit(1);}
  if(Array.IndexOf(args,"--ui")>=0){
   using(var d=new Desk())using(var bm=new Bitmap(d.Width,d.Height)){d.DrawToBitmap(bm,new Rectangle(0,0,d.Width,d.Height));Check(d.Controls.Count>=11);
    foreach(Control c in d.Controls)Check(c.Bottom<=d.ClientSize.Height&&c.Right<=d.ClientSize.Width);
    bool hasDemo=false,hasCopy=false,hasWeb=false,armDisabled=false;
    foreach(Control c in d.Controls){if(c.Text.Contains("全屏演练"))hasDemo=true;if(c.Text.Contains("复制联调"))hasCopy=true;if(c.Text.Contains("打开手环网页"))hasWeb=true;if(c.Text=="启用强制专注"&&!c.Enabled)armDisabled=true;}
    Check(hasDemo&&hasCopy&&!hasWeb&&armDisabled);
    if(renderDir!=null){
     RenderHidden(d,bm,"紧急解除");bm.Save(Path.Combine(renderDir,"desktop-offline.png"));
     // Render a connected-but-disarmed form without showing any window or polling.
     var type=typeof(Desk);var flags=BindingFlags.Instance|BindingFlags.NonPublic;
     var gUI=(Gate)type.GetField("gate",flags).GetValue(d);
     var t=((System.Diagnostics.Stopwatch)type.GetField("clock",flags).GetValue(d)).ElapsedMilliseconds;
     gUI.Accept(Band.Parse(rest),t);type.GetField("connected",flags).SetValue(d,true);
     type.GetMethod("UpdateUI",flags).Invoke(d,null);Check(!gUI.Cover);
     RenderHidden(d,bm,"全屏演练");bm.Save(Path.Combine(renderDir,"desktop-connected.png"));
    }
   }
   bool left=false;
   using(var f=new Sheet(new Rectangle(0,0,1280,720),delegate{left=true;}))
   using(var bm=new Bitmap(1280,720)){
    f.s=a;f.DrawToBitmap(bm,f.ClientRectangle);Check(f.Controls[0].Bottom<720&&f.TopMost);f.exit();Check(left);
    if(renderDir!=null){RenderHidden(f,bm,null);bm.Save(Path.Combine(renderDir,"overlay-offscreen.png"));}
   }
   foreach(var size in new[]{new Size(320,240),new Size(1024,768),new Size(1366,768),new Size(1920,1080)})using(var f=new Sheet(new Rectangle(0,0,size.Width,size.Height),delegate{})){
    var button=f.Controls[0];Check(button.Left>=0&&button.Top>=0&&button.Right<=size.Width&&button.Bottom<=size.Height);
   }
  }
  Console.WriteLine("PASS "+n);
 }
}
