#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

// ============== CONFIG ==============
#define RELAY_1     13
#define RELAY_2     12
#define RELAY_3     14
#define RELAY_4     27

const int relayPins[] = {RELAY_1, RELAY_2, RELAY_3, RELAY_4};
const int relayCount = 4;

const char* ssid = "MatrixRelay";
const char* password = "12345678";

const byte DNS_PORT = 53;
IPAddress apIP(192, 168, 4, 1);
DNSServer dnsServer;
WebServer server(80);

// ============== ANIMATION ==============
struct Step {
    uint8_t states;
    uint16_t duration;
};

Step sequence[50];  // Increased buffer
int seqLen = 0;
int curStep = 0;
bool playing = false;
bool loopMode = true;
unsigned long lastStepTime = 0;
unsigned long lastWiFiCheck = 0;

// ============== HTML ==============
const char INDEX_HTML[] PROGMEM = 
"<!DOCTYPE html>"
"<html>"
"<head>"
"<meta charset='UTF-8'>"
"<meta name='viewport' content='width=device-width, initial-scale=1.0'>"
"<title>Matrix Relay</title>"
"<style>"
"*{margin:0;padding:0;box-sizing:border-box;font-family:Arial,sans-serif}"
"body{background:#0a0a0a;color:#fff;padding:10px;max-width:700px;margin:0 auto}"
"h2{text-align:center;margin:10px 0;color:#00ff88;text-shadow:0 0 10px #00ff88}"
".r{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin:15px 0}"
".rb{height:90px;background:#1a1a1a;border:2px solid #333;border-radius:10px;"
"display:flex;flex-direction:column;align-items:center;justify-content:center;cursor:pointer;transition:.2s}"
".rb.on{background:#00ff88;border-color:#00ff88;box-shadow:0 0 20px #00ff88;color:#000}"
".rn{font-size:24px;font-weight:bold}"
".rp{font-size:11px;opacity:.7}"
".btn{width:100%;padding:12px;margin:5px 0;border:none;border-radius:6px;"
"font-size:14px;font-weight:bold;cursor:pointer;background:#222;color:#fff;border:1px solid #444}"
".btn:hover{background:#333}"
".btn.p{background:#00ff88;color:#000}"
".btn.d{background:#ff0055;color:#fff}"
".btn.a{background:#00d4ff;color:#000}"
".seq{background:#111;padding:10px;border-radius:8px;margin:10px 0;max-height:250px;overflow-y:auto}"
".st{display:flex;align-items:center;gap:8px;padding:8px;background:#1a1a1a;margin:5px 0;border-radius:4px;font-size:13px}"
".st span{width:24px;height:24px;background:#00d4ff;border-radius:50%;display:flex;align-items:center;justify-content:center;font-size:12px;color:#000;font-weight:bold}"
".st label{display:flex;align-items:center;gap:4px;margin:0 6px;cursor:pointer}"
".st input[type=checkbox]{width:16px;height:16px;accent-color:#00ff88}"
".st input[type=number]{width:60px;padding:4px;border:none;border-radius:4px;background:#333;color:#fff}"
".del{width:26px;height:26px;background:#ff0055;border:none;border-radius:50%;color:#fff;cursor:pointer;margin-left:auto;font-weight:bold}"
".info{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin:15px 0;font-size:11px;text-align:center}"
".info div{background:#111;padding:10px 4px;border-radius:6px}"
".info .v{color:#00ff88;font-size:14px;font-weight:bold}"
"select{width:100%;padding:10px;margin:10px 0;border-radius:6px;border:none;background:#222;color:#fff}"
".bar{height:4px;background:#222;border-radius:2px;margin-top:10px}"
".fill{height:100%;background:#00ff88;width:0%;transition:.3s;box-shadow:0 0 10px #00ff88}"
".preset-grid{display:grid;grid-template-columns:repeat(2,1fr);gap:8px;margin:10px 0}"
".preset-btn{padding:10px;background:#1a1a1a;border:1px solid #333;border-radius:6px;cursor:pointer;color:#fff;font-size:12px}"
".preset-btn:hover{background:#00ff88;color:#000}"
".speed-ctrl{display:flex;gap:10px;align-items:center;margin:10px 0;background:#111;padding:10px;border-radius:6px}"
".speed-ctrl input{flex:1}"
"</style>"
"</head>"
"<body>"
"<h2>MATRIX RELAY PRO</h2>"
"<div style='text-align:center;font-size:12px;color:#666;margin-bottom:15px'>GPIO 13-12-14-27 | 50+ Animations</div>"

