# ThermoPad

A Wi-Fi smart USB heating pad built around an ESP32-C3 SuperMini.

Most cheap 5V USB heating pads don't have any real temperature control. You just plug them in and hope for the best—they either get way too hot or barely warm up. ThermoPad fixes that by taping a 10K NTC thermistor straight onto the pad, switching a 5V relay to hold the temperature you want, and running a simple web page on the ESP32 so you can control everything from your phone.

<img width="1273" height="808" alt="ThermoPad 3D Enclosure" src="https://github.com/user-attachments/assets/fda93fe4-b198-42d6-84a5-99234e4cb41e" />

---

## What it does

- **Actual temperature control:** A 10K NTC thermistor stuck to the pad with Kapton tape reads the surface temperature (using the Steinhart-Hart equation) and switches the relay to hold your target, up to 50 °C.
- **Simple web UI:** Hosted right from the ESP32 at `http://thermopad.local`. E-ink inspired look with automatic light/dark mode, a ruler-style slider, and live readings.
- **Schedules:** Set start/stop times, target temps, and repeat days (Weekdays, Weekend, Every day, or just once). Time syncs over NTP.
- **Manual override that still shuts off:** If you turn it on manually, it ignores upcoming start times and just heats. It still turns off when an active schedule's stop time hits, so it won't stay on all night under a pillow.
- **Basic safety cutoffs:** Kills the relay if the temp goes over 51 °C or if the thermistor disconnects or shorts out.
- **Nightstand case:** The ESP32 and relay live in a snap-fit 3D-printed box next to the bed with a KCD11 rocker switch on the side, connected to the pad with a flexible 22 AWG cable.

<img width="1909" height="955" alt="ThermoPad Web Interface" src="https://github.com/user-attachments/assets/4546755d-b521-41d2-ac0d-352f081811b0" />

---

## Hardware & Wiring

Full parts list and prices are in [`BOM.csv`](BOM.csv).

- ESP32-C3 SuperMini
- 5V 1-Channel Relay Module (optocoupler)
- 10K NTC Thermistor probe + 10K Ω resistor (`R1`)
- 5V USB Carbon Fiber Heating Pad
- KCD11 rocker switch & 170-point breadboard
- 22 AWG 2-conductor flexible wire & Kapton tape
- 5V USB-C power supply (tested with a 30W GaN charger)

### Pinout

| Part | Pin / Terminal | Goes To | Notes |
| :--- | :--- | :--- | :--- |
| **ESP32-C3 SuperMini** | `5V` / `GND` | `+5V` / `GND` | Main 5V power |
| **ESP32-C3 SuperMini** | `3V3` | `VCC` rail | Reference for the thermistor divider |
| **10K NTC Thermistor** | Pin 1 / Pin 2 | `GND` / `GPIO 0` + `R1` | Voltage divider with `R1` (10K Ω) to `3V3` |
| **5V Relay (Control)** | `VCC` / `GND` / `SIG` | `+5V` / `GND` / `GPIO 5` | Optocoupler trigger on 3.3V logic |
| **5V Relay (Load)** | `COM` / `NO` | `+5V` / Heating Pad `+` | Switches +5V to the pad; pad `-` goes to `GND` |

The editable EasyEDA file and exported schematic are in [`schematic/`](schematic).

<img width="695" height="422" alt="EasyEDA Schematic" src="https://github.com/user-attachments/assets/93c9faa3-9913-4634-b52c-07606606374b" />

---

## Setup & Flashing

1. **Clone the repo**
   ```bash
   git clone https://github.com/matteo-delbroek/ThermoPad.git
   cd ThermoPad
   ```

2. **Set your Wi-Fi details**
   Copy `firmware/secrets.example.h` to `firmware/secrets.h` (it's in `.gitignore`) and fill in your Wi-Fi plus fallback hotspot credentials:
   ```bash
   cp firmware/secrets.example.h firmware/secrets.h
   ```
   ```cpp
   #define WIFI_SSID "YourWiFiName"
   #define WIFI_PASS "YourWiFiPassword"
   #define AP_SSID "ThermoPad-Setup"
   #define AP_PASS "12345678"
   ```

3. **Flash `firmware/main.ino`**
   - Open `firmware/main.ino` in the Arduino IDE.
   - Pick **ESP32C3 Dev Module** as the board.
   - Turn on **USB CDC On Boot** if you want serial output at `115200` baud.
   - Upload and go to `http://thermopad.local` once it connects.

---

## 3D-Printed Enclosure

Everything for the case is in [`3d files/`](3d%20files):
- `Assembly.step` — Full CAD assembly with the case, lid, ESP32-C3, relay module, 170-point breadboard, and KCD11 rocker switch.
- `thermopad case.stl` — Main box with cutouts for the USB-C port, heating pad wire, and rocker switch.
- `Thermopad case lid.stl` — Snap-fit lid, no screws or heat-set inserts needed.
- **Why PLA?** The case is printed in standard PLA. Since the actual heating pad sits outside on the end of a 22 AWG cable, the box on the nightstand only holds the ESP32 and relay, which stay well below PLA's softening temp (~55–60 °C). PLA prints cleanly, keeps tight tolerances for the snap-fit lid, and there's no need for PETG or ABS here.

---

## Folder Structure

```text
├── 3d files/            # Assembly.step, Fusion (.f3d), STEP, and STL files
├── firmware/            # main.ino and secrets.example.h
├── schematic/           # Editable EasyEDA source and schematic export
├── Website/             # HTML, CSS, and JS source files
├── .gitignore           # Keeps secrets.h out of git
├── BOM.csv              # Parts list
└── JOURNAL.md           # Build log
```