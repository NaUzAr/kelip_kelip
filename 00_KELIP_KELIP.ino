/*
 * KELIP_KELIP - Program Lampu Motor WS2812B
 * ==========================================
 * Dengan Web Interface untuk setting preset
 * Speed & Color terpisah untuk setiap output
 */

#include "FX_simple.h"
#include <ArduinoJson.h>
#include <FastLED.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <WiFi.h>

// ============== WiFi Configuration ==============
const char *AP_SSID = "KELIP_KELIP";
const char *AP_PASS = "12345678";

// ============== Web Server ==============
WebServer server(80);

// ============== KONFIGURASI PIN ==============
#define PIN_INPUT_SEIN_KANAN 36
#define PIN_INPUT_SEIN_KIRI 34
#define PIN_INPUT_REM 26
#define PIN_INPUT_DEVIL 14

#define PIN_LED_SEIN_KANAN 18
#define PIN_LED_SEIN_KIRI 19
#define PIN_LED_REM 21
#define PIN_LED_DEVIL 23

// ============== KONFIGURASI LED ==============
#define NUM_LEDS_SEIN_KANAN 10
#define NUM_LEDS_SEIN_KIRI 10
#define NUM_LEDS_REM 15
#define NUM_LEDS_DEVIL 20

#define LED_TYPE WS2812B
#define COLOR_ORDER GRB

// ============== ARRAY LED ==============
CRGB ledsSeinKanan[NUM_LEDS_SEIN_KANAN];
CRGB ledsSeinKiri[NUM_LEDS_SEIN_KIRI];
CRGB ledsRem[NUM_LEDS_REM];
CRGB ledsDevil[NUM_LEDS_DEVIL];

// ============== Segment IDs ==============
uint8_t segSeinKanan, segSeinKiri, segRem, segDevil;

// ============== Settings - Terpisah untuk setiap output ==============
struct OutputSettings {
  uint8_t effect = 0;
  uint8_t speed = 128;
  uint8_t palette = 0;
  uint8_t brightness = 200;      // Brightness per output
  uint32_t color = 0xFF8000;     // Default orange
  uint8_t idleEffect = 0;        // Idle effect mode
  uint8_t idleBrightness = 30;   // Idle brightness (dimmer)
  uint32_t idleColor = 0xFF8000; // Idle color (default same as active)
};

struct Settings {
  OutputSettings sein;
  OutputSettings rem;
  OutputSettings devil;
} settings;

// ============== State Variables ==============
bool seinKananOn = false;
bool seinKiriOn = false;
bool hazardOn = false;
bool remOn = true;

// ============== Test Mode Variables ==============
bool testModeRem = false; // Virtual rem input for testing

// ============== Effect Lists ==============
// Sein effects - optimized for turn signals (15 effects)
const uint8_t seinEffects[] = {FX_MODE_SCAN, // 0: Scanner (Knight Rider)
                               FX_MODE_LARSON_SCANNER, // 1: Larson Scanner
                               FX_MODE_THEATER_CHASE,  // 2: Theater Chase
                               FX_MODE_COLOR_WIPE,     // 3: Color Wipe
                               FX_MODE_BLINK,          // 4: Blink
                               FX_MODE_RUNNING_LIGHTS, // 5: Running Lights
                               FX_MODE_FADE,           // 6: Fade
                               FX_MODE_BREATH,         // 7: Breath
                               FX_MODE_CHASE_RAINBOW,  // 8: Chase Rainbow
                               FX_MODE_COMET,          // 9: Comet
                               FX_MODE_METEOR,         // 10: Meteor
                               FX_MODE_METEOR_SMOOTH,  // 11: Meteor Smooth
                               FX_MODE_TWINKLE,        // 12: Twinkle
                               FX_MODE_SPARKLE,        // 13: Sparkle
                               FX_MODE_DISSOLVE};      // 14: Dissolve
const uint8_t numSeinEffects = 15;

// Rem effects - optimized for brake lights (15 effects)
const uint8_t remEffects[] = {FX_MODE_STATIC,         // 0: Solid (always on)
                              FX_MODE_BREATH,         // 1: Breathing
                              FX_MODE_STROBE,         // 2: Strobe (fast flash)
                              FX_MODE_BLINK,          // 3: Blink (slower flash)
                              FX_MODE_FADE,           // 4: Fade In/Out
                              FX_MODE_SPARKLE,        // 5: Sparkle (attention)
                              FX_MODE_GLITTER,        // 6: Glitter (shimmer)
                              FX_MODE_SCAN,           // 7: Scanner
                              FX_MODE_LARSON_SCANNER, // 8: Larson Scanner
                              FX_MODE_THEATER_CHASE,  // 9: Theater Chase
                              FX_MODE_RUNNING_LIGHTS, // 10: Running Lights
                              FX_MODE_COMET,          // 11: Comet
                              FX_MODE_METEOR,         // 12: Meteor
                              FX_MODE_TWINKLE,        // 13: Twinkle
                              FX_MODE_DISSOLVE};      // 14: Dissolve
const uint8_t numRemEffects = 15;