"<div class='r'>"
"<div class='rb' id='r0' onclick='t(0)'><span class='rn'>R1</span><span class='rp'>GPIO 13</span></div>"
"<div class='rb' id='r1' onclick='t(1)'><span class='rn'>R2</span><span class='rp'>GPIO 12</span></div>"
"<div class='rb' id='r2' onclick='t(2)'><span class='rn'>R3</span><span class='rp'>GPIO 14</span></div>"
"<div class='rb' id='r3' onclick='t(3)'><span class='rn'>R4</span><span class='rp'>GPIO 27</span></div>"
"</div>"

"<div style='display:grid;grid-template-columns:repeat(2,1fr);gap:8px'>"
"<button class='btn p' onclick='play()'>PLAY</button>"
"<button class='btn d' onclick='stop()'>STOP</button>"
"</div>"

"<div class='bar'><div class='fill' id='prog'></div></div>"

"<h3 style='margin:15px 0 10px;color:#00d4ff'>ANIMATION PRESETS (50+)</h3>"
"<div class='preset-grid'>"
"<button class='preset-btn' onclick='loadP(0)'>Chaser</button>"
"<button class='preset-btn' onclick='loadP(1)'>Blink All</button>"
"<button class='preset-btn' onclick='loadP(2)'>Wave</button>"
"<button class='preset-btn' onclick='loadP(3)'>Random</button>"
"<button class='preset-btn' onclick='loadP(4)'>Knight Rider</button>"
"<button class='preset-btn' onclick='loadP(5)'>Binary Count</button>"
"<button class='preset-btn' onclick='loadP(6)'>Ping Pong</button>"
"<button class='preset-btn' onclick='loadP(7)'>Fill Up</button>"
"<button class='preset-btn' onclick='loadP(8)'>Fill Down</button>"
"<button class='preset-btn' onclick='loadP(9)'>Bounce</button>"
"<button class='preset-btn' onclick='loadP(10)'>Chaos</button>"
"<button class='preset-btn' onclick='loadP(11)'>Heartbeat</button>"
"<button class='preset-btn' onclick='loadP(12)'>Scanner</button>"
"<button class='preset-btn' onclick='loadP(13)'>Diverge</button>"
"<button class='preset-btn' onclick='loadP(14)'>Converge</button>"
"<button class='preset-btn' onclick='loadP(15)'>Strobe</button>"
"<button class='preset-btn' onclick='loadP(16)'>Theater</button>"
"<button class='preset-btn' onclick='loadP(17)'>Meteor</button>"
"<button class='preset-btn' onclick='loadP(18)'>Pulse</button>"
"<button class='preset-btn' onclick='loadP(19)'>Twinkle</button>"
"<button class='preset-btn' onclick='loadP(20)'>Zigzag</button>"
"<button class='preset-btn' onclick='loadP(21)'>Spiral</button>"
"<button class='preset-btn' onclick='loadP(22)'>Explosion</button>"
"<button class='preset-btn' onclick='loadP(23)'>Fade In Out</button>"
"<button class='preset-btn' onclick='loadP(24)'>Alternate</button>"
"<button class='preset-btn' onclick='loadP(25)'>Snake</button>"
"<button class='preset-btn' onclick='loadP(26)'>Waterfall</button>"
"<button class='preset-btn' onclick='loadP(27)'>Rainbow</button>"
"<button class='preset-btn' onclick='loadP(28)'>Collision</button>"
"<button class='preset-btn' onclick='loadP(29)'>Split</button>"
"<button class='preset-btn' onclick='loadP(30)'>Merge</button>"
"<button class='preset-btn' onclick='loadP(31)'>Breath</button>"
"<button class='preset-btn' onclick='loadP(32)'>Police</button>"
"<button class='preset-btn' onclick='loadP(33)'>Ambulance</button>"
"<button class='preset-btn' onclick='loadP(34)'>Fire Truck</button>"
"<button class='preset-btn' onclick='loadP(35)'>Traffic Light</button>"
"<button class='preset-btn' onclick='loadP(36)'>Disco</button>"
"<button class='preset-btn' onclick='loadP(37)'>Rave</button>"
"<button class='preset-btn' onclick='loadP(38)'>Matrix Rain</button>"
"<button class='preset-btn' onclick='loadP(39)'>SOS Signal</button>"
"<button class='preset-btn' onclick='loadP(40)'>Lighthouse</button>"
"<button class='preset-btn' onclick='loadP(41)'>Railway Cross</button>"
"<button class='preset-btn' onclick='loadP(42)'>Runway</button>"
"<button class='preset-btn' onclick='loadP(43)'>Loading Bar</button>"
"<button class='preset-btn' onclick='loadP(44)'>Tetris</button>"
"<button class='preset-btn' onclick='loadP(45)'>Pacman</button>"
"<button class='preset-btn' onclick='loadP(46)'>Space Invader</button>"
"<button class='preset-btn' onclick='loadP(47)'>DNA Helix</button>"
"<button class='preset-btn' onclick='loadP(48)'>Equalizer</button>"
"<button class='preset-btn' onclick='loadP(49)'>Ripple</button>"
"<button class='preset-btn' onclick='loadP(50)'>Christmas</button>"
"<button class='preset-btn' onclick='loadP(51)'>Halloween</button>"
"<button class='preset-btn' onclick='loadP(52)'>Party Mode</button>"
"<button class='preset-btn' onclick='loadP(53)'>Cylon</button>"
"</div>"

