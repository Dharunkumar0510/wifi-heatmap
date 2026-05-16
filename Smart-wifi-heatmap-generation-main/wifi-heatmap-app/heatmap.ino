// #include <Arduino.h>
// #include <WiFi.h>
// #include <WebServer.h>
// #include <DNSServer.h>
// #include <Wire.h>
// #include <LiquidCrystal_I2C.h>`

// // ===== BUTTON PINS =====
// #define BTN_CENTER 25
// #define BTN_LEFT   26
// #define BTN_RIGHT  27
// #define BTN_UP     14
// #define BTN_DOWN   12
// #define BTN_POWER  13

// #define DNS_PORT 53

// LiquidCrystal_I2C lcd(0x27,20,4);
// WebServer server(80);
// DNSServer dnsServer;

// const char *apName="SignalScape";

// // ================== MODERN DASHBOARD ==================
// String webpage = R"rawliteral(

// <!DOCTYPE html>

// <html>
// <head>
// <meta name="viewport" content="width=device-width, initial-scale=1">
// <title>SignalScape Analytics</title>

// <style>
// body{margin:0;font-family:'Segoe UI',sans-serif;background:#0b1020;color:#e6ecff;}
// .dashboard{display:grid;grid-template-columns:260px 1fr;height:100vh;}
// .sidebar{background:#14192d;padding:24px;border-right:1px solid #1f2a4a;}
// .logo{font-size:20px;font-weight:600;margin-bottom:25px;color:#7dd3fc;}
// .main{padding:25px;}
// .cards{display:grid;grid-template-columns:repeat(4,1fr);gap:15px;margin-bottom:20px;}
// .card{background:#1e2847;padding:18px;border-radius:14px;}
// .mapbox{background:#14192d;padding:18px;border-radius:16px;}
// canvas{background:#020617;border-radius:12px;}
// button,select{padding:10px;margin:6px;border-radius:8px;border:none;background:#1e2a4a;color:#fff;}
// </style>

// </head>

// <body>

// <div class="dashboard">

// <div class="sidebar">
// <div class="logo">SignalScape</div>
// <p>RF Analytics System</p>
// </div>

// <div class="main">

// <div class="cards">
// <div class="card">Coverage<br><span id="coverage">--%</span></div>
// <div class="card">Dead Zone<br><span id="deadzone">--%</span></div>
// <div class="card">Mean RSSI<br><span id="mean">--</span></div>
// <div class="card">Samples<br><span id="samples">--</span></div>
// </div>

// <div class="mapbox">

// <select id="ssidList"></select> <button onclick="setSSID()">Select</button> <button onclick="generate()">Generate Map</button>

// <p>Room Size: <span id="area">--</span></p>

// <canvas id="map" width="360" height="360"></canvas>

// </div>
// </div>
// </div>

// <script>

// // ===== LOAD NETWORKS =====
// async function loadNetworks(){
//  let r=await fetch('/networks');
//  let d=await r.json();
//  let s=document.getElementById("ssidList");
//  s.innerHTML="";
//  d.networks.forEach(n=>{
//   let o=document.createElement("option");
//   o.value=n;o.text=n;
//   s.appendChild(o);
//  });
// }

// async function setSSID(){
//  let ssid=document.getElementById("ssidList").value;
//  await fetch('/set?ssid='+ssid);
//  alert("Press center button to map");
// }

// // ===== CONVEX HULL =====
// function hull(pts){
//  pts.sort((a,b)=>a.x-b.x||a.y-b.y);
//  const cross=(o,a,b)=>
//   (a.x-o.x)*(b.y-o.y)-(a.y-o.y)*(b.x-o.x);

//  let L=[],U=[];
//  for(let p of pts){
//   while(L.length>=2 && cross(L.at(-2),L.at(-1),p)<=0) L.pop();
//   L.push(p);
//  }
//  for(let i=pts.length-1;i>=0;i--){
//   let p=pts[i];
//   while(U.length>=2 && cross(U.at(-2),U.at(-1),p)<=0) U.pop();
//   U.push(p);
//  }
//  U.pop();L.pop();
//  return L.concat(U);
// }

