
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// =====================================
// WIFI ACCESS POINT
// =====================================

const char* ssid = "ESP32_MONITORING";
const char* password = "12345678";

WebServer server(80);

// =====================================
// OLED 0.96
// =====================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT,
  &Wire, OLED_RESET
);

// =====================================
// SENSOR DHT22
// =====================================

#define DHTPIN 14
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

// =====================================
// PIN RELAY
// =====================================

#define RELAY_SUHU 26
#define RELAY_HUMIDITY 27

// Relay aktif LOW
#define RELAY_ON LOW
#define RELAY_OFF HIGH

// =====================================
// NILAI SENSOR
// =====================================

float suhu = 0;
float kelembaban = 0;

bool sensorValid = false;

bool relaySuhuStatus = false;
bool relayHumidityStatus = false;

// =====================================
// PENGATURAN BATAS SENSOR
// =====================================

// Batas suhu awal
float suhuMin = 29.0;
float suhuMax = 32.0;

// Batas kelembaban awal
float humMin = 70.0;
float humMax = 80.0;

// =====================================
// TIMER SENSOR
// =====================================

unsigned long previousMillis = 0;
const long interval = 2000;

// =====================================
// KONTROL RELAY OTOMATIS
// =====================================

void kontrolRelay() {

  if (!sensorValid) {

    relaySuhuStatus = false;
    relayHumidityStatus = false;

  } else {

    // Kontrol relay suhu
    relaySuhuStatus =
      (suhu >= suhuMin && suhu <= suhuMax);

    // Kontrol relay kelembaban
    relayHumidityStatus =
      (kelembaban >= humMin &&
       kelembaban <= humMax);
  }

  digitalWrite(
    RELAY_SUHU,
    relaySuhuStatus ? RELAY_ON : RELAY_OFF
  );

  digitalWrite(
    RELAY_HUMIDITY,
    relayHumidityStatus ? RELAY_ON : RELAY_OFF
  );
}

// =====================================
// MEMBACA SENSOR DHT22
// =====================================

void bacaSensor() {

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {

    sensorValid = false;

    Serial.println("DHT22 ERROR!");

  } else {

    sensorValid = true;

    suhu = t;
    kelembaban = h;

    Serial.print("Suhu: ");
    Serial.print(suhu);
    Serial.println(" C");

    Serial.print("Kelembaban: ");
    Serial.print(kelembaban);
    Serial.println(" %");
  }

  kontrolRelay();
}

// =====================================
// TAMPILAN OLED
// =====================================

void tampilOLED() {

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(15, 0);
  display.println("ESP32 MONITORING");

  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  // Suhu
  display.setCursor(5, 17);
  display.print("SUHU:");

  display.setTextSize(2);
  display.setCursor(5, 27);

  if (sensorValid) {
    display.print(suhu, 1);
  } else {
    display.print("--");
  }

  display.print(" C");

  // Kelembaban
  display.setTextSize(1);
  display.setCursor(5, 51);
  display.print("HUM: ");

  if (sensorValid) {
    display.print(kelembaban, 1);
  } else {
    display.print("--");
  }

  display.print(" %");

  display.display();
}

// =====================================
// HALAMAN WEB SERVER
// =====================================

