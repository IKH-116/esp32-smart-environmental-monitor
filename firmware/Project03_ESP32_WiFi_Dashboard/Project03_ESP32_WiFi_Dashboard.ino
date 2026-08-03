#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// =========================
// Wi-Fi Configuration
// =========================

const char* WIFI_NAME = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

WebServer server(80);

// =========================
// Hardware Configuration
// =========================

#define DHT_PIN 4
#define DHT_TYPE DHT11

const int BUZZER_PIN = 18;
const float ALARM_TEMPERATURE = 30.0;

// =========================
// OLED Configuration
// =========================

const int SCREEN_WIDTH = 128;
const int SCREEN_HEIGHT = 64;
const int OLED_RESET = -1;
const int OLED_ADDRESS = 0x3C;
const int OLED_SDA = 21;
const int OLED_SCL = 22;

DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// =========================
// Sensor and Alarm State
// =========================

float temperature = 0.0;
float humidity = 0.0;
bool sensorError = true;
bool alarmEnabled = true;
bool oledAvailable = false;

// =========================
// Timing
// =========================

unsigned long previousSensorTime = 0;
unsigned long previousWiFiAttemptTime = 0;
const unsigned long SENSOR_INTERVAL = 2000;
const unsigned long WIFI_RECONNECT_INTERVAL = 10000;

// =========================
// Dashboard HTML (flash stored)
// =========================

