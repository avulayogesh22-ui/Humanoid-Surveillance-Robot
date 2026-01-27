/****************************************************
 * ESP32-CAM Security System - FINAL VERSION
 * Auto Detection + Flash Light + Family Detection
 ****************************************************/

#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "esp_http_server.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

/* ========== USER SETTINGS ========== */
const char* WIFI_SSID     = "enter your name";
const char* WIFI_PASSWORD = "enter your password";

String BOT_TOKEN = "telegram bot token";
String CHAT_ID   = "telegram chat id";

// Roboflow credentials
#define ROBOFLOW_API_KEY "if i have roboflow ai detection if needed"
#define ROBOFLOW_MODEL "with model id  if needed"
#define ROBOFLOW_VERSION "1"
/* ================================== */

#define FLASH_LED_PIN 4
#define CAMERA_MODEL_AI_THINKER

#if defined(CAMERA_MODEL_AI_THINKER)
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
#endif

httpd_handle_t web_server = NULL;
httpd_handle_t stream_server = NULL;

// Detection settings
bool AUTO_MODE = false;
unsigned long lastDetection = 0;
const unsigned long DETECTION_INTERVAL = 15000;  // 15 seconds
String lastDetectedPerson = "";

/* ========== HTML PAGE ========== */
static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Security System</title>
<style>
body{
  background:#0a0a0a;
  color:#fff;
  font-family:Arial, sans-serif;
  padding:15px;
  margin:0;
}
h2{
  color:#00ff88;
  text-align:center;
  margin:20px 0;
  font-size:26px;
}
.container{
  max-width:1200px;
  margin:0 auto;
  display:grid;
  grid-template-columns:2fr 1fr;
  gap:20px;
}
@media (max-width:968px){
  .container{grid-template-columns:1fr;}
}
.video-section{
  background:#111;
  border-radius:10px;
  padding:15px;
  border:2px solid #00ff88;
}
.live-badge{
  display:inline-block;
  background:#ff0000;
  color:white;
  padding:8px 20px;
  border-radius:20px;
  font-weight:bold;
  margin-bottom:10px;
  animation:pulse 2s infinite;
}
@keyframes pulse{
  0%,100%{opacity:1;}
  50%{opacity:0.6;}
}
#cam{
  width:100%;
  border:2px solid #00ff88;
  border-radius:8px;
  background:#000;
}
.control-panel{
  background:#111;
  border-radius:10px;
  padding:15px;
  border:2px solid #00ff88;
}
.section{
  margin-bottom:20px;
}
.section-title{
  font-size:14px;
  color:#00ff88;
  margin-bottom:10px;
  padding-bottom:5px;
  border-bottom:1px solid #333;
}
.mode-toggle{
  display:grid;
  grid-template-columns:1fr 1fr;
  gap:10px;
  margin-bottom:15px;
}
.mode-btn{
  padding:12px;
  font-size:14px;
  font-weight:bold;
  border:2px solid #444;
  border-radius:8px;
  cursor:pointer;
  background:#222;
  color:#fff;
  transition:all 0.3s;
}
.mode-btn.active{
  background:#00ff88;
  color:#000;
  border-color:#00ff88;
}
button{
  width:100%;
  padding:14px;
  margin-bottom:10px;
  font-size:15px;
  font-weight:bold;
  border-radius:8px;
  border:none;
  cursor:pointer;
  transition:all 0.3s;
  color:white;
}
button:hover{
  transform:translateY(-2px);
  box-shadow:0 4px 10px rgba(0,255,136,0.3);
}
button:active{
  transform:translateY(0);
}
.btn-emergency{background:#ff0844;}
.btn-police{background:#2c5364;}
.btn-detect{background:#667eea;}
.btn-capture{background:#11998e;}
#status{
  margin-top:15px;
  padding:12px;
  border-radius:8px;
  text-align:center;
  display:none;
  font-weight:bold;
}
.success{background:#11998e;display:block;}
.error{background:#ff0844;display:block;}
.info{background:#667eea;display:block;}
.detection-info{
  background:#1a1a1a;
  padding:12px;
  border-radius:8px;
  margin-top:10px;
  border:1px solid #333;
}
.detection-label{
  font-size:11px;
  color:#888;
  margin-bottom:5px;
}
.detection-value{
  font-size:16px;
  color:#00ff88;
  font-weight:bold;
}
.stats{
  display:grid;
  grid-template-columns:1fr 1fr;
  gap:10px;
  margin-top:15px;
}
.stat{
  background:#1a1a1a;
  padding:12px;
  border-radius:8px;
  text-align:center;
  border:1px solid #333;
}
.stat-value{
  font-size:24px;
  color:#00ff88;
  font-weight:bold;
}
.stat-label{
  font-size:11px;
  color:#888;
  margin-top:3px;
}
.auto-info{
  background:#1a1a1a;
  padding:10px;
  border-radius:8px;
  margin-top:10px;
  font-size:12px;
  color:#aaa;
  border:1px solid #333;
  display:none;
}
</style>
</head>
<body>

<h2>SECURITY SYSTEM</h2>

<div class="container">
  <!-- LIVE STREAM -->
  <div class="video-section">
    <span class="live-badge">LIVE</span>
    <img id="cam" src="">
  </div>
  
  <!-- CONTROL PANEL -->
  <div class="control-panel">
    
    <!-- MODE -->
    <div class="section">
      <div class="section-title">MODE</div>
      <div class="mode-toggle">
        <button class="mode-btn active" id="manualBtn" onclick="setMode('manual')">MANUAL</button>
        <button class="mode-btn" id="autoBtn" onclick="setMode('auto')">AUTO</button>
      </div>
      <div class="auto-info" id="autoInfo">
        Auto mode: Detects and sends alerts every 15 seconds
      </div>
    </div>
    
    <!-- EMERGENCY -->
    <div class="section">
      <div class="section-title">EMERGENCY</div>
      <button class="btn-emergency" onclick="sendEmergency()">
        CALL POLICE - EMERGENCY
      </button>
      <button class="btn-police" onclick="sendPolice()">
        SECURITY BREACH ALERT
      </button>
    </div>
    
    <!-- DETECTION -->
    <div class="section">
      <div class="section-title">MANUAL CONTROL</div>
      <button class="btn-detect" onclick="detectNow()">
        Detect Person Now
      </button>
      <button class="btn-capture" onclick="capturePhoto()">
        Capture Photo
      </button>
    </div>
    
    <!-- LAST DETECTION -->
    <div class="section">
      <div class="section-title">LAST DETECTION</div>
      <div class="detection-info">
        <div class="detection-label">Status:</div>
        <div class="detection-value" id="lastPerson">No detection yet</div>
      </div>
    </div>
    
    <!-- STATS -->
    <div class="stats">
      <div class="stat">
        <div class="stat-value" id="alerts">0</div>
        <div class="stat-label">Alerts</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="detections">0</div>
        <div class="stat-label">Detections</div>
      </div>
    </div>
    
    <div id="status"></div>
  </div>
</div>

<script>
let alertCount = 0;
let detectionCount = 0;

window.onload = function() {
  document.getElementById('cam').src = 
    window.location.protocol + '//' + window.location.hostname + ':81/stream';
  setInterval(updateStatus, 2000);
};

function showStatus(msg, type) {
  const status = document.getElementById('status');
  status.textContent = msg;
  status.className = type;
  setTimeout(() => status.style.display = 'none', 4000);
}

function updateStats() {
  document.getElementById('alerts').textContent = alertCount;
  document.getElementById('detections').textContent = detectionCount;
}

function updateStatus() {
  fetch('/status')
    .then(r => r.json())
    .then(data => {
      document.getElementById('lastPerson').textContent = data.lastPerson || 'No detection yet';
    });
}

function setMode(mode) {
  document.getElementById('autoBtn').classList.remove('active');
  document.getElementById('manualBtn').classList.remove('active');
  
  if (mode === 'auto') {
    document.getElementById('autoBtn').classList.add('active');
    document.getElementById('autoInfo').style.display = 'block';
  } else {
    document.getElementById('manualBtn').classList.add('active');
    document.getElementById('autoInfo').style.display = 'none';
  }
  
  fetch('/mode?set=' + mode)
    .then(r => r.text())
    .then(data => showStatus(data, 'info'));
}

function sendEmergency() {
  if (!confirm('Send EMERGENCY ALERT to call police?')) return;
  showStatus('Sending emergency alert...', 'info');
  fetch('/emergency')
    .then(r => r.text())
    .then(data => {
      alertCount++;
      updateStats();
      showStatus(data, 'success');
    })
    .catch(e => showStatus('Error: ' + e, 'error'));
}

function sendPolice() {
  showStatus('Sending security alert...', 'info');
  fetch('/police')
    .then(r => r.text())
    .then(data => {
      alertCount++;
      updateStats();
      showStatus(data, 'success');
    })
    .catch(e => showStatus('Error: ' + e, 'error'));
}

function detectNow() {
  showStatus('Detecting...', 'info');
  fetch('/detect')
    .then(r => r.text())
    .then(data => {
      detectionCount++;
      updateStats();
      showStatus(data, 'success');
    })
    .catch(e => showStatus('Error: ' + e, 'error'));
}

function capturePhoto() {
  showStatus('Capturing...', 'info');
  fetch('/capture')
    .then(r => r.text())
    .then(data => {
      detectionCount++;
      updateStats();
      showStatus(data, 'success');
    })
    .catch(e => showStatus('Error: ' + e, 'error'));
}
</script>

</body>
</html>
)rawliteral";

/* ========== FLASH LIGHT CONTROL ========== */
void flashOn() {
  digitalWrite(FLASH_LED_PIN, HIGH);
}

void flashOff() {
  digitalWrite(FLASH_LED_PIN, LOW);
}

void flashBlink(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(FLASH_LED_PIN, HIGH);
    delay(150);
    digitalWrite(FLASH_LED_PIN, LOW);
    delay(150);
  }
}

/* ========== TELEGRAM FUNCTIONS ========== */
void sendTelegramMessage(String msg) {
  WiFiClientSecure client;
  client.setInsecure();
  
  if (!client.connect("api.telegram.org", 443)) {
    Serial.println("Telegram failed");
    return;
  }
  
  msg.replace(" ", "%20");
  msg.replace("!", "%21");
  msg.replace("\n", "%0A");
  
  String url = "/bot" + BOT_TOKEN + "/sendMessage?chat_id=" + CHAT_ID + "&text=" + msg;
  
  client.print("GET " + url + " HTTP/1.1\r\n" +
               "Host: api.telegram.org\r\n" +
               "Connection: close\r\n\r\n");
  
  delay(1000);
  client.stop();
  Serial.println("Message sent");
}

void sendTelegramPhoto(camera_fb_t *fb, String caption) {
  Serial.println("Sending photo...");
  
  WiFiClientSecure client;
  client.setInsecure();
  
  if (!client.connect("api.telegram.org", 443)) {
    Serial.println("Upload failed");
    return;
  }
  
  String boundary = "----ESP32";
  String head = "--" + boundary + "\r\n" +
                "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n" +
                CHAT_ID + "\r\n" +
                "--" + boundary + "\r\n" +
                "Content-Disposition: form-data; name=\"caption\"\r\n\r\n" +
                caption + "\r\n" +
                "--" + boundary + "\r\n" +
                "Content-Disposition: form-data; name=\"photo\"; filename=\"cam.jpg\"\r\n" +
                "Content-Type: image/jpeg\r\n\r\n";
  
  String tail = "\r\n--" + boundary + "--\r\n";
  
  client.println("POST /bot" + BOT_TOKEN + "/sendPhoto HTTP/1.1");
  client.println("Host: api.telegram.org");
  client.println("Content-Type: multipart/form-data; boundary=" + boundary);
  client.println("Content-Length: " + String(head.length() + fb->len + tail.length()));
  client.println();
  client.print(head);
  
  const size_t chunkSize = 512;
  for (size_t i = 0; i < fb->len; i += chunkSize) {
    client.write(fb->buf + i, min(chunkSize, fb->len - i));
  }
  
  client.print(tail);
  delay(1000);
  client.stop();
  Serial.println("Photo sent");
}

/* ========== IMPROVED AI DETECTION ========== */
String detectPerson(camera_fb_t *fb) {
  HTTPClient http;
  
  // Lower confidence for better detection
  String url = "https://detect.roboflow.com/" ROBOFLOW_MODEL "/" ROBOFLOW_VERSION 
               "?api_key=" ROBOFLOW_API_KEY "&confidence=20&overlap=30";
  
  Serial.println("AI detecting...");
  http.begin(url);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  http.setTimeout(20000);  // Increased timeout
  
  int code = http.POST(fb->buf, fb->len);
  
  if (code > 0) {
    String payload = http.getString();
    Serial.println("Response received");
    
    DynamicJsonDocument doc(4096);
    DeserializationError error = deserializeJson(doc, payload);
    
    if (error) {
      Serial.println("JSON parse failed");
      http.end();
      return "";
    }
    
    JsonArray predictions = doc["predictions"];
    
    if (predictions.size() > 0) {
      // Get highest confidence detection
      float maxConf = 0;
      String bestName = "";
      
      for (JsonObject pred : predictions) {
        float conf = pred["confidence"].as<float>();
        if (conf > maxConf) {
          maxConf = conf;
          bestName = pred["class"].as<String>();
        }
      }
      
      Serial.printf("Detected: %s (%.1f%%)\n", bestName.c_str(), maxConf * 100);
      http.end();
      return bestName;
    } else {
      Serial.println("No predictions in response");
    }
  } else {
    Serial.println("HTTP Error: " + String(code));
  }
  
  http.end();
  return "";
}

/* ========== HTTP HANDLERS ========== */
esp_err_t index_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, INDEX_HTML, HTTPD_RESP_USE_STRLEN);
}

esp_err_t status_handler(httpd_req_t *req) {
  char json[128];
  snprintf(json, sizeof(json), "{\"lastPerson\":\"%s\"}", 
           lastDetectedPerson.length() > 0 ? lastDetectedPerson.c_str() : "No detection yet");
  httpd_resp_set_type(req, "application/json");
  return httpd_resp_send(req, json, strlen(json));
}

esp_err_t mode_handler(httpd_req_t *req) {
  char query[32];
  if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
    if (strstr(query, "auto")) {
      AUTO_MODE = true;
      lastDetection = millis();  // Reset timer
      Serial.println("AUTO MODE ON");
      flashBlink(2);
      return httpd_resp_send(req, "Auto mode enabled - detecting every 15 seconds", HTTPD_RESP_USE_STRLEN);
    } else {
      AUTO_MODE = false;
      Serial.println("MANUAL MODE");
      flashBlink(1);
      return httpd_resp_send(req, "Manual mode enabled", HTTPD_RESP_USE_STRLEN);
    }
  }
  return httpd_resp_send(req, "Mode updated", HTTPD_RESP_USE_STRLEN);
}

esp_err_t emergency_handler(httpd_req_t *req) {
  Serial.println("EMERGENCY - CALL POLICE!");
  
  // Flash 5 times for emergency
  flashBlink(5);
  
  sendTelegramMessage("EMERGENCY ALERT\n\nCALL POLICE IMMEDIATELY!\n\nSomeone came - Security breach detected\n\nRequesting immediate assistance!");
  
  // Turn on flash for photo
  flashOn();
  delay(100);
  
  camera_fb_t *fb = esp_camera_fb_get();
  if (fb) {
    sendTelegramPhoto(fb, "EMERGENCY - CALL POLICE - Someone detected");
    esp_camera_fb_return(fb);
  }
  
  flashOff();
  
  return httpd_resp_send(req, "Emergency alert sent - Police notified", HTTPD_RESP_USE_STRLEN);
}

esp_err_t police_handler(httpd_req_t *req) {
  Serial.println("SECURITY BREACH!");
  
  flashBlink(3);
  
  sendTelegramMessage("SECURITY BREACH ALERT\n\nUnauthorized access detected\n\nImmediate action required");
  
  flashOn();
  delay(100);
  
  camera_fb_t *fb = esp_camera_fb_get();
  if (fb) {
    sendTelegramPhoto(fb, "Security breach detected");
    esp_camera_fb_return(fb);
  }
  
  flashOff();
  
  return httpd_resp_send(req, "Security alert sent", HTTPD_RESP_USE_STRLEN);
}

esp_err_t detect_handler(httpd_req_t *req) {
  Serial.println("Manual detection triggered");
  
  flashOn();
  delay(100);
  
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    flashOff();
    return httpd_resp_send(req, "Camera error", HTTPD_RESP_USE_STRLEN);
  }
  
  String detected = detectPerson(fb);
  
  if (detected != "" && detected.length() > 0) {
    // Check if it's a trained person (family member)
    if (detected != "Unknown" && detected != "unknown" && detected != "person") {
      lastDetectedPerson = "Family Member: " + detected;
      sendTelegramMessage("Family Member Detected: " + detected);
      sendTelegramPhoto(fb, "Family Member: " + detected);
      
      esp_camera_fb_return(fb);
      flashOff();
      return httpd_resp_send(req, ("Family Member: " + detected).c_str(), HTTPD_RESP_USE_STRLEN);
    } else {
      lastDetectedPerson = "Unknown Person Detected";
      sendTelegramMessage("ALERT: Unknown Person Detected!");
      sendTelegramPhoto(fb, "Unknown Person Detected");
      
      esp_camera_fb_return(fb);
      flashOff();
      return httpd_resp_send(req, "Unknown Person Detected", HTTPD_RESP_USE_STRLEN);
    }
  }
  
  lastDetectedPerson = "No person detected";
  esp_camera_fb_return(fb);
  flashOff();
  return httpd_resp_send(req, "No person detected", HTTPD_RESP_USE_STRLEN);
}