void handleRoot() {

  String html = R"rawliteral(
  <!DOCTYPE html>
  <html>
  <head>

  <meta name="viewport"
  content="width=device-width, initial-scale=1">

  <title>ESP32 Monitoring</title>

  <style>

  body {
    font-family: Arial;
    background: #eaf2f8;
    margin: 0;
    padding: 15px;
    text-align: center;
  }

  .container {
    max-width: 480px;
    margin: auto;
  }

  h2 {
    color: #154360;
  }

  .card {
    background: white;
    padding: 18px;
    margin: 15px 0;
    border-radius: 15px;
    box-shadow: 0 3px 10px #bbb;
  }

  .value {
    font-size: 35px;
    font-weight: bold;
    color: #2874a6;
  }

  .status {
    font-size: 17px;
    font-weight: bold;
    margin-top: 10px;
  }

  .on {
    color: green;
  }

  .off {
    color: red;
  }

  input {
    width: 42%;
    padding: 12px 5px;
    margin: 5px;
    border: 1px solid #aaa;
    border-radius: 8px;
    font-size: 17px;
    text-align: center;
    box-sizing: border-box;
  }

  button {
    width: 95%;
    padding: 13px;
    margin-top: 12px;
    background: #2471a3;
    color: white;
    border: none;
    border-radius: 8px;
    font-size: 16px;
    font-weight: bold;
    cursor: pointer;
  }

  button:active {
    background: #154360;
  }

  .save {
    background: #239b56;
  }

  .info {
    color: #666;
    font-size: 13px;
  }

  #message {
    font-weight: bold;
    margin-top: 12px;
  }

  </style>
  </head>

  <body>

  <div class="container">

  <h2>ESP32 MONITORING</h2>
  <p>Monitoring Suhu dan Kelembaban</p>

  <!-- DATA SUHU -->

  <div class="card">

    <h3>SUHU</h3>

    <div class="value">
      <span id="suhu">--</span> &deg;C
    </div>

    <p class="info">
      Batas: <span id="sMin">29</span> -
      <span id="sMax">32</span> &deg;C
    </p>

    <div class="status" id="relaySuhu">
      RELAY SUHU OFF
    </div>

  </div>

  <!-- DATA KELEMBABAN -->

  <div class="card">

    <h3>KELEMBABAN</h3>

    <div class="value">
      <span id="humidity">--</span> %
    </div>

    <p class="info">
      Batas: <span id="hMin">70</span> -
      <span id="hMax">80</span> %
    </p>

    <div class="status" id="relayHumidity">
      RELAY HUMIDITY OFF
    </div>

  </div>

  <!-- PENGATURAN SUHU -->

  <div class="card">

    <h3>PENGATURAN BATAS SUHU</h3>

    <p>Batas Suhu Minimum (&deg;C)</p>

    <input type="number"
    id="suhuMin" step="0.1" min="0" max="80"
    value="29">

    <p>Batas Suhu Maksimum (&deg;C)</p>

    <input type="number"
    id="suhuMax" step="0.1" min="0" max="80"
    value="32">

  </div>

  <!-- PENGATURAN KELEMBABAN -->

  <div class="card">

    <h3>PENGATURAN BATAS KELEMBABAN</h3>

    <p>Batas Kelembaban Minimum (%)</p>

    <input type="number"
    id="humMin" step="0.1" min="0" max="100"
    value="70">

    <p>Batas Kelembaban Maksimum (%)</p>

    <input type="number"
    id="humMax" step="0.1" min="0" max="100"
    value="80">

    <button class="save" onclick="simpanPengaturan()">
      SIMPAN PENGATURAN
    </button>

    <div id="message"></div>

  </div>

  <p class="info">
    ESP32 Access Point Web Server
  </p>

  </div>

  <script>

  // =================================
  // MEMBACA DATA SENSOR
  // =================================

  function updateData() {

    fetch('/data')
    .then(response => response.json())
    .then(data => {

      if (data.valid) {

        document.getElementById("suhu").innerHTML =
          data.suhu;

        document.getElementById("humidity").innerHTML =
          data.humidity;

      } else {

        document.getElementById("suhu").innerHTML = "--";
        document.getElementById("humidity").innerHTML = "--";
      }

      document.getElementById("sMin").innerHTML =
        data.suhuMin;

      document.getElementById("sMax").innerHTML =
        data.suhuMax;

      document.getElementById("hMin").innerHTML =
        data.humMin;

      document.getElementById("hMax").innerHTML =
        data.humMax;

      let rs = document.getElementById("relaySuhu");

      rs.innerHTML = data.relaySuhu
        ? "RELAY SUHU ON"
        : "RELAY SUHU OFF";

      rs.className = data.relaySuhu
        ? "status on" : "status off";

      let rh = document.getElementById("relayHumidity");

      rh.innerHTML = data.relayHumidity
        ? "RELAY HUMIDITY ON"
        : "RELAY HUMIDITY OFF";

      rh.className = data.relayHumidity
        ? "status on" : "status off";

    })
    .catch(error => {
      console.log("Gagal mengambil data");
    });
  }

  // =================================
  // SIMPAN PENGATURAN
  // =================================

  function simpanPengaturan() {

    let sMin = parseFloat(
      document.getElementById("suhuMin").value
    );

    let sMax = parseFloat(
      document.getElementById("suhuMax").value
    );

    let hMin = parseFloat(
      document.getElementById("humMin").value
    );

    let hMax = parseFloat(
      document.getElementById("humMax").value
    );

    let msg = document.getElementById("message");

    if (
      !Number.isFinite(sMin) ||
      !Number.isFinite(sMax) ||
      !Number.isFinite(hMin) ||
      !Number.isFinite(hMax) ||
      sMin < 0 || sMax > 80 ||
      hMin < 0 || hMax > 100 ||
      sMin > sMax ||
      hMin > hMax
    ) {

      msg.style.color = "red";
      msg.innerHTML = "Nilai batas tidak valid!";
      return;
    }

    let params = new URLSearchParams();

    params.append("suhuMin", sMin);
    params.append("suhuMax", sMax);
    params.append("humMin", hMin);
    params.append("humMax", hMax);

    fetch('/save', {
      method: 'POST',
      headers: {
        'Content-Type':
          'application/x-www-form-urlencoded'
      },
      body: params.toString()
    })

    .then(response => response.json())

    .then(data => {

      msg.style.color = data.success ? "green" : "red";
      msg.innerHTML = data.message;

      if (data.success) {
        updateData();
      }

    })

    .catch(error => {

      msg.style.color = "red";
      msg.innerHTML = "Gagal menyimpan pengaturan!";

    });

  }

  // Update setiap 2 detik
  setInterval(updateData, 2000);

  updateData();

  </script>

  </body>
  </html>
  )rawliteral";

  server.send(200, "text/html", html);
}