"<div class='speed-ctrl'>"
"<span>Speed:</span>"
"<input type='range' id='spd' min='50' max='1000' value='200' onchange='setSpd()'>"
"<span id='spdval'>200ms</span>"
"</div>"

"<button class='btn a' onclick='add()'>+ ADD CUSTOM STEP</button>"
"<button class='btn' onclick='clr()'>CLEAR SEQUENCE</button>"

"<div class='seq' id='list'></div>"

"<div class='info'>"
"<div>STATUS<br><span class='v' id='st'>STOP</span></div>"
"<div>STEP<br><span class='v' id='step'>0/0</span></div>"
"<div>LOOP<br><span class='v' id='lp'>ON</span></div>"
"<div>SPEED<br><span class='v' id='curspd'>200ms</span></div>"
"</div>"

"<script>"
"let seq=[],playing=false,baseSpeed=200,retryCount=0;"

"function u(s){for(let i=0;i<4;i++){let d=document.getElementById('r'+i);d.className='rb'+(s&(1<<i)?' on':'')}}"

"function t(n){fetch('/t?r='+n).catch(e=>console.log('Toggle error'))}"

"function setSpd(){baseSpeed=parseInt(document.getElementById('spd').value);document.getElementById('spdval').innerText=baseSpeed+'ms';document.getElementById('curspd').innerText=baseSpeed+'ms';}"

"function add(){seq.push({s:0,d:baseSpeed});render()}"

"function del(i){seq.splice(i,1);render()}"

"function tog(i,b){seq[i].s^=(1<<b);render()}"

"function upd(i,v){seq[i].d=parseInt(v);}"

"function render(){"
"let h='';seq.forEach((st,i)=>{"
"h+=`<div class='st'><span>${i+1}</span>`;"
"h+=`<label><input type='checkbox' ${st.s&1?'checked':''} onchange='tog(${i},0)'>1</label>`;"
"h+=`<label><input type='checkbox' ${st.s&2?'checked':''} onchange='tog(${i},1)'>2</label>`;"
"h+=`<label><input type='checkbox' ${st.s&4?'checked':''} onchange='tog(${i},2)'>3</label>`;"
"h+=`<label><input type='checkbox' ${st.s&8?'checked':''} onchange='tog(${i},3)'>4</label>`;"
"h+=`<input type='number' value='${st.d}' min='50' max='2000' step='50' onchange='upd(${i},this.value)'>`;"
"h+=`<button class='del' onclick='del(${i})'>×</button></div>`;"
"});"
"document.getElementById('list').innerHTML=h||'<div style=\\\"text-align:center;color:#666;padding:20px\\\">No custom steps</div>';"
"}"

