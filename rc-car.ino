// ESP8266 Web Controlled Robot Car — Joystick + PWM hiz kontrolu
// PWM, L298N'in IN pinlerine uygulanir; ENA/ENB jumper'lari TAKILI kalacak.

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ---- Motor pinleri ----
const int in1 = D1;  // GPIO5
const int in2 = D2;  // GPIO4
const int in3 = D3;  // GPIO0  -> onerilen: D5 (GPIO14)
const int in4 = D4;  // GPIO2  -> onerilen: D6 (GPIO12)

// ---- Wi-Fi (Access Point) ----
const char* ssid = "ESP8266_CAR";
const char* password = "12345678";

ESP8266WebServer server(80);

// ---- PWM ayarlari ----
// TT motorlar dusuk duty'de donmez, sadece vinlar; MIN_DUTY alt taban.
const int PWM_MAX  = 1023;
const int MIN_DUTY = 400;   // motor donmuyorsa yukselt, cok hizli basliyorsa dusur

// hiz: 0..1023 (0 = dur)
void drive(char dir, int spd) {
  spd = constrain(spd, 0, PWM_MAX);
  if (spd > 0) spd = map(spd, 1, PWM_MAX, MIN_DUTY, PWM_MAX);

  switch (dir) {
    case 'F': analogWrite(in1, 0);   analogWrite(in2, spd);
              analogWrite(in3, 0);   analogWrite(in4, spd); break;
    case 'B': analogWrite(in1, spd); analogWrite(in2, 0);
              analogWrite(in3, spd); analogWrite(in4, 0);   break;
    case 'L': analogWrite(in1, spd); analogWrite(in2, 0);
              analogWrite(in3, 0);   analogWrite(in4, spd); break;
    case 'R': analogWrite(in1, 0);   analogWrite(in2, spd);
              analogWrite(in3, spd); analogWrite(in4, 0);   break;
    default : analogWrite(in1, 0);   analogWrite(in2, 0);
              analogWrite(in3, 0);   analogWrite(in4, 0);   break;
  }
}