static const char DASHBOARD_HTML[] PROGMEM = R"ESP32DASH(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32 Environmental Dashboard</title>
  <style>
    * { box-sizing: border-box; }
    :root {
      color-scheme: dark;
      --panel: rgba(255, 255, 255, 0.07);
      --border: rgba(255, 255, 255, 0.09);
      --muted: #94a3b8;
      --text: #e2e8f0;
      --safe: #22c55e;
      --danger: #ef4444;
      --warning: #f59e0b;
      --accent: #38bdf8;
    }
    body {
      margin: 0;
      min-height: 100vh;
      padding: 28px 16px;
      font-family: Arial, Helvetica, sans-serif;
      background: linear-gradient(135deg, #0f172a, #1e293b);
      color: var(--text);
    }
    .container { width: 100%; max-width: 1050px; margin: 0 auto; }
    .header { text-align: center; margin-bottom: 28px; }
    .header h1 { margin: 0 0 10px; font-size: 32px; }
    .header p { margin: 0; color: var(--muted); font-size: 15px; }
    .connection {
      display: inline-flex;
      align-items: center;
      gap: 8px;
      margin-top: 14px;
      padding: 8px 14px;
      border-radius: 999px;
      background: rgba(255, 255, 255, 0.08);
      font-size: 13px;
    }
    .dot {
      width: 10px;
      height: 10px;
      border-radius: 50%;
      background: var(--warning);
      box-shadow: 0 0 10px rgba(245, 158, 11, 0.9);
    }
    .dot.online {
      background: var(--safe);
      box-shadow: 0 0 10px rgba(34, 197, 94, 0.9);
    }
    .dot.offline {
      background: var(--danger);
      box-shadow: 0 0 10px rgba(239, 68, 68, 0.9);
    }
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(220px, 1fr));
      gap: 18px;
    }
    .card, .panel {
      border: 1px solid var(--border);
      border-radius: 18px;
      background: var(--panel);
      backdrop-filter: blur(10px);
      box-shadow: 0 12px 30px rgba(0, 0, 0, 0.25);
    }
    .card {
      padding: 24px;
      transition: transform 0.2s ease, border-color 0.2s ease;
    }
    .card:hover { transform: translateY(-4px); border-color: rgba(255, 255, 255, 0.18); }
    .icon { font-size: 28px; margin-bottom: 14px; }
    .label { color: var(--muted); font-size: 14px; margin-bottom: 10px; }
    .value { font-size: 34px; font-weight: bold; line-height: 1.15; overflow-wrap: anywhere; }
    .unit { font-size: 18px; color: #cbd5e1; }
    .badge {
      display: inline-block;
      margin-top: 12px;
      padding: 7px 11px;
      border-radius: 999px;
      font-size: 13px;
      font-weight: bold;
    }
    .safe { background: rgba(34, 197, 94, 0.18); color: #86efac; }
    .danger { background: rgba(239, 68, 68, 0.18); color: #fca5a5; }
    .warning { background: rgba(245, 158, 11, 0.18); color: #fcd34d; }
    .neutral { background: rgba(56, 189, 248, 0.16); color: #7dd3fc; }
    .alert {
      margin-top: 20px;
      padding: 18px;
      border-radius: 16px;
      text-align: center;
      font-weight: bold;
    }
    .panel { margin-top: 20px; padding: 22px; }
    .panel h2 { margin: 0 0 16px; font-size: 20px; }
    .controls { display: flex; flex-wrap: wrap; gap: 10px; }
    button {
      appearance: none;
      border: 1px solid rgba(255, 255, 255, 0.15);
      border-radius: 10px;
      padding: 11px 15px;
      background: #334155;
      color: var(--text);
      font-size: 14px;
      font-weight: bold;
      cursor: pointer;
      transition: background 0.2s ease, transform 0.2s ease, opacity 0.2s ease;
    }
    button:hover:not(:disabled) { background: #475569; transform: translateY(-1px); }
    button:disabled { cursor: not-allowed; opacity: 0.45; }
    button.enable { background: #166534; }
    button.disable { background: #991b1b; }
    button.refresh { background: #075985; }
    .command-message { min-height: 21px; margin-top: 13px; color: var(--muted); font-size: 14px; }
    .command-message.success { color: #86efac; }
    .command-message.failure { color: #fca5a5; }
    .chart-wrap { position: relative; height: 290px; }
    .chart-note { color: var(--muted); font-size: 13px; margin-top: 10px; }
    .details {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
      gap: 12px;
      margin-top: 16px;
    }
    .detail { padding: 13px; border-radius: 12px; background: rgba(15, 23, 42, 0.5); }
    .detail span { display: block; color: var(--muted); font-size: 12px; margin-bottom: 5px; }
    .detail strong { font-size: 14px; }
    .footer { margin-top: 22px; text-align: center; color: var(--muted); font-size: 13px; }
    @media (max-width: 600px) {
      .header h1 { font-size: 25px; }
      .value { font-size: 29px; }
      body { padding: 20px 12px; }
      .panel { padding: 18px; }
    }
  </style>
</head>
<body>
<div class="container">
  <div class="header">
    <h1>Smart Environmental Monitor</h1>
    <p>ESP32-based real-time temperature and humidity dashboard</p>
    <div class="connection">
      <span id="connectionDot" class="dot"></span>
      <span id="connectionText">Connecting to ESP32...</span>
    </div>
  </div>

  <div class="grid">
    <div class="card">
      <div class="icon">&#127777;</div>
      <div class="label">Temperature</div>
      <div class="value"><span id="temperature">--</span> <span class="unit">&deg;C</span></div>
    </div>
    <div class="card">
      <div class="icon">&#128167;</div>
      <div class="label">Humidity</div>
      <div class="value"><span id="humidity">--</span> <span class="unit">%</span></div>
    </div>
    <div class="card">
      <div class="icon">&#128200;</div>
      <div class="label">Environment Status</div>
      <div id="statusValue" class="value">LOADING</div>
      <span id="statusBadge" class="badge warning">Waiting for data</span>
    </div>
    <div class="card">
      <div class="icon">&#128680;</div>
      <div class="label">Alarm State</div>
      <div id="alarmValue" class="value">--</div>
      <span id="alarmBadge" class="badge neutral">Loading</span>
    </div>
  </div>

  <div id="systemAlert" class="alert warning">Waiting for the first sensor update...</div>

  <div class="panel">
    <h2>Alarm and Sensor Controls</h2>
    <div class="controls">
      <button id="enableButton" class="enable" type="button">Enable Alarm</button>
      <button id="disableButton" class="disable" type="button">Disable Alarm</button>
      <button id="refreshButton" class="refresh" type="button">Refresh Sensor</button>
    </div>
    <div id="commandMessage" class="command-message" role="status" aria-live="polite"></div>
  </div>

  <div class="panel">
    <h2>Live Temperature History</h2>
    <div class="chart-wrap"><canvas id="temperatureChart"></canvas></div>
    <div id="chartNote" class="chart-note">Loading optional chart library...</div>
  </div>

  <div class="panel">
    <h2>System Details</h2>
    <div class="details">
      <div class="detail"><span>Alarm threshold</span><strong id="threshold">30.0 &deg;C</strong></div>
      <div class="detail"><span>Uptime</span><strong id="uptime">--</strong></div>
      <div class="detail"><span>Wi-Fi RSSI</span><strong id="rssi">--</strong></div>
      <div class="detail"><span>IP address</span><strong id="ipAddress">--</strong></div>
    </div>
  </div>

  <div class="footer">Values update with AJAX every 2 seconds. Chart history stays in this browser only.</div>
</div>

<script>
  'use strict';

  const historyLabels = [];
  const temperatureHistory = [];
  let temperatureChart = null;
  let requestInProgress = false;
  let lastAlarmEnabled = null;

  const byId = (id) => document.getElementById(id);

  function setConnection(online, text) {
    byId('connectionText').textContent = text;
    byId('connectionDot').className = 'dot ' + (online ? 'online' : 'offline');
  }

  function setBadge(element, styleName, text) {
    element.className = 'badge ' + styleName;
    element.textContent = text;
  }

  function formatUptime(totalSeconds) {
    const seconds = Number(totalSeconds) || 0;
    const days = Math.floor(seconds / 86400);
    const hours = Math.floor((seconds % 86400) / 3600);
    const minutes = Math.floor((seconds % 3600) / 60);
    const remainingSeconds = seconds % 60;
    return (days ? days + 'd ' : '') +
      String(hours).padStart(2, '0') + ':' +
      String(minutes).padStart(2, '0') + ':' +
      String(remainingSeconds).padStart(2, '0');
  }

  function addHistoryPoint(data) {
    historyLabels.push(new Date().toLocaleTimeString([], {
      hour: '2-digit', minute: '2-digit', second: '2-digit'
    }));
    temperatureHistory.push(data.sensorError ? null : data.temperature);

    if (historyLabels.length > 20) {
      historyLabels.shift();
      temperatureHistory.shift();
    }

    if (temperatureChart) {
      temperatureChart.update('none');
    }
  }

  function renderData(data, addToHistory) {
    lastAlarmEnabled = data.alarmEnabled;
    const hasReading = !data.sensorError;
    byId('temperature').textContent = hasReading ? Number(data.temperature).toFixed(1) : '--';
    byId('humidity').textContent = hasReading ? Number(data.humidity).toFixed(1) : '--';
    byId('statusValue').textContent = data.status;
    byId('alarmValue').textContent = data.alarmActive ? 'ON' : 'OFF';
    byId('threshold').innerHTML = Number(data.alarmThreshold).toFixed(1) + ' &deg;C';
    byId('uptime').textContent = formatUptime(data.uptimeSeconds);
    byId('rssi').textContent = data.wifiRssi + ' dBm';
    byId('ipAddress').textContent = data.ipAddress;

    const statusStyle = data.sensorError ? 'warning' : (data.alarmActive ? 'danger' : 'safe');
    setBadge(byId('statusBadge'), statusStyle, data.status);

    if (!data.alarmEnabled) {
      setBadge(byId('alarmBadge'), 'neutral', 'Alarm disabled');
    } else if (data.alarmActive) {
      setBadge(byId('alarmBadge'), 'danger', 'Threshold reached');
    } else {
      setBadge(byId('alarmBadge'), 'safe', 'Automatic alarm armed');
    }

    const alertElement = byId('systemAlert');
    if (data.sensorError) {
      alertElement.className = 'alert warning';
      alertElement.textContent = 'DHT11 sensor reading failed. Check power, ground, GPIO4, and sensor configuration.';
    } else if (data.alarmActive) {
      alertElement.className = 'alert danger';
      alertElement.textContent = 'Warning: temperature is at or above the configured alarm threshold.';
    } else if (!data.alarmEnabled) {
      alertElement.className = 'alert warning';
      alertElement.textContent = 'Temperature monitoring is active, but the buzzer alarm is disabled.';
    } else {
      alertElement.className = 'alert safe';
      alertElement.textContent = 'System operating normally.';
    }

    byId('enableButton').disabled = data.alarmEnabled;
    byId('disableButton').disabled = !data.alarmEnabled;

    if (addToHistory) {
      addHistoryPoint(data);
    }
  }

  async function fetchData(addToHistory = true) {
    if (requestInProgress) return;
    requestInProgress = true;

    try {
      const response = await fetch('/api/data', { cache: 'no-store' });
      if (!response.ok) throw new Error('Data request failed (HTTP ' + response.status + ')');
      const data = await response.json();
      renderData(data, addToHistory);
      setConnection(true, 'ESP32 Connected');
    } catch (error) {
      setConnection(false, 'ESP32 Unreachable');
      byId('commandMessage').className = 'command-message failure';
      byId('commandMessage').textContent = error.message;
    } finally {
      requestInProgress = false;
    }
  }

  function setControlsBusy(busy) {
    byId('enableButton').disabled = busy || lastAlarmEnabled === true;
    byId('disableButton').disabled = busy || lastAlarmEnabled === false;
    byId('refreshButton').disabled = busy;
  }

  async function sendCommand(path, successText, addToHistory) {
    setControlsBusy(true);
    const messageElement = byId('commandMessage');
    messageElement.className = 'command-message';
    messageElement.textContent = 'Sending command...';

    try {
      const response = await fetch(path, { method: 'POST', cache: 'no-store' });
      let result;
      try {
        result = await response.json();
      } catch (parseError) {
        throw new Error('ESP32 returned an invalid command response.');
      }
      if (!response.ok || !result.success) {
        throw new Error(result.message || ('Command failed (HTTP ' + response.status + ')'));
      }
      messageElement.className = 'command-message success';
      messageElement.textContent = successText;
      await fetchData(addToHistory);
    } catch (error) {
      await fetchData(addToHistory);
      messageElement.className = 'command-message failure';
      messageElement.textContent = error.message;
    } finally {
      setControlsBusy(false);
    }
  }

  function initializeChart() {
    if (typeof Chart === 'undefined') {
      chartUnavailable();
      return;
    }

    const context = byId('temperatureChart').getContext('2d');
    temperatureChart = new Chart(context, {
      type: 'line',
      data: {
        labels: historyLabels,
        datasets: [{
          label: 'Temperature (°C)',
          data: temperatureHistory,
          borderColor: '#38bdf8',
          backgroundColor: 'rgba(56, 189, 248, 0.14)',
          pointBackgroundColor: '#7dd3fc',
          borderWidth: 2,
          tension: 0.3,
          fill: true,
          spanGaps: false
        }]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        animation: false,
        plugins: { legend: { labels: { color: '#cbd5e1' } } },
        scales: {
          x: { ticks: { color: '#94a3b8', maxRotation: 45 }, grid: { color: 'rgba(148, 163, 184, 0.12)' } },
          y: { ticks: { color: '#94a3b8' }, grid: { color: 'rgba(148, 163, 184, 0.12)' } }
        }
      }
    });
    byId('chartNote').textContent = 'Latest 20 browser readings; gaps indicate sensor errors.';
  }

  function chartUnavailable() {
    byId('temperatureChart').style.display = 'none';
    byId('chartNote').textContent = 'Chart library unavailable. Live values and controls continue to work.';
  }

  byId('enableButton').addEventListener('click', () =>
    sendCommand('/api/alarm/enable', 'Alarm enabled. Automatic threshold control restored.', false));
  byId('disableButton').addEventListener('click', () =>
    sendCommand('/api/alarm/disable', 'Alarm disabled. Buzzer switched off immediately.', false));
  byId('refreshButton').addEventListener('click', () =>
    sendCommand('/api/sensor/refresh', 'Fresh DHT11 reading completed.', true));

  fetchData(true);
  window.setInterval(() => fetchData(true), 2000);
</script>
<script async src="https://cdn.jsdelivr.net/npm/chart.js@4.4.7/dist/chart.umd.min.js"
        onload="initializeChart()" onerror="chartUnavailable()"></script>
</body>
</html>
)ESP32DASH";

// =========================
// Sensor Functions
// =========================

const char* getTemperatureStatus()
{
    if (sensorError)
    {
        return "SENSOR ERROR";
    }
    if (temperature < 20.0)
    {
        return "LOW";
    }
    if (temperature < 23.0)
    {
        return "COOL";
    }
    if (temperature < 25.0)
    {
        return "NORMAL";
    }
    if (temperature <= 30.0)
    {
        return "WARM";
    }
    return "HIGH TEMP";
}

bool isAlarmActive()
{
    return alarmEnabled && !sensorError && temperature >= ALARM_TEMPERATURE;
}

bool readSensor(bool forceRead = false)
{
    const bool readSucceeded = dht.read(forceRead);
    const float newTemperature = readSucceeded ? dht.readTemperature() : NAN;
    const float newHumidity = readSucceeded ? dht.readHumidity() : NAN;

    if (isnan(newTemperature) || isnan(newHumidity))
    {
        sensorError = true;
        return false;
    }

    temperature = newTemperature;
    humidity = newHumidity;
    sensorError = false;
    return true;
}

// =========================
// Output Functions
// =========================

void controlBuzzer()
{
    digitalWrite(BUZZER_PIN, isAlarmActive() ? HIGH : LOW);
}

void updateOLED()
{
    if (!oledAvailable)
    {
        return;
    }

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);

    if (sensorError)
    {
        display.setCursor(18, 22);
        display.println("SENSOR ERROR");
        display.setCursor(8, 38);
        display.println("Check DHT11");
    }
    else
    {
        display.setCursor(0, 0);
        display.println("ENVIRONMENT MONITOR");
        display.drawLine(0, 10, 127, 10, SSD1306_WHITE);
        display.setCursor(0, 18);
        display.print("Temp: ");
        display.print(temperature, 1);
        display.println(" C");
        display.setCursor(0, 32);
        display.print("Hum : ");
        display.print(humidity, 1);
        display.println(" %");
        display.setCursor(0, 46);
        display.print("Status: ");
        display.println(getTemperatureStatus());
    }

    display.display();
}

void printSystemData()
{
    if (sensorError)
    {
        Serial.println("DHT11 reading failed");
        return;
    }

    Serial.print("Temperature: ");
    Serial.print(temperature, 1);
    Serial.print(" C | Humidity: ");
    Serial.print(humidity, 1);
    Serial.print(" % | Status: ");
    Serial.print(getTemperatureStatus());
    Serial.print(" | Alarm: ");
    Serial.print(isAlarmActive() ? "ON" : "OFF");
    Serial.print(" | Alarm control: ");
    Serial.println(alarmEnabled ? "ENABLED" : "DISABLED");
}

// =========================
// Wi-Fi Functions
// =========================

void maintainWiFi(unsigned long currentTime)
{
    static wl_status_t previousStatus = WL_IDLE_STATUS;
    const wl_status_t currentStatus = WiFi.status();

    if (currentStatus != previousStatus)
    {
        if (currentStatus == WL_CONNECTED)
        {
            Serial.println("Wi-Fi connected");
            Serial.print("ESP32 IP address: ");
            Serial.println(WiFi.localIP());
        }
        else if (previousStatus == WL_CONNECTED)
        {
            Serial.println("Wi-Fi connection lost");
        }
        previousStatus = currentStatus;
    }

    if (currentStatus != WL_CONNECTED &&
        currentTime - previousWiFiAttemptTime >= WIFI_RECONNECT_INTERVAL)
    {
        previousWiFiAttemptTime = currentTime;
        Serial.println("Attempting Wi-Fi reconnection...");
        WiFi.reconnect();
    }
}

// =========================
// JSON and Web Handlers
// =========================

String createDataJson()
{
    char temperatureValue[16];
    char humidityValue[16];

    if (sensorError)
    {
        snprintf(temperatureValue, sizeof(temperatureValue), "null");
        snprintf(humidityValue, sizeof(humidityValue), "null");
    }
    else
    {
        snprintf(temperatureValue, sizeof(temperatureValue), "%.1f", temperature);
        snprintf(humidityValue, sizeof(humidityValue), "%.1f", humidity);
    }

    const bool wifiConnected = WiFi.status() == WL_CONNECTED;
    const long wifiRssi = wifiConnected ? WiFi.RSSI() : 0;
    const String ipAddress = wifiConnected ? WiFi.localIP().toString() : String("0.0.0.0");

    char json[384];
    snprintf(
        json,
        sizeof(json),
        "{\"sensorError\":%s,\"temperature\":%s,\"humidity\":%s,"
        "\"status\":\"%s\",\"alarmActive\":%s,\"alarmEnabled\":%s,"
        "\"alarmThreshold\":%.1f,\"uptimeSeconds\":%lu,\"wifiRssi\":%ld,"
        "\"ipAddress\":\"%s\"}",
        sensorError ? "true" : "false",
        temperatureValue,
        humidityValue,
        getTemperatureStatus(),
        isAlarmActive() ? "true" : "false",
        alarmEnabled ? "true" : "false",
        ALARM_TEMPERATURE,
        millis() / 1000UL,
        wifiRssi,
        ipAddress.c_str()
    );

    return String(json);
}

void sendJson(int statusCode, const String& json)
{
    server.sendHeader("Cache-Control", "no-store");
    server.send(statusCode, "application/json; charset=utf-8", json);
}

void sendCommandResponse(int statusCode, bool success, const char* message)
{
    char json[192];
    snprintf(
        json,
        sizeof(json),
        "{\"success\":%s,\"message\":\"%s\"}",
        success ? "true" : "false",
        message
    );
    sendJson(statusCode, String(json));
}

void handleHome()
{
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", DASHBOARD_HTML);
}

void handleData()
{
    sendJson(200, createDataJson());
}

void handleAlarmEnable()
{
    alarmEnabled = true;
    controlBuzzer();
    sendCommandResponse(200, true, "Alarm enabled");
}

void handleAlarmDisable()
{
    alarmEnabled = false;
    controlBuzzer();
    sendCommandResponse(200, true, "Alarm disabled; buzzer is off");
}

void handleSensorRefresh()
{
    const bool success = readSensor(true);
    previousSensorTime = millis();
    controlBuzzer();
    updateOLED();
    printSystemData();

    if (success)
    {
        sendCommandResponse(200, true, "Sensor refreshed");
    }
    else
    {
        sendCommandResponse(503, false, "DHT11 reading failed");
    }
}

void handleNotFound()
{
    sendCommandResponse(404, false, "Route not found");
}

// =========================
// Setup
// =========================

void setup()
{
    Serial.begin(115200);

    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);

    dht.begin();
    Wire.begin(OLED_SDA, OLED_SCL);

    oledAvailable = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
    if (!oledAvailable)
    {
        Serial.println("OLED initialization failed; continuing without OLED output");
    }
    else
    {
        display.clearDisplay();
        display.setTextColor(SSD1306_WHITE);
        display.setTextSize(1);
        display.setCursor(15, 25);
        display.println("SYSTEM STARTING");
        display.display();
    }

    readSensor();
    previousSensorTime = millis();
    controlBuzzer();
    updateOLED();
    printSystemData();

    WiFi.mode(WIFI_STA);
    WiFi.persistent(false);
    WiFi.setAutoReconnect(true);
    Serial.print("Connecting to ");
    Serial.println(WIFI_NAME);
    WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
    previousWiFiAttemptTime = millis();

    server.on("/", HTTP_GET, handleHome);
    server.on("/api/data", HTTP_GET, handleData);
    server.on("/api/alarm/enable", HTTP_POST, handleAlarmEnable);
    server.on("/api/alarm/disable", HTTP_POST, handleAlarmDisable);
    server.on("/api/sensor/refresh", HTTP_POST, handleSensorRefresh);
    server.onNotFound(handleNotFound);
    server.begin();

    Serial.println("Web server started; waiting for Wi-Fi without blocking the main loop");
}

// =========================
// Main Loop
// =========================

void loop()
{
    server.handleClient();

    const unsigned long currentTime = millis();
    maintainWiFi(currentTime);

    if (currentTime - previousSensorTime >= SENSOR_INTERVAL)
    {
        previousSensorTime = currentTime;
        readSensor();
        controlBuzzer();
        updateOLED();
        printSystemData();
    }
}
