#define USAR_BLE 1

#include <WiFiS3.h>
#include <Servo.h>
#include <EEPROM.h>
#include <LiquidCrystal.h>
#include <math.h>

#if USAR_BLE
#include <ArduinoBLE.h>
#endif

const bool BLOQUEO_AGUANTA_REINICIO = false;

const char RED_NOMBRE[] = "CYBERLOCK";
const char RED_CLAVE[]  = "CyberLock2026";

const char ADMIN_NOMBRE[] = "MANU";
const char ADMIN_PIN[]    = "2005";
const char U2_NOMBRE[]    = "TEACHER";
const char U3_NOMBRE[]    = "GUEST";

const int SERVO_PIN   = 9;
const int ANG_CERRADO = 0;
const int ANG_ABIERTO = 90;

const unsigned long MS_ABIERTA = 15000;

const bool USAR_SENSOR_LUZ = false;
const int  LUZ_PIN    = A0;
const int  LUZ_UMBRAL = 300;

LiquidCrystal pantalla(2, 3, 4, 5, 6, 7);

const byte FILAS = 4;
const byte COLS  = 4;
const byte PIN_FILA[FILAS] = {A1, A2, A3, A4};
const byte PIN_COL[COLS]   = {10, 11, 12, 13};
const char TECLAS[FILAS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

const byte MEMORIA_VERSION = 7;

const int DIR_FIRMA   = 0;
const int DIR_VERSION = 1;
const int DIR_HUECO   = 2;
const int DIR_CUANTOS = 3;
const int DIR_TOTALEV = 4;
const int DIR_VISTOS  = 8;
const int DIR_APERT   = 12;
const int DIR_FALLOS  = 16;
const int DIR_NIVEL   = 20;
const int DIR_SELLO   = 21;
const int DIR_USUARIO = 24;
const int DIR_REG     = 112;

const int USUARIOS  = 6;
const int U_BYTES   = 13;
const int REG_MAX   = 60;
const int REG_BYTES = 9;

const int DIR_MODO    = 660;
const int DIR_IA_AVIS = 661;
const int DIR_IA_N    = 664;
const int DIR_IA_SIN = 668;
const int DIR_IA_COS = 672;
const int DIR_IA_ULT = 676;
const int DIR_IA_EST = 680;

const int EST_BYTES   = 12;
const int EST_HORA    = DIR_IA_EST;
const int EST_FALLOS  = DIR_IA_EST + EST_BYTES;
const int EST_HUECO   = DIR_IA_EST + EST_BYTES * 2;
const int DIR_HORA    = DIR_IA_EST + EST_BYTES * 3;
const int DIR_HUSO    = DIR_HORA + 4;
const int FIN_MEMORIA = DIR_HUSO + 4;

const byte MODO_WIFI = 0;
const byte MODO_BLE  = 1;

const byte EV_ENCENDIDO = 1;
const byte EV_ABIERTA   = 2;
const byte EV_PIN_MAL   = 3;
const byte EV_BLOQUEO   = 4;
const byte EV_PIN_NUEVO = 5;
const byte EV_FORZADA   = 6;
const byte EV_ABIERTA_T = 7;
const byte EV_PIN_MAL_T = 8;
const byte EV_ALTA      = 9;
const byte EV_BAJA      = 10;
const byte EV_NUEVO     = 11;
const byte EV_BORRADO   = 12;
const byte EV_IA_RARO   = 13;
const byte EV_ABIERTA_B = 14;
const byte EV_MODO      = 15;

const byte EV_MAX = 15;

const byte NADIE = 255;

const byte LIBRE   = 0;
const byte CON_PIN = 1;
const byte SIN_PIN = 2;
const byte BORRADO = 3;

const byte ORIGEN_WEB = 0;
const byte ORIGEN_TEC = 1;
const byte ORIGEN_BLE = 2;

const float IA_UMBRAL_Z = 3.0f;
const int   IA_MINIMO   = 8;

const float PISO_HORA   = 0.08f;
const float PISO_FALLOS = 0.50f;
const float PISO_HUECO  = 0.35f;

WiFiServer servidor(80);
Servo cerrojo;

byte modo = MODO_WIFI;

bool          abierta      = false;
unsigned long cuandoAbrio  = 0;
int           fallos       = 0;
int           nivelBloqueo = 0;
unsigned long bloqueoHasta = 0;
String        aviso        = "";

unsigned long horaBase   = 0;
unsigned long horaMillis = 0;
bool          horaPuesta = false;
long          husoSeg    = 0;
int           escritosSesion = 0;

bool luzAntes = false;
int  indiceApertura = -1;
byte tono = 0;
bool admOk = false;

String tecleado      = "";
char   teclaAnterior = 0;
unsigned long teclaMillis = 0;
String lineaArriba   = "";
String lineaAbajo    = "";
bool   turnoWifi     = false;
unsigned long turnoMillis = 0;

bool pideReinicio = false;
byte modoNuevo = 0;

int   iaNormal = -1;
float iaZ[3]   = {0.0f, 0.0f, 0.0f};
bool  iaRaro   = false;
int   fallosDesdeExito = 0;

#if USAR_BLE
BLEService serviCaja("19b10000-e8f2-537e-4f6c-d104768a1214");
BLEStringCharacteristic caracPin("19b10001-e8f2-537e-4f6c-d104768a1214",
                                 BLERead | BLEWrite | BLEWriteWithoutResponse, 16);
BLEStringCharacteristic caracEstado("19b10002-e8f2-537e-4f6c-d104768a1214",
                                    BLERead | BLENotify, 32);
bool bleArrancado = false;
#endif

const char PAGINA[] =R"HTML(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CYBERLOCK</title><style>
*{box-sizing:border-box}
body{background:#000;color:#fff;font-family:system-ui,sans-serif;margin:0;
padding:18px 14px 44px;text-align:center}
.wrap{max-width:860px;margin:0 auto}
h1{color:#ffd400;letter-spacing:5px;font-size:22px;margin:4px 0 2px}
.sub{color:#777;font-size:10px;letter-spacing:3px;margin-bottom:14px}
.cols{display:flex;gap:30px;justify-content:center;align-items:flex-start;flex-wrap:wrap}
.col{flex:1 1 300px;max-width:340px}
.lk{width:70px;height:70px;margin:2px 0}
.lk path,.lk rect{fill:none;stroke:#fff;stroke-width:4;stroke-linecap:round;
stroke-linejoin:round}
#st{font-size:23px;font-weight:700;letter-spacing:2px;margin:0}
#cd{color:#ffd400;font-size:13px;min-height:17px}
#msg{font-size:13px;min-height:34px;margin:4px 0;color:#9a9a9a;line-height:1.4}
#msg.ok{color:#5bd98a}#msg.bad{color:#ff6b6b}
.dead{background:#2a0000;border:1px solid #ff6b6b;color:#ff6b6b;font-size:13px;
padding:10px;border-radius:8px;margin:0 0 12px}
.d{display:inline-block;width:12px;height:12px;border-radius:50%;
border:2px solid #ffd400;margin:0 4px}
.d.on{background:#ffd400}
.pad{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;max-width:230px;
margin:12px auto 0}
button{background:#141414;color:#fff;border:1px solid #333;border-radius:9px;
padding:15px;font-size:18px;font-family:inherit}
.main{background:#ffd400;color:#000;font-weight:700;border:none;width:100%;
max-width:230px;margin-top:9px;letter-spacing:2px;padding:14px}
.dark{background:#141414;color:#fff;border:1px solid #333}
.ghost{display:inline-block;background:none;border:1px solid #333;color:#888;
font-size:12px;padding:9px 14px;margin:14px 4px 0;letter-spacing:1px;
border-radius:8px;text-decoration:none;font-family:inherit}
h2{font-size:11px;letter-spacing:2px;color:#777;font-weight:600;margin:26px 0 8px;
text-transform:uppercase}
.sum{display:flex;gap:8px}
.sc{flex:1;background:#111;border:1px solid #1e1e1e;border-radius:8px;padding:9px 4px}
.sc b{display:block;font-size:19px;color:#fff}
.sc span{font-size:10px;color:#777;letter-spacing:1px}
.meta{font-size:11px;color:#777;margin-top:8px;line-height:1.7}
.seal{display:inline-block;font-size:11px;padding:2px 9px;border-radius:9px;
background:#0d2616;color:#5bd98a}
.seal.no{background:#2a0000;color:#ff6b6b}
.graf{display:flex;align-items:flex-end;justify-content:space-between;gap:5px;
height:66px;margin:4px 0 0}
.bw{flex:1;display:flex;flex-direction:column;align-items:center;gap:4px}
.bar{width:100%;background:#ffd400;border-radius:3px 3px 0 0;min-height:2px}
.bw span{font-size:10px;color:#666}
.hgraf{display:flex;align-items:flex-end;gap:2px;height:50px;margin:4px 0 2px}
.hb{flex:1;background:#3a6ea5;border-radius:2px 2px 0 0;min-height:2px}
.hx{display:flex;justify-content:space-between;font-size:9px;color:#555}
.ub{display:flex;align-items:center;gap:8px;margin:5px 0;font-size:11px}
.ub i{font-style:normal;color:#aaa;width:62px;text-align:left;overflow:hidden;
white-space:nowrap}
.ut{flex:1;background:#141414;border-radius:4px;height:11px;overflow:hidden}
.uf{background:#ffd400;height:100%;border-radius:4px}
.ub b{color:#777;font-weight:600;width:20px;text-align:right}
select{width:100%;background:#141414;border:1px solid #333;color:#fff;
border-radius:8px;padding:9px;font-size:13px;font-family:inherit;margin-bottom:6px}
table{width:100%;border-collapse:collapse;font-size:12px;text-align:left}
td{padding:6px 4px;border-bottom:1px solid #1c1c1c;color:#ccc}
td.t{color:#666;white-space:nowrap;width:1%;padding-right:9px}
td.w{color:#ffd400;white-space:nowrap;width:1%;padding-right:9px}
.new{background:#ffd400;color:#000;border-radius:9px;padding:1px 7px;font-size:11px;
font-weight:700;margin-left:6px}
.box{display:none;max-width:260px;margin:10px auto 0;text-align:left}
.box input,.box select{width:100%;background:#141414;border:1px solid #333;color:#fff;
border-radius:8px;padding:11px;font-size:16px;margin:4px 0 9px;font-family:inherit}
.box label{font-size:11px;color:#888;letter-spacing:1px}
.ai{background:#0c0c0c;border:1px solid #1e1e1e;border-radius:10px;padding:13px;
text-align:left}
.ai p{font-size:11px;color:#777;line-height:1.6;margin:0 0 10px}
.score{font-size:30px;font-weight:700;letter-spacing:1px}
.score.hi{color:#5bd98a}.score.lo{color:#ff6b6b}.score.na{color:#5a5a5a}
.scl{font-size:10px;color:#666;letter-spacing:1px;margin-bottom:10px}
.zs{display:flex;gap:6px;margin:10px 0 2px}
.zs div{flex:1;background:#111;border:1px solid #1e1e1e;border-radius:8px;
padding:8px 3px;text-align:center}
.zs b{display:block;font-size:15px;color:#fff}
.zs b.warn{color:#ffd400}.zs b.bad{color:#ff6b6b}
.zs span{font-size:9px;color:#666;letter-spacing:1px;line-height:1.3;display:block}
.aimeta{font-size:11px;color:#666;line-height:1.7;margin-top:10px}
.aimeta b{color:#aaa;font-weight:600}
.dl{display:flex;gap:8px;margin-top:10px}
.dl a{flex:1;display:block;background:none;border:1px solid #333;color:#888;
font-size:11px;padding:10px 4px;letter-spacing:1px;border-radius:8px;
text-decoration:none;text-align:center}
</style></head><body><div class="wrap">

<h1>CYBERLOCK</h1>
<div class="sub">PASSWORD VAULT &#183; IoT + EDGE AI</div>

<div id="dead" class="dead" style="display:none">No answer from the box.
Check that it is still switched on.</div>

<div class="cols">
<div class="col">

<svg class="lk" viewBox="0 0 48 48"><rect x="9" y="22" width="30" height="20" rx="3"/>
<path id="sh" d="M16 22 V16 a8 8 0 0 1 16 0 V22"/></svg>
<div id="st">---</div>
<div id="cd"></div>
<div id="msg"></div>

<div><span class="d"></span><span class="d"></span>
<span class="d"></span><span class="d"></span></div>

<div class="pad">
<button onclick="k(1)">1</button><button onclick="k(2)">2</button>
<button onclick="k(3)">3</button><button onclick="k(4)">4</button>
<button onclick="k(5)">5</button><button onclick="k(6)">6</button>
<button onclick="k(7)">7</button><button onclick="k(8)">8</button>
<button onclick="k(9)">9</button><button onclick="del()">&larr;</button>
<button onclick="k(0)">0</button><button onclick="clr()">C</button>
</div>

<button class="main" onclick="abre()">OPEN</button>
<button class="main dark" onclick="cierra()">CLOSE NOW</button>

<div>
<button class="ghost" onclick="panel('bp')">MY PIN</button>
<a class="ghost" href="/users">USERS</a>
<button class="ghost" onclick="panel('bb')">BLUETOOTH</button>
</div>

<div id="bp" class="box">
<label>YOUR CURRENT PIN</label><input id="o" type="tel" maxlength="4">
<label>NEW PIN</label><input id="n1b" type="tel" maxlength="4">
<label>REPEAT NEW PIN</label><input id="n2b" type="tel" maxlength="4">
<button class="main" onclick="guarda()">SAVE MY NEW PIN</button>
</div>

<div id="bb" class="box">
<p style="font-size:11px;color:#777;line-height:1.6;margin:0 0 10px">
The radio chip has one antenna shared between WiFi and Bluetooth, so only one can
run at a time. Switching will stop this page. To come back, type your PIN on the
keypad and press B.</p>
<label>YOUR ADMIN PIN</label><input id="bpin" type="tel" maxlength="4">
<button class="main" onclick="aBle()">SWITCH TO BLUETOOTH</button>
</div>

</div>
<div class="col">

<h2>Summary</h2>
<div class="sum">
<div class="sc"><b id="c1">0</b><span>OPENED</span></div>
<div class="sc"><b id="c2">0</b><span>FAILED</span></div>
<div class="sc"><b id="c3">0</b><span>NEW</span></div>
</div>
<div class="meta" id="meta"></div>

<h2>Routine check &#183; on-device AI</h2>
<div class="ai">
<div id="sco" class="score na">--</div>
<div class="scl" id="scl">STILL LEARNING</div>
<p id="aitxt"></p>
<div class="zs">
<div><b id="z1">-</b><span>TIME<br>OF DAY</span></div>
<div><b id="z2">-</b><span>FAILED<br>TRIES</span></div>
<div><b id="z3">-</b><span>GAP SINCE<br>LAST</span></div>
</div>
<div class="aimeta" id="aimeta"></div>
<button class="ghost" style="width:100%;margin:12px 0 0"
onclick="panel('bir')">RESET WHAT IT LEARNED</button>
<div id="bir" class="box">
<label>YOUR ADMIN PIN</label><input id="irp" type="tel" maxlength="4">
<button class="main" onclick="iaReset()">FORGET AND START AGAIN</button>
</div>
</div>

<h2>Opened in the last 7 days</h2>
<div class="graf" id="graf"></div>

<h2>Busiest hours</h2>
<div class="hgraf" id="hgraf"></div>
<div class="hx"><span>00h</span><span>06h</span><span>12h</span>
<span>18h</span><span>23h</span></div>

<h2>Who opens it</h2>
<div id="ugraf"></div>

<h2>Access log<span id="nb" class="new" style="display:none"></span></h2>
<select id="fil" onchange="pinta(ultimo)">
<option value="0">Everything</option>
<option value="1">Only the box opening</option>
<option value="2">Only failed attempts</option>
<option value="3">Only changes to users</option>
</select>
<table id="log"><tr><td>Waiting for the first event.</td></tr></table>
<button class="ghost" onclick="leido()">MARK AS READ</button>

<div class="dl">
<a href="/log.csv">DOWNLOAD THE LOG AS CSV</a>
</div>

</div>
</div>


<script>
const NOMBRE=["","Power on","Opened from phone","Wrong PIN from phone","Locked out",
"PIN changed","Lid forced open","Opened from keypad","Wrong PIN from keypad",
"PIN created for user","PIN deleted","New user added","User removed",
"Unusual access pattern","Opened over Bluetooth","Radio mode changed"];
const GRUPO={2:1,7:1,14:1,3:2,8:2,4:2,6:2,13:2,9:3,10:3,5:3,11:3,12:3};
const $=i=>document.getElementById(i);
let p="",usuarios=[],ultimo=null,visto=0;
function bolas(){document.querySelectorAll(".d").forEach(
(d,i)=>d.className=i<p.length?"d on":"d")}
function k(n){if(p.length<4){p+=n;bolas()}}
function del(){p=p.slice(0,-1);bolas()}
function clr(){p="";bolas()}
function manda(u,b){return fetch(u,{method:"POST",body:b})
.then(r=>r.json()).then(llega)}
function abre(){manda("/open","pin="+p);p="";bolas()}
function cierra(){manda("/close","")}
function leido(){manda("/read","")}
function iaReset(){let v=$("irp").value;
if(v.length!=4){$("msg").textContent="Type your admin PIN first.";
$("msg").className="bad";return}
$("irp").value="";manda("/iareset","adm="+v)}
function aBle(){let v=$("bpin").value;
if(v.length!=4){$("msg").textContent="Type your admin PIN first.";
$("msg").className="bad";return}
$("bpin").value="";manda("/mode","adm="+v)}
function panel(id){let b=$(id);
b.style.display=b.style.display=="block"?"none":"block"}
function guarda(){manda("/pin","old="+$("o").value+"&new1="+$("n1b").value+
"&new2="+$("n2b").value);$("o").value="";$("n1b").value="";$("n2b").value=""}
function cuando(t){if(!t)return "unknown";
let d=new Date(t*1000);
return d.toLocaleDateString([],{day:"2-digit",month:"2-digit"})+" "+
d.toLocaleTimeString([],{hour:"2-digit",minute:"2-digit"})}
function rato(s){
if(s<60)return s+(s==1?" second":" seconds");
let m=Math.floor(s/60);if(m<60)return m+(m==1?" minute":" minutes");
let h=Math.floor(s/3600);if(h<48)return h+(h==1?" hour":" hours");
let d=Math.floor(s/86400);return d+(d==1?" day":" days")}
function grafico(log){
let dias=[],hoy=new Date();hoy.setHours(0,0,0,0);
for(let i=6;i>=0;i--){let d=new Date(hoy);d.setDate(d.getDate()-i);dias.push([d.getTime(),0])}
for(const r of log){if(GRUPO[r[0]]!=1||!r[2])continue;
let f=new Date(r[2]*1000);f.setHours(0,0,0,0);
let g=dias.find(x=>x[0]==f.getTime());if(g)g[1]++}
let max=Math.max(1,...dias.map(x=>x[1]));
$("graf").innerHTML=dias.map(x=>'<div class="bw"><div class="bar" style="height:'+
Math.round(x[1]/max*50)+'px"></div><span>'+
new Date(x[0]).toLocaleDateString([],{weekday:"short"}).slice(0,2)+'</span></div>').join("")}
function horas(log){
let h=new Array(24).fill(0);
for(const r of log){if(!r[2])continue;h[new Date(r[2]*1000).getHours()]++}
let max=Math.max(1,...h);
$("hgraf").innerHTML=h.map(v=>'<div class="hb" style="height:'+
Math.max(2,Math.round(v/max*46))+'px" title="'+v+'"></div>').join("")}
function porUsuario(log){
let c={};
for(const r of log){if(GRUPO[r[0]]!=1)continue;
let n=(r[1]<usuarios.length&&usuarios[r[1]][0])?usuarios[r[1]][0]:"UNKNOWN";
c[n]=(c[n]||0)+1}
let e=Object.entries(c).sort((a,b)=>b[1]-a[1]);
if(!e.length){$("ugraf").innerHTML='<p style="font-size:11px;color:#555">Nobody has opened it yet.</p>';return}
let max=e[0][1];
$("ugraf").innerHTML=e.map(x=>'<div class="ub"><i>'+x[0]+'</i><div class="ut">'+
'<div class="uf" style="width:'+Math.round(x[1]/max*100)+'%"></div></div>'+
'<b>'+x[1]+'</b></div>').join("")}
function hhmm(m){if(m<0)return "--:--";
let h=Math.floor(m/60)%24,q=m%60;
return (h<10?"0":"")+h+":"+(q<10?"0":"")+q}
function zz(id,v,lim){let e=$(id);
if(v<0){e.textContent="-";e.className="";return}
e.textContent=(v/10).toFixed(1);
e.className=v>=lim*10?"bad":(v>=lim*6?"warn":"")}
function ia(s){
let e=$("sco"),l=$("scl"),lim=s.iaz0/10;
$("aitxt").textContent=s.ian<s.iamin
?"The box is learning your routine. After "+s.iamin+" openings it will start checking "+
"each new one. Nothing is sent anywhere: it all happens inside the box."
:"The box compares every opening with your usual routine and flags the odd ones. "+
"It keeps learning from the normal ones. Nothing is sent anywhere.";
zz("z1",s.iaz1,lim);zz("z2",s.iaz2,lim);zz("z3",s.iaz3,lim);
$("aimeta").innerHTML="Learned from <b>"+s.ian+"</b> openings"+
(s.iah>=0?" &#183; usual time around <b>"+hhmm(s.iah)+"</b>":"")+
"<br>Flagged so far: <b>"+s.iaf+"</b> &#183; anything under <b>50%</b> is flagged";
if(s.ian<s.iamin){e.textContent=(s.iamin-s.ian)+"";e.className="score na";
l.textContent="MORE OPENINGS NEEDED";return}
if(s.ianorm<0){e.textContent="--";e.className="score na";
l.textContent="WAITING FOR THE NEXT OPENING";return}
e.textContent=s.ianorm+"%";
e.className="score "+(s.iararo?"lo":"hi");
l.textContent=s.iararo?"THIS ONE LOOKS UNUSUAL":"LOOKS LIKE YOUR ROUTINE"}
function llega(s){visto=Date.now();$("dead").style.display="none";pinta(s)}
function pinta(s){
if(!s)return;ultimo=s;
$("st").textContent=s.open?"UNLOCKED":"LOCKED";
$("st").style.color=s.open?"#ffd400":"#fff";
$("sh").setAttribute("d",s.open?"M24 22 V16 a8 8 0 0 1 16 0 V22":
"M16 22 V16 a8 8 0 0 1 16 0 V22");
document.querySelectorAll(".lk path,.lk rect").forEach(
e=>e.style.stroke=s.open?"#ffd400":"#fff");
$("cd").textContent=s.open&&s.left?"Closes in "+s.left+" s":
(s.wait?"Locked for "+s.wait+" s":"");
$("msg").textContent=s.msg;
$("msg").className=s.tone==1?"ok":(s.tone==2?"bad":"");
$("c1").textContent=s.op;$("c2").textContent=s.fl;$("c3").textContent=s.nw;
$("meta").innerHTML=(s.lw?"Last opened by "+s.lw+", "+cuando(s.lt):"Never opened yet")+
"<br>Running for "+rato(s.up)+
'<br>Log <span class="seal'+(s.sea?"":" no")+'">'+
(s.sea?"sealed and unchanged":"HAS BEEN CHANGED")+"</span>";
$("nb").style.display=s.nw>0?"inline":"none";
if(s.nw>0)$("nb").textContent=s.nw+" new";
usuarios=s.us;
grafico(s.log);horas(s.log);porUsuario(s.log);ia(s);
let f=parseInt($("fil").value),h="";
for(const r of s.log){if(f&&GRUPO[r[0]]!=f)continue;
h+="<tr><td class='t'>"+cuando(r[2])+"</td><td class='w'>"+
(r[1]<usuarios.length?usuarios[r[1]][0]:"")+"</td><td>"+NOMBRE[r[0]]+
(r[3]?" ("+r[3]+" s)":"")+"</td></tr>"}
$("log").innerHTML=h||"<tr><td>Nothing to show here.</td></tr>"}
manda("/time","t="+Math.floor(Date.now()/1000)+
"&tz="+(-new Date().getTimezoneOffset()*60));
setInterval(()=>fetch("/state").then(r=>r.json()).then(llega).catch(()=>{}),1300);
setInterval(()=>{if(visto&&Date.now()-visto>6000)$("dead").style.display="block"},1000);
</script></div></body></html>
)HTML";

const char PAGINA_U[] = R"USERS(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CYBERLOCK users</title><style>
*{box-sizing:border-box}
body{background:#000;color:#fff;font-family:system-ui,sans-serif;margin:0;
padding:18px 14px 44px;text-align:center}
.wrap{max-width:420px;margin:0 auto}
h1{color:#ffd400;letter-spacing:5px;font-size:22px;margin:4px 0 2px}
.sub{color:#777;font-size:10px;letter-spacing:3px;margin-bottom:22px}
.lead{color:#aaa;font-size:14px;line-height:1.6;margin:0 0 16px}
input{width:100%;background:#141414;border:1px solid #333;color:#fff;
border-radius:8px;padding:13px;font-size:17px;font-family:inherit;text-align:center;
margin-bottom:10px}
input.pin{letter-spacing:4px}
.main{background:#ffd400;color:#000;font-weight:700;border:none;width:100%;
letter-spacing:2px;padding:14px;border-radius:9px;font-size:15px;font-family:inherit}
.who{background:#111;border:1px solid #1e1e1e;border-radius:8px;padding:10px;
font-size:13px;color:#777;margin-bottom:18px}
.who b{color:#ffd400}
.card{background:#111;border:1px solid #1e1e1e;border-radius:12px;padding:16px;
margin-bottom:12px;text-align:left}
.name{font-size:17px;font-weight:700;letter-spacing:2px;color:#fff}
.badge{display:inline-block;font-size:11px;padding:3px 10px;border-radius:9px;
margin:8px 0 14px;letter-spacing:1px}
.badge.si{background:#0d2616;color:#5bd98a}
.badge.no{background:#2a2200;color:#ffd400}
.acts{display:flex;gap:8px;flex-wrap:wrap}
.acts button{flex:1 1 40%;background:#191919;color:#ddd;border:1px solid #333;
border-radius:8px;padding:11px 6px;font-size:12px;letter-spacing:1px;
font-family:inherit}
.acts button.dan{color:#ff8f8f;border-color:#4a1f1f}
.form{display:none;margin-top:12px;padding-top:12px;border-top:1px solid #1e1e1e}
h2{font-size:11px;letter-spacing:2px;color:#777;font-weight:600;margin:26px 0 10px;
text-transform:uppercase}
.gone{background:#0d0d0d;border:1px solid #1a1a1a;border-radius:8px;padding:10px 14px;
margin-bottom:8px;text-align:left;font-size:13px;color:#555;letter-spacing:1px}
.gone b{color:#777;font-weight:700}
#msg{font-size:13px;min-height:36px;margin:16px 0 4px;color:#9a9a9a;line-height:1.5}
#msg.ok{color:#5bd98a}#msg.bad{color:#ff6b6b}
.back{display:inline-block;color:#777;font-size:13px;text-decoration:none;
border:1px solid #333;border-radius:8px;padding:11px 20px;margin-top:10px}
.nota{font-size:11px;color:#555;line-height:1.6;margin:14px 0 0}
</style></head><body><div class="wrap">

<h1>CYBERLOCK</h1>
<div class="sub">USER MANAGEMENT</div>

<div id="paso1">
<p class="lead">Only the admin can add people or change their PIN.<br>
Type your admin PIN to continue.</p>
<input id="ap" class="pin" type="tel" maxlength="4" placeholder="----">
<button class="main" onclick="entra()">UNLOCK</button>
</div>

<div id="paso2" style="display:none">
<div class="who">Signed in as <b id="yo">ADMIN</b></div>
<div id="tarjetas"></div>

<div id="zonanueva">
<h2>Add someone</h2>
<div class="card">
<input id="nn" maxlength="8" placeholder="NAME">
<input id="np" class="pin" type="tel" maxlength="4" placeholder="PIN">
<button class="main" onclick="crea()">ADD THIS PERSON</button>
</div>
</div>

<div id="zonabaja"></div>
</div>

<div id="msg"></div>
<a class="back" href="/">Back to the box</a>

<script>
const $=i=>document.getElementById(i);
let clave="",dentro=false,previo="";
function pon(s){$("msg").textContent=s.msg;
$("msg").className=s.tone==1?"ok":(s.tone==2?"bad":"")}
function manda(u,b){return fetch(u,{method:"POST",body:b}).then(r=>r.json())}
function entra(){
let v=$("ap").value;
if(v.length!=4){$("msg").textContent="Type the four digits first.";
$("msg").className="bad";return}
manda("/check","adm="+v).then(s=>{pon(s);
if(s.adm){clave=v;dentro=true;$("paso1").style.display="none";
$("paso2").style.display="block";$("ap").value="";dibuja(s)}
else $("ap").value=""})}
function dibuja(s){
let us=s.us,firma=JSON.stringify(us);
if(firma==previo)return;
previo=firma;
$("yo").textContent=us[0][0];
let h="",libres=0,fuera="";
for(let i=1;i<us.length;i++){
let e=us[i][1];
if(e==0){libres++;continue}
if(e==3){fuera+='<div class="gone"><b>'+us[i][0]+'</b> &#183; removed</div>';continue}
h+='<div class="card"><div class="name">'+us[i][0]+'</div>'+
'<div class="badge '+(e==1?"si":"no")+'">'+
(e==1?"Can open the box":"No PIN yet")+'</div>'+
'<div class="acts"><button onclick="despliega('+i+')">'+
(e==1?"CHANGE PIN":"GIVE A PIN")+'</button>'+
(e==1?'<button onclick="quita('+i+')">REMOVE PIN</button>':'')+
'<button class="dan" onclick="borra('+i+')">DELETE USER</button>'+
'</div><div class="form" id="f'+i+'">'+
'<input id="p'+i+'" class="pin" type="tel" maxlength="4" placeholder="----">'+
'<button class="main" onclick="guarda('+i+')">SAVE</button></div></div>'}
$("tarjetas").innerHTML=h||'<p class="lead">Nobody else yet.</p>';
$("zonanueva").style.display=libres?"block":"none";
$("zonabaja").innerHTML=fuera?'<h2>No longer here</h2>'+fuera+
'<p class="nota">Their name stays so the log keeps telling the truth about who did what. Their slot is not given to anyone else.</p>':"";}
function despliega(i){let f=$("f"+i);
f.style.display=f.style.display=="block"?"none":"block"}
function guarda(i){let v=$("p"+i).value;
if(v.length!=4){$("msg").textContent="A PIN is four digits.";
$("msg").className="bad";return}
manda("/user","act=pin&adm="+clave+"&who="+i+"&pin="+v).then(s=>{pon(s);
previo="";dibuja(s)})}
function quita(i){manda("/user","act=pin&adm="+clave+"&who="+i+"&pin=")
.then(s=>{pon(s);previo="";dibuja(s)})}
function borra(i){
manda("/user","act=del&adm="+clave+"&who="+i).then(s=>{pon(s);previo="";dibuja(s)})}
function crea(){
let n=$("nn").value.toUpperCase().replace(/[^A-Z0-9]/g,"");
let p=$("np").value;
if(n.length<2){$("msg").textContent="Type a name first, at least two letters.";
$("msg").className="bad";return}
if(p.length!=4){$("msg").textContent="A PIN is four digits.";
$("msg").className="bad";return}
manda("/user","act=new&adm="+clave+"&name="+n+"&pin="+p).then(s=>{pon(s);
$("nn").value="";$("np").value="";previo="";dibuja(s)})}
setInterval(()=>{if(dentro)fetch("/state").then(r=>r.json())
.then(dibuja).catch(()=>{})},2500);
</script></div></body></html>
)USERS";

void decir(String t, byte k) { aviso = t; tono = k; }

unsigned int mezcla(unsigned int h, byte b) {
  h ^= b;
  h = ((h << 5) | (h >> 11)) & 0xFFFF;
  h = (h + 0x9E37) & 0xFFFF;
  return h;
}

unsigned long leerL(int dir) {
  unsigned long v = 0;
  for (int b = 0; b < 4; b++) v |= ((unsigned long)EEPROM.read(dir + b)) << (8 * b);
  return v;
}

void escribirL(int dir, unsigned long v) {
  for (int b = 0; b < 4; b++) EEPROM.write(dir + b, (byte)((v >> (8 * b)) & 0xFF));
}

unsigned int leerE(int dir) {
  return EEPROM.read(dir) | (EEPROM.read(dir + 1) << 8);
}

void escribirE(int dir, unsigned int v) {
  EEPROM.write(dir, v & 0xFF);
  EEPROM.write(dir + 1, (v >> 8) & 0xFF);
}

unsigned int selloBase() {
  return EEPROM.read(DIR_SELLO) | (EEPROM.read(DIR_SELLO + 1) << 8);
}

unsigned int selloGuardado(int idx) {
  int d = DIR_REG + idx * REG_BYTES;
  return EEPROM.read(d + 7) | (EEPROM.read(d + 8) << 8);
}

unsigned int calcSello(int dir, unsigned int prev) {
  unsigned int h = prev;
  for (int i = 0; i < 6; i++) h = mezcla(h, EEPROM.read(dir + i));
  return h;
}

bool integridad() {
  int hueco = EEPROM.read(DIR_HUECO);
  int cuantos = EEPROM.read(DIR_CUANTOS);
  if (cuantos > REG_MAX) return false;
  unsigned int prev = selloBase();
  for (int i = 0; i < cuantos; i++) {
    int idx = (hueco - cuantos + i + REG_MAX * 2) % REG_MAX;
    unsigned int sel = calcSello(DIR_REG + idx * REG_BYTES, prev);
    if (sel != selloGuardado(idx)) return false;
    prev = sel;
  }
  return true;
}

int dirUsuario(int i) { return DIR_USUARIO + i * U_BYTES; }

String nombreDe(int i) {
  if (i < 0 || i >= USUARIOS) return "";
  String s = "";
  for (int c = 0; c < 8; c++) {
    char ch = EEPROM.read(dirUsuario(i) + 1 + c);
    if (ch == 0) break;
    s += ch;
  }
  return s;
}

String pinDe(int i) {
  String s = "";
  for (int c = 0; c < 4; c++) s += (char)EEPROM.read(dirUsuario(i) + 9 + c);
  return s;
}

byte estadoDe(int i) {
  if (i < 0 || i >= USUARIOS) return LIBRE;
  return EEPROM.read(dirUsuario(i));
}

bool tienePin(int i) { return estadoDe(i) == CON_PIN; }

int huecoLibre() {
  for (int i = 1; i < USUARIOS; i++) if (estadoDe(i) == LIBRE) return i;
  return -1;
}

void ponerNombre(int i, const char *n) {
  for (int c = 0; c < 8; c++) EEPROM.write(dirUsuario(i) + 1 + c, (c < (int)strlen(n)) ? n[c] : 0);
}

void ponerPin(int i, String pin) {
  if (pin.length() == 4) {
    for (int c = 0; c < 4; c++) EEPROM.write(dirUsuario(i) + 9 + c, pin[c]);
    EEPROM.write(dirUsuario(i), CON_PIN);
  } else {
    for (int c = 0; c < 4; c++) EEPROM.write(dirUsuario(i) + 9 + c, 0);
    EEPROM.write(dirUsuario(i), SIN_PIN);
  }
}

int usuarioPorPin(String pin) {
  if (pin.length() != 4) return -1;
  for (int i = 0; i < USUARIOS; i++)
    if (tienePin(i) && pinDe(i) == pin) return i;
  return -1;
}

bool adminDeFabrica() { return tienePin(0) && pinDe(0) == String(ADMIN_PIN); }

void iaOlvidar();

void memoriaIniciar() {
  if (EEPROM.read(DIR_FIRMA) != 0xC1 || EEPROM.read(DIR_VERSION) != MEMORIA_VERSION) {
    for (int d = 0; d < FIN_MEMORIA; d++) EEPROM.write(d, 0);
    EEPROM.write(DIR_FIRMA, 0xC1);
    EEPROM.write(DIR_VERSION, MEMORIA_VERSION);
    ponerNombre(0, ADMIN_NOMBRE); ponerPin(0, String(ADMIN_PIN));
    ponerNombre(1, U2_NOMBRE);    ponerPin(1, "");
    ponerNombre(2, U3_NOMBRE);    ponerPin(2, "");
    for (int i = 3; i < USUARIOS; i++) {
      ponerNombre(i, "");
      EEPROM.write(dirUsuario(i), LIBRE);
    }
    EEPROM.write(DIR_SELLO, 0x0C);
    EEPROM.write(DIR_SELLO + 1, 0xC1);
    EEPROM.write(DIR_MODO, MODO_WIFI);
    escribirE(DIR_IA_AVIS, 0);
    iaOlvidar();
  }

  modo = EEPROM.read(DIR_MODO);
  if (modo > MODO_BLE) modo = MODO_WIFI;

  nivelBloqueo = EEPROM.read(DIR_NIVEL);
  if (nivelBloqueo > 3) nivelBloqueo = 0;
  if (BLOQUEO_AGUANTA_REINICIO && nivelBloqueo > 0) bloqueoHasta = 30000;
  else nivelBloqueo = 0;
}

unsigned long ahora() {
  if (!horaPuesta) return 0;
  return horaBase + (millis() - horaMillis) / 1000;
}

void guardarHora() {
  if (!horaPuesta) return;
  escribirL(DIR_HORA, ahora());
  escribirL(DIR_HUSO, (unsigned long)(husoSeg + 50400L));
}

void recuperarHora() {
  unsigned long t = leerL(DIR_HORA);
  if (t < 1700000000UL || t > 2500000000UL) return;
  horaBase   = t;
  horaMillis = millis();
  horaPuesta = true;
  unsigned long h = leerL(DIR_HUSO);
  if (h <= 100800UL) husoSeg = (long)h - 50400L;
}

int apuntar(byte ev, byte quien) {
  int hueco = EEPROM.read(DIR_HUECO);
  int cuantos = EEPROM.read(DIR_CUANTOS);
  if (hueco < 0 || hueco >= REG_MAX) hueco = 0;
  int dir = DIR_REG + hueco * REG_BYTES;
  unsigned int prev = (cuantos == 0) ? selloBase()
                    : selloGuardado((hueco - 1 + REG_MAX) % REG_MAX);
  if (cuantos >= REG_MAX) {
    unsigned int viejo = selloGuardado(hueco);
    EEPROM.write(DIR_SELLO, viejo & 0xFF);
    EEPROM.write(DIR_SELLO + 1, (viejo >> 8) & 0xFF);
  }
  EEPROM.write(dir, ev);
  EEPROM.write(dir + 1, quien);
  escribirL(dir + 2, ahora());
  EEPROM.write(dir + 6, 0);
  unsigned int sel = calcSello(dir, prev);
  EEPROM.write(dir + 7, sel & 0xFF);
  EEPROM.write(dir + 8, (sel >> 8) & 0xFF);
  EEPROM.write(DIR_HUECO, (hueco + 1) % REG_MAX);
  if (cuantos < REG_MAX) EEPROM.write(DIR_CUANTOS, cuantos + 1);
  escribirL(DIR_TOTALEV, leerL(DIR_TOTALEV) + 1);
  if (escritosSesion < REG_MAX) escritosSesion++;
  return hueco;
}

float leerF(int dir) {
  union { float f; byte b[4]; } u;
  for (int i = 0; i < 4; i++) u.b[i] = EEPROM.read(dir + i);
  if (isnan(u.f) || isinf(u.f)) return 0.0f;
  return u.f;
}

void escribirF(int dir, float v) {
  union { float f; byte b[4]; } u;
  u.f = v;
  for (int i = 0; i < 4; i++) EEPROM.write(dir + i, u.b[i]);
}

float zDe(int est, float x, float piso) {
  float n = leerF(est);
  if (n < 2.0f) return 0.0f;
  float media = leerF(est + 4);
  float m2    = leerF(est + 8);
  float sd = sqrtf(m2 / (n - 1.0f));
  if (sd < piso) sd = piso;
  float z = (x - media) / sd;
  return z < 0.0f ? -z : z;
}

void aprenderEn(int est, float x) {
  float n     = leerF(est) + 1.0f;
  float media = leerF(est + 4);
  float m2    = leerF(est + 8);
  float d = x - media;
  media += d / n;
  m2 += d * (x - media);
  escribirF(est, n);
  escribirF(est + 4, media);
  escribirF(est + 8, m2);
}

float anguloDelDia(unsigned long t) {
  long s = (long)((t + husoSeg) % 86400UL);
  if (s < 0) s += 86400L;
  return 6.2831853f * (s / 86400.0f);
}

int horaTipica() {
  if (leerL(DIR_IA_N) == 0) return -1;
  float ms = leerF(DIR_IA_SIN), mc = leerF(DIR_IA_COS);
  if (ms * ms + mc * mc < 0.0004f) return -1;
  float a = atan2f(ms, mc);
  if (a < 0) a += 6.2831853f;
  return (int)(a / 6.2831853f * 1440.0f);
}

void iaOlvidar() {
  escribirL(DIR_IA_N, 0);
  escribirF(DIR_IA_SIN, 0.0f);
  escribirF(DIR_IA_COS, 0.0f);
  escribirL(DIR_IA_ULT, 0);
  for (int k = 0; k < 3; k++) {
    escribirF(DIR_IA_EST + k * EST_BYTES, 0.0f);
    escribirF(DIR_IA_EST + k * EST_BYTES + 4, 0.0f);
    escribirF(DIR_IA_EST + k * EST_BYTES + 8, 0.0f);
  }
  iaNormal = -1;
  iaRaro = false;
  for (int k = 0; k < 3; k++) iaZ[k] = -1.0f;
}

void iaRevisar() {
  if (!horaPuesta) { iaNormal = -1; iaRaro = false; return; }

  unsigned long t = ahora();
  float ang = anguloDelDia(t);
  float s = sinf(ang), c = cosf(ang);

  unsigned long n   = leerL(DIR_IA_N);
  unsigned long ult = leerL(DIR_IA_ULT);
  float ms = leerF(DIR_IA_SIN), mc = leerF(DIR_IA_COS);

  float dist = (n == 0) ? 0.0f : sqrtf((s - ms) * (s - ms) + (c - mc) * (c - mc));
  float fall = (float)fallosDesdeExito;
  float hueco = (ult > 0 && t > ult) ? (t - ult) / 3600.0f : 0.0f;
  if (hueco > 720.0f) hueco = 720.0f;
  hueco = log1pf(hueco);

  if (n >= (unsigned long)IA_MINIMO) {
    iaZ[0] = zDe(EST_HORA,   dist,  PISO_HORA);
    iaZ[1] = zDe(EST_FALLOS, fall,  PISO_FALLOS);
    iaZ[2] = zDe(EST_HUECO,  hueco, PISO_HUECO);
    float peor = iaZ[0];
    if (iaZ[1] > peor) peor = iaZ[1];
    if (iaZ[2] > peor) peor = iaZ[2];
    iaRaro = (peor >= IA_UMBRAL_Z);
    float r = peor / IA_UMBRAL_Z;
    int v = 100 - (int)(50.0f * r * r + 0.5f);
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    iaNormal = v;
  } else {
    iaZ[0] = iaZ[1] = iaZ[2] = -1.0f;
    iaRaro = false;
    iaNormal = -1;
  }

  aprenderEn(EST_HORA,   dist);
  aprenderEn(EST_FALLOS, fall);
  aprenderEn(EST_HUECO,  hueco);
  float k = 1.0f / (float)(n + 1);
  escribirF(DIR_IA_SIN, ms + (s - ms) * k);
  escribirF(DIR_IA_COS, mc + (c - mc) * k);
  escribirL(DIR_IA_N, n + 1);
  escribirL(DIR_IA_ULT, t);
}

void resellarUltimos(int n) {
  int hueco = EEPROM.read(DIR_HUECO);
  int cuantos = EEPROM.read(DIR_CUANTOS);
  if (cuantos > REG_MAX) return;
  if (n > cuantos) n = cuantos;
  for (int i = n - 1; i >= 0; i--) {
    int idx = (hueco - 1 - i + REG_MAX * 2) % REG_MAX;
    int pos = cuantos - 1 - i;
    unsigned int prev = (pos == 0) ? selloBase()
                                   : selloGuardado((idx - 1 + REG_MAX) % REG_MAX);
    unsigned int sel = calcSello(DIR_REG + idx * REG_BYTES, prev);
    EEPROM.write(DIR_REG + idx * REG_BYTES + 7, sel & 0xFF);
    EEPROM.write(DIR_REG + idx * REG_BYTES + 8, (sel >> 8) & 0xFF);
  }
}

String registroJson() {
  int hueco = EEPROM.read(DIR_HUECO);
  int cuantos = EEPROM.read(DIR_CUANTOS);
  if (cuantos > REG_MAX) cuantos = REG_MAX;
  String s = "";
  s.reserve(REG_MAX * 36);
  for (int i = 0; i < cuantos; i++) {
    int idx = (hueco - 1 - i + REG_MAX * 2) % REG_MAX;
    int dir = DIR_REG + idx * REG_BYTES;
    byte ev = EEPROM.read(dir);
    if (ev < 1 || ev > EV_MAX) continue;
    if (s.length() > 0) s += ",";
    s += "[" + String(ev) + "," + String(EEPROM.read(dir + 1)) + ","
       + String(leerL(dir + 2)) + "," + String(EEPROM.read(dir + 6)) + "]";
  }
  return s;
}

void ultimaApertura(String &quien, unsigned long &cuando) {
  quien = ""; cuando = 0;
  int hueco = EEPROM.read(DIR_HUECO);
  int cuantos = EEPROM.read(DIR_CUANTOS);
  for (int i = 0; i < cuantos; i++) {
    int idx = (hueco - 1 - i + REG_MAX * 2) % REG_MAX;
    int dir = DIR_REG + idx * REG_BYTES;
    byte ev = EEPROM.read(dir);
    if (ev == EV_ABIERTA || ev == EV_ABIERTA_T || ev == EV_ABIERTA_B) {
      quien = nombreDe(EEPROM.read(dir + 1));
      cuando = leerL(dir + 2);
      return;
    }
  }
}

void cerrar() {
  cerrojo.write(ANG_CERRADO);
  if (abierta && indiceApertura >= 0) {
    unsigned long seg = (millis() - cuandoAbrio) / 1000;
    if (seg > 255) seg = 255;
    EEPROM.write(DIR_REG + indiceApertura * REG_BYTES + 6, (byte)seg);
    indiceApertura = -1;
  }
  abierta = false;
}

String campo(String cuerpo, String clave) {
  String busca = clave + "=";
  int p = cuerpo.indexOf(busca);
  if (p < 0) return "";
  p += busca.length();
  int f = cuerpo.indexOf('&', p);
  String v = (f < 0) ? cuerpo.substring(p) : cuerpo.substring(p, f);
  v.trim();
  return v;
}

bool soloNumeros(String s) {
  if (s.length() != 4) return false;
  for (int i = 0; i < 4; i++) if (s[i] < '0' || s[i] > '9') return false;
  return true;
}

void contarFallo(byte ev) {
  fallos++;
  fallosDesdeExito++;
  escribirL(DIR_FALLOS, leerL(DIR_FALLOS) + 1);
  apuntar(ev, NADIE);
  if (fallos >= 3) {
    fallos = 0;
    nivelBloqueo++;
    if (nivelBloqueo > 3) nivelBloqueo = 3;
    EEPROM.write(DIR_NIVEL, (byte)nivelBloqueo);
    unsigned long seg = 30;
    if (nivelBloqueo == 2) seg = 120;
    if (nivelBloqueo >= 3) seg = 600;
    bloqueoHasta = millis() + seg * 1000;
    decir("Too many tries. Locked for " + String(seg) + " seconds.", 2);
    apuntar(EV_BLOQUEO, NADIE);
  }
}

void intentarAbrir(String pin, byte origen) {
  if (millis() < bloqueoHasta) { decir("Locked. Please wait.", 2); return; }
  int u = usuarioPorPin(pin);
  if (u >= 0) {
    cerrojo.write(ANG_ABIERTO);
    abierta      = true;
    cuandoAbrio  = millis();
    fallos       = 0;
    nivelBloqueo = 0;
    EEPROM.write(DIR_NIVEL, 0);
    decir("Access granted. Hello " + nombreDe(u) + ".", 1);
    escribirL(DIR_APERT, leerL(DIR_APERT) + 1);
    byte ev = EV_ABIERTA;
    if (origen == ORIGEN_TEC) ev = EV_ABIERTA_T;
    if (origen == ORIGEN_BLE) ev = EV_ABIERTA_B;
    indiceApertura = apuntar(ev, (byte)u);

    iaRevisar();
    guardarHora();
    fallosDesdeExito = 0;
    if (iaRaro) {
      escribirE(DIR_IA_AVIS, leerE(DIR_IA_AVIS) + 1);
      apuntar(EV_IA_RARO, (byte)u);
      decir("Open, but this does not look like the usual routine.", 2);
    }
    return;
  }
  fallos++;
  decir("Wrong PIN", 2);
  contarFallo(origen == ORIGEN_TEC ? EV_PIN_MAL_T : EV_PIN_MAL);
}

void comprobarAdmin(String cuerpo) {
  admOk = false;
  if (millis() < bloqueoHasta) { decir("Locked. Please wait.", 2); return; }
  if (usuarioPorPin(campo(cuerpo, "adm")) == 0) {
    admOk = true;
    fallos = 0;
    decir("Welcome, " + nombreDe(0) + ".", 1);
    return;
  }
  decir("That is not the admin PIN", 2);
  contarFallo(EV_PIN_MAL);
}

void cambiarPin(String cuerpo) {
  if (millis() < bloqueoHasta) { decir("Locked. Please wait.", 2); return; }
  String vieja = campo(cuerpo, "old");
  String n1    = campo(cuerpo, "new1");
  String n2    = campo(cuerpo, "new2");
  int u = usuarioPorPin(vieja);
  if (u < 0) { decir("Current PIN is wrong", 2); apuntar(EV_PIN_MAL, NADIE); return; }
  if (!soloNumeros(n1)) { decir("The new PIN must be 4 digits", 2); return; }
  if (n1 != n2)         { decir("The two new PINs are not the same", 2); return; }
  if (usuarioPorPin(n1) >= 0) { decir("Another user already has that PIN", 2); return; }
  ponerPin(u, n1);
  decir("PIN changed for " + nombreDe(u), 1);
  apuntar(EV_PIN_NUEVO, (byte)u);
}

String limpiarNombre(String n) {
  String r = "";
  n.toUpperCase();
  for (unsigned int i = 0; i < n.length() && r.length() < 8; i++) {
    char c = n[i];
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) r += c;
  }
  return r;
}

void gestionarUsuario(String cuerpo) {
  if (millis() < bloqueoHasta) { decir("Locked. Please wait.", 2); return; }
  if (usuarioPorPin(campo(cuerpo, "adm")) != 0) {
    decir("Admin PIN is wrong", 2);
    contarFallo(EV_PIN_MAL);
    return;
  }
  String act = campo(cuerpo, "act");
  String nue = campo(cuerpo, "pin");

  if (act == "new") {
    String nom = limpiarNombre(campo(cuerpo, "name"));
    if (nom.length() < 2) { decir("Type a name with at least two letters", 2); return; }
    if (!soloNumeros(nue)) { decir("The PIN must be 4 digits", 2); return; }
    if (usuarioPorPin(nue) >= 0) { decir("Another user already has that PIN", 2); return; }
    int hueco = huecoLibre();
    if (hueco < 0) { decir("No free slots left for a new person", 2); return; }
    ponerNombre(hueco, nom.c_str());
    ponerPin(hueco, nue);
    decir(nom + " can open the box now", 1);
    apuntar(EV_NUEVO, (byte)hueco);
    return;
  }

  int quien = campo(cuerpo, "who").toInt();
  if (quien < 1 || quien >= USUARIOS) { decir("That user does not exist", 2); return; }
  if (estadoDe(quien) == LIBRE || estadoDe(quien) == BORRADO) {
    decir("That user does not exist", 2);
    return;
  }

  if (act == "del") {
    String nom = nombreDe(quien);
    for (int c = 0; c < 4; c++) EEPROM.write(dirUsuario(quien) + 9 + c, 0);
    EEPROM.write(dirUsuario(quien), BORRADO);
    decir(nom + " has been removed", 1);
    apuntar(EV_BORRADO, (byte)quien);
    return;
  }

  if (nue.length() == 0) {
    ponerPin(quien, "");
    decir(nombreDe(quien) + " can no longer open the box", 1);
    apuntar(EV_BAJA, (byte)quien);
    return;
  }
  if (!soloNumeros(nue)) { decir("The PIN must be 4 digits", 2); return; }
  if (usuarioPorPin(nue) >= 0) { decir("Another user already has that PIN", 2); return; }
  ponerPin(quien, nue);
  decir(nombreDe(quien) + " can open the box now", 1);
  apuntar(EV_ALTA, (byte)quien);
}

void reiniciarIa(String cuerpo) {
  if (usuarioPorPin(campo(cuerpo, "adm")) != 0) {
    decir("Admin PIN is wrong", 2);
    contarFallo(EV_PIN_MAL);
    return;
  }
  iaOlvidar();
  escribirE(DIR_IA_AVIS, 0);
  decir("The box has forgotten the routine. It starts learning again now.", 1);
}

void pedirCambioRadio(String cuerpo) {
  if (usuarioPorPin(campo(cuerpo, "adm")) != 0) {
    decir("Admin PIN is wrong", 2);
    contarFallo(EV_PIN_MAL);
    return;
  }
#if USAR_BLE
  guardarHora();
  EEPROM.write(DIR_MODO, MODO_BLE);
  apuntar(EV_MODO, 0);
  modoNuevo = MODO_BLE;
  pideReinicio = true;
  decir("Bluetooth mode saved. Switch the box off and on again.", 1);
#else
  decir("This build was compiled without Bluetooth.", 2);
#endif
}

void ponerHora(String cuerpo) {
  String z = campo(cuerpo, "tz");
  if (z.length()) {
    long h = z.toInt();
    if (h > -50400L && h < 50400L) husoSeg = h;
  }
  unsigned long t = (unsigned long) campo(cuerpo, "t").toInt();
  if (t < 1700000000UL) return;

  bool primera = !horaPuesta;
  horaBase   = t;
  horaMillis = millis();
  horaPuesta = true;
  guardarHora();

  if (!primera) return;

  unsigned long arranque = horaBase - (horaMillis / 1000);
  int hueco = EEPROM.read(DIR_HUECO);
  int tocados = 0;
  for (int i = 0; i < escritosSesion; i++) {
    int idx = (hueco - 1 - i + REG_MAX * 2) % REG_MAX;
    if (leerL(DIR_REG + idx * REG_BYTES + 2) != 0) continue;
    escribirL(DIR_REG + idx * REG_BYTES + 2, arranque);
    tocados = i + 1;
  }
  if (tocados) resellarUltimos(tocados);
}

String usuariosJson() {
  String s = "";
  for (int i = 0; i < USUARIOS; i++) {
    if (i) s += ",";
    s += "[\"" + nombreDe(i) + "\"," + String(estadoDe(i)) + "]";
  }
  return s;
}

String estadoJson() {
  unsigned long espera = 0;
  if (millis() < bloqueoHasta) espera = (bloqueoHasta - millis()) / 1000 + 1;
  unsigned long quedan = 0;
  if (abierta) {
    unsigned long pasado = millis() - cuandoAbrio;
    if (pasado < MS_ABIERTA) quedan = (MS_ABIERTA - pasado) / 1000 + 1;
  }
  unsigned long tot = leerL(DIR_TOTALEV), vis = leerL(DIR_VISTOS);
  String quien; unsigned long cuando;
  ultimaApertura(quien, cuando);

  String s = "";
  s.reserve(REG_MAX * 36 + 560);
  s += "{";
  s += "\"open\":";   s += abierta ? "true" : "false";
  s += ",\"wait\":";  s += String(espera);
  s += ",\"left\":";  s += String(quedan);
  s += ",\"def\":";   s += adminDeFabrica() ? "true" : "false";
  s += ",\"op\":";    s += String(leerL(DIR_APERT));
  s += ",\"fl\":";    s += String(leerL(DIR_FALLOS));
  s += ",\"nw\":";    s += String(tot > vis ? tot - vis : 0);
  s += ",\"lw\":\"";  s += quien; s += "\"";
  s += ",\"lt\":";    s += String(cuando);
  s += ",\"msg\":\""; s += aviso; s += "\"";
  s += ",\"tone\":";  s += String(tono);
  s += ",\"up\":";    s += String(millis() / 1000);
  s += ",\"sea\":";   s += integridad() ? "true" : "false";
  s += ",\"adm\":";   s += admOk ? "true" : "false";
  s += ",\"ian\":";    s += String(leerL(DIR_IA_N));
  s += ",\"iamin\":";  s += String(IA_MINIMO);
  s += ",\"ianorm\":"; s += String(iaNormal);
  s += ",\"iararo\":"; s += iaRaro ? "true" : "false";
  s += ",\"iah\":";    s += String(horaTipica());
  s += ",\"iaf\":";    s += String(leerE(DIR_IA_AVIS));
  s += ",\"iaz0\":";   s += String((int)(IA_UMBRAL_Z * 10.0f));
  for (int i = 0; i < 3; i++) {
    s += ",\"iaz"; s += String(i + 1); s += "\":";
    s += String(iaZ[i] < 0 ? -1 : (int)(iaZ[i] * 10.0f + 0.5f));
  }
  s += ",\"us\":[";   s += usuariosJson(); s += "]";
  s += ",\"log\":[";  s += registroJson(); s += "]";
  s += "}";
  return s;
}

void mandarJson(WiFiClient &c, String j) {
  c.println("HTTP/1.1 200 OK");
  c.println("Content-Type: application/json");
  c.println("Connection: close");
  c.println();
  c.print(j);
}

void mandarPagina(WiFiClient &c, const char *p) {
  c.println("HTTP/1.1 200 OK");
  c.println("Content-Type: text/html");
  c.println("Connection: close");
  c.println();
  c.print(p);
}

void cabeceraCsv(WiFiClient &c, const char *nombre) {
  c.println("HTTP/1.1 200 OK");
  c.println("Content-Type: text/csv");
  c.print("Content-Disposition: attachment; filename=");
  c.println(nombre);
  c.println("Connection: close");
  c.println();
}

void mandarLogCsv(WiFiClient &c) {
  cabeceraCsv(c, "cyberlock_log.csv");
  c.println("index,event_id,event,user_id,user,unix_time,seconds_open");
  int hueco = EEPROM.read(DIR_HUECO);
  int cuantos = EEPROM.read(DIR_CUANTOS);
  if (cuantos > REG_MAX) cuantos = REG_MAX;
  const char *N[] = {"", "Power on", "Opened from phone", "Wrong PIN from phone",
    "Locked out", "PIN changed", "Lid forced open", "Opened from keypad",
    "Wrong PIN from keypad", "PIN created for user", "PIN deleted",
    "New user added", "User removed", "Unusual access pattern",
    "Opened over Bluetooth", "Radio mode changed"};
  for (int i = 0; i < cuantos; i++) {
    int idx = (hueco - 1 - i + REG_MAX * 2) % REG_MAX;
    int dir = DIR_REG + idx * REG_BYTES;
    byte ev = EEPROM.read(dir);
    if (ev < 1 || ev > EV_MAX) continue;
    byte q = EEPROM.read(dir + 1);
    c.print(i);           c.print(",");
    c.print(ev);          c.print(",");
    c.print(N[ev]);       c.print(",");
    c.print(q);           c.print(",");
    c.print(q < USUARIOS ? nombreDe(q) : String("")); c.print(",");
    c.print(leerL(dir + 2)); c.print(",");
    c.println(EEPROM.read(dir + 6));
  }
}

char mirarTeclado() {
  char encontrada = 0;
  for (byte c = 0; c < COLS; c++) {
    pinMode(PIN_COL[c], OUTPUT);
    digitalWrite(PIN_COL[c], LOW);
    delayMicroseconds(50);
    for (byte f = 0; f < FILAS; f++) {
      if (digitalRead(PIN_FILA[f]) == LOW) encontrada = TECLAS[f][c];
    }
    pinMode(PIN_COL[c], INPUT);
  }
  if (encontrada != teclaAnterior && millis() - teclaMillis > 40) {
    teclaAnterior = encontrada;
    teclaMillis   = millis();
    return encontrada;
  }
  return 0;
}

void escribir(String arriba, String abajo) {
  while (arriba.length() < 16) arriba += ' ';
  while (abajo.length()  < 16) abajo  += ' ';
  if (arriba.length() > 16) arriba = arriba.substring(0, 16);
  if (abajo.length()  > 16) abajo  = abajo.substring(0, 16);
  if (arriba != lineaArriba) {
    pantalla.setCursor(0, 0); pantalla.print(arriba); lineaArriba = arriba;
  }
  if (abajo != lineaAbajo) {
    pantalla.setCursor(0, 1); pantalla.print(abajo); lineaAbajo = abajo;
  }
}

void pintarPantalla() {
  String arriba = "CYBERLOCK LOCKED";
  String abajo;

  if (millis() - turnoMillis > 3000) { turnoWifi = !turnoWifi; turnoMillis = millis(); }

  if (pideReinicio) {
    escribir("SWITCH OFF & ON", modoNuevo == MODO_BLE ? "to start BLE" : "to start WiFi");
    return;
  }

  if (abierta) {
    unsigned long pasado = millis() - cuandoAbrio;
    unsigned long quedan = (pasado < MS_ABIERTA) ? (MS_ABIERTA - pasado) / 1000 + 1 : 0;
    arriba = iaRaro ? "OPEN - UNUSUAL!" : "CYBERLOCK  OPEN";
    abajo  = "Closing in " + String(quedan) + " s";
  } else if (millis() < bloqueoHasta) {
    unsigned long espera = (bloqueoHasta - millis()) / 1000 + 1;
    abajo = "Wait " + String(espera) + " s";
  } else if (tecleado.length() > 0) {
    abajo = "PIN: ";
    for (unsigned int i = 0; i < tecleado.length(); i++) abajo += '*';
    abajo += "  #=OK";
  } else {
    if (modo == MODO_BLE) {
      arriba = "CYBERLOCK   BLE";
      abajo  = turnoWifi ? "BLE: CYBERLOCK" : "Type PIN then #";
    } else {
      abajo = turnoWifi ? "WiFi: CYBERLOCK" : "Type PIN then #";
    }
  }
  escribir(arriba, abajo);
}

void tecladoPaso() {
  char t = mirarTeclado();
  if (!t) return;

  if (t >= '0' && t <= '9') {
    if (tecleado.length() < 4) tecleado += t;
    return;
  }

  if (t == '*') {
    tecleado = "";
    return;
  }

  if (t == '#') {
    intentarAbrir(tecleado, ORIGEN_TEC);
    tecleado = "";
    return;
  }

  if (t == 'A' && abierta) {
    cerrar();
    decir("Closed by user", 0);
    return;
  }

  if (t == 'B') {
#if USAR_BLE
    if (usuarioPorPin(tecleado) == 0) {
      guardarHora();
      byte actual = EEPROM.read(DIR_MODO);
      byte nuevo = (actual == MODO_BLE) ? MODO_WIFI : MODO_BLE;
      EEPROM.write(DIR_MODO, nuevo);
      apuntar(EV_MODO, 0);
      modoNuevo = nuevo;
      pideReinicio = (nuevo != modo);
      decir(nuevo == MODO_BLE ? "Will start in Bluetooth mode." : "Will start in WiFi mode.", 1);
    } else {
      decir("Only the admin can change the radio mode.", 2);
    }
#endif
    tecleado = "";
    return;
  }
}

void atenderWeb() {
  WiFiClient c = servidor.available();
  if (!c) return;

  String peticion = c.readStringUntil('\n');

  int largo = 0;
  while (c.connected()) {
    String h = c.readStringUntil('\n');
    if (h.length() <= 1) break;
    String b = h;
    b.toLowerCase();
    if (b.startsWith("content-length:")) largo = b.substring(15).toInt();
  }

  String cuerpo = "";
  unsigned long t0 = millis();
  while ((int) cuerpo.length() < largo && millis() - t0 < 1500) {
    if (c.available()) cuerpo += (char) c.read();
  }

  if (peticion.startsWith("GET / ")) {
    mandarPagina(c, PAGINA);
  } else if (peticion.startsWith("GET /users")) {
    mandarPagina(c, PAGINA_U);
  } else if (peticion.startsWith("GET /log.csv")) {
    mandarLogCsv(c);
  } else {
    admOk = false;
    if      (peticion.startsWith("POST /open"))  intentarAbrir(campo(cuerpo, "pin"), ORIGEN_WEB);
    else if (peticion.startsWith("POST /check")) comprobarAdmin(cuerpo);
    else if (peticion.startsWith("POST /pin"))   cambiarPin(cuerpo);
    else if (peticion.startsWith("POST /user"))  gestionarUsuario(cuerpo);
    else if (peticion.startsWith("POST /time"))  ponerHora(cuerpo);
    else if (peticion.startsWith("POST /iareset")) reiniciarIa(cuerpo);
    else if (peticion.startsWith("POST /mode"))  pedirCambioRadio(cuerpo);
    else if (peticion.startsWith("POST /read"))  escribirL(DIR_VISTOS, leerL(DIR_TOTALEV));
    else if (peticion.startsWith("POST /close")) { cerrar(); decir("Closed by user", 0); }
    mandarJson(c, estadoJson());
  }

  delay(5);
  c.stop();
}

#if USAR_BLE
void bleArrancar() {
  if (!BLE.begin()) {
    escribir("BLE FAILED", "Check firmware");
    return;
  }
  BLE.setLocalName("CYBERLOCK");
  BLE.setDeviceName("CYBERLOCK");
  serviCaja.addCharacteristic(caracPin);
  serviCaja.addCharacteristic(caracEstado);
  BLE.addService(serviCaja);
  BLE.setAdvertisedService(serviCaja);
  caracEstado.writeValue("LOCKED");
  BLE.advertise();
  bleArrancado = true;
}

void bleEstado() {
  static bool antes = false;
  if (abierta != antes) {
    caracEstado.writeValue(abierta ? "UNLOCKED" : "LOCKED");
    antes = abierta;
  }
}

void bleRecibido() {
  String v = caracPin.value();
  v.trim();

  if (v.length() > 1 && (v[0] == 'T' || v[0] == 't')) {
    unsigned long t = (unsigned long) v.substring(1).toInt();
    if (t >= 1700000000UL) {
      horaBase = t; horaMillis = millis(); horaPuesta = true;
      guardarHora();
      caracEstado.writeValue("TIME SET");
    } else {
      caracEstado.writeValue("BAD TIME");
    }
    return;
  }

  bool antesAbierta = abierta;
  intentarAbrir(v, ORIGEN_BLE);
  if (abierta && !antesAbierta) caracEstado.writeValue("UNLOCKED");
  else if (abierta)             caracEstado.writeValue("ALREADY OPEN");
  else                          caracEstado.writeValue("DENIED");
}

void blePaso() {
  if (!bleArrancado) return;

  BLEDevice central = BLE.central();
  if (!central) return;

  escribir("CYBERLOCK   BLE", "Phone connected");

  while (central.connected()) {
    if (caracPin.written()) bleRecibido();

    if (abierta && millis() - cuandoAbrio > MS_ABIERTA) {
      cerrar();
      decir("Closed automatically", 0);
    }
    tecladoPaso();
    pintarPantalla();
    bleEstado();
    if (pideReinicio) return;
  }
}
#endif

void setup() {
  Serial.begin(115200);

  memoriaIniciar();
  recuperarHora();

  pantalla.begin(16, 2);
  pantalla.clear();
  pantalla.print("CYBERLOCK");
  pantalla.setCursor(0, 1);
  pantalla.print("Starting...");

  for (byte f = 0; f < FILAS; f++) pinMode(PIN_FILA[f], INPUT_PULLUP);
  for (byte c = 0; c < COLS;  c++) pinMode(PIN_COL[c],  INPUT);

  cerrojo.attach(SERVO_PIN);
  cerrojo.write(ANG_CERRADO);
  abierta = false;

  apuntar(EV_ENCENDIDO, NADIE);

#if USAR_BLE
  if (modo == MODO_BLE) {
    bleArrancar();
    Serial.println("CYBERLOCK listo en modo BLE");
  } else {
#endif
    WiFi.beginAP(RED_NOMBRE, RED_CLAVE);
    delay(3000);
    servidor.begin();
    Serial.println("CYBERLOCK listo en modo WiFi");
    Serial.print("Red: ");       Serial.println(RED_NOMBRE);
    Serial.print("Direccion: "); Serial.println(WiFi.localIP());
#if USAR_BLE
  }
#else
  modo = MODO_WIFI;
#endif

  if (USAR_SENSOR_LUZ) luzAntes = (analogRead(LUZ_PIN) > LUZ_UMBRAL);
}

void loop() {

  if (abierta && millis() - cuandoAbrio > MS_ABIERTA) {
    cerrar();
    decir("Closed automatically", 0);
  }

  if (USAR_SENSOR_LUZ && !abierta) {
    bool luz = (analogRead(LUZ_PIN) > LUZ_UMBRAL);
    if (luz && !luzAntes) {
      apuntar(EV_FORZADA, NADIE);
      decir("The lid was opened by force", 2);
    }
    luzAntes = luz;
  }

  tecladoPaso();
  pintarPantalla();

#if USAR_BLE
  if (modo == MODO_BLE) { blePaso(); return; }
#endif

  atenderWeb();
}