// ---- Web arayuzu (PROGMEM) ----
static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, user-scalable=no, viewport-fit=cover">
<title>CAR-01</title>
<style>
  :root{
    --bg:#14161a; --panel:#1c1f25; --line:#2b2f37;
    --ink:#e8e6df; --dim:#7d838d;
    --go:#ffb020; --goSoft:rgba(255,176,32,.14);
  }
  *{margin:0;padding:0;box-sizing:border-box;-webkit-tap-highlight-color:transparent}
  html,body{height:100%;overflow:hidden;overscroll-behavior:none}
  body{
    background:var(--bg); color:var(--ink);
    font-family:ui-monospace,"SF Mono",Menlo,Consolas,monospace;
    display:flex; flex-direction:column;
    padding:env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left);
    user-select:none;-webkit-user-select:none; touch-action:none;
  }

  header{
    display:flex; justify-content:space-between; align-items:baseline;
    padding:14px 18px; border-bottom:1px solid var(--line);
  }
  header h1{font-size:15px; font-weight:600; letter-spacing:.14em}
  header h1 span{color:var(--go)}
  #link{font-size:11px; color:var(--dim); letter-spacing:.08em}
  #link.ok::before{content:"● "; color:#5dbb63}
  #link.bad::before{content:"● "; color:#d05353}

  /* Ileride ESP32-CAM: <img src="http://KAMERA_IP/stream"> */
  #camslot{
    flex:0 0 auto; margin:14px 18px 0; border:1px dashed var(--line); border-radius:8px;
    display:none; overflow:hidden; aspect-ratio:4/3; background:#000;
  }
  #camslot img{width:100%;height:100%;object-fit:cover;display:block}

  main{flex:1; display:flex; align-items:center; justify-content:center; padding:10px}

  #pad{
    position:relative; width:min(72vw,340px); aspect-ratio:1;
    border-radius:50%; background:var(--panel);
    border:1px solid var(--line);
    box-shadow:inset 0 0 0 1px rgba(255,255,255,.02);
  }
  #pad i{
    position:absolute; font-style:normal; font-size:10px; letter-spacing:.2em; color:var(--dim);
    left:50%; top:50%; transition:color .12s;
  }
  #pad i.n{transform:translate(-50%,-50%) translateY(calc(min(72vw,340px)/-2 + 16px))}
  #pad i.s{transform:translate(-50%,-50%) translateY(calc(min(72vw,340px)/2 - 16px))}
  #pad i.w{transform:translate(-50%,-50%) translateX(calc(min(72vw,340px)/-2 + 16px))}
  #pad i.e{transform:translate(-50%,-50%) translateX(calc(min(72vw,340px)/2 - 16px))}
  #pad i.on{color:var(--go)}

  #ring{position:absolute; inset:18%; border-radius:50%; border:1px solid var(--line)}
  #knob{
    position:absolute; width:34%; aspect-ratio:1; border-radius:50%;
    left:33%; top:33%;
    background:linear-gradient(180deg,#262a31,#1a1d22);
    border:1px solid #3a3f49;
    box-shadow:0 4px 14px rgba(0,0,0,.5);
    display:flex; align-items:center; justify-content:center;
    transition:box-shadow .12s;
  }
  #knob.live{box-shadow:0 0 0 10px var(--goSoft), 0 4px 14px rgba(0,0,0,.5); border-color:var(--go)}
  #knob b{font-size:12px; font-weight:600; letter-spacing:.18em; color:var(--dim)}
  #knob.live b{color:var(--go)}

  /* hiz gostergesi */
  #speedbar{
    height:4px; margin:0 18px; border-radius:2px; background:var(--line);
    overflow:hidden;
  }
  #speedfill{height:100%; width:0%; background:var(--go); transition:width .08s linear}

  footer{
    display:flex; justify-content:space-between;
    padding:12px 18px; border-top:1px solid var(--line);
    font-size:11px; color:var(--dim); letter-spacing:.08em;
  }
  #cmdlog{color:var(--ink)}
</style>
</head>
<body>
  <header>
    <h1>CAR<span>—01</span></h1>
    <div id="link" class="ok">BAGLI</div>
  </header>

  <div id="camslot"></div>

  <main>
    <div id="pad">
      <i class="n">ILERI</i><i class="s">GERI</i><i class="w">SOL</i><i class="e">SAG</i>
      <div id="ring"></div>
      <div id="knob"><b id="cmdtxt">DUR</b></div>
    </div>
  </main>

  <div id="speedbar"><div id="speedfill"></div></div>

  <footer>
    <div>KOMUT: <span id="cmdlog">S 0</span></div>
    <div id="ping">— ms</div>
  </footer>

