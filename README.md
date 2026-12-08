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

// =================================
// KONFIGURASI WIFI ACCESS POINT
// =================================

const char* ssid = "ESP32_MONITORING";
const char* password = "12345678";

WebServer server(80);

// =================================
// KONFIGURASI OLED
// =================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// =================================
// KONFIGURASI SENSOR DHT22
// =================================

#define DHTPIN 14
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

// =================================
// KONFIGURASI RELAY
// =================================

#define RELAY_SUHU 26
#define RELAY_HUMIDITY 27

// Relay module umumnya aktif LOW
#define RELAY_ON LOW
#define RELAY_OFF HIGH

// =================================
// VARIABEL SENSOR
// =================================

float suhu = 0;
float kelembaban = 0;

bool relaySuhuStatus = false;
bool relayHumidityStatus = false;

unsigned long previousMillis = 0;
const long interval = 2000;

// =================================
// HALAMAN WEB SERVER
// =================================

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
        text-align: center;
        background: #eaf2f8;
        margin: 0;
        padding: 20px;
      }

      h2 {
        color: #154360;
      }

      .container {
        max-width: 450px;
        margin: auto;
      }

      .card {
        background: white;
        padding: 20px;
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
        font-size: 20px;
        font-weight: bold;
      }

      .on {
        color: green;
      }

      .off {
        color: red;
      }

      .footer {
        font-size: 12px;
        color: gray;
      }
    </style>
  </head>

  <body>

    <div class="container">

      <h2>ESP32 MONITORING</h2>
      <h3>Suhu dan Kelembaban</h3>

      <div class="card">
        <h3>SUHU</h3>
        <div class="value">
          <span id="suhu">--</span> &deg;C
        </div>
        <p>Batas Relay: 29 - 32 &deg;C</p>
        <div class="status" id="relaySuhu">--</div>
      </div>

      <div class="card">
        <h3>KELEMBABAN</h3>
        <div class="value">
          <span id="humidity">--</span> %
        </div>
        <p>Batas Relay: 80 - 90 %</p>
        <div class="status" id="relayHumidity">--</div>
      </div>

      <p class="footer">
        ESP32 Access Point Web Server
      </p>

    </div>

    <script>

      function updateData() {

        fetch('/data')
        .then(response => response.json())
        .then(data => {

          document.getElementById("suhu")
          .innerHTML = data.suhu;

          document.getElementById("humidity")
          .innerHTML = data.humidity;

          let rs = document.getElementById("relaySuhu");

          rs.innerHTML = data.relaySuhu
          ? "RELAY SUHU AKTIF"
          : "RELAY SUHU NONAKTIF";

          rs.className = data.relaySuhu
          ? "status on" : "status off";

          let rh = document.getElementById("relayHumidity");

          rh.innerHTML = data.relayHumidity
          ? "RELAY HUMIDITY AKTIF"
          : "RELAY HUMIDITY NONAKTIF";

          rh.className = data.relayHumidity
          ? "status on" : "status off";

        });
      }

      setInterval(updateData, 2000);

      updateData();

    </script>

  </body>
  </html>
  )rawliteral";

  server.send(200, "text/html", html);
}

// =================================
// DATA SENSOR KE WEB
// =================================

void handleData() {

  String json = "{";

  if (isnan(suhu) || isnan(kelembaban)) {
    json += "\"suhu\":null,";
    json += "\"humidity\":null,";
  } else {
    json += "\"suhu\":" + String(suhu, 1) + ",";
    json += "\"humidity\":" + String(kelembaban, 1) + ",";
  }

  json += "\"relaySuhu\":";
  json += relaySuhuStatus ? "true" : "false";
  json += ",";

  json += "\"relayHumidity\":";
  json += relayHumidityStatus ? "true" : "false";

  json += "}";

  server.send(200, "application/json", json);
}

// =================================
// MEMBACA SENSOR
// =================================