// function area(poly){
//  let A=0;
//  for(let i=0;i<poly.length;i++){
//   let j=(i+1)%poly.length;
//   A+=poly[i].x*poly[j].y-poly[j].x*poly[i].y;
//  }
//  return Math.abs(A)/2;
// }

// function color(r){
//  if(r>-45) return [255,0,0];
//  if(r>-55) return [255,120,0];
//  if(r>-65) return [255,255,0];
//  if(r>-75) return [0,255,0];
//  if(r>-85) return [0,150,255];
//  return [0,0,180];
// }

// async function generate(){

//  let r=await fetch('/data');
//  let d=await r.json();
//  if(d.samples.length<3) return;

//  let pts=d.samples.map(p=>({x:p.x,y:p.y}));
//  let H=hull(pts);

//  let area_sqft=area(H)*10.764;
//  document.getElementById("area").innerText =
//   area_sqft.toFixed(1)+" sq.ft";

//  let c=document.getElementById("map");
//  let ctx=c.getContext("2d");
//  let W=c.width,Ht=c.height;

//  let xs=pts.map(p=>p.x);
//  let ys=pts.map(p=>p.y);
//  let rs=d.samples.map(p=>p.rssi);

//  let minX=Math.min(...xs),maxX=Math.max(...xs);
//  let minY=Math.min(...ys),maxY=Math.max(...ys);

//  let sx=W/(maxX-minX+0.01);
//  let sy=Ht/(maxY-minY+0.01);

//  ctx.clearRect(0,0,W,Ht);

//  ctx.beginPath();
//  H.forEach((p,i)=>{
//   let X=(p.x-minX)*sx;
//   let Y=(p.y-minY)*sy;
//   if(i==0) ctx.moveTo(X,Y);
//   else ctx.lineTo(X,Y);
//  });
//  ctx.closePath();
//  ctx.clip();

//  let img=ctx.createImageData(W,Ht);
//  let pix=img.data;

//  let coverage=0,dead=0,total=W*Ht;

//  for(let px=0;px<W;px++){
//   for(let py=0;py<Ht;py++){

//    let rx=px/sx+minX;
//    let ry=py/sy+minY;

//    let num=0,den=0;

//    d.samples.forEach(pt=>{
//     let dx=rx-pt.x;
//     let dy=ry-pt.y;
//     let dist=Math.sqrt(dx*dx+dy*dy);

//     if(dist<15){
//      let w=1/Math.pow(dist+0.001,2);
//      num+=w*pt.rssi;
//      den+=w;
//     }
//    });

//    let v=(den==0)?-100:num/den;

//    if(v>-70) coverage++;
//    if(v<-80) dead++;

//    let C=color(v);

//    let i=(py*W+px)*4;
//    pix[i]=C[0];
//    pix[i+1]=C[1];
//    pix[i+2]=C[2];
//    pix[i+3]=255;
//   }
//  }

//  ctx.putImageData(img,0,0);

//  ctx.lineWidth=3;
//  ctx.strokeStyle="white";
//  ctx.stroke();

//  document.getElementById("coverage")
//    .innerText=((coverage/total)*100).toFixed(1);

//  document.getElementById("deadzone")
//    .innerText=((dead/total)*100).toFixed(1);

//  document.getElementById("mean")
//    .innerText=(rs.reduce((a,b)=>a+b)/rs.length).toFixed(1);

//  document.getElementById("samples")
//    .innerText=d.samples.length;
// }

// loadNetworks();

// </script>

// </body>
// </html>

// )rawliteral";

// // ================= SYSTEM =================
// enum State { OFF, IDLE, READY, MAPPING, FINISHED };
// State state = IDLE;

// String selectedSSID="";
// float posX=0,posY=0;
// float step=0.7;

// struct Sample{float x,y;int rssi;} samples[1200];
// int sampleCount=0;

// // ================= LCD =================
// void updateLCD(){

// lcd.clear();

// if(state==OFF){
// lcd.setCursor(0,1);
// lcd.print("Device OFF");
// return;
// }