esp_err_t capture_handler(httpd_req_t *req) {
  flashOn();
  delay(100);
  
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    flashOff();
    return httpd_resp_send(req, "Camera error", HTTPD_RESP_USE_STRLEN);
  }
  
  sendTelegramPhoto(fb, "Manual capture from security system");
  esp_camera_fb_return(fb);
  
  flashOff();
  
  return httpd_resp_send(req, "Photo sent to Telegram", HTTPD_RESP_USE_STRLEN);
}

esp_err_t stream_handler(httpd_req_t *req) {
  camera_fb_t *fb = NULL;
  esp_err_t res = ESP_OK;
  char part_buf[64];
  
  static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=123456789";
  static const char* _STREAM_BOUNDARY = "\r\n--123456789\r\n";
  static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";
  
  httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
  
  while (true) {
    fb = esp_camera_fb_get();
    if (!fb) {
      res = ESP_FAIL;
      break;
    }
    
    if (res == ESP_OK) {
      res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
    }
    if (res == ESP_OK) {
      size_t hlen = snprintf(part_buf, 64, _STREAM_PART, fb->len);
      res = httpd_resp_send_chunk(req, part_buf, hlen);
    }
    if (res == ESP_OK) {
      res = httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len);
    }
    
    esp_camera_fb_return(fb);
    if (res != ESP_OK) break;
    delay(10);
  }
  
  return res;
}