// Idle effects - subtle effects for when off (8 effects)
const uint8_t idleEffects[] = {FX_MODE_STATIC,         // 0: Static dim
                               FX_MODE_BREATH,         // 1: Breathing
                               FX_MODE_FADE,           // 2: Fade
                               FX_MODE_TWINKLE,        // 3: Twinkle
                               FX_MODE_SPARKLE,        // 4: Sparkle
                               FX_MODE_RUNNING_LIGHTS, // 5: Running Lights
                               FX_MODE_GLITTER,        // 6: Glitter
                               FX_MODE_RAINBOW_CYCLE}; // 7: Rainbow
const uint8_t numIdleEffects = 8;

const uint8_t devilEffects[] = {FX_MODE_STATIC,         FX_MODE_BLINK,
                                FX_MODE_BREATH,         FX_MODE_FADE,
                                FX_MODE_STROBE,         FX_MODE_RAINBOW,
                                FX_MODE_RAINBOW_CYCLE,  FX_MODE_PALETTE,
                                FX_MODE_COLORWAVES,     FX_MODE_BPM,
                                FX_MODE_COLOR_WIPE,     FX_MODE_THEATER_CHASE,
                                FX_MODE_RUNNING_LIGHTS, FX_MODE_CHASE_RAINBOW,
                                FX_MODE_SCAN,           FX_MODE_LARSON_SCANNER,
                                FX_MODE_SPARKLE,        FX_MODE_TWINKLE,
                                FX_MODE_GLITTER,        FX_MODE_DISSOLVE,
                                FX_MODE_FIRE_2012,      FX_MODE_METEOR,
                                FX_MODE_METEOR_SMOOTH,  FX_MODE_COMET,
                                FX_MODE_JUGGLE,         FX_MODE_SINELON};
const uint8_t numDevilEffects = 26;

// Palette names
const char *paletteNames[] = {"Rainbow", "Rainbow Stripe", "Cloud",  "Party",
                              "Lava",    "Ocean",          "Forest", "Heat"};
const uint8_t numPalettes = 8;

bool buttonPressed = false;
unsigned long lastButtonPress = 0;

// ============== Dual Core Variables ==============
TaskHandle_t ledTaskHandle = NULL;
SemaphoreHandle_t settingsMutex = NULL;
volatile bool settingsChanged = false;

