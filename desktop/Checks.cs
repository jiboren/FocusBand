using System;
using System.Drawing;
using System.Windows.Forms;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading.Tasks;
using System.IO;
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
   if(i==0)gate.armed=true;
   Check(state.mode==modes[i]&&state.session.HasValue);
   Check(gate.Cover==covered[i]);
  }
  Console.WriteLine("PASS: 10 C++ /state fixtures via "+(http?"loopback":"JSON")+"");
 }
 static int n;
 static void Check(bool ok){if(!ok)throw new Exception("check "+(n+1));n++;}
 [STAThread] static void Main(){
  string json="{\"mode\":1,\"boot\":4123456789,\"rev\":7,\"ms\":4000,\"since\":4000,\"goal\":20000,\"snoozeRemainingSec\":0,\"demo\":false,\"task\":\"学习\"}";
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
  string round=json.Replace("\"rev\":7","\"rev\":7,\"session\":1");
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
  var args=Environment.GetCommandLineArgs();
  int replay=Array.IndexOf(args,"--replay");
  if(replay>=0)try{Replay(args[replay+1],Array.IndexOf(args,"--http")>=0);}catch(Exception ex){for(;ex!=null;ex=ex.InnerException)Console.WriteLine(ex.GetType().Name+" "+ex.Message);Environment.Exit(1);}
  if(Array.IndexOf(args,"--ui")>=0){
   using(var d=new Desk())using(var bm=new Bitmap(d.Width,d.Height)){d.DrawToBitmap(bm,new Rectangle(0,0,d.Width,d.Height));Check(d.Controls.Count>=11);
    foreach(Control c in d.Controls)Check(c.Bottom<=d.ClientSize.Height&&c.Right<=d.ClientSize.Width);
   }
   bool left=false;
   using(var f=new Sheet(new Rectangle(0,0,1280,720),delegate{left=true;}))
   using(var bm=new Bitmap(1280,720)){
    f.s=a;f.DrawToBitmap(bm,f.ClientRectangle);Check(f.Controls[0].Bottom<720&&f.TopMost);f.exit();Check(left);
   }
  }
  Console.WriteLine("PASS "+n);
 }
}