"function play(){if(seq.length==0)return;fetch('/p',{method:'POST',body:JSON.stringify({q:seq})}).catch(e=>console.log('Play error'));playing=true;document.getElementById('st').innerText='PLAY'}"

"function stop(){fetch('/x').catch(e=>console.log('Stop error'));playing=false;document.getElementById('st').innerText='STOP';document.getElementById('prog').style.width='0%'}"

"function clr(){seq=[];render();stop()}"

"function loadP(p){fetch('/m?p='+p+'&s='+baseSpeed).then(r=>r.json()).then(d=>{seq=d.q;render();play()}).catch(e=>{console.log('Load error');retryCount++;if(retryCount<3)setTimeout(()=>loadP(p),500)})}"

"function status(){fetch('/s',{signal:AbortSignal.timeout(2000)}).then(r=>r.json()).then(d=>{"
"u(d.r);document.getElementById('step').innerText=d.c+'/'+d.t;"
"if(d.p){document.getElementById('prog').style.width=((d.c/d.t)*100)+'%';document.getElementById('st').innerText='PLAY'}"
"else{document.getElementById('st').innerText='STOP'};"
"retryCount=0;"
"}).catch(e=>{retryCount++;if(retryCount>5)document.getElementById('st').innerText='OFFLINE'})}"

"setInterval(status,300);"
"loadP(0);"
"</script>"
"</body>"
"</html>";

// ============== FUNCTIONS ==============
void setupRelays() {
    for(int i=0; i<relayCount; i++) {
        pinMode(relayPins[i], OUTPUT);
        digitalWrite(relayPins[i], HIGH);
    }
}

void setRelays(uint8_t s) {
    for(int i=0; i<relayCount; i++) {
        digitalWrite(relayPins[i], (s>>i)&1 ? LOW : HIGH);
    }
}

void allOff() {
    for(int i=0; i<relayCount; i++) {
        digitalWrite(relayPins[i], HIGH);
    }
}

