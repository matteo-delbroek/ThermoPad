# ThermoPad

A Wi-Fi USB heating pad using an ESP32-C3 SuperMini.

I made this because cheap 5V USB heating pads don't have temperature control and just run at full power until you unplug them. I taped a 10K NTC thermistor straight onto the pad and hooked up a 5V relay so I can set a temp from my phone and have it shut off on a schedule.

<img width="1273" height="808" alt="ThermoPad 3D Enclosure" src="assembly.png" />

## Features

It reads the pad temperature with the thermistor (Steinhart-Hart) and switches the relay to hold up to 50 °C. Above 51 °C, or if the thermistor disconnects or shorts, it kills the relay.

You control it from `http://thermopad.local` in your browser, which has light/dark mode, a slider, and schedules synced over NTP (weekdays, weekend, every day, or once). If you turn it on manually it ignores upcoming start times, though it still shuts off when an active schedule ends.

All the electronics live in a snap-fit box next to the bed with a KCD11 rocker switch on the side, wired to the pad with 22 AWG cable.

<img width="1909" height="955" alt="ThermoPad Web Interface" src="https://github.com/user-attachments/assets/4546755d-b521-41d2-ac0d-352f081811b0" />

## Hardware & Wiring

Full parts list is in [`BOM.csv`](BOM.csv).

- ESP32-C3 SuperMini
- 5V 1-Channel Relay Module (optocoupler)
- 10K NTC Thermistor probe + 10K Ω resistor (R1)
- 5V USB Carbon Fiber Heating Pad
- KCD11 rocker switch & 170-point breadboard
- 22 AWG 2-conductor wire & Kapton tape
- 5V USB-C power supply (tested with a 30W GaN charger)

| Part | Pin | Goes To |
| --- | --- | --- |
| ESP32-C3 | 5V / GND | +5V / GND |
| ESP32-C3 | 3V3 | VCC rail (thermistor divider) |
| NTC Thermistor | Pin 1 / Pin 2 | GND / GPIO 0 + R1 (10K to 3V3) |
| Relay (Control) | VCC / GND / SIG | +5V / GND / GPIO 5 |
| Relay (Load) | COM / NO | +5V / Heating Pad + (pad - goes to GND) |

EasyEDA source and exported schematic are in [`schematic/`](schematic).

<img width="695" height="422" alt="EasyEDA Schematic" src="https://github.com/user-attachments/assets/93c9faa3-9913-4634-b52c-07606606374b" />

## 3D Case

Files are in [`3d files/`](3d%20files): `Assembly.step` (full CAD assembly with the board, relay, breadboard, and switch), `thermopad case.stl`, and `Thermopad case lid.stl` (snap-fit, no screws).

Printed in standard PLA since the heating pad sits outside on a cable and the box stays cool.

## Flashing

Copy `firmware/secrets.example.h` to `firmware/secrets.h` and fill in your Wi-Fi and fallback AP credentials. Open `firmware/main.ino` in the Arduino IDE, pick **ESP32C3 Dev Module**, enable **USB CDC On Boot** if you want serial output at 115200 baud, and upload. Once it's on Wi-Fi, go to `http://thermopad.local`.

Might swap the relay for a MOSFET later if the clicking gets annoying at night.

## Repo

- `3d files/` - Fusion (.f3d), STEP, and STL files
- `firmware/` - main.ino and secrets.example.h
- `schematic/` - EasyEDA source and export
- `Website/` - HTML, CSS, and JS
- `BOM.csv` / `JOURNAL.md`