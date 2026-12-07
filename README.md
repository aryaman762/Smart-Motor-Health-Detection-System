# ⚙️ Smart Motor Health Detection System

An ESP32-based condition-monitoring system that tracks a motor's **temperature, vibration, current and speed**, computes a **0–100 health score**, and raises visual and audible alerts before a failure happens. Built for **OUTR Hackfest 2026** by Team SURGEX and fully simulated on [Wokwi](https://wokwi.com).

> 🔗 **Live simulation:** https://wokwi.com/projects/482685944805488641

---

## 🚨 Problem
Unplanned motor failures cause costly downtime. Overheating, bearing wear (vibration), overload (current) and speed deviation are early warning signs, but they usually go unmonitored in small plants and workshops.

## 💡 Solution
A low-cost embedded monitor that reads four key parameters, classifies each as normal / warning / critical, combines them into one health score, and alerts the operator through LEDs, a buzzer and an OLED display. Data can optionally be pushed to the cloud (ThingSpeak).

## ✨ Features
- Real-time monitoring of temperature, vibration, current and speed
- Health score (0–100) with **HEALTHY / WARNING / CRITICAL** status
- Green / yellow / red LED indication and buzzer alarm on critical state
- 128x64 OLED live dashboard
- CSV-formatted Serial output (easy to plot or log)
- Optional ThingSpeak cloud upload (WiFi)
- Configurable thresholds

## 🧰 Hardware (simulated in Wokwi)
| Part | Purpose |
|---|---|
| ESP32 DevKit C v4 | Microcontroller |
| MPU6050 | Vibration |
| DS18B20 | Motor temperature |
| Potentiometer ×2 | Current (ACS712 stand-in) and speed (Hall/IR stand-in) |
| SSD1306 OLED | Display |
| LEDs (G/Y/R) + buzzer | Status indication and alarm |

See [docs/wiring.md](docs/wiring.md) for the pin map.

## 🏗️ System Flow
```
Sensors ──► ESP32 ──► Threshold check + Health score ──► OLED / LEDs / Buzzer / Serial
                                                    └──► (optional) ThingSpeak
```

## 📏 Thresholds (editable in `sketch.ino`)
| Parameter | Warning | Critical |
|---|---|---|
| Temperature | 70 °C | 85 °C |
| Vibration (RMS) | 2.0 m/s² | 4.0 m/s² |
| Current (rated 10 A) | 11 A | 12.5 A |
| Speed deviation from 1440 RPM | 3 % | 6 % |

## 🧮 How the health score works
1. Each reading is compared with its warning/critical limits; the **worst** level sets the status.
2. Each parameter subtracts a penalty from 100 once it passes 70 % of its critical limit.
3. Overrides: any critical reading caps the score at 49; any warning caps it at 79.

| Score / Status | LED |
|---|---|
| HEALTHY (no warnings) | 🟢 Green |
| WARNING (score ≤ 79) | 🟡 Yellow |
| CRITICAL (score ≤ 49) | 🔴 Red + buzzer |

## ▶️ How to run
**Option A – Wokwi (easiest)**
1. Open the [live simulation](https://wokwi.com/projects/482685944805488641) and press ▶ Start.
2. Drag the potentiometers (current, speed), the DS18B20 temperature and the MPU6050 sliders to simulate faults.
3. Watch the OLED, LEDs and Serial Monitor change status.

**Option B – Import this repo**
1. Create a new ESP32 project on Wokwi.
2. Copy the files from [`simulation/`](simulation/) (`sketch.ino`, `diagram.json`, `libraries.txt`).

**Optional cloud:** set `USE_CLOUD = true` and add your ThingSpeak write key in `sketch.ino` (don't commit real keys).

## 📟 Serial output format
```
temp_C,vib_ms2,current_A,rpm,score,status
```

## 📁 Repository structure
```
.
├── simulation/
│   ├── sketch.ino        # ESP32 firmware
│   ├── diagram.json      # Wokwi circuit
│   ├── libraries.txt     # Required libraries
│   └── wokwi-project.txt
├── docs/
│   └── wiring.md
├── README.md
├── LICENSE
└── .gitignore
```

## 🔮 Future scope
- Real ACS712 and Hall/IR sensors on a physical motor
- ML-based predictive maintenance and anomaly detection
- Web/mobile dashboard and SMS/email alerts
- Multi-motor monitoring over MQTT

## 🏆 Event
**OUTR Hackfest 2026**

## 👥 Team
- **Team name:** SURGEX
- **Institution:** Odisha University of Technology and Research (OUTR)
- **Department / Year:** Electronics and Instrumentation, 1st Year, 1st Semester
- **Members:**
  - Aryaman Praharaj
  - Anshuman Praharaj
  - Ayushman Praharaj
  - Arkadyuti Baral

