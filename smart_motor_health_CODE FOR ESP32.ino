/*
  Smart Motor Health Detection System  (ESP32 + Wokwi)
  ----------------------------------------------------
  Sensors (simulated in Wokwi):
    MPU6050  -> vibration (I2C 0x68)
    DS18B20  -> motor temperature (GPIO4)
    Pot 1    -> motor current   0-15 A   (stands in for ACS712) (GPIO34)
    Pot 2    -> motor speed  1000-1880 RPM (stands in for Hall/IR sensor) (GPIO35)
  Outputs: SSD1306 OLED, green/yellow/red LEDs, buzzer, Serial Monitor.
  Optional: send data to ThingSpeak (set USE_CLOUD = true and add your key).

  Example limits (change them from your motor's datasheet).
*/
#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <HTTPClient.h>

// ---------- pins ----------
#define ONEWIRE_PIN 4
#define CURRENT_PIN 34
#define SPEED_PIN   35
#define LED_G 25
#define LED_Y 26
#define LED_R 27
#define BUZZ  23
#define MPU_ADDR 0x68

// ---------- limits ----------
const float T_WARN = 70,  T_CRIT = 85;     // deg C
const float V_WARN = 2.0, V_CRIT = 4.0;    // vibration RMS, m/s^2
const float I_WARN = 11,  I_CRIT = 12.5;   // A (motor rated 10 A)
const float RATED_RPM = 1440;
const float S_WARN = 0.03, S_CRIT = 0.06;  // allowed speed deviation (3 %, 6 %)

// ---------- optional cloud ----------
const bool USE_CLOUD = false;              // set true to post to ThingSpeak
const char* WRITE_KEY = "YOUR_THINGSPEAK_WRITE_KEY";

OneWire oneWire(ONEWIRE_PIN);
DallasTemperature ds(&oneWire);
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
unsigned long lastCloud = 0;

// ---------- MPU6050 (raw I2C, +/-8 g) ----------
void mpuInit() {
  Wire.beginTransmission(MPU_ADDR); Wire.write(0x6B); Wire.write(0x00); Wire.endTransmission(true); // wake up
  Wire.beginTransmission(MPU_ADDR); Wire.write(0x1C); Wire.write(0x10); Wire.endTransmission(true); // +/-8 g
}
int16_t read16() {
  int16_t hi = Wire.read();
  int16_t lo = Wire.read();
  return (hi << 8) | lo;
}
// RMS of (|a| - 1 g) over 64 samples, converted to m/s^2.
// Real vibration makes |a| fluctuate; in Wokwi, move the MPU6050 sliders to simulate it.
float readVibration() {
  const int N = 64;
  double sum = 0;
  for (int n = 0; n < N; n++) {
    Wire.beginTransmission(MPU_ADDR); Wire.write(0x3B); Wire.endTransmission(false);
    Wire.requestFrom(MPU_ADDR, 6, true);
    int16_t ax = read16(), ay = read16(), az = read16();
    float gx = ax / 4096.0f, gy = ay / 4096.0f, gz = az / 4096.0f;
    float mag = sqrt(gx * gx + gy * gy + gz * gz);
    float dev = (mag - 1.0f) * 9.81f;
    sum += dev * dev;
    delay(2);
  }
  return sqrt(sum / N);
}

// ---------- logic ----------
int level(float x, float warn, float crit) { return x >= crit ? 2 : (x >= warn ? 1 : 0); }
float pen(float ratio) { float p = (ratio - 0.7f) * 120.0f; return p > 0 ? p : 0; }

void beep() {                                  // ~1 kHz, 200 ms
  for (int i = 0; i < 200; i++) {
    digitalWrite(BUZZ, HIGH); delayMicroseconds(500);
    digitalWrite(BUZZ, LOW);  delayMicroseconds(500);
  }
}

void sendCloud(float t, float v, float i, float rpm, int score) {
  if (!USE_CLOUD || WiFi.status() != WL_CONNECTED) return;
  if (millis() - lastCloud < 20000) return;    // ThingSpeak free limit ~15 s
  lastCloud = millis();
  HTTPClient http;
  String url = String("http://api.thingspeak.com/update?api_key=") + WRITE_KEY +
               "&field1=" + t + "&field2=" + v + "&field3=" + i +
               "&field4=" + rpm + "&field5=" + score;
  http.begin(url);
  int code = http.GET();
  Serial.printf("ThingSpeak HTTP %d\n", code);
  http.end();
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_G, OUTPUT); pinMode(LED_Y, OUTPUT); pinMode(LED_R, OUTPUT); pinMode(BUZZ, OUTPUT);
  Wire.begin(21, 22);
  mpuInit();
  ds.begin();
  analogReadResolution(12);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
  oled.setCursor(0, 20); oled.println("Motor Health Monitor"); oled.println("Starting..."); oled.display();
  if (USE_CLOUD) {
    WiFi.begin("Wokwi-GUEST", "", 6);
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) delay(250);
    Serial.println(WiFi.status() == WL_CONNECTED ? "WiFi connected" : "WiFi failed");
  }
  Serial.println("temp_C,vib_ms2,current_A,rpm,score,status");
}

void loop() {
  ds.requestTemperatures();
  float temp = ds.getTempCByIndex(0);
  float vib  = readVibration();
  float amps = analogRead(CURRENT_PIN) / 4095.0f * 15.0f;
  float rpm  = 1000.0f + analogRead(SPEED_PIN) / 4095.0f * 880.0f;
  float dev  = fabs(rpm - RATED_RPM) / RATED_RPM;

  int worst = max(max(level(temp, T_WARN, T_CRIT), level(vib, V_WARN, V_CRIT)),
                  max(level(amps, I_WARN, I_CRIT), level(dev, S_WARN, S_CRIT)));

  float s = 100.0f - pen(temp / T_CRIT) - pen(vib / V_CRIT) - pen(amps / I_CRIT) - pen(dev / S_CRIT);
  if (s < 0) s = 0;
  if (worst == 2 && s > 49) s = 49;            // any critical reading caps the score
  else if (worst == 1 && s > 79) s = 79;
  int score = (int)(s + 0.5f);
  const char* status = worst == 0 ? "HEALTHY" : (worst == 1 ? "WARNING" : "CRITICAL");

  digitalWrite(LED_G, worst == 0);
  digitalWrite(LED_Y, worst == 1);
  digitalWrite(LED_R, worst == 2);

  oled.clearDisplay(); oled.setCursor(0, 0);
  oled.printf("Temp : %.1f C\n", temp);
  oled.printf("Vib  : %.2f m/s2\n", vib);
  oled.printf("Curr : %.1f A\n", amps);
  oled.printf("Speed: %.0f RPM\n", rpm);
  oled.printf("Score: %d\n", score);
  oled.setTextSize(2); oled.setCursor(0, 48); oled.print(status); oled.setTextSize(1);
  oled.display();

  Serial.printf("%.1f,%.2f,%.1f,%.0f,%d,%s\n", temp, vib, amps, rpm, score, status);
  if (worst == 2) beep();
  sendCloud(temp, vib, amps, rpm, score);
  delay(700);
}