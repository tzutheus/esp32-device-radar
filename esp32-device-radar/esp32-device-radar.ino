// ESP32 Device Radar
// Counts nearby Bluetooth (BLE) devices and WiFi networks and shows them
// on a live radar / sonar page on your phone.
// Features: radar & sonar view, brand breakdown, tracker warning,
// place leaderboard, share card, WiFi channel chart.
//
// Board: any classic ESP32 or ESP32-S3 (NOT ESP32-S2, it has no Bluetooth)
// Arduino IDE: install "esp32" by Espressif, pick your board,
// set Partition Scheme to "Huge APP (3MB No OTA)".
// Phone: join WiFi "Scanner" (password below) -> open http://192.168.4.1
//
// Privacy: only counts are kept. No names, MAC addresses or data are stored.
// Note: dot distance comes from signal strength (rough estimate);
// dot direction is only a visualization - the ESP32 cannot detect direction.
//
// License: MIT

#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

const char* AP_NAME = "Scanner";
const char* AP_PASS = "scanner123";   // CHANGE THIS (min. 8 characters)
const int LED_PIN = 2;                                   // on-board LED: on = tracker warning
const unsigned long TRACKER_ALARM_MS = 10UL * 60 * 1000; // warn after 10 minutes

struct Stats {
  int total, apple, samsung, microsoft, google, other;
  int nearC, room, far;
  int trackers;
};

Stats cur;
Stats last;
int wifiCount = 0;
int chCount[13];          // WiFi networks per channel 1-13
int maxBle = 0;
unsigned long trackerSince = 0;
bool trackerAlarm = false;

WebServer server(80);
BLEScan* bleScan;

class ScanCallback : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice d) {
    cur.total++;
    int rssi = d.getRSSI();
    if (rssi > -60) cur.nearC++;
    else if (rssi > -80) cur.room++;
    else cur.far++;

    bool tracker = false;
    if (d.haveManufacturerData()) {
      auto md = d.getManufacturerData();
      if (md.length() >= 2) {
        uint16_t id = (uint8_t)md[0] | ((uint8_t)md[1] << 8);
        if (id == 0x004C) {
          cur.apple++;
          if (md.length() >= 3 && (uint8_t)md[2] == 0x12) tracker = true;
        }
        else if (id == 0x0075) cur.samsung++;
        else if (id == 0x0006) cur.microsoft++;
        else if (id == 0x00E0) cur.google++;
        else cur.other++;
      } else cur.other++;
    } else cur.other++;

    if (d.haveServiceUUID()) {
      if (d.isAdvertisingService(BLEUUID((uint16_t)0xFD5A)) ||
          d.isAdvertisingService(BLEUUID((uint16_t)0xFEED)))
        tracker = true;
    }
    if (tracker) cur.trackers++;
  }
};

