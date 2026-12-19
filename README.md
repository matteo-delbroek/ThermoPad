# ThermoPad

A Wi-Fi smart USB heating pad powered by an ESP32-C3 SuperMini.

Most cheap 5V USB heating pads have zero temperature regulation—they just run at full power until you unplug them, either getting way too hot or barely warming up. ThermoPad solves this by placing a 10K NTC thermistor directly on the heating surface, switching a 5V relay via closed-loop control, and hosting a lightweight web interface on the ESP32 so you can set exact temperatures and sleep schedules from your phone.

<img width="1273" height="808" alt="ThermoPad 3D Enclosure" src="https://github.com/user-attachments/assets/fda93fe4-b198-42d6-84a5-99234e4cb41e" />

---

## How It Works & Features

- **Closed-Loop Temperature Control:** A 10K NTC thermistor taped to the heating pad with Kapton tape measures the actual surface temperature using the Steinhart-Hart equation. The ESP32-C3 toggles the relay to hold your target temperature (up to 50 °C).
- **Local E-Ink Style Web UI:** Served straight from the ESP32's flash (`http://thermopad.local`) with automatic light/dark mode, a ruler-style temperature slider, and live sensor feedback.
- **Bedtime & Day-of-Week Schedules:** Create multiple heating schedules with custom start/stop times, target temperatures, and day repeats (Weekdays, Weekend, Every day, or one-time runs) synced over NTP.
- **Smart Manual Override:** Turning the heater on manually keeps it running regardless of schedule start times, while still automatically cutting off when an active schedule's stop time hits—so it won't stay on all night under a pillow.
- **Hardware & Software Safety:** Automatically cuts relay power if the temperature exceeds 51 °C or if the thermistor disconnects or shorts out.
- **Nightstand Enclosure:** The electronics stay cool and accessible inside a snap-fit 3D-printed case on the nightstand, wired to the heating pad via a flexible 22 AWG extension cable.

<img width="1909" height="955" alt="ThermoPad Web Interface" src="https://github.com/user-attachments/assets/4546755d-b521-41d2-ac0d-352f081811b0" />

---

## Hardware & Wiring

Full component breakdown and pricing are listed in [`BOM.csv`](BOM.csv).

- **Microcontroller:** ESP32-C3 SuperMini
- **Relay:** 5V 1-Channel Relay Module (with optocoupler)
- **Sensor:** 10K NTC Thermistor probe + 10K Ω resistor (`R1`)
- **Heater:** 5V USB Carbon Fiber Heating Pad
- **Wiring:** 22 AWG 2-conductor flexible wire & Kapton tape
- **Power:** 5V USB-C supply (tested on a 30W GaN charger)

### Pinout

| Component | Pin / Terminal | Connected To | Notes |
| :--- | :--- | :--- | :--- |
| **ESP32-C3 SuperMini** | `5V` / `GND` | `+5V` / `GND` | Main 5V power input |
| **ESP32-C3 SuperMini** | `3V3` | `VCC` rail | Reference voltage for the thermistor divider |
| **10K NTC Thermistor** | Pin 1 / Pin 2 | `GND` / `GPIO 0` + `R1` | Voltage divider with `R1` (10K Ω) pulled up to `3V3` |
| **5V Relay (Control)** | `VCC` / `GND` / `SIG` | `+5V` / `GND` / `GPIO 5` | Optocoupler-isolated trigger driven at 3.3V logic |
| **5V Relay (Load)** | `COM` / `NO` | `+5V` / Heating Pad `+` | Switches +5V to the pad; pad `-` connects to `GND` |

<img width="695" height="422" alt="EasyEDA Schematic" src="https://github.com/user-attachments/assets/93c9faa3-9913-4634-b52c-07606606374b" />

---

## Setup & Flashing

1. **Clone the repository**
   ```bash
   git clone https://github.com/matteo-delbroek/ThermoPad.git
   cd ThermoPad
   ```

2. **Add your Wi-Fi credentials**
   Copy `secrets.example.h` to `secrets.h` (which is ignored by Git) and enter your Wi-Fi details along with fallback hotspot credentials:
   ```bash
   cp secrets.example.h secrets.h
   ```
   ```cpp
   #define WIFI_SSID "YourWiFiName"
   #define WIFI_PASS "YourWiFiPassword"
   #define AP_SSID "ThermoPad-Setup"
   #define AP_PASS "12345678"
   ```

3. **Upload `main.ino`**
   - Open `main.ino` in the Arduino IDE.
   - Select **ESP32C3 Dev Module** as the board.
   - Enable **USB CDC On Boot** if you want serial debug output at `115200` baud.
   - Flash the board and open `http://thermopad.local` in your browser once connected.

---

## 3D-Printed Enclosure

The [`3d files/`](3d%20files) directory holds the Autodesk Fusion source (`.f3d`), `.step`, and `.stl` files for the two-part case:
- `thermopad case.stl` — Houses the ESP32-C3 SuperMini and 5V relay module with a rear USB-C cutout.
- `Thermopad case lid.stl` — Stepped snap-fit lid that closes without screws or inserts.

---

## Repository Contents

```text
├── 3d files/            # Fusion 360 (.f3d), STEP, and STL files
├── Website/             # Source HTML, CSS, and JS files
├── main.ino             # ESP32-C3 firmware, web server, NTP & safety logic
├── secrets.example.h    # Wi-Fi and fallback AP configuration template
├── BOM.csv              # Bill of materials
└── JOURNAL.md           # Build log
```