// ============== 54 ANIMATION PRESETS ==============
void loadPreset(int p, int speed) {
    seqLen = 0;
    int s = speed;
    
    switch(p) {
        case 0: // Chaser
            for(int i=0; i<4 && seqLen<50; i++) {
                sequence[seqLen++] = {(uint8_t)(1<<i), (uint16_t)s};
            }
            break;
            
        case 1: // Blink All
            for(int i=0; i<6 && seqLen<50; i++) {
                sequence[seqLen++] = {0x0F, (uint16_t)s};
                sequence[seqLen++] = {0x00, (uint16_t)s};
            }
            break;
            
        case 2: { // Wave
            uint8_t w[] = {0x01,0x03,0x07,0x0F,0x00};
            for(int i=0; i<5 && seqLen<50; i++) {
                sequence[seqLen++] = {w[i], (uint16_t)(s/2)};
            }
            break;
        }
            
        case 3: { // Random
            uint8_t r[] = {0x05,0x0A,0x03,0x0C,0x06,0x09,0x0F,0x00};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {r[i], (uint16_t)s};
            }
            break;
        }
            
        case 4: { // Knight Rider
            uint8_t k[] = {0x01,0x02,0x04,0x08,0x04,0x02};
            for(int i=0; i<6 && seqLen<50; i++) {
                sequence[seqLen++] = {k[i], (uint16_t)(s/2)};
            }
            break;
        }
            
        case 5: // Binary Count
            for(int i=0; i<16 && seqLen<50; i++) {
                sequence[seqLen++] = {(uint8_t)i, (uint16_t)(s/2)};
            }
            break;
            
        case 6: { // Ping Pong
            uint8_t pp[] = {0x01,0x02,0x04,0x08,0x08,0x04,0x02,0x01};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {pp[i], (uint16_t)(s/2)};
            }
            break;
        }
            
        case 7: { // Fill Up
            uint8_t fu[] = {0x01,0x03,0x07,0x0F,0x00};
            for(int i=0; i<5 && seqLen<50; i++) {
                sequence[seqLen++] = {fu[i], (uint16_t)s};
            }
            break;
        }
            
        case 8: { // Fill Down
            uint8_t fd[] = {0x08,0x0C,0x0E,0x0F,0x00};
            for(int i=0; i<5 && seqLen<50; i++) {
                sequence[seqLen++] = {fd[i], (uint16_t)s};
            }
            break;
        }
            
        case 9: { // Bounce
            uint8_t b[] = {0x01,0x02,0x04,0x08,0x04,0x02,0x01,0x02,0x04,0x02};
            for(int i=0; i<10 && seqLen<50; i++) {
                sequence[seqLen++] = {b[i], (uint16_t)(s/2)};
            }
            break;
        }
            
        case 10: { // Chaos
            uint8_t c[] = {0x0A,0x05,0x0C,0x03,0x0E,0x01,0x0F,0x00,0x06,0x09};
            for(int i=0; i<10 && seqLen<50; i++) {
                sequence[seqLen++] = {c[i], (uint16_t)(s/3)};
            }
            break;
        }
            
        case 11: // Heartbeat
            for(int i=0; i<4 && seqLen<50; i++) {
                sequence[seqLen++] = {0x0F, (uint16_t)(s/4)};
                sequence[seqLen++] = {0x00, (uint16_t)(s/4)};
                sequence[seqLen++] = {0x0F, (uint16_t)(s/2)};
                sequence[seqLen++] = {0x00, (uint16_t)s};
            }
            break;
            
        case 12: { // Scanner
            uint8_t sc[] = {0x01,0x02,0x04,0x08,0x08,0x04,0x02,0x01};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {sc[i], (uint16_t)(s/3)};
            }
            break;
        }
            
        case 13: { // Diverge
            uint8_t d[] = {0x06,0x0F,0x00,0x06,0x0F};
            for(int i=0; i<5 && seqLen<50; i++) {
                sequence[seqLen++] = {d[i], (uint16_t)s};
            }
            break;
        }
            
        case 14: { // Converge
            uint8_t c[] = {0x09,0x0F,0x00,0x09,0x0F};
            for(int i=0; i<5 && seqLen<50; i++) {
                sequence[seqLen++] = {c[i], (uint16_t)s};
            }
            break;
        }
            
        case 15: // Strobe
            for(int i=0; i<20 && seqLen<50; i++) {
                sequence[seqLen++] = {0x0F, (uint16_t)(s/5)};
                sequence[seqLen++] = {0x00, (uint16_t)(s/5)};
            }
            break;

        case 16: { // Theater
            uint8_t t[] = {0x05,0x0A,0x05,0x0A};
            for(int i=0; i<4 && seqLen<50; i++) {
                sequence[seqLen++] = {t[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 17: { // Meteor
            uint8_t m[] = {0x01,0x03,0x02,0x06,0x04,0x0C,0x08,0x00};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {m[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 18: { // Pulse
            uint8_t p[] = {0x00,0x06,0x0F,0x06,0x00};
            for(int i=0; i<5 && seqLen<50; i++) {
                sequence[seqLen++] = {p[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 19: { // Twinkle
            uint8_t tw[] = {0x01,0x00,0x04,0x00,0x02,0x00,0x08,0x00};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {tw[i], (uint16_t)(s/3)};
            }
            break;
        }

        case 20: { // Zigzag
            uint8_t z[] = {0x01,0x02,0x01,0x04,0x02,0x08,0x04};
            for(int i=0; i<7 && seqLen<50; i++) {
                sequence[seqLen++] = {z[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 21: { // Spiral
            uint8_t sp[] = {0x01,0x05,0x0D,0x0F,0x0E,0x0A,0x02,0x00};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {sp[i], (uint16_t)s};
            }
            break;
        }

        case 22: { // Explosion
            uint8_t ex[] = {0x06,0x0F,0x0F,0x06,0x00};
            for(int i=0; i<5 && seqLen<50; i++) {
                sequence[seqLen++] = {ex[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 23: { // Fade In Out
            uint8_t f[] = {0x00,0x01,0x03,0x07,0x0F,0x07,0x03,0x01,0x00};
            for(int i=0; i<9 && seqLen<50; i++) {
                sequence[seqLen++] = {f[i], (uint16_t)s};
            }
            break;
        }

        case 24: { // Alternate
            uint8_t a[] = {0x05,0x0A,0x05,0x0A};
            for(int i=0; i<4 && seqLen<50; i++) {
                sequence[seqLen++] = {a[i], (uint16_t)s};
            }
            break;
        }

        case 25: { // Snake
            uint8_t sn[] = {0x01,0x03,0x06,0x0C,0x08,0x00};
            for(int i=0; i<6 && seqLen<50; i++) {
                sequence[seqLen++] = {sn[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 26: { // Waterfall
            uint8_t wf[] = {0x08,0x0C,0x06,0x03,0x01,0x00};
            for(int i=0; i<6 && seqLen<50; i++) {
                sequence[seqLen++] = {wf[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 27: { // Rainbow
            uint8_t rb[] = {0x01,0x03,0x07,0x0F,0x0E,0x0C,0x08,0x00};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {rb[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 28: { // Collision
            uint8_t co[] = {0x09,0x06,0x06,0x09,0x00};
            for(int i=0; i<5 && seqLen<50; i++) {
                sequence[seqLen++] = {co[i], (uint16_t)s};
            }
            break;
        }

        case 29: { // Split
            uint8_t sp[] = {0x06,0x09,0x00,0x06,0x09};
            for(int i=0; i<5 && seqLen<50; i++) {
                sequence[seqLen++] = {sp[i], (uint16_t)s};
            }
            break;
        }

        case 30: { // Merge
            uint8_t mg[] = {0x09,0x06,0x00,0x09,0x06};
            for(int i=0; i<5 && seqLen<50; i++) {
                sequence[seqLen++] = {mg[i], (uint16_t)s};
            }
            break;
        }

        case 31: { // Breath
            uint8_t br[] = {0x00,0x01,0x03,0x07,0x0F,0x0F,0x07,0x03,0x01,0x00};
            for(int i=0; i<10 && seqLen<50; i++) {
                sequence[seqLen++] = {br[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 32: { // Police
            uint8_t po[] = {0x03,0x00,0x03,0x00,0x0C,0x00,0x0C,0x00};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {po[i], (uint16_t)(s/3)};
            }
            break;
        }

        case 33: { // Ambulance
            uint8_t am[] = {0x0F,0x00,0x0F,0x00};
            for(int i=0; i<4 && seqLen<50; i++) {
                sequence[seqLen++] = {am[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 34: { // Fire Truck
            uint8_t ft[] = {0x05,0x0A,0x05,0x0A,0x0F,0x00};
            for(int i=0; i<6 && seqLen<50; i++) {
                sequence[seqLen++] = {ft[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 35: { // Traffic Light
            uint8_t tl[] = {0x01,0x00,0x02,0x00,0x04,0x00,0x08,0x00};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {tl[i], (uint16_t)s};
            }
            break;
        }

        case 36: { // Disco
            uint8_t di[] = {0x05,0x0A,0x03,0x0C,0x09,0x06};
            for(int i=0; i<6 && seqLen<50; i++) {
                sequence[seqLen++] = {di[i], (uint16_t)(s/3)};
            }
            break;
        }

        case 37: { // Rave
            uint8_t ra[] = {0x0F,0x00,0x05,0x0A,0x03,0x0C};
            for(int i=0; i<6 && seqLen<50; i++) {
                sequence[seqLen++] = {ra[i], (uint16_t)(s/4)};
            }
            break;
        }

        case 38: { // Matrix Rain
            uint8_t mr[] = {0x01,0x03,0x06,0x0C,0x08,0x00,0x02,0x06,0x0C,0x08};
            for(int i=0; i<10 && seqLen<50; i++) {
                sequence[seqLen++] = {mr[i], (uint16_t)(s/3)};
            }
            break;
        }

        case 39: { // SOS Signal
            for(int j=0; j<3 && seqLen<50; j++) {
                for(int i=0; i<3; i++) {
                    sequence[seqLen++] = {0x0F, (uint16_t)(s/4)};
                    sequence[seqLen++] = {0x00, (uint16_t)(s/4)};
                }
                for(int i=0; i<3; i++) {
                    sequence[seqLen++] = {0x0F, (uint16_t)s};
                    sequence[seqLen++] = {0x00, (uint16_t)s};
                }
                for(int i=0; i<3; i++) {
                    sequence[seqLen++] = {0x0F, (uint16_t)(s/4)};
                    sequence[seqLen++] = {0x00, (uint16_t)(s/4)};
                }
                sequence[seqLen++] = {0x00, (uint16_t)(s*2)};
            }
            break;
        }

        case 40: { // Lighthouse
            uint8_t lh[] = {0x01,0x02,0x04,0x08,0x00,0x00};
            for(int i=0; i<6 && seqLen<50; i++) {
                sequence[seqLen++] = {lh[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 41: { // Railway Crossing
            uint8_t rc[] = {0x05,0x0A,0x05,0x0A};
            for(int i=0; i<4 && seqLen<50; i++) {
                sequence[seqLen++] = {rc[i], (uint16_t)s};
            }
            break;
        }

        case 42: { // Runway
            uint8_t rw[] = {0x09,0x00,0x09,0x00,0x06,0x00,0x06,0x00};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {rw[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 43: { // Loading Bar
            uint8_t lb[] = {0x01,0x03,0x07,0x0F,0x0F,0x00};
            for(int i=0; i<6 && seqLen<50; i++) {
                sequence[seqLen++] = {lb[i], (uint16_t)s};
            }
            break;
        }

        case 44: { // Tetris
            uint8_t te[] = {0x03,0x00,0x0C,0x00,0x06,0x00,0x09,0x00};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {te[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 45: { // Pacman
            uint8_t pm[] = {0x01,0x03,0x07,0x0F,0x0E,0x0C,0x08,0x00};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {pm[i], (uint16_t)(s/3)};
            }
            break;
        }

        case 46: { // Space Invader
            uint8_t si[] = {0x0A,0x05,0x0A,0x05,0x00};
            for(int i=0; i<5 && seqLen<50; i++) {
                sequence[seqLen++] = {si[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 47: { // DNA Helix
            uint8_t dna[] = {0x09,0x06,0x09,0x06};
            for(int i=0; i<4 && seqLen<50; i++) {
                sequence[seqLen++] = {dna[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 48: { // Equalizer
            uint8_t eq[] = {0x01,0x03,0x07,0x03,0x02,0x06,0x0E,0x06,0x04,0x0C};
            for(int i=0; i<10 && seqLen<50; i++) {
                sequence[seqLen++] = {eq[i], (uint16_t)(s/3)};
            }
            break;
        }

        case 49: { // Ripple
            uint8_t ri[] = {0x06,0x09,0x00,0x06,0x0F,0x00};
            for(int i=0; i<6 && seqLen<50; i++) {
                sequence[seqLen++] = {ri[i], (uint16_t)s};
            }
            break;
        }

        case 50: { // Christmas
            uint8_t ch[] = {0x03,0x0C,0x03,0x0C,0x0F,0x00};
            for(int i=0; i<6 && seqLen<50; i++) {
                sequence[seqLen++] = {ch[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 51: { // Halloween
            uint8_t hw[] = {0x05,0x0A,0x0F,0x00,0x0F,0x00};
            for(int i=0; i<6 && seqLen<50; i++) {
                sequence[seqLen++] = {hw[i], (uint16_t)(s/2)};
            }
            break;
        }

        case 52: { // Party Mode
            uint8_t pt[] = {0x0F,0x00,0x0A,0x05,0x0F,0x00,0x06,0x09};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {pt[i], (uint16_t)(s/4)};
            }
            break;
        }

        case 53: { // Cylon
            uint8_t cy[] = {0x01,0x03,0x06,0x0C,0x08,0x0C,0x06,0x03};
            for(int i=0; i<8 && seqLen<50; i++) {
                sequence[seqLen++] = {cy[i], (uint16_t)(s/3)};
            }
            break;
        }
    }
}

// ============== HANDLERS ==============
void handleRoot() {
    server.send_P(200, "text/html", INDEX_HTML);
}

void handleStatus() {
    uint8_t r = 0;
    for(int i=0; i<relayCount; i++) {
        if(digitalRead(relayPins[i]) == LOW) r |= (1<<i);
    }
    
    String json = "{\"r\":" + String(r) + 
                  ",\"p\":" + (playing?"1":"0") + 
                  ",\"c\":" + String(curStep) + 
                  ",\"t\":" + String(seqLen) + "}";
    server.send(200, "application/json", json);
}

void handlePlay() {
    if(server.hasArg("plain")) {
        String body = server.arg("plain");
        seqLen = 0;
        
        int idx = body.indexOf("[");
        while(idx != -1 && seqLen < 50) {
            int sIdx = body.indexOf("\"s\":", idx);
            int dIdx = body.indexOf("\"d\":", idx);
            if(sIdx == -1 || dIdx == -1) break;
            
            int sEnd = body.indexOf(",", sIdx);
            int dEnd = body.indexOf("}", dIdx);
            if(sEnd == -1) sEnd = body.indexOf("}", sIdx);
            
            sequence[seqLen].states = body.substring(sIdx+4, sEnd).toInt();
            sequence[seqLen].duration = body.substring(dIdx+4, dEnd).toInt();
            seqLen++;
            
            idx = body.indexOf("{", dEnd);
        }
        
        playing = true;
        curStep = 0;
        lastStepTime = 0;
    }
    server.send(200, "text/plain", "OK");
}

void handleStop() {
    playing = false;
    allOff();
    curStep = 0;
    server.send(200, "text/plain", "OK");
}

void handleToggle() {
    int r = server.arg("r").toInt();
    if(r >= 0 && r < relayCount) {
        digitalWrite(relayPins[r], !digitalRead(relayPins[r]));
    }
    server.send(200, "text/plain", "OK");
}

void handlePreset() {
    int p = server.arg("p").toInt();
    int s = server.arg("s").toInt();
    if(s < 50) s = 50;
    if(s > 2000) s = 2000;
    
    loadPreset(p, s);
    
    String json = "{\"q\":[";
    for(int i=0; i<seqLen; i++) {
        if(i) json += ",";
        json += "{\"s\":" + String(sequence[i].states) + 
                ",\"d\":" + String(sequence[i].duration) + "}";
    }
    json += "]}";
    server.send(200, "application/json", json);
}

void handleNotFound() {
    server.send_P(200, "text/html", INDEX_HTML);
}

// ============== SETUP & LOOP ==============
void setup() {
    Serial.begin(115200);
    delay(500);
    
    Serial.println("\n[Matrix Relay Pro - 54 Animations]");
    Serial.println("Logic: HIGH=OFF, LOW=ON");
    Serial.printf("Pins: %d,%d,%d,%d\n", RELAY_1, RELAY_2, RELAY_3, RELAY_4);
    
    setupRelays();
    allOff();
    
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(apIP, apIP, IPAddress(255,255,255,0));
    WiFi.softAP(ssid, password);
    WiFi.setTxPower(WIFI_POWER_19_5dBm);  // Max WiFi power
    
    Serial.printf("AP: %s | IP: %s\n", ssid, apIP.toString().c_str());
    
    dnsServer.start(DNS_PORT, "*", apIP);
    dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    
    server.on("/", handleRoot);
    server.on("/s", handleStatus);
    server.on("/p", HTTP_POST, handlePlay);
    server.on("/x", handleStop);
    server.on("/t", handleToggle);
    server.on("/m", handlePreset);
    server.onNotFound(handleNotFound);
    
    server.begin();
    Serial.println("Ready! 54 Animations Loaded");
}

void loop() {
    // Priority: DNS & Web Server (handle first untuk responsiveness)
    dnsServer.processNextRequest();
    server.handleClient();
    
    // WiFi keepalive check setiap 30 detik
    unsigned long now = millis();
    if(now - lastWiFiCheck > 30000) {
        if(WiFi.softAPgetStationNum() == 0) {
            WiFi.softAPdisconnect(false);
            WiFi.softAP(ssid, password);
        }
        lastWiFiCheck = now;
    }
    
    // Animation execution (non-blocking)
    if(playing && seqLen > 0) {
        if(now - lastStepTime >= sequence[curStep].duration) {
            setRelays(sequence[curStep].states);
            curStep++;
            lastStepTime = now;
            
            if(curStep >= seqLen) {
                if(loopMode) curStep = 0;
                else {
                    playing = false;
                    allOff();
                    curStep = 0;
                }
            }
        }
    }
    
    yield(); // Give time to WiFi stack
}