void bacaSensor() {

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    Serial.println("Gagal membaca sensor DHT22!");

    // Matikan relay saat pembacaan gagal
    relaySuhuStatus = false;
    relayHumidityStatus = false;

    digitalWrite(RELAY_SUHU, RELAY_OFF);
    digitalWrite(RELAY_HUMIDITY, RELAY_OFF);

    return;
  }

  suhu = t;
  kelembaban = h;

  Serial.print("Suhu: ");
  Serial.print(suhu);
  Serial.println(" C");

  Serial.print("Kelembaban: ");
  Serial.print(kelembaban);
  Serial.println(" %");

  // =================================
  // KONTROL RELAY SUHU
  // =================================

  if (suhu >= 29.0 && suhu <= 32.0) {
    relaySuhuStatus = true;
    digitalWrite(RELAY_SUHU, RELAY_ON);
  } else {
    relaySuhuStatus = false;
    digitalWrite(RELAY_SUHU, RELAY_OFF);
  }

  // =================================
  // KONTROL RELAY KELEMBABAN
  // =================================

  if (kelembaban >= 80.0 && kelembaban <= 90.0) {
    relayHumidityStatus = true;
    digitalWrite(RELAY_HUMIDITY, RELAY_ON);
  } else {
    relayHumidityStatus = false;
    digitalWrite(RELAY_HUMIDITY, RELAY_OFF);
  }

}

// =================================
// TAMPILAN OLED
// =================================

void tampilOLED() {

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  // Judul
  display.setTextSize(1);
  display.setCursor(15, 0);
  display.println("ESP32 MONITORING");

  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  // Suhu
  display.setCursor(5, 18);
  display.println("SUHU");

  display.setTextSize(2);
  display.setCursor(5, 28);

  if (isnan(suhu)) {
    display.print("--");
  } else {
    display.print(suhu, 1);
  }

  display.print(" C");

  // Kelembaban
  display.setTextSize(1);
  display.setCursor(5, 50);
  display.print("HUM: ");

  if (isnan(kelembaban)) {
    display.print("--");
  } else {
    display.print(kelembaban, 1);
  }

  display.print(" %");

  display.display();
}

// =================================
// SETUP
// =================================

void setup() {

  Serial.begin(115200);

  // Inisialisasi relay
  pinMode(RELAY_SUHU, OUTPUT);
  pinMode(RELAY_HUMIDITY, OUTPUT);

  digitalWrite(RELAY_SUHU, RELAY_OFF);
  digitalWrite(RELAY_HUMIDITY, RELAY_OFF);

  // Inisialisasi DHT22
  dht.begin();

  // Inisialisasi OLED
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

  // =================================
  // MEMBUAT ACCESS POINT
  // =================================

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

  // =================================
  // ROUTE WEB SERVER
  // =================================

  server.on("/", handleRoot);
  server.on("/data", handleData);

  server.begin();

  Serial.println("Web Server Aktif!");

  delay(2000);
}

// =================================
// LOOP
// =================================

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

<img width="539" height="603" alt="image" src="https://github.com/user-attachments/assets/f9dd2ede-2879-4f03-b123-dbabb475d1e3" />


**Catatan keselamatan dan penggunaan:**

- Jika menggunakan modul relay 5V, pastikan catu daya relay sesuai spesifikasinya. Jangan mengambil beban relay dari pin 3V3 ESP32.
- Gunakan GND bersama antara ESP32 dan modul relay jika menggunakan catu daya terpisah non-isolasi.
- Program mematikan kedua relay apabila pembacaan sensor gagal.
- Relay akan bekerja secara otomatis berdasarkan rentang nilai yang ditentukan, tanpa perlu menekan tombol di Web Server.

**Hasil akhirnya:** ESP32 berfungsi sebagai sistem monitoring suhu dan kelembaban sekaligus kontrol otomatis dua relay, dengan pemantauan melalui OLED dan browser HP/laptop.