const char PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html><html><head><meta charset='utf-8'>
<meta name='viewport' content='width=device-width,initial-scale=1,user-scalable=no'>
<style>
:root{--c:#00ff55}
html,body{margin:0;height:100%;background:#000;color:var(--c);font-family:monospace;overflow:hidden}
#wrap{display:flex;flex-direction:column;align-items:center;justify-content:center;height:100%;text-align:center}
#lbl{font-size:15px;letter-spacing:4px}
#num{font-size:116px;line-height:1;margin:4px 0 12px;font-weight:bold;text-shadow:0 0 25px var(--c)}
#chBars{display:flex;align-items:flex-end;justify-content:space-between;height:220px;max-width:380px;margin:20px auto 6px;gap:4px}
#chBars div{flex:1;display:flex;flex-direction:column;justify-content:flex-end;align-items:center;height:100%;font-size:12px}
#chBars i{display:block;width:100%;background:#00ff55;border-radius:4px 4px 0 0;min-height:2px}
#chBars .best i{background:#00b3ff}
#chNums{display:flex;justify-content:space-between;max-width:380px;margin:0 auto;gap:4px;font-size:12px}
#chNums span{flex:1}
#chTip{font-size:18px;margin:24px auto;max-width:360px;line-height:1.4}
canvas#r{width:86vw;max-width:410px;height:auto}
.info{font-size:12px;opacity:.8;margin-top:6px}
#alarm{display:none;position:fixed;top:0;left:0;right:0;background:#f00;color:#fff;padding:12px;font-weight:bold;text-align:center;z-index:5}
#start{position:fixed;inset:0;background:rgba(0,0,0,.92);display:flex;align-items:center;justify-content:center;font-size:24px;color:#00ff55;letter-spacing:3px;z-index:20}
#mb{position:fixed;top:12px;right:12px;z-index:6;background:none;border:1px solid #063;color:#0a5;font-size:20px;border-radius:8px;padding:2px 10px}
.panel{display:none;position:fixed;inset:0;background:#000;z-index:10;padding:30px 20px;box-sizing:border-box;overflow:auto;text-align:center}
.panel button,.panel input{display:block;width:100%;max-width:360px;margin:10px auto;padding:13px;font:16px monospace;background:#001a0a;color:#00ff55;border:1px solid #00ff55;border-radius:10px;box-sizing:border-box}
.panel input{background:#000}
.s{font-size:13px;opacity:.8}
#lb h2{font-size:28px;letter-spacing:4px;margin:30px 0 20px}
#lbList{list-style:none;padding:0;margin:0 auto;max-width:380px}
#lbList li{display:flex;justify-content:space-between;font-size:22px;padding:12px 4px;border-bottom:1px solid #063}
#lbList li b{font-size:26px}
#cimg{width:80%;max-width:320px;border:1px solid #063}
body.flash{animation:fl .5s}
@keyframes fl{0%{background:#330000}100%{background:#000}}
</style></head><body>
<div id='alarm'>&#9888; TRACKER NEARBY FOR OVER 10 MIN</div>
<button id='mb'>&#9776;</button>
<div id='wrap'>
  <div id='lbl'>DEVICES AROUND ME</div>
  <div id='num'>0</div>
  <canvas id='r' width='600' height='600'></canvas>
  <div class='info' id='i1'></div>
  <div class='info' id='i2'></div>
</div>

<div id='menu' class='panel'>
  <button id='modeBtn'></button>
  <input id='place' placeholder='Place name, e.g. Lucerne Station'>
  <div class='s'>Peak here: <b id='pk'>0</b></div>
  <button id='saveBtn'>SAVE PEAK FOR THIS PLACE</button>
  <button id='rstBtn'>RESET PEAK</button>
  <button id='lbBtn'>LEADERBOARD</button>
  <button id='chBtn'>WIFI CHANNELS</button>
  <button id='cardBtn'>SHARE CARD</button>
  <button class='close'>CLOSE</button>
</div>

<div id='lb' class='panel'>
  <h2>&#127942; MOST DEVICES</h2>
  <ul id='lbList'></ul>
  <p class='s' id='lbEmpty'>No places saved yet.</p>
  <button id='clrBtn'>CLEAR LIST</button>
  <button class='close'>CLOSE</button>
</div>

<div id='ch' class='panel'>
  <h2 style='font-size:24px;letter-spacing:3px;margin:20px 0 4px'>WIFI CHANNELS</h2>
  <p class='s'>Networks per 2.4&nbsp;GHz channel nearby</p>
  <div id='chBars'></div>
  <div id='chNums'></div>
  <p id='chTip'>Waiting for scan...</p>
  <p class='s'>Routers should use channel 1, 6 or 11. The ESP32 only sees 2.4&nbsp;GHz, not 5&nbsp;GHz.</p>
  <button class='close'>CLOSE</button>
</div>

<div id='cardV' class='panel'>
  <img id='cimg' alt='share card'>
  <p class='s'>Long-press the image &rarr; Save to Photos</p>
  <button class='close'>CLOSE</button>
</div>

<div id='start'>TAP TO START &#128266;</div>
<script>
var shown=0,target=0,data=null,audio=null,sweep=0,pulse=0,frame=0,mode='radar',peak=0,places=[];
try{places=JSON.parse(localStorage.getItem('places')||'[]');}catch(e){places=[];}
try{mode=localStorage.getItem('mode')||'radar';}catch(e){}
function store(){try{localStorage.setItem('places',JSON.stringify(places));localStorage.setItem('mode',mode);}catch(e){}}
function $(id){return document.getElementById(id);}
var cv=$('r'),ctx=cv.getContext('2d');

$('start').onclick=function(){
  try{audio=new (window.AudioContext||window.webkitAudioContext)();}catch(e){}
  this.remove();
};
function beep(){
  if(!audio)return;
  var o=audio.createOscillator(),g=audio.createGain(),t=audio.currentTime;
  o.frequency.value=mode=='sonar'?700+Math.random()*200:1100+Math.random()*400;
  g.gain.setValueAtTime(0.25,t);g.gain.exponentialRampToValueAtTime(0.001,t+0.15);
  o.connect(g);g.connect(audio.destination);o.start(t);o.stop(t+0.16);
}
function color(n){return n<15?'#00ff55':(n<40?'#ffd000':'#ff2a2a');}

function dots(){
  var d=[];if(!data)return d;
  if(mode=='radar'){
    var add=function(cnt,a,b,off){
      for(var i=0;i<cnt;i++){
        var k=i+off,ang=((k*137.508)%360)*Math.PI/180,fr=(k*0.618034)%1;
        d.push({ang:ang,rad:a+(b-a)*fr});
      }
    };
    add(data.near,0.12,0.35,1);add(data.room,0.40,0.68,101);add(data.far,0.72,0.95,201);
  } else {
    var ring=function(cnt,rad,off){
      for(var i=0;i<cnt;i++)d.push({ang:off+2*Math.PI*i/Math.max(cnt,1),rad:rad});
    };
    ring(data.near,0.28,0);ring(data.room,0.58,0.3);ring(data.far,0.88,0.6);
  }
  return d;
}

function scene(x,W,col,live){
  var c=W/2,R=W*0.475,i,ds=dots();
  x.strokeStyle=col;x.fillStyle=col;x.lineWidth=W/300;
  if(mode=='radar'){
    x.globalAlpha=0.35;
    for(i=1;i<=3;i++){x.beginPath();x.arc(c,c,R*i/3,0,2*Math.PI);x.stroke();}
    x.beginPath();x.moveTo(c-R,c);x.lineTo(c+R,c);x.moveTo(c,c-R);x.lineTo(c,c+R);x.stroke();
    for(i=0;i<30;i++){
      x.globalAlpha=0.28*(1-i/30);
      x.beginPath();x.moveTo(c,c);x.arc(c,c,R,sweep-(i+1)*0.035,sweep-i*0.035);x.closePath();x.fill();
    }
    x.globalAlpha=1;x.beginPath();x.moveTo(c,c);x.lineTo(c+R*Math.cos(sweep),c+R*Math.sin(sweep));x.stroke();
    for(i=0;i<ds.length;i++){
      var p=ds[i],diff=(sweep-p.ang)%(2*Math.PI);if(diff<0)diff+=2*Math.PI;
      x.globalAlpha=live?Math.max(0.25,1-diff/(2*Math.PI)*1.6):1;
      x.beginPath();x.arc(c+R*p.rad*Math.cos(p.ang),c+R*p.rad*Math.sin(p.ang),W/75,0,2*Math.PI);x.fill();
    }
  } else {
    var rings=[0.28,0.58,0.88],names=['NEAR','ROOM','FAR'];
    x.globalAlpha=0.3;
    for(i=0;i<3;i++){x.beginPath();x.arc(c,c,R*rings[i],0,2*Math.PI);x.stroke();}
    x.globalAlpha=0.55;x.font=(W/40)+'px monospace';x.textAlign='center';
    for(i=0;i<3;i++)x.fillText(names[i],c,c-R*rings[i]-W/120);
    if(live){
      for(var k=0;k<2;k++){
        var pr=(pulse+k*0.5)%1;
        x.globalAlpha=0.6*(1-pr);x.lineWidth=W/150;
        x.beginPath();x.arc(c,c,R*pr,0,2*Math.PI);x.stroke();
      }
      x.lineWidth=W/300;
    }
    for(i=0;i<ds.length;i++){
      var q=ds[i],a=1;
      if(live){var d1=Math.abs(pulse-q.rad),d2=Math.abs((pulse+0.5)%1-q.rad);a=Math.max(0.3,1-Math.min(d1,d2)*3);}
      x.globalAlpha=a;
      x.beginPath();x.arc(c+R*q.rad*Math.cos(q.ang),c+R*q.rad*Math.sin(q.ang),W/75,0,2*Math.PI);x.fill();
    }
    x.globalAlpha=1;x.beginPath();x.arc(c,c,W/80,0,2*Math.PI);x.fill();
  }
  x.globalAlpha=1;
}

function draw(){
  var col=color(target);
  ctx.clearRect(0,0,600,600);
  scene(ctx,600,col,true);
  sweep=(sweep+0.04)%(2*Math.PI);
  pulse=(pulse+0.008)%1;
  frame++;
  if(frame%3==0&&shown!=target){shown+=shown<target?1:-1;$('num').textContent=shown;}
  document.documentElement.style.setProperty('--c',col);
  requestAnimationFrame(draw);
}

function poll(){
  fetch('/data',{cache:'no-store'}).then(function(r){return r.json();}).then(function(j){
    var prev=data?data.total:null;data=j;
    if(prev!==null&&j.total>prev){
      var n=Math.min(j.total-prev,8);
      for(var k=0;k<n;k++)setTimeout(beep,k*140);
      document.body.classList.remove('flash');void document.body.offsetWidth;document.body.classList.add('flash');
    }
    target=j.total;
    if(j.total>peak)peak=j.total;
    $('pk').textContent=peak;
    $('i1').textContent='WiFi networks: '+j.wifi+'  ·  Peak: '+peak+'  ·  Trackers: '+j.trackers;
    $('i2').textContent='Apple '+j.apple+'  ·  Samsung '+j.samsung+'  ·  Google '+j.google+'  ·  Other '+(j.other+j.microsoft);
    $('alarm').style.display=j.alarm?'block':'none';
    if($('ch').style.display=='block')renderCh();
  }).catch(function(){}).then(function(){setTimeout(poll,2000);});
}

function show(id){var ps=document.querySelectorAll('.panel');for(var i=0;i<ps.length;i++)ps[i].style.display='none';if(id)$(id).style.display='block';}
function sorted(){return places.slice().sort(function(a,b){return b.v-a.v;});}
function modeLabel(){$('modeBtn').textContent='VIEW: '+(mode=='radar'?'RADAR':'SONAR (distance only)');}
function renderLb(){
  var ul=$('lbList');ul.innerHTML='';var s=sorted();
  for(var i=0;i<s.length;i++){
    var li=document.createElement('li'),a=document.createElement('span'),b=document.createElement('b');
    a.textContent=(i+1)+'. '+s[i].n;b.textContent=s[i].v;li.appendChild(a);li.appendChild(b);ul.appendChild(li);
  }
  $('lbEmpty').style.display=s.length?'none':'block';
}

$('mb').onclick=function(){modeLabel();show('menu');};
var cl=document.querySelectorAll('.close');for(var i=0;i<cl.length;i++)cl[i].onclick=function(){show(null);};
$('modeBtn').onclick=function(){mode=mode=='radar'?'sonar':'radar';store();modeLabel();};
$('saveBtn').onclick=function(){
  var name=$('place').value.trim()||('Place '+(places.length+1));
  places.push({n:name.slice(0,30),v:peak});store();
  peak=data?data.total:0;$('pk').textContent=peak;$('place').value='';
  this.textContent='SAVED ✓';var b=this;setTimeout(function(){b.textContent='SAVE PEAK FOR THIS PLACE';},1500);
};
$('rstBtn').onclick=function(){peak=data?data.total:0;$('pk').textContent=peak;};
$('lbBtn').onclick=function(){renderLb();show('lb');};
$('clrBtn').onclick=function(){places=[];store();renderLb();};
$('chBtn').onclick=function(){renderCh();show('ch');};
$('cardBtn').onclick=function(){$('cimg').src=makeCard();show('cardV');};

function makeCard(){
  var c=document.createElement('canvas');c.width=1080;c.height=1920;
  var x=c.getContext('2d'),n=peak||target,col=color(n),name=$('place').value.trim()||'Right here',i;
  x.fillStyle='#000';x.fillRect(0,0,1080,1920);
  x.textAlign='center';x.fillStyle=col;
  x.font='bold 54px monospace';x.fillText('DEVICES AROUND ME',540,190);
  x.globalAlpha=0.8;x.font='44px monospace';x.fillText(name.slice(0,30),540,270);x.globalAlpha=1;
  x.font='bold 340px monospace';x.fillText(n,540,640);
  x.save();x.translate(240,780);scene(x,600,col,false);x.restore();
  x.fillStyle=col;x.textAlign='left';x.font='40px monospace';
  var s=sorted().slice(0,5);
  if(s.length){
    x.textAlign='center';x.font='bold 44px monospace';x.fillText('LEADERBOARD',540,1490);
    x.font='38px monospace';
    for(i=0;i<s.length;i++){
      x.textAlign='left';x.fillText((i+1)+'. '+s[i].n.slice(0,22),160,1560+i*58);
      x.textAlign='right';x.fillText(s[i].v,920,1560+i*58);
    }
  }
  x.textAlign='center';x.globalAlpha=0.6;x.font='32px monospace';x.fillText('built with an ESP32',540,1870);
  return c.toDataURL('image/png');
}

function renderCh(){
  if(!data||!data.ch)return;
  var ch=data.ch,mx=1,i;for(i=0;i<13;i++)if(ch[i]>mx)mx=ch[i];
  function load(c){var s=0;for(var k=c-2;k<=c+2;k++)if(k>=1&&k<=13)s+=ch[k-1]*(k==c?1:0.5);return s;}
  var best=[1,6,11].sort(function(a,b){return load(a)-load(b);})[0];
  var bars=$('chBars'),nums=$('chNums');bars.innerHTML='';nums.innerHTML='';
  for(i=0;i<13;i++){
    var d=document.createElement('div'),lab=document.createElement('span'),bar=document.createElement('i'),n=document.createElement('span');
    lab.textContent=ch[i]||'';bar.style.height=(ch[i]/mx*85)+'%';
    if(i+1==best)d.className='best';
    d.appendChild(lab);d.appendChild(bar);bars.appendChild(d);
    n.textContent=i+1;nums.appendChild(n);
  }
  var total=0;for(i=0;i<13;i++)total+=ch[i];
  $('chTip').textContent=total?('Least crowded: channel '+best+' \u2192 set your router to '+best):'No networks found yet.';
}

poll();draw();
</script></body></html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", PAGE);
}

void handleData() {
  String j = "{";
  j += "\"total\":" + String(last.total);
  j += ",\"near\":" + String(last.nearC);
  j += ",\"room\":" + String(last.room);
  j += ",\"far\":" + String(last.far);
  j += ",\"apple\":" + String(last.apple);
  j += ",\"samsung\":" + String(last.samsung);
  j += ",\"microsoft\":" + String(last.microsoft);
  j += ",\"google\":" + String(last.google);
  j += ",\"other\":" + String(last.other);
  j += ",\"trackers\":" + String(last.trackers);
  j += ",\"wifi\":" + String(wifiCount);
  j += ",\"max\":" + String(maxBle);
  j += ",\"alarm\":" + String(trackerAlarm ? "true" : "false");
  j += ",\"ch\":[";
  for (int i = 0; i < 13; i++) { if (i) j += ","; j += String(chCount[i]); }
  j += "]";
  j += "}";
  server.send(200, "application/json", j);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_NAME, AP_PASS);
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();

  BLEDevice::init("");
  bleScan = BLEDevice::getScan();
  bleScan->setAdvertisedDeviceCallbacks(new ScanCallback());
  bleScan->setActiveScan(false);
  bleScan->setInterval(100);
  bleScan->setWindow(99);

  Serial.println("Device Radar started. WiFi 'Scanner' -> http://192.168.4.1");
}

void loop() {
  server.handleClient();

  static unsigned long lastScan = 0;
  if (millis() - lastScan < 5000) return;
  lastScan = millis();

  memset(&cur, 0, sizeof(cur));
  bleScan->start(3, false);
  bleScan->clearResults();
  last = cur;
  if (last.total > maxBle) maxBle = last.total;

  if (last.trackers > 0) {
    if (trackerSince == 0) trackerSince = millis();
    trackerAlarm = millis() - trackerSince > TRACKER_ALARM_MS;
  } else {
    trackerSince = 0;
    trackerAlarm = false;
  }
  digitalWrite(LED_PIN, trackerAlarm ? HIGH : LOW);

  server.handleClient();

  int n = WiFi.scanNetworks();
  wifiCount = n > 0 ? n : 0;
  memset(chCount, 0, sizeof(chCount));
  for (int i = 0; i < n; i++) {
    int c = WiFi.channel(i);
    if (c >= 1 && c <= 13) chCount[c - 1]++;
  }
  WiFi.scanDelete();

  Serial.printf("BLE %d | near %d room %d far %d | trackers %d | WiFi %d\n",
                last.total, last.nearC, last.room, last.far, last.trackers, wifiCount);
}
