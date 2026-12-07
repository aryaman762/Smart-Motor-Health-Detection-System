# Wiring & Pin Map

| Component | Role | ESP32 Pin |
|---|---|---|
| MPU6050 | Vibration (I2C `0x68`) | GPIO21 (SDA), GPIO22 (SCL) |
| SSD1306 OLED 128x64 | Display (I2C `0x3C`) | GPIO21 (SDA), GPIO22 (SCL) |
| DS18B20 | Motor temperature | GPIO4 (+ 4.7 kΩ pull-up to 3V3) |
| Potentiometer 1 | Motor current 0–15 A (stands in for ACS712) | GPIO34 (ADC) |
| Potentiometer 2 | Motor speed 1000–1880 RPM (stands in for Hall/IR sensor) | GPIO35 (ADC) |
| Green LED | HEALTHY | GPIO25 (via 220 Ω) |
| Yellow LED | WARNING | GPIO26 (via 220 Ω) |
| Red LED | CRITICAL | GPIO27 (via 220 Ω) |
| Buzzer | Alarm on CRITICAL | GPIO23 |

The full circuit is in [`simulation/diagram.json`](../simulation/diagram.json).

## Moving to real hardware
- Replace Pot 1 with an **ACS712** current sensor (scale the ADC reading by the sensor's mV/A).
- Replace Pot 2 with a **Hall-effect / IR tach sensor** and count pulses to compute RPM.
- Mount the MPU6050 rigidly on the motor body.