// ============== HTML Page ==============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>KELIP KELIP</title>
  <style>
    *{box-sizing:border-box;margin:0;padding:0}
    body{font-family:Arial,sans-serif;background:linear-gradient(135deg,#1a1a2e,#16213e);color:#fff;min-height:100vh;padding:10px}
    .header{text-align:center;padding:15px 0;border-bottom:1px solid #333;margin-bottom:15px}
    .header h1{font-size:22px;color:#ff8c00}
    .card{background:rgba(255,255,255,0.05);border-radius:12px;padding:12px;margin-bottom:12px;border:1px solid rgba(255,255,255,0.1)}
    .card h3{font-size:14px;margin-bottom:10px;display:flex;align-items:center;gap:6px}
    .row{display:flex;gap:8px;margin-bottom:8px;align-items:center}
    .row label{min-width:60px;font-size:11px;color:#aaa}
    .row input,.row select{flex:1}
    .btn-group{display:flex;flex-wrap:wrap;gap:6px}
    .btn{flex:1;min-width:60px;padding:10px 5px;border:none;border-radius:8px;font-size:11px;font-weight:600;cursor:pointer}
    .btn:active{transform:scale(0.95)}
    .btn-orange{background:#ff8c00;color:#fff}
    .btn-gray{background:#444;color:#fff}
    .btn-teal{background:#00bcd4;color:#fff}
    .effect-grid{display:grid;grid-template-columns:repeat(4,1fr);gap:5px;margin-top:8px}
    .effect-btn{padding:8px 3px;font-size:9px;background:rgba(255,255,255,0.1);border:1px solid rgba(255,255,255,0.2);color:#fff;border-radius:6px;cursor:pointer}
    .effect-btn.active{background:#3366ff;border-color:#3366ff}
    .slider{width:100%;height:6px;border-radius:3px;background:#333;-webkit-appearance:none}
    .slider::-webkit-slider-thumb{-webkit-appearance:none;width:18px;height:18px;border-radius:50%;background:#3366ff;cursor:pointer}
    select{padding:8px;border-radius:6px;background:#333;color:#fff;border:none;font-size:11px}
    .color-picker{width:50px;height:35px;border:none;border-radius:6px;cursor:pointer;padding:0}
    .tabs{display:flex;gap:5px;margin-bottom:10px}
    .tab{flex:1;padding:10px;text-align:center;background:#333;border-radius:8px;cursor:pointer;font-size:11px}
    .tab.active{background:#3366ff}
    .tab-content{display:none}
    .tab-content.active{display:block}
    .save-btn{width:100%;padding:12px;background:#33cc66;color:#fff;border:none;border-radius:8px;font-size:14px;font-weight:bold;cursor:pointer;margin-top:10px}
    .test-row{display:flex;align-items:center;justify-content:space-between;padding:12px;background:rgba(255,255,255,0.03);border-radius:8px;margin-bottom:8px}
    .test-row label{font-size:13px;display:flex;align-items:center}
    .ind{display:inline-block;width:12px;height:12px;border-radius:50%;margin-right:8px;background:#444}
    .ind.on{background:#4caf50;box-shadow:0 0 8px #4caf50}
    .tbtn{padding:8px 20px;border:none;border-radius:6px;font-size:11px;font-weight:600;cursor:pointer;background:#444;color:#fff}
    .tbtn.on{background:#4caf50;box-shadow:0 0 8px rgba(76,175,80,0.5)}
  </style>
</head>
<body>
  <div class="header"><h1>🏍️ KELIP KELIP</h1></div>
  <div class="tabs">
    <div class="tab active" onclick="showTab(0)">🔶 Sein</div>
    <div class="tab" onclick="showTab(1)">🔴 Rem</div>
    <div class="tab" onclick="showTab(2)">😈 Devil</div>
    <div class="tab" onclick="showTab(3)">🧪 Test</div>
  </div>

  <!-- SEIN TAB -->
  <div class="tab-content active" id="tab0">
    <div class="card">
      <h3>🔶 Kontrol Sein</h3>
      <div class="btn-group">
        <button class="btn btn-orange" onclick="sein('kanan')">Kanan</button>
        <button class="btn btn-orange" onclick="sein('kiri')">Kiri</button>
        <button class="btn btn-orange" onclick="sein('hazard')">Hazard</button>
        <button class="btn btn-gray" onclick="sein('off')">OFF</button>
      </div>
    </div>
    <div class="card">
      <h3>⚡ Mode Aktif</h3>
      <div class="row"><label>Brightness</label><input type="range" class="slider" id="sb" min="0" max="255" value="200" oninput="api('/sein/bri?v='+this.value)"></div>
      <div class="row"><label>Efek</label>
        <select id="se" onchange="api('/sein/fx?v='+this.value)">
          <option value="0">Scanner</option><option value="1">Larson</option><option value="2">Theater</option>
          <option value="3">Wipe</option><option value="4">Blink</option><option value="5">Running</option>
          <option value="6">Fade</option><option value="7">Breath</option><option value="8">Chase</option>
          <option value="9">Comet</option><option value="10">Meteor</option><option value="11">Meteor2</option>
          <option value="12">Twinkle</option><option value="13">Sparkle</option><option value="14">Dissolve</option>
        </select>
      </div>
      <div class="row"><label>Speed</label><input type="range" class="slider" id="ss" min="0" max="255" value="128" oninput="api('/sein/spd?v='+this.value)"></div>
      <div class="row"><label>Warna</label><input type="color" class="color-picker" id="sc" value="#ff8000" onchange="api('/sein/col?c='+this.value.substring(1))"></div>
    </div>
    <div class="card">
      <h3>💤 Mode Idle</h3>
      <div class="row"><label>Brightness</label><input type="range" class="slider" id="sib" min="0" max="100" value="30" oninput="api('/sein/idle/bri?v='+this.value)"></div>
      <div class="row"><label>Efek</label>
        <select id="sie" onchange="api('/sein/idle/fx?v='+this.value)">
          <option value="0">Static</option><option value="1">Breath</option><option value="2">Fade</option>
          <option value="3">Twinkle</option><option value="4">Sparkle</option><option value="5">Running</option>
          <option value="6">Glitter</option><option value="7">Rainbow</option>
        </select>
      </div>
      <div class="row"><label>Warna</label><input type="color" class="color-picker" id="sic" value="#ff8000" onchange="api('/sein/idle/col?c='+this.value.substring(1))"></div>
    </div>
  </div>

  <!-- REM TAB -->
  <div class="tab-content" id="tab1">
    <div class="card">
      <h3>⚡ Mode Aktif (Rem ON)</h3>
      <div class="row"><label>Brightness</label><input type="range" class="slider" id="rb" min="0" max="255" value="200" oninput="api('/rem/bri?v='+this.value)"></div>
      <div class="row"><label>Efek</label>
        <select id="re" onchange="api('/rem/fx?v='+this.value)">
          <option value="0">Solid</option><option value="1">Breath</option><option value="2">Strobe</option>
          <option value="3">Blink</option><option value="4">Fade</option><option value="5">Sparkle</option>
          <option value="6">Glitter</option><option value="7">Scanner</option><option value="8">Larson</option>
          <option value="9">Theater</option><option value="10">Running</option><option value="11">Comet</option>
          <option value="12">Meteor</option><option value="13">Twinkle</option><option value="14">Dissolve</option>
        </select>
      </div>
      <div class="row"><label>Speed</label><input type="range" class="slider" id="rs" min="0" max="255" value="128" oninput="api('/rem/spd?v='+this.value)"></div>
      <div class="row"><label>Warna</label><input type="color" class="color-picker" id="rc" value="#ff0000" onchange="api('/rem/col?c='+this.value.substring(1))"></div>
    </div>
    <div class="card">
      <h3>💤 Mode Idle (Rem OFF)</h3>
      <div class="row"><label>Brightness</label><input type="range" class="slider" id="rib" min="0" max="100" value="30" oninput="api('/rem/idle/bri?v='+this.value)"></div>
      <div class="row"><label>Efek</label>
        <select id="rie" onchange="api('/rem/idle/fx?v='+this.value)">
          <option value="0">Static</option><option value="1">Breath</option><option value="2">Fade</option>
          <option value="3">Twinkle</option><option value="4">Sparkle</option><option value="5">Running</option>
          <option value="6">Glitter</option><option value="7">Rainbow</option>
        </select>
      </div>
      <div class="row"><label>Warna</label><input type="color" class="color-picker" id="ric" value="#ff0000" onchange="api('/rem/idle/col?c='+this.value.substring(1))"></div>
    </div>
  </div>

  <!-- DEVIL TAB -->
  <div class="tab-content" id="tab2">
    <div class="card">
      <h3>😈 Pengaturan Devil</h3>
      <div class="row"><label>Brightness</label><input type="range" class="slider" id="db" min="0" max="255" value="200" oninput="api('/devil/bri?v='+this.value)"></div>
      <div class="row"><label>Speed</label><input type="range" class="slider" id="ds" min="0" max="255" value="128" oninput="api('/devil/spd?v='+this.value)"></div>
      <div class="row"><label>Warna</label><input type="color" class="color-picker" id="dc" value="#0000ff" onchange="api('/devil/col?c='+this.value.substring(1))"></div>
      <label style="font-size:11px;color:#aaa;margin:8px 0 5px;display:block">Pilih Efek</label>
      <div class="effect-grid" id="fxGrid"></div>
    </div>
  </div>

  <!-- TEST TAB -->
  <div class="tab-content" id="tab3">
    <div class="card">
      <h3>🧪 Test Mode</h3>
      <p style="font-size:10px;color:#888;margin-bottom:12px">Simulasi input tanpa switch fisik</p>
      <div class="test-row"><label><span class="ind" id="i0"></span>Sein Kanan</label><button class="tbtn" id="b0" onclick="tgl(0)">OFF</button></div>
      <div class="test-row"><label><span class="ind" id="i1"></span>Sein Kiri</label><button class="tbtn" id="b1" onclick="tgl(1)">OFF</button></div>
      <div class="test-row"><label><span class="ind" id="i2"></span>Hazard</label><button class="tbtn" id="b2" onclick="tgl(2)">OFF</button></div>
      <div class="test-row"><label><span class="ind" id="i3"></span>Rem</label><button class="tbtn" id="b3" onclick="tgl(3)">OFF</button></div>
      <div style="display:flex;gap:8px;margin-top:12px">
        <button class="btn btn-teal" style="flex:1" onclick="allOn()">🔆 Semua ON</button>
        <button class="btn btn-gray" style="flex:1" onclick="allOff()">⭕ Semua OFF</button>
      </div>
    </div>
  </div>

  <button class="save-btn" onclick="api('/save')">💾 Simpan</button>
  <script>
    const fx=['Static','Blink','Breath','Fade','Strobe','Rainbow','R.Cycle','Palette','Waves','BPM','Wipe','Theater','Running','Chase','Scan','Larson','Sparkle','Twinkle','Glitter','Dissolve','Fire','Meteor','Meteor2','Comet','Juggle','Sinelon'];
    const grid=document.getElementById('fxGrid');let curFx=5;
    fx.forEach((n,i)=>{const b=document.createElement('button');b.className='effect-btn'+(i==curFx?' active':'');b.textContent=n;b.onclick=()=>{document.querySelectorAll('.effect-btn').forEach((x,j)=>x.classList.toggle('active',j==i));curFx=i;api('/devil/fx?v='+i);};grid.appendChild(b);});
    function showTab(n){document.querySelectorAll('.tab').forEach((t,i)=>t.classList.toggle('active',i==n));document.querySelectorAll('.tab-content').forEach((c,i)=>c.classList.toggle('active',i==n));}
    function api(u){fetch(u).catch(e=>console.error(e))}
    function sein(m){api('/sein?m='+m)}
    let ts=[0,0,0,0];
    function tgl(n){ts[n]=1-ts[n];updUI();sendT();}
    function allOn(){ts=[1,1,1,1];updUI();sendT();}
    function allOff(){ts=[0,0,0,0];updUI();sendT();}
    function updUI(){for(let i=0;i<4;i++){document.getElementById('b'+i).textContent=ts[i]?'ON':'OFF';document.getElementById('b'+i).classList.toggle('on',ts[i]);document.getElementById('i'+i).classList.toggle('on',ts[i]);}}
    function sendT(){fetch('/test?sk='+ts[0]+'&sl='+ts[1]+'&hz='+ts[2]+'&rm='+ts[3]).catch(e=>console.error(e));}
    function loadSettings(){
      fetch('/settings').then(r=>r.json()).then(d=>{
        // Sein
        if(d.se!=null)document.getElementById('se').value=d.se;
        if(d.ss!=null)document.getElementById('ss').value=d.ss;
        if(d.sb!=null)document.getElementById('sb').value=d.sb;
        if(d.sc)document.getElementById('sc').value='#'+d.sc.padStart(6,'0');
        if(d.sie!=null)document.getElementById('sie').value=d.sie;
        if(d.sib!=null)document.getElementById('sib').value=d.sib;
        if(d.sic)document.getElementById('sic').value='#'+d.sic.padStart(6,'0');
        // Rem
        if(d.re!=null)document.getElementById('re').value=d.re;
        if(d.rs!=null)document.getElementById('rs').value=d.rs;
        if(d.rb!=null)document.getElementById('rb').value=d.rb;
        if(d.rc)document.getElementById('rc').value='#'+d.rc.padStart(6,'0');
        if(d.rie!=null)document.getElementById('rie').value=d.rie;
        if(d.rib!=null)document.getElementById('rib').value=d.rib;
        if(d.ric)document.getElementById('ric').value='#'+d.ric.padStart(6,'0');
        // Devil
        if(d.de!=null){curFx=d.de;document.querySelectorAll('.effect-btn').forEach((x,j)=>x.classList.toggle('active',j==curFx));}
        if(d.ds!=null)document.getElementById('ds').value=d.ds;
        if(d.db!=null)document.getElementById('db').value=d.db;
        if(d.dc)document.getElementById('dc').value='#'+d.dc.padStart(6,'0');
      }).catch(e=>console.log('Load settings error:',e));
    }
    loadSettings();
  </script>
</body>
</html>
)rawliteral";

// ============== Function Declarations ==============
void setupWiFi();
void setupWebServer();
void loadSettings();
void saveSettings();
void updateSegments();
void applyPalette(uint8_t seg, uint8_t pal);

// ============== SETUP ==============
void setup() {
  Serial.begin(115200);
  Serial.println("\n=================================");
  Serial.println("KELIP_KELIP v2.0");
  Serial.println("Speed & Color per Output");
  Serial.println("=================================");

  // Default settings
  settings.sein.color = 0xFF8000;     // Orange
  settings.sein.idleColor = 0xFF8000; // Orange idle
  settings.sein.brightness = 200;     // Default brightness
  settings.rem.color = 0xFF0000;      // Red
  settings.rem.idleColor = 0xFF0000;  // Red idle
  settings.rem.brightness = 200;      // Default brightness
  settings.devil.color = 0x0000FF;    // Blue
  settings.devil.brightness = 200;    // Default brightness
  settings.devil.effect = 5;          // Rainbow

  // Setup pins
  // Note: GPIO 36/34 need external 10K resistor to GND!
  pinMode(PIN_INPUT_SEIN_KANAN, INPUT); // GPIO 36
  pinMode(PIN_INPUT_SEIN_KIRI, INPUT);  // GPIO 34
  pinMode(PIN_INPUT_REM, INPUT);        // GPIO 26
  pinMode(PIN_INPUT_DEVIL, INPUT_PULLUP);

  // Setup FastLED
  FastLED.addLeds<LED_TYPE, PIN_LED_SEIN_KANAN, COLOR_ORDER>(
      ledsSeinKanan, NUM_LEDS_SEIN_KANAN);
  FastLED.addLeds<LED_TYPE, PIN_LED_SEIN_KIRI, COLOR_ORDER>(ledsSeinKiri,
                                                            NUM_LEDS_SEIN_KIRI);
  FastLED.addLeds<LED_TYPE, PIN_LED_REM, COLOR_ORDER>(ledsRem, NUM_LEDS_REM);
  FastLED.addLeds<LED_TYPE, PIN_LED_DEVIL, COLOR_ORDER>(ledsDevil,
                                                        NUM_LEDS_DEVIL);

  // Setup segments
  segSeinKanan = strip.addSegment(ledsSeinKanan, NUM_LEDS_SEIN_KANAN);
  segSeinKiri = strip.addSegment(ledsSeinKiri, NUM_LEDS_SEIN_KIRI);
  segRem = strip.addSegment(ledsRem, NUM_LEDS_REM);
  segDevil = strip.addSegment(ledsDevil, NUM_LEDS_DEVIL);

  // LittleFS
  if (LittleFS.begin(true)) {
    Serial.println("LittleFS OK");
    loadSettings();
  }

  // Initial brightness will be applied per segment in loop
  updateSegments();
  FastLED.clear();
  FastLED.show();

  setupWiFi();
  setupWebServer();

  // Create mutex for thread-safe settings access
  settingsMutex = xSemaphoreCreateMutex();

  // Create LED task on Core 1 (Arduino loop runs on Core 1 by default)
  xTaskCreatePinnedToCore(ledTask,        // Task function
                          "LED_Task",     // Task name
                          8192,           // Stack size
                          NULL,           // Parameters
                          1,              // Priority (1 = normal)
                          &ledTaskHandle, // Task handle
                          1               // Core 1 for LED processing
  );

  Serial.println("\nReady! (Dual Core Mode)");
  Serial.println("Core 0: Web Server");
  Serial.println("Core 1: LED Processing");
  Serial.print("WiFi: ");
  Serial.println(AP_SSID);
  Serial.print("URL: http://");
  Serial.println(WiFi.softAPIP());
}

// ============== LED Task (Core 1) ==============
void ledTask(void *parameter) {
  for (;;) {
    // Read inputs - connect to 3.3V to activate
    bool seinKananRaw = digitalRead(PIN_INPUT_SEIN_KANAN) == HIGH;
    bool seinKiriRaw = digitalRead(PIN_INPUT_SEIN_KIRI) == HIGH;
    bool remInput = digitalRead(PIN_INPUT_REM) == HIGH;
    bool devilButton = digitalRead(PIN_INPUT_DEVIL) == LOW;

    // Apply logic: both sein = hazard, single = kanan/kiri only
    bool seinKananInput = seinKananRaw && !seinKiriRaw;
    bool seinKiriInput = seinKiriRaw && !seinKananRaw;
    bool hazardInput = seinKananRaw && seinKiriRaw;

    // Devil button handling
    if (devilButton && !buttonPressed && (millis() - lastButtonPress > 300)) {
      buttonPressed = true;
      lastButtonPress = millis();
      if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        settings.devil.effect = (settings.devil.effect + 1) % numDevilEffects;
        updateSegments();
        xSemaphoreGive(settingsMutex);
      }
    }
    if (!devilButton)
      buttonPressed = false;

    // Take mutex to read settings safely
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
      // Check if settings changed from web
      if (settingsChanged) {
        updateSegments();
        // Reset effect state for sein and rem so they restart
        strip.getSegment(segSeinKanan).step = 0;
        strip.getSegment(segSeinKanan).call = 0;
        strip.getSegment(segSeinKiri).step = 0;
        strip.getSegment(segSeinKiri).call = 0;
        strip.getSegment(segRem).step = 0;
        strip.getSegment(segRem).call = 0;
        settingsChanged = false;
        Serial.println("Settings updated!");
      }

      // Update states - include test mode and hardware hazard
      bool seinKananActive =
          seinKananOn || seinKananInput || hazardOn || hazardInput;
      bool seinKiriActive =
          seinKiriOn || seinKiriInput || hazardOn || hazardInput;
      bool remActive = remOn && (remInput || testModeRem); // Include test mode

      // Sein Kanan - active or idle
      if (seinKananActive) {
        strip.getSegment(segSeinKanan).mode =
            seinEffects[settings.sein.effect % numSeinEffects];
        strip.getSegment(segSeinKanan).colors[0] = settings.sein.color;
      } else {
        strip.getSegment(segSeinKanan).mode =
            idleEffects[settings.sein.idleEffect % numIdleEffects];
        strip.getSegment(segSeinKanan).colors[0] = settings.sein.idleColor;
      }
      strip.getSegment(segSeinKanan).on = true;

      // Sein Kiri - active or idle
      if (seinKiriActive) {
        strip.getSegment(segSeinKiri).mode =
            seinEffects[settings.sein.effect % numSeinEffects];
        strip.getSegment(segSeinKiri).colors[0] = settings.sein.color;
      } else {
        strip.getSegment(segSeinKiri).mode =
            idleEffects[settings.sein.idleEffect % numIdleEffects];
        strip.getSegment(segSeinKiri).colors[0] = settings.sein.idleColor;
      }
      strip.getSegment(segSeinKiri).on = true;

      // Rem - active or idle
      if (remActive) {
        strip.getSegment(segRem).mode =
            remEffects[settings.rem.effect % numRemEffects];
        strip.getSegment(segRem).colors[0] = settings.rem.color;
      } else {
        strip.getSegment(segRem).mode =
            idleEffects[settings.rem.idleEffect % numIdleEffects];
        strip.getSegment(segRem).colors[0] = settings.rem.idleColor;
      }
      strip.getSegment(segRem).on = true;

      strip.getSegment(segDevil).on = true;

      // Apply brightness
      uint8_t seinKananBri = seinKananActive ? settings.sein.brightness
                                             : settings.sein.idleBrightness;
      uint8_t seinKiriBri = seinKiriActive ? settings.sein.brightness
                                           : settings.sein.idleBrightness;
      uint8_t remBri =
          remActive ? settings.rem.brightness : settings.rem.idleBrightness;

      xSemaphoreGive(settingsMutex);

      // Run effects
      strip.service();

      // Apply brightness scaling
      for (int i = 0; i < NUM_LEDS_SEIN_KANAN; i++)
        ledsSeinKanan[i].nscale8(seinKananBri);
      for (int i = 0; i < NUM_LEDS_SEIN_KIRI; i++)
        ledsSeinKiri[i].nscale8(seinKiriBri);
      for (int i = 0; i < NUM_LEDS_REM; i++)
        ledsRem[i].nscale8(remBri);
      for (int i = 0; i < NUM_LEDS_DEVIL; i++)
        ledsDevil[i].nscale8(settings.devil.brightness);

      FastLED.show();
    }

    vTaskDelay(pdMS_TO_TICKS(10)); // 10ms delay, ~100 FPS
  }
}

// ============== MAIN LOOP (Core 1 - Web Server) ==============
void loop() {
  // Web server runs on Core 1 (Arduino default)
  // But we'll keep it light - just handle clients
  server.handleClient();
  delay(1); // Yield to other tasks
}

// ============== WiFi Setup ==============
void setupWiFi() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  delay(100);
}

// ============== Update Segments ==============
void updateSegments() {
  // Sein - update color, speed, and reset effect state
  strip.getSegment(segSeinKanan).colors[0] = settings.sein.color;
  strip.getSegment(segSeinKanan).speed = settings.sein.speed;
  strip.getSegment(segSeinKanan).step = 0;
  strip.getSegment(segSeinKanan).call = 0;

  strip.getSegment(segSeinKiri).colors[0] = settings.sein.color;
  strip.getSegment(segSeinKiri).speed = settings.sein.speed;
  strip.getSegment(segSeinKiri).step = 0;
  strip.getSegment(segSeinKiri).call = 0;

  // Rem - update color, speed, and reset effect state
  strip.getSegment(segRem).colors[0] = settings.rem.color;
  strip.getSegment(segRem).speed = settings.rem.speed;
  strip.getSegment(segRem).step = 0;
  strip.getSegment(segRem).call = 0;

  // Devil - update all params
  strip.getSegment(segDevil).mode =
      devilEffects[settings.devil.effect % numDevilEffects];
  strip.getSegment(segDevil).colors[0] = settings.devil.color;
  strip.getSegment(segDevil).speed = settings.devil.speed;
  strip.getSegment(segDevil).step = 0;
  strip.getSegment(segDevil).call = 0;

  // Apply palette
  Segment::setPalette(settings.devil.palette);
}

// ============== Load/Save ==============
void loadSettings() {
  File f = LittleFS.open("/cfg.json", "r");
  if (!f)
    return;
  StaticJsonDocument<768> doc;
  if (!deserializeJson(doc, f)) {
    settings.sein.effect = doc["se"] | 0;
    settings.sein.speed = doc["ss"] | 128;
    settings.sein.color = doc["sc"] | 0xFF8000;
    settings.sein.palette = doc["sp"] | 0;
    settings.sein.brightness = doc["sb"] | 200;
    settings.sein.idleEffect = doc["sie"] | 0;
    settings.sein.idleBrightness = doc["sib"] | 30;
    settings.sein.idleColor = doc["sic"] | 0xFF8000;
    settings.rem.effect = doc["re"] | 0;
    settings.rem.speed = doc["rs"] | 128;
    settings.rem.color = doc["rc"] | 0xFF0000;
    settings.rem.palette = doc["rp"] | 0;
    settings.rem.brightness = doc["rb"] | 200;
    settings.rem.idleEffect = doc["rie"] | 0;
    settings.rem.idleBrightness = doc["rib"] | 30;
    settings.rem.idleColor = doc["ric"] | 0xFF0000;
    settings.devil.effect = doc["de"] | 5;
    settings.devil.speed = doc["ds"] | 128;
    settings.devil.color = doc["dc"] | 0x0000FF;
    settings.devil.palette = doc["dp"] | 0;
    settings.devil.brightness = doc["db"] | 200;
  }
  f.close();
}

void saveSettings() {
  File f = LittleFS.open("/cfg.json", "w");
  if (!f)
    return;
  StaticJsonDocument<768> doc;
  doc["se"] = settings.sein.effect;
  doc["ss"] = settings.sein.speed;
  doc["sc"] = settings.sein.color;
  doc["sp"] = settings.sein.palette;
  doc["sb"] = settings.sein.brightness;
  doc["sie"] = settings.sein.idleEffect;
  doc["sib"] = settings.sein.idleBrightness;
  doc["sic"] = settings.sein.idleColor;
  doc["re"] = settings.rem.effect;
  doc["rs"] = settings.rem.speed;
  doc["rc"] = settings.rem.color;
  doc["rp"] = settings.rem.palette;
  doc["rb"] = settings.rem.brightness;
  doc["rie"] = settings.rem.idleEffect;
  doc["rib"] = settings.rem.idleBrightness;
  doc["ric"] = settings.rem.idleColor;
  doc["de"] = settings.devil.effect;
  doc["ds"] = settings.devil.speed;
  doc["dc"] = settings.devil.color;
  doc["dp"] = settings.devil.palette;
  doc["db"] = settings.devil.brightness;
  serializeJson(doc, f);
  f.close();
  Serial.println("Saved!");
}

// ============== Web Server ==============
void setupWebServer() {
  server.on("/", []() { server.send_P(200, "text/html", index_html); });

  // Sein Control
  server.on("/sein", []() {
    String m = server.arg("m");
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      seinKananOn = (m == "kanan" || m == "hazard");
      seinKiriOn = (m == "kiri" || m == "hazard");
      hazardOn = (m == "hazard");
      if (m == "off")
        seinKananOn = seinKiriOn = hazardOn = false;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/sein/bri", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.sein.brightness = server.arg("v").toInt();
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/sein/fx", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.sein.effect = server.arg("v").toInt();
      settingsChanged = true;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/sein/spd", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.sein.speed = server.arg("v").toInt();
      settingsChanged = true;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/sein/col", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.sein.color = strtol(server.arg("c").c_str(), NULL, 16);
      settingsChanged = true;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/sein/pal", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.sein.palette = server.arg("v").toInt();
      settingsChanged = true;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/sein/idle/fx", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.sein.idleEffect = server.arg("v").toInt();
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/sein/idle/bri", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.sein.idleBrightness = server.arg("v").toInt();
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/sein/idle/col", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.sein.idleColor = strtol(server.arg("c").c_str(), NULL, 16);
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  // Rem
  server.on("/rem/bri", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.rem.brightness = server.arg("v").toInt();
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/rem/fx", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.rem.effect = server.arg("v").toInt();
      settingsChanged = true;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/rem/spd", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.rem.speed = server.arg("v").toInt();
      settingsChanged = true;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/rem/col", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.rem.color = strtol(server.arg("c").c_str(), NULL, 16);
      settingsChanged = true;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/rem/pal", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.rem.palette = server.arg("v").toInt();
      settingsChanged = true;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/rem/idle/fx", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.rem.idleEffect = server.arg("v").toInt();
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/rem/idle/bri", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.rem.idleBrightness = server.arg("v").toInt();
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/rem/idle/col", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.rem.idleColor = strtol(server.arg("c").c_str(), NULL, 16);
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  // Devil
  server.on("/devil/bri", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.devil.brightness = server.arg("v").toInt();
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/devil/fx", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.devil.effect = server.arg("v").toInt();
      settingsChanged = true;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/devil/spd", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.devil.speed = server.arg("v").toInt();
      settingsChanged = true;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/devil/col", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.devil.color = strtol(server.arg("c").c_str(), NULL, 16);
      settingsChanged = true;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  server.on("/devil/pal", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      settings.devil.palette = server.arg("v").toInt();
      Segment::setPalette(settings.devil.palette);
      settingsChanged = true;
      xSemaphoreGive(settingsMutex);
    }
    server.send(200);
  });

  // Save
  server.on("/save", []() {
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
      saveSettings();
      xSemaphoreGive(settingsMutex);
    }
    server.send(200, "text/plain", "OK");
  });

  // Test Mode Control
  server.on("/test", []() {
    Serial.println("TEST endpoint called!");
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      // Get test mode values from params
      seinKananOn = server.arg("sk").toInt() == 1;
      seinKiriOn = server.arg("sl").toInt() == 1;
      hazardOn = server.arg("hz").toInt() == 1;
      testModeRem = server.arg("rm").toInt() == 1;
      Serial.printf("Test: SK=%d SL=%d HZ=%d RM=%d\n", seinKananOn, seinKiriOn,
                    hazardOn, testModeRem);
      xSemaphoreGive(settingsMutex);
    }
    server.send(200, "text/plain", "OK");
  });

  // Status endpoint for monitoring
  server.on("/status", []() {
    String json = "{";
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      json += "\"sk\":" + String(seinKananOn || hazardOn ? 1 : 0) + ",";
      json += "\"sl\":" + String(seinKiriOn || hazardOn ? 1 : 0) + ",";
      json += "\"hz\":" + String(hazardOn ? 1 : 0) + ",";
      json += "\"rm\":" + String(testModeRem ? 1 : 0);
      xSemaphoreGive(settingsMutex);
    }
    json += "}";
    server.send(200, "application/json", json);
  });

  // Get all settings (for web UI to load current values)
  server.on("/settings", []() {
    String json = "{";
    if (xSemaphoreTake(settingsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      // Sein settings
      json += "\"se\":" + String(settings.sein.effect) + ",";
      json += "\"ss\":" + String(settings.sein.speed) + ",";
      json += "\"sb\":" + String(settings.sein.brightness) + ",";
      json += "\"sc\":\"" + String(settings.sein.color, HEX) + "\",";
      json += "\"sie\":" + String(settings.sein.idleEffect) + ",";
      json += "\"sib\":" + String(settings.sein.idleBrightness) + ",";
      json += "\"sic\":\"" + String(settings.sein.idleColor, HEX) + "\",";
      // Rem settings
      json += "\"re\":" + String(settings.rem.effect) + ",";
      json += "\"rs\":" + String(settings.rem.speed) + ",";
      json += "\"rb\":" + String(settings.rem.brightness) + ",";
      json += "\"rc\":\"" + String(settings.rem.color, HEX) + "\",";
      json += "\"rie\":" + String(settings.rem.idleEffect) + ",";
      json += "\"rib\":" + String(settings.rem.idleBrightness) + ",";
      json += "\"ric\":\"" + String(settings.rem.idleColor, HEX) + "\",";
      // Devil settings
      json += "\"de\":" + String(settings.devil.effect) + ",";
      json += "\"ds\":" + String(settings.devil.speed) + ",";
      json += "\"db\":" + String(settings.devil.brightness) + ",";
      json += "\"dc\":\"" + String(settings.devil.color, HEX) + "\"";
      xSemaphoreGive(settingsMutex);
    }
    json += "}";
    server.send(200, "application/json", json);
  });

  server.begin();
}
