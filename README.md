# esp32_dht22_oled_relay2ch_webserver

Berikut program lengkap **ESP32 Monitoring Suhu dan Kelembaban menggunakan DHT22, OLED 0.96, Access Point Web Server, dan 2 Relay**.

Program ini memiliki fungsi:

1. Membaca suhu dari sensor DHT22 pada GPIO 14.
2. Membaca kelembaban udara dari sensor DHT22.
3. Menampilkan suhu dan kelembaban pada OLED 0.96 inci.
4. Membuat ESP32 sebagai Access Point WiFi.
5. Menampilkan data suhu dan kelembaban melalui Web Server.
6. Relay 1 aktif ketika suhu berada di antara 29°C sampai 32°C.
7. Relay 2 aktif ketika kelembaban berada di antara 80% sampai 90%.
8. Tombol pengaturan batas suhu minimum dan maksimum.
9. Tombol pengaturan batas kelembaban minimum dan maksimum.
10. Tombol SIMPAN PENGATURAN untuk menerapkan nilai baru.
11. Status Relay 1 dan Relay 2 diperbarui otomatis sesuai batas yang ditentukan.
12. OLED tetap menampilkan suhu dan kelembaban aktual.
13. Web Server memperbarui data sensor secara otomatis setiap 2 detik.

## **1. Konfigurasi pin ESP32**

| Komponen   | Pin ESP32 | Keterangan         |
| ---------- | --------- | ------------------ |
| DHT22 DATA | GPIO 14   | Input sensor       |
| OLED SDA   | GPIO 21   | I2C                |
| OLED SCL   | GPIO 22   | I2C                |
| Relay 1 IN | GPIO 26   | Kontrol suhu       |
| Relay 2 IN | GPIO 27   | Kontrol kelembaban |

## **2. Library yang digunakan**

Instal library berikut melalui Arduino IDE:

```
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
```

Tambahan library:

- DHT sensor library by Adafruit
- Adafruit Unified Sensor

## **3. Kode program lengkap ESP32**

```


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
float humMin = 80.0;
float humMax = 90.0;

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
      Batas: <span id="hMin">80</span> -
      <span id="hMax">90</span> %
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
    value="80">

    <p>Batas Kelembaban Maksimum (%)</p>

    <input type="number"
    id="humMax" step="0.1" min="0" max="100"
    value="90">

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


```
2. Contoh tampilan pengaturan pada HP
<img width="615" height="550" alt="image" src="https://github.com/user-attachments/assets/f53bc847-d770-4c9f-b607-de6fbc89f903" />
3. Contoh perubahan pengaturan
Pengaturan	Nilai awal	Nilai baru
Suhu minimum	29°C	27°C
Suhu maksimum	32°C	30°C
Kelembaban minimum	80%	70%
Kelembaban maksimum	90%	85%

Setelah tombol SIMPAN PENGATURAN ditekan, ESP32 langsung menggunakan nilai baru.
5. 



## **4. Cara kerja sistem relay**

**Relay 1 – Kontrol suhu**

# **29–32°C**

Relay aktif

- Suhu kurang dari 29°C: OFF
- Suhu 29°C sampai 32°C: ON
- Suhu lebih dari 32°C: OFF

  **Relay 2 – Kontrol kelembaban**
  # **80–90%**
  Relay aktif
- Kelembaban kurang dari 80%: OFF
- Kelembaban 80% sampai 90%: ON
- Kelembaban lebih dari 90%: OFF

**Catatan:** Relay menggunakan logika aktif LOW (umum pada modul relay 5V). Jika modul relay yang digunakan aktif HIGH, ubah konfigurasi menjadi:

```
#define RELAY_ON HIGH
#define RELAY_OFF LOW
```

## **5. Cara mengakses Web Server**

1. Upload program ke ESP32 melalui Arduino IDE.
2. Buka Serial Monitor dengan baud rate 115200.
3. Hubungkan HP atau laptop ke WiFi berikut.

**Nama WiFi (SSID)**

&#x20;Salin

`ESP32_MONITORING`

**Password**

&#x20;Salin

`12345678`

**Alamat Web Server**

# **192.168.4.1**

&#x20;Salin alamat Web

## **6. Gambaran tampilan sistem**

[Projekt termometru do HomeAssistant ESPHome - Projekty - DIY - FORBOT](https://images.openai.com/static-rsc-4/Yhv354qTdhWoCKlZ651zJmLl0Ix6hoYmXHxWMvNLZI_t_xQqpx_Ql4cWz1qiQoSIiEIOqjeKulSXn3gP9pfBeLMleX8PzG818cuH2ibgjygSYU3saTSMXOziu_Jro413jtk64kEdasPvfxi2Mk6VzH_c-haF1dWLC6SF5h6FXTM?purpose=inline)

**OLED 0.96**

Tampilan suhu dan kelembaban pada perangkat.

[ESP32 DHT11 & DHT22 Temperature Humidity Web Server IoT Guide – Zaitronics](https://images.openai.com/static-rsc-4/YscoCPXY_1EpOuKmG3nn6cnqK5KvyRoeFyXW9xqry0-bf4FuSEoRt7DCXLcdpYfwyqQLq51a9-7wnR53wL7hLs3KChYqGiGu90Wa7ncwp9_v-MEojD3XCDcQTdmHzOfodo6pA6e_PBa7uLQcpAoO8rAnzDwp2CgqvR232nWSnQE?purpose=inline)

**Web Server**

Tampilan monitoring melalui browser HP.

## **7. Diagram alur sistem**

<img width="592" height="529" alt="image" src="https://github.com/user-attachments/assets/220cc0a3-5c5d-486b-a5b6-d102471df68c" />



**Catatan keselamatan dan penggunaan:**

- Jika menggunakan modul relay 5V, pastikan catu daya relay sesuai spesifikasinya. Jangan mengambil beban relay dari pin 3V3 ESP32.
- Gunakan GND bersama antara ESP32 dan modul relay jika menggunakan catu daya terpisah non-isolasi.
- Program mematikan kedua relay apabila pembacaan sensor gagal.
- Relay akan bekerja secara otomatis berdasarkan rentang nilai yang ditentukan, tanpa perlu menekan tombol di Web Server.

**Hasil akhirnya:** ESP32 berfungsi sebagai sistem monitoring suhu dan kelembaban sekaligus kontrol otomatis dua relay, dengan pemantauan melalui OLED dan browser HP/laptop.