/* ========== SETUP ========== */
void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  
  Serial.begin(115200);
  Serial.println("\n\nSECURITY SYSTEM v2.0");
  
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);
  
  // Camera with higher quality for better detection
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_SVGA;  // 800x600 - Better for detection
  config.jpeg_quality = 10;  // Higher quality
  config.fb_count = 2;
  config.grab_mode = CAMERA_GRAB_LATEST;
  
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera failed: 0x%x\n", err);
    ESP.restart();
  }
  
  sensor_t *s = esp_camera_sensor_get();
  s->set_brightness(s, 0);
  s->set_contrast(s, 0);
  s->set_saturation(s, 0);
  s->set_hmirror(s, 1);
  s->set_vflip(s, 1);
  
  Serial.println("Camera OK");
  
  // WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setSleep(false);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nWiFi failed!");
    ESP.restart();
  }
  
  Serial.println("\nWiFi OK");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  
  flashBlink(3);
  
  // Web server
  httpd_config_t web_cfg = HTTPD_DEFAULT_CONFIG();
  web_cfg.server_port = 80;
  web_cfg.max_open_sockets = 7;
  
  if (httpd_start(&web_server, &web_cfg) == ESP_OK) {
    httpd_uri_t uri_index     = {"/", HTTP_GET, index_handler};
    httpd_uri_t uri_status    = {"/status", HTTP_GET, status_handler};
    httpd_uri_t uri_mode      = {"/mode", HTTP_GET, mode_handler};
    httpd_uri_t uri_emergency = {"/emergency", HTTP_GET, emergency_handler};
    httpd_uri_t uri_police    = {"/police", HTTP_GET, police_handler};
    httpd_uri_t uri_detect    = {"/detect", HTTP_GET, detect_handler};
    httpd_uri_t uri_capture   = {"/capture", HTTP_GET, capture_handler};
    
    httpd_register_uri_handler(web_server, &uri_index);
    httpd_register_uri_handler(web_server, &uri_status);
    httpd_register_uri_handler(web_server, &uri_mode);
    httpd_register_uri_handler(web_server, &uri_emergency);
    httpd_register_uri_handler(web_server, &uri_police);
    httpd_register_uri_handler(web_server, &uri_detect);
    httpd_register_uri_handler(web_server, &uri_capture);
    
    Serial.println("Web server OK");
  }
  
  // Stream server
  httpd_config_t stream_cfg = HTTPD_DEFAULT_CONFIG();
  stream_cfg.server_port = 81;
  stream_cfg.ctrl_port = 32769;
  stream_cfg.max_open_sockets = 7;
  
  if (httpd_start(&stream_server, &stream_cfg) == ESP_OK) {
    httpd_uri_t uri_stream = {"/stream", HTTP_GET, stream_handler};
    httpd_register_uri_handler(stream_server, &uri_stream);
    Serial.println("Stream OK");
  }
  
  Serial.println("\nSYSTEM READY");
  Serial.print("Open: http://");
  Serial.println(WiFi.localIP());
  
  sendTelegramMessage("Security System Online\nAI detection ready");
}

