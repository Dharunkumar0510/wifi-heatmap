#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <MPU6050.h>
#include <QMC5883LCompass.h>

#define BUTTON_PIN 25
#define DNS_PORT 53
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
MPU6050 mpu;
QMC5883LCompass compass;
WebServer server(80);
DNSServer dnsServer;

const char *apName = "SignalScape";

// ================== HTML DASHBOARD ==================
String webpage = R"rawliteral(

<!DOCTYPE html>

<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>SignalScape AI Analytics</title>
<style>
body{margin:0;font-family:'Segoe UI',Arial,sans-serif;background:#0a0e1a;color:#e0e7ff;}
.dashboard{display:grid;grid-template-columns:280px 1fr;height:100vh;}
.sidebar{background:linear-gradient(180deg,#0d1117 0%,#151b28 100%);padding:24px;border-right:1px solid rgba(100,200,255,0.1);box-shadow:4px 0 20px rgba(0,0,0,0.5);}
.stat{margin:12px 0;padding:14px;background:rgba(31,41,55,0.6);border-radius:8px;border:1px solid rgba(100,200,255,0.15);backdrop-filter:blur(10px);box-shadow:0 2px 8px rgba(0,0,0,0.3);}
.main{padding:30px;background:radial-gradient(circle at 50% 0%,#0f1629 0%,#0a0e1a 100%);}
canvas{background:#020617;border-radius:12px;box-shadow:0 8px 32px rgba(0,0,0,0.6),inset 0 1px 0 rgba(100,200,255,0.1);border:1px solid rgba(100,200,255,0.2);}
button,select{padding:10px 16px;margin:6px;background:linear-gradient(135deg,#1f2937 0%,#374151 100%);color:#e0e7ff;border:1px solid rgba(100,200,255,0.2);border-radius:8px;cursor:pointer;font-size:14px;transition:all 0.3s;}
button:hover{background:linear-gradient(135deg,#374151 0%,#4b5563 100%);box-shadow:0 4px 12px rgba(100,200,255,0.3);transform:translateY(-1px);}
h3{color:#60a5fa;font-weight:600;font-size:18px;margin-bottom:20px;text-shadow:0 2px 8px rgba(96,165,250,0.4);}
</style>
</head>
<body>

<div class="dashboard">

<div class="sidebar">
<h3>WiFi Analytics</h3>
<div class="stat">Coverage: <span id="coverage">--</span>%</div>
<div class="stat">Dead Zone: <span id="deadzone">--</span>%</div>
<div class="stat">Mean RSSI: <span id="mean">--</span></div>
<div class="stat">Samples: <span id="samples">--</span></div>
<div class="stat">Recommendation:</div>
<div class="stat" id="recommend">--</div>
</div>

<div class="main">

<select id="ssidList"></select> <button onclick="setSSID()">Select Network</button> <button onclick="loadHeatmap()">Generate</button>

<br><br> <canvas id="heatmap" width="320" height="320"></canvas>

</div>
</div>

<script>

async function loadNetworks(){
 try{
  let res=await fetch('/networks');
  if(!res.ok) throw new Error('Network error');
  let data=await res.json();
  let s=document.getElementById("ssidList");
  s.innerHTML="";
  data.networks.forEach(n=>{
    let o=document.createElement("option");
    o.value=n;o.text=n;s.appendChild(o);
  });
 }catch(e){
  console.error('Failed to load networks:',e);
 }
}

async function setSSID(){
 try{
  let ssid=document.getElementById("ssidList").value;
  let res=await fetch('/set?ssid='+encodeURIComponent(ssid));
  if(!res.ok) throw new Error('Failed to set SSID');
  alert("Press device button to start mapping");
 }catch(e){
  console.error('Failed to set SSID:',e);
  alert('Error setting network');
 }
}

function atmosphericGradient(rssi){
 let t=Math.max(0,Math.min(1,(rssi+95)/45));
 let r,g,b;
 if(t<0.2){
  let s=t/0.2;
  r=Math.floor(15+s*25);
  g=Math.floor(5+s*15);
  b=Math.floor(45+s*55);
 }else if(t<0.4){
  let s=(t-0.2)/0.2;
  r=Math.floor(40+s*20);
  g=Math.floor(20+s*60);
  b=Math.floor(100+s*80);
 }else if(t<0.6){
  let s=(t-0.4)/0.2;
  r=Math.floor(60+s*80);
  g=Math.floor(80+s*100);
  b=Math.floor(180-s*80);
 }else if(t<0.8){
  let s=(t-0.6)/0.2;
  r=Math.floor(140+s*80);
  g=Math.floor(180+s*60);
  b=Math.floor(100-s*60);
 }else{
  let s=(t-0.8)/0.2;
  r=Math.floor(220+s*35);
  g=Math.floor(240-s*20);
  b=Math.floor(40+s*40);
 }
 return[r,g,b,Math.floor(200+t*55)];
}

function gaussianBlur(imgData,w,h,radius){
 let src=imgData.data;
 let dst=new Uint8ClampedArray(src);
 let rad=Math.ceil(radius);
 let kernel=[];
 let sum=0;
 for(let i=-rad;i<=rad;i++){
  let val=Math.exp(-(i*i)/(2*radius*radius));
  kernel.push(val);
  sum+=val;
 }
 kernel=kernel.map(v=>v/sum);
 for(let y=0;y<h;y++){
  for(let x=0;x<w;x++){
   let r=0,g=0,b=0,a=0;
   for(let i=-rad;i<=rad;i++){
    let sx=Math.max(0,Math.min(w-1,x+i));
    let idx=(y*w+sx)*4;
    let k=kernel[i+rad];
    r+=src[idx]*k;
    g+=src[idx+1]*k;
    b+=src[idx+2]*k;
    a+=src[idx+3]*k;
   }
   let idx=(y*w+x)*4;
   dst[idx]=r;dst[idx+1]=g;dst[idx+2]=b;dst[idx+3]=a;
  }
 }
 for(let x=0;x<w;x++){
  for(let y=0;y<h;y++){
   let r=0,g=0,b=0,a=0;
   for(let i=-rad;i<=rad;i++){
    let sy=Math.max(0,Math.min(h-1,y+i));
    let idx=(sy*w+x)*4;
    let k=kernel[i+rad];
    r+=dst[idx]*k;
    g+=dst[idx+1]*k;
    b+=dst[idx+2]*k;
    a+=dst[idx+3]*k;
   }
   let idx=(y*w+x)*4;
   src[idx]=r;src[idx+1]=g;src[idx+2]=b;src[idx+3]=a;
  }
 }
}

async function loadHeatmap(){
 try{

 let res=await fetch('/data');
 if(!res.ok) throw new Error('Network error');
 let data=await res.json();
 if(!data.samples || data.samples.length<2) return;

 let c=document.getElementById("heatmap");
 let ctx=c.getContext("2d");
 let w=c.width,h=c.height;

 let xs=data.samples.map(p=>p.x);
 let ys=data.samples.map(p=>p.y);
 let rs=data.samples.map(p=>p.rssi);

 let minX=Math.min(...xs),maxX=Math.max(...xs);
 let minY=Math.min(...ys),maxY=Math.max(...ys);

 let rangeX=Math.max(maxX-minX, 1.0);
 let rangeY=Math.max(maxY-minY, 1.0);
 let scaleX=w/rangeX;
 let scaleY=h/rangeY;

 let img=ctx.createImageData(w,h);
 let pixels=img.data;

 let coverage=0,dead=0,total=w*h;
 let mean=rs.reduce((a,b)=>a+b, 0)/rs.length;

 for(let px=0;px<w;px++){
  for(let py=0;py<h;py++){

   let realX=px/scaleX+minX;
   let realY=py/scaleY+minY;

   let num=0,den=0;

   data.samples.forEach(pt=>{
    let dx=realX-pt.x;
    let dy=realY-pt.y;
    let dist=Math.sqrt(dx*dx+dy*dy);
    if(dist<15){
     let weight=Math.exp(-dist*dist/20);
     num+=weight*pt.rssi;
     den+=weight;
    }
   });

   let val=(den===0)?-100:num/den;

   if(val>-70) coverage++;
   if(val<-80) dead++;

   let col=atmosphericGradient(val);

   let i=(py*w+px)*4;
   pixels[i]=col[0];
   pixels[i+1]=col[1];
   pixels[i+2]=col[2];
   pixels[i+3]=col[3];
  }
 }

 gaussianBlur(img,w,h,3.5);

 ctx.fillStyle='#020617';
 ctx.fillRect(0,0,w,h);
 ctx.globalCompositeOperation='screen';
 ctx.putImageData(img,0,0);

 ctx.globalCompositeOperation='overlay';
 ctx.putImageData(img,0,0);

 ctx.globalCompositeOperation='source-over';
 ctx.strokeStyle='rgba(100,200,255,0.15)';
 ctx.lineWidth=1.5;
 let contours=[-50,-60,-70,-80];
 contours.forEach(lvl=>{
  data.samples.forEach(pt=>{
   if(Math.abs(pt.rssi-lvl)<5){
    let x=(pt.x-minX)*scaleX;
    let y=(pt.y-minY)*scaleY;
    ctx.beginPath();
    ctx.arc(x,y,20,0,Math.PI*2);
    ctx.stroke();
   }
  });
 });

 data.samples.forEach(pt=>{
  let x=(pt.x-minX)*scaleX;
  let y=(pt.y-minY)*scaleY;
  let grd=ctx.createRadialGradient(x,y,0,x,y,4);
  grd.addColorStop(0,'rgba(255,255,255,0.8)');
  grd.addColorStop(1,'rgba(100,200,255,0)');
  ctx.fillStyle=grd;
  ctx.beginPath();
  ctx.arc(x,y,4,0,Math.PI*2);
  ctx.fill();
 });

 document.getElementById("coverage").innerText=((coverage/total)*100).toFixed(1);
 document.getElementById("deadzone").innerText=((dead/total)*100).toFixed(1);
 document.getElementById("mean").innerText=mean.toFixed(1);
 document.getElementById("samples").innerText=data.samples.length;

 let rec="Optimal Placement";
 if(mean<-75) rec="Coverage Poor — Add Repeater";
 else if(dead/total>0.25) rec="Move Router to Center";

 document.getElementById("recommend").innerText=rec;

 }catch(e){
  console.error('Heatmap error:',e);
  alert('Failed to generate heatmap: '+e.message);
 }
}

loadNetworks();
</script>

</body>
</html>
)rawliteral";

// ================= STATE =================
enum State
{
    IDLE,
    READY,
    MAPPING,
    FINISHED
};
State state = IDLE;

String selectedSSID = "";
struct Sample
{
    float x, y;
    int rssi;
} samples[1200];
int sampleCount = 0;

float posX = 0, posY = 0;
float stepLength = 0.7;
int currentRSSI = -100;
unsigned long lastButton = 0;

// ================= OLED =================
void updateLCD()
{
    display.clearDisplay();

    display.setCursor(0, 0);
    display.println("WiFi Heatmap");

    display.setCursor(0, 16);
    display.print("SSID:");
    display.println(selectedSSID);

    display.setCursor(0, 32);
    if (state == IDLE)
        display.println("IDLE");
    if (state == READY)
        display.println("READY");
    if (state == MAPPING)
        display.println("MAPPING");
    if (state == FINISHED)
        display.println("DONE");

    display.setCursor(0, 48);
    display.print("Samples:");
    display.println(sampleCount);

    display.display();
}

// ================= RSSI =================
int getRSSI()
{
    if (selectedSSID == "")
        return -100;
    int n = WiFi.scanNetworks(false, true);
    for (int i = 0; i < n; i++)
        if (WiFi.SSID(i) == selectedSSID)
            return WiFi.RSSI(i);
    return -100;
}

// ================= SENSOR TASK =================
void sensorTask(void *pv)
{

    while (true)
    {
        if (state == MAPPING)
        {

            int16_t ax, ay, az;
            mpu.getAcceleration(&ax, &ay, &az);

            float mag = sqrt((ax * ax) + (ay * ay) + (az * az)) / 16384.0;

            if (mag > 1.2 && sampleCount < 1200)
            {

                compass.read();
                float heading = compass.getAzimuth() * PI / 180;

                posX += stepLength * cos(heading);
                posY += stepLength * sin(heading);

                int rssiSum = 0;
                for (int i = 0; i < 3; i++)
                {
                    rssiSum += getRSSI();
                    delay(30);
                }
                currentRSSI = rssiSum / 3;

                if (currentRSSI > -95)
                {
                    samples[sampleCount++] = {posX, posY, currentRSSI};
                }

                delay(300);
            }
        }
        vTaskDelay(10);
    }
}

// ================= ROUTES =================
void handleRoot() { server.send(200, "text/html", webpage); }

void handleNetworks()
{
    int n = WiFi.scanNetworks();
    String j = "{\"networks\":[";
    for (int i = 0; i < n; i++)
    {
        j += "\"" + WiFi.SSID(i) + "\"";
        if (i < n - 1)
            j += ",";
    }
    j += "]}";
    server.send(200, "application/json", j);
}

void handleSet()
{
    selectedSSID = server.arg("ssid");
    state = READY;
    updateLCD();
    server.send(200, "text/plain", "OK");
}

void handleData()
{
    if (sampleCount < 0 || sampleCount > 1200)
    {
        server.send(500, "text/plain", "Invalid sample count");
        return;
    }
    String j = "{\"samples\":[";
    for (int i = 0; i < sampleCount; i++)
    {
        j += "{\"x\":" + String(samples[i].x, 2) +
             ",\"y\":" + String(samples[i].y, 2) +

             ",\"rssi\":" + String(samples[i].rssi) + "}";
        if (i < sampleCount - 1)
            j += ",";
    }
    j += "]}";
    server.send(200, "application/json", j);
}

// ================= SETUP =================
void setup()
{

    Serial.begin(115200);
    Wire.begin(21, 22);
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    {
        Serial.println(F("SSD1306 allocation failed"));
        for (;;)
            ;
    }
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.display();

    mpu.initialize();
    compass.init();

    WiFi.softAP(apName);
    dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());

    server.on("/", handleRoot);
    server.on("/networks", handleNetworks);
    server.on("/set", handleSet);
    server.on("/data", handleData);
    server.begin();

    xTaskCreatePinnedToCore(sensorTask, "sensor", 4096, NULL, 1, NULL, 1);

    updateLCD();
}

// ================= LOOP =================
void loop()
{

    dnsServer.processNextRequest();
    server.handleClient();

    if (digitalRead(BUTTON_PIN) == LOW && millis() - lastButton > 400)
    {

        lastButton = millis();

        if (state == READY)
        {
            state = MAPPING;
            sampleCount = 0;
            posX = posY = 0;
        }
        else if (state == MAPPING)
        {
            state = FINISHED;
        }

        updateLCD();
    }
}