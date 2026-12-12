# ⚡ Pro Isolated DSO, Function Generator & LCR System

A wireless, dual-channel Digital Storage Oscilloscope (DSO), High-Voltage Digital Multimeter (DMM), Arbitrary Function Generator, and RC Capacitance Tester built using an **ESP32**, **ADS1115 16-bit ADC**, **ESP8266 (NodeMCU)**, and a **Web Serial API** HTML5 dashboard.

By decoupling the high-voltage sensing front-end (ESP32) from the PC interface (ESP8266) over **ESP-NOW** at 2.4 GHz, the user's computer remains galvanically isolated from the test circuit.

---

## 🚀 Key Features

* **Galvanic Wireless Isolation:** Low-latency bidirectional telemetry over ESP-NOW (Channel 1 locked) between the ESP32 probe unit and the ESP8266 USB bridge.
* **Channel 1 (High-Voltage DMM):** 16-bit precision measurements via ADS1115 (`0x48`) paired with a $91\times$ resistive divider network ($9 \times 100\text{k}\Omega + 10\text{k}\Omega$), supporting up to $300\text{V}$.
* **Channel 2 (Analog Scope):** Real-time waveform capture via ESP32 12-bit ADC (GPIO 35) with an $11\times$ hardware divider ($100\text{k}\Omega / 10\text{k}\Omega$).
* **Built-in Function Generator:** Real-time DAC synthesis on GPIO 25 supporting **Sine, Square, and Triangle waves** ($1\text{ Hz} – 150\text{ Hz}$), adjustable live from the web dashboard.
* **Automated RC Capacitance Tester:** Measures unknown capacitors using RC time-constant ($\tau = R \times C$) charging via GPIO 26 through a $10\text{k}\Omega$ reference resistor.
* **Zero-Install Web Dashboard:** Browser-based oscilloscope UI (`dashboard.html`) using the **Web Serial API** (`250000` baud) with Hold/Pan controls, X-Y measurement cursors, AC/DC coupling modes, and scroll-wheel fine calibration.

---

## 🛠️ Hardware Architecture & Pinout

### ESP32 Transmitter / Probe Unit
| Component / Signal | ESP32 Pin | Notes / Hardware Network |
| :--- | :--- | :--- |
| **ADS1115 SDA** | `GPIO 22` | I2C Data (`0x48`) |
| **ADS1115 SCL** | `GPIO 21` | I2C Clock |
| **CH1 High-Voltage Input** | `ADS1115 A0` | $900\text{k}\Omega : 10\text{k}\Omega$ divider ($91.0\times$ ratio) |
| **CH2 Scope Input** | `GPIO 35` | $100\text{k}\Omega : 10\text{k}\Omega$ divider ($11.0\times$ ratio) + $1\text{k}\Omega$ pull-down |
| **Function Generator Out** | `GPIO 25` | 8-bit internal DAC ($0\text{V} – 3.3\text{V}$) |
| **Capacitance Charge Out**| `GPIO 26` | Connected to `GPIO 35` via a $10\text{k}\Omega$ precision resistor |

### ESP8266 (NodeMCU) USB Receiver
* Connects directly to PC via USB (`250000` baud).
* Bridges bidirectional ESP-NOW packets (`TelemetryPacket` & `GeneratorPacket`) as JSON strings over Serial.

---

## 📦 Software Setup

1. **Dependencies (Arduino IDE):**
   * `Adafruit ADS1X15` library
   * ESP32 Board Core (`v3.x` compatible)
   * ESP8266 Board Core
2. **MAC Address Configuration:**
   * Update `esp8266_Mac[]` in `esp32_dso_transmitter.ino` with your NodeMCU's STA MAC address.
   * Update `esp32_Mac[]` in `esp8266_usb_receiver.ino` with your ESP32's MAC address.
3. **Launch Dashboard:**
   * Open `web-dashboard/dashboard.html` in Google Chrome or Microsoft Edge.
   * Click **🔌 CONNECT TO NODEMCU USB** and select your COM port.

---

## ⚠️ High-Voltage Safety Disclaimer
When probing mains or high-voltage DC circuits on Channel 1, ensure the ESP32 transmitter unit is powered via an isolated battery pack, use properly rated high-voltage resistors in series, and never touch the exposed perfboard while energized.