/* ========== LOOP - AUTO MODE ========== */
void loop() {
  // AUTO MODE DETECTION
  if (AUTO_MODE) {
    if (millis() - lastDetection >= DETECTION_INTERVAL) {
      Serial.println("\n=== AUTO DETECTION ===");
      
      flashOn();
      delay(100);
      
      camera_fb_t *fb = esp_camera_fb_get();
      if (fb) {
        String detected = detectPerson(fb);
        
        if (detected != "" && detected.length() > 0) {
          // Check if family member or unknown
          if (detected != "Unknown" && detected != "unknown" && detected != "person") {
            Serial.println("AUTO: Family Member - " + detected);
            lastDetectedPerson = "Family Member: " + detected;
            
            sendTelegramMessage("Family Member Detected: " + detected);
            sendTelegramPhoto(fb, "Family Member: " + detected);
          } else {
            Serial.println("AUTO: Unknown Person!");
            lastDetectedPerson = "Unknown Person";
            
            sendTelegramMessage("ALERT: Unknown Person Detected!");
            sendTelegramPhoto(fb, "Unknown Person Detected");
          }
        } else {
          Serial.println("AUTO: No person detected");
        }
        
        esp_camera_fb_return(fb);
      }
      
      flashOff();
      lastDetection = millis();
    }
  }
  
  // WiFi check
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 10000) {
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("WiFi reconnecting...");
      WiFi.reconnect();
    }
    lastCheck = millis();
  }
  
  delay(100);
}