// lcd.setCursor(0,0);
// lcd.print("SignalScape");

// lcd.setCursor(0,1);
// lcd.print("SSID:");
// lcd.print(selectedSSID);

// lcd.setCursor(0,2);
// if(state==IDLE) lcd.print("IDLE");
// if(state==READY) lcd.print("READY");
// if(state==MAPPING) lcd.print("MAPPING");
// if(state==FINISHED) lcd.print("DONE");

// lcd.setCursor(0,3);
// lcd.print("S:");
// lcd.print(sampleCount);
// lcd.print(" X:");
// lcd.print(posX,1);
// }

// // ================= RSSI =================
// int getRSSI(){
// if(selectedSSID=="") return -100;
// int n=WiFi.scanNetworks(false,true);
// for(int i=0;i<n;i++)
// if(WiFi.SSID(i)==selectedSSID)
// return WiFi.RSSI(i);
// return -100;
// }

// // ================= ROUTES =================
// void handleRoot(){ server.send(200,"text/html",webpage); }

// void handleNetworks(){
// int n=WiFi.scanNetworks();
// String j="{"networks":[";
// for(int i=0;i<n;i++){
// j+="""+WiFi.SSID(i)+""";
// if(i<n-1) j+=",";
// }
// j+="]}";
// server.send(200,"application/json",j);
// }

// void handleSet(){
// selectedSSID=server.arg("ssid");
// state=READY;
// updateLCD();
// server.send(200,"text/plain","OK");
// }

// void handleData(){
// String j="{"samples":[";
// for(int i=0;i<sampleCount;i++){
// j+="{"x":"+String(samples[i].x,2)+
// ","y":"+String(samples[i].y,2)+
// ","rssi":"+String(samples[i].rssi)+"}";
// if(i<sampleCount-1) j+=",";
// }
// j+="]}";
// server.send(200,"application/json",j);
// }

// // ================= SETUP =================
// void setup(){

// Serial.begin(115200);
// Wire.begin(21,22);

// pinMode(BTN_CENTER,INPUT_PULLUP);
// pinMode(BTN_LEFT,INPUT_PULLUP);
// pinMode(BTN_RIGHT,INPUT_PULLUP);
// pinMode(BTN_UP,INPUT_PULLUP);
// pinMode(BTN_DOWN,INPUT_PULLUP);
// pinMode(BTN_POWER,INPUT_PULLUP);

// lcd.init();
// lcd.backlight();

// WiFi.softAP(apName);
// dnsServer.start(DNS_PORT,"*",WiFi.softAPIP());

// server.on("/",handleRoot);
// server.on("/networks",handleNetworks);
// server.on("/set",handleSet);
// server.on("/data",handleData);
// server.begin();

// updateLCD();
// }

// // ================= LOOP =================
// void loop(){

// dnsServer.processNextRequest();
// server.handleClient();

// // POWER BUTTON
// if(digitalRead(BTN_POWER)==LOW){
// delay(300);
// if(state==OFF){
// state=IDLE;
// lcd.backlight();
// }else{
// state=OFF;
// lcd.noBacklight();
// }
// updateLCD();
// }

// if(state==OFF) return;

// // CENTER BUTTON
// if(digitalRead(BTN_CENTER)==LOW){
// delay(300);
// if(state==READY){
// state=MAPPING;
// sampleCount=0;
// posX=posY=0;
// }
// else if(state==MAPPING){
// state=FINISHED;
// }
// updateLCD();
// }

// if(state==MAPPING){

// if(digitalRead(BTN_UP)==LOW) posY+=step;
// if(digitalRead(BTN_DOWN)==LOW) posY-=step;
// if(digitalRead(BTN_RIGHT)==LOW) posX+=step;
// if(digitalRead(BTN_LEFT)==LOW) posX-=step;

// int rssi=getRSSI();

// if(rssi>-95 && sampleCount<1200){
// samples[sampleCount++]={posX,posY,rssi};
// updateLCD();
// delay(300);
// }
// }
// }