// =====================================
// DATA SENSOR KE WEB SERVER
// =====================================

void handleData() {

  String json = "{";

  json += "\"valid\":";
  json += sensorValid ? "true" : "false";
  json += ",";

  json += "\"suhu\":" + String(suhu, 1) + ",";
  json += "\"humidity\":" + String(kelembaban, 1) + ",";

  json += "\"suhuMin\":" + String(suhuMin, 1) + ",";
  json += "\"suhuMax\":" + String(suhuMax, 1) + ",";

  json += "\"humMin\":" + String(humMin, 1) + ",";
  json += "\"humMax\":" + String(humMax, 1) + ",";

  json += "\"relaySuhu\":";
  json += relaySuhuStatus ? "true" : "false";
  json += ",";

  json += "\"relayHumidity\":";
  json += relayHumidityStatus ? "true" : "false";

  json += "}";

  server.send(200, "application/json", json);
}

// =====================================
// MENYIMPAN PENGATURAN DARI WEB
// =====================================

void handleSave() {

  if (
    !server.hasArg("suhuMin") ||
    !server.hasArg("suhuMax") ||
    !server.hasArg("humMin") ||
    !server.hasArg("humMax")
  ) {

    server.send(400, "application/json",
      "{\"success\":false,\"message\":\"Data tidak lengkap!\"}");

    return;
  }

  float newSuhuMin = server.arg("suhuMin").toFloat();
  float newSuhuMax = server.arg("suhuMax").toFloat();

  float newHumMin = server.arg("humMin").toFloat();
  float newHumMax = server.arg("humMax").toFloat();

  // Validasi nilai
  if (
    newSuhuMin < 0 || newSuhuMax > 80 ||
    newHumMin < 0 || newHumMax > 100 ||
    newSuhuMin > newSuhuMax ||
    newHumMin > newHumMax
  ) {

    server.send(400, "application/json",
      "{\"success\":false,\"message\":\"Batas nilai tidak valid!\"}");

    return;
  }

  // Memperbarui batas suhu
  suhuMin = newSuhuMin;
  suhuMax = newSuhuMax;

  // Memperbarui batas kelembaban
  humMin = newHumMin;
  humMax = newHumMax;

  // Langsung memperbarui kondisi relay
  kontrolRelay();

  Serial.println("PENGATURAN DIPERBARUI");

  Serial.print("Suhu: ");
  Serial.print(suhuMin);
  Serial.print(" - ");
  Serial.println(suhuMax);

  Serial.print("Humidity: ");
  Serial.print(humMin);
  Serial.print(" - ");
  Serial.println(humMax);

  server.send(200, "application/json",
    "{\"success\":true,\"message\":\"Pengaturan berhasil disimpan!\"}");
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  // Inisialisasi relay
  pinMode(RELAY_SUHU, OUTPUT);
  pinMode(RELAY_HUMIDITY, OUTPUT);

  digitalWrite(RELAY_SUHU, RELAY_OFF);
  digitalWrite(RELAY_HUMIDITY, RELAY_OFF);

  // Sensor
  dht.begin();

  // OLED
  Wire.begin(21, 22);

  if (!display.begin(
    SSD1306_SWITCHCAPVCC, 0x3C)) {

    Serial.println("OLED tidak ditemukan!");

    while (true);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(15, 20);
  display.println("ESP32 MONITORING");
  display.setCursor(30, 35);
  display.println("STARTING...");
  display.display();

  // Access Point
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);

  Serial.println();
  Serial.println("ACCESS POINT AKTIF");

  Serial.print("SSID: ");
  Serial.println(ssid);

  Serial.print("Password: ");
  Serial.println(password);

  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  // Web Server
  server.on("/", HTTP_GET, handleRoot);
  server.on("/data", HTTP_GET, handleData);
  server.on("/save", HTTP_POST, handleSave);

  server.begin();

  Serial.println("WEB SERVER AKTIF");

  delay(2000);

  // Pembacaan awal sensor
  bacaSensor();
  tampilOLED();

  previousMillis = millis();
}

// =====================================
// LOOP
// =====================================

void loop() {

  server.handleClient();

  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {

    previousMillis = currentMillis;

    bacaSensor();

    tampilOLED();
  }
}