<script>
(function(){
  const pad  = document.getElementById('pad');
  const knob = document.getElementById('knob');
  const txt  = document.getElementById('cmdtxt');
  const log  = document.getElementById('cmdlog');
  const link = document.getElementById('link');
  const ping = document.getElementById('ping');
  const fill = document.getElementById('speedfill');
  const arrows = {F:'.n', B:'.s', L:'.w', R:'.e'};
  const names  = {F:'ILERI', B:'GERI', L:'SOL', R:'SAG', S:'DUR'};

  const DEAD = 0.28;      // olu bolge (yaricapin orani)
  const SEND_MS = 120;    // en fazla bu siklikta istek (ESP'yi bogma)
  const SPD_STEP = 60;    // hiz bu kadar degismeden yeni istek atma

  let cur = {d:'S', s:0};       // hedef durum
  let sent = {d:'S', s:0};      // ESP'ye giden son durum
  let inflight = false, lastSend = 0, timer = null;

  function send(){
    if(inflight) return;
    const now = performance.now();
    const dirChanged = cur.d !== sent.d;
    const spdChanged = Math.abs(cur.s - sent.s) >= SPD_STEP;
    if(!dirChanged && !spdChanged) return;
    if(!dirChanged && (now - lastSend) < SEND_MS){
      clearTimeout(timer); timer = setTimeout(send, SEND_MS);
      return;
    }
    inflight = true; lastSend = now;
    const snap = {d:cur.d, s:cur.s};
    const t0 = performance.now();
    fetch('/go?d='+snap.d+'&s='+snap.s).then(()=>{
      sent = snap;
      link.className='ok'; link.textContent='BAGLI';
      ping.textContent = Math.round(performance.now()-t0)+' ms';
    }).catch(()=>{
      link.className='bad'; link.textContent='KOPTU';
    }).finally(()=>{
      inflight = false;
      send(); // bu arada durum degistiyse hemen tazele
    });
  }

  function setState(d, s){
    if(d==='S') s = 0;
    if(d===cur.d && s===cur.s) return;
    cur = {d:d, s:s};
    txt.textContent = names[d];
    log.textContent = d+' '+s;
    fill.style.width = (s/1023*100)+'%';
    knob.classList.toggle('live', d!=='S');
    pad.querySelectorAll('i').forEach(el=>el.classList.remove('on'));
    if(arrows[d]) pad.querySelector(arrows[d]).classList.add('on');
    send();
  }

  function moveKnob(dx, dy, r){
    const max = r*0.55, d = Math.hypot(dx,dy), k = d>max ? max/d : 1;
    knob.style.transform = 'translate('+(dx*k)+'px,'+(dy*k)+'px)';
  }

  let active = false;
  function handle(e){
    const rect = pad.getBoundingClientRect();
    const r  = rect.width/2;
    const dx = e.clientX - (rect.left + r);
    const dy = e.clientY - (rect.top  + r);
    moveKnob(dx, dy, r);

    const dist = Math.hypot(dx,dy) / r;   // 0..1+
    if(dist < DEAD){ setState('S', 0); return; }

    const dir = (Math.abs(dx) > Math.abs(dy)) ? (dx>0?'R':'L') : (dy>0?'B':'F');
    // olu bolge sonrasi mesafe -> 0..1023
    const spd = Math.round(Math.min((dist-DEAD)/(1-DEAD), 1) * 1023);
    setState(dir, spd);
  }
  function release(){
    active = false;
    knob.style.transform = '';
    setState('S', 0);
  }

  pad.addEventListener('pointerdown', e=>{ active=true; pad.setPointerCapture(e.pointerId); handle(e); });
  pad.addEventListener('pointermove', e=>{ if(active) handle(e); });
  pad.addEventListener('pointerup', release);
  pad.addEventListener('pointercancel', release);
  window.addEventListener('blur', release);

  // emniyet: 2 sn'de bir durumu tazele
  setInterval(()=>{ sent = {d:'?', s:-999}; send(); }, 2000);
})();
</script>
</body>
</html>)rawliteral";

void handleRoot() { server.send_P(200, "text/html", INDEX_HTML); }

void handleGo() {
  String d = server.arg("d");
  int s = server.arg("s").toInt();
  char dir = d.length() ? d[0] : 'S';
  drive(dir, s);
  server.send(200, "text/plain", "ok");
}

void setup() {
  Serial.begin(115200);

  pinMode(in1, OUTPUT); pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT); pinMode(in4, OUTPUT);

  analogWriteFreq(1000);     // 1 kHz: L298N icin rahat, vinlama az
  analogWriteRange(1023);    // 0..1023 olcek
  drive('S', 0);

  WiFi.softAP(ssid, password);
  Serial.println();
  Serial.println("WiFi AP basladi");
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/",   handleRoot);
  server.on("/go", handleGo);
  server.begin();
}

void loop() {
  server.handleClient();
}
