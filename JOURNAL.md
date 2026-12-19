---
title: "ThermoPad"
github: "https://github.com/matteo-delbroek/ThermoPad"
description: "ThermoPad is a WiFi-controlled smart electric heating pad with an ESP32-C3 SuperMini and 5V USB power source.\n\nRegular USB-powered heating pads do not have temperature control and either overheat or cool down randomly. I am developing a new product, ThermoPad, which is going to use closed loop thermal control to address the problem – a 10K NTC thermistor glued to the heating pad surface using Kapton tape will turn a 5V relay module on/off to keep it at a particular warmness level.\n\nThe ESP32-C3 runs a local web interface to show current temperatures, adjust a target temperature level, and configure an automatic shutdown timer in case something goes wrong. All components will be enclosed in a custom made 3D printed housing using Fusion 360 software."
created_at: "2026-11-28"
total_time: "15h 48m"
---

# November 28, 2026: Planned 5V circuit and created the BOM
<!-- fabricate:entry 4116 -->

## November 28, 2026: Planning the circuit and putting together the BOM

Today I started planning out ThermoPad and figuring out what parts I actually need to make a normal USB heating pad smart and safe to use. Most cheap USB pads just stay on constantly without knowing how hot they are getting, so the main goal is adding real temperature feedback and a simple web interface to control it.

I spent some time comparing parts on Amazon and double-checking how everything will get powered. Since the carbon fiber heating pad runs on 5V USB, I decided to run the whole setup off a single 5V supply (my 30W GaN charger) to keep the wiring clean and avoid needing extra boost converters or separate batteries:

- **Controller:** ESP32-C3 SuperMini for built-in Wi-Fi and its small footprint so it fits in a compact 3D-printed case.
- **Switching:** A 5V 1-channel relay module with an optocoupler to switch the heating pad on and off safely without pulling high current through the ESP32 pins.
- **Temperature sensing:** A 10K NTC thermistor probe paired with a 10K ohm resistor as a voltage divider, held directly against the heating pad with Kapton tape so it stays put when it warms up.

Everything came out to €35.81 total, which fits nicely inside the Tier 4 grant budget. Next step is drawing up the wiring diagram and starting on the 3D-printed enclosure in Fusion.

![](https://fabricate.hackclub-assets.com/99bbd7f63c3ea5b8567a336858226c4cdda95ed47ff3934c5e9d77e60c7a2621/image-png/image.png)

**Total time spent: 1h 42m**

# November 28, 2026 (entry 2): Built and tested the wiring in Wokwi
<!-- fabricate:entry 4122 -->

Before drawing the final schematic in EasyEDA, I put together the circuit in Wokwi to double-check my pinout and make sure the relay switches properly from the ESP32-C3.

Since Wokwi does not have a dedicated heating pad component, I wired a red LED with a 220-ohm resistor across the relay's COM and NO terminals to represent the 5V heating load. One detail I noticed while wiring it up is that Wokwi's NTC module already includes an onboard 10K pull-up resistor, whereas my physical 2-wire NTC probe will need an external 10K resistor on the 3.3V rail to form the voltage divider on `GPIO 0`.

I ran a quick test sketch toggling `GPIO 5` every two seconds to verify that the optocoupler relay triggers cleanly on a 3.3V logic signal without resetting the board. Next up is drawing the full schematic in EasyEDA including the external 10K voltage divider resistor for the real hardware.
![](https://fabricate.hackclub-assets.com/2cb21a2479f0c7078d1e458b4a21a9311656735d441932c654757f835e414bd9/image-png/image.png)

![](https://fabricate.hackclub-assets.com/0ee0eb380b47434586409a645af60121d8c8c18cfe3a601eef44f520bd780e97/image-png/image.png)

**Total time spent: 42m**

# November 28, 2026 (entry 3): Completed EasyEDA schematic and finalized Fabricate BOM
<!-- fabricate:entry 4125 -->

After verifying the pinout in Wokwi, I drew the complete hardware schematic for ThermoPad in EasyEDA Standard and exported it for the repository documentation.

In the schematic, I included the external 10K voltage divider resistor on the 3.3V rail connected to `GPIO0` for the 2-wire 10K NTC thermistor probe, alongside the 5V optocoupler relay driven by `GPIO5` to switch the 5V heating pad cleanly. While putting the schematic together, I also updated and finalized the Bill of Materials directly in Fabricate with accurate component entries and purchase links so everything matches the exact hardware design.

Next up is writing the full ESP32-C3 firmware to read temperatures via the Steinhart-Hart equation, enforce safety cutoffs, and host the local web interface.
![](https://fabricate.hackclub-assets.com/0983174baed28a78ea62540b83d8c6e3eafb194c4cdd6ee470cb6b3c754f2e3a/image-png/image.png)

![](https://fabricate.hackclub-assets.com/da321f27bfc08b9a4215108e5c6bab7a944f550b38540528e37fcaac442578dc/image-png/Schematic_ThermoPad_2026-11-28.png)

**Total time spent: 1h 30m**

# November 29, 2026: Planned bedtime timer concept and added wire to BOM
<!-- fabricate:entry 4179 -->

Today I spent time thinking through how ThermoPad will actually be used in practice, specifically how to use it safely under a pillowcase before going to sleep without wasting power all night.

To keep the electronics cool and accessible, I decided that the 3D-printed enclosure with the ESP32-C3 SuperMini and relay will stay on the nightstand while a longer cable runs to the heating pad and NTC sensor under the pillow. I selected and added 22 AWG 2-conductor flexible wire to the Bill of Materials so the extension can safely handle the 5V current without voltage drop.

I also planned out the timer and alarm features I want to build into the future web interface: using NTP time over Wi-Fi (with a browser fallback), the user will be able to set a cutoff time like 22:00 so the relay cuts power completely once asleep, preventing overnight energy waste while staying within strict temperature safety limits. Next, I will start coding the firmware and building this web interface.

![](https://fabricate.hackclub-assets.com/a667fe27efc7d76aee0c5a0708bec78664a177cc6d005081d20cb720ea248076/image-png/Schermafbeelding%202026-11-29%20095751.png)
![](https://fabricate.hackclub-assets.com/a0a34ef18510118995b0a35668f7d85da1ba8acdb761f842d600f3bf191e8497/image-png/Schermafbeelding%202026-11-29%20095757.png)

**Total time spent: 42m**

# November 29, 2026 (entry 2): Built initial English HTML and CSS layout for ThermoPad
<!-- fabricate:entry 4195 -->

Today I started building the web interface for ThermoPad by writing the base HTML structure (`index.html`) and styling (`style.css`) in English before connecting the backend logic.

I designed a dark-mode, mobile-friendly card layout so it is easy to read and tap on a phone in bed. The layout includes three main sections:
- **Heating Control Card:** Displays the current heater status (`OFF`/`ON`), live sensor temperature readout, and a custom toggle switch.
- **Manual Temperature Slider:** A styled range slider capped at 43 °C for safety, with live target temperature feedback.
- **Schedules Section:** A time-window form (`Start at`, `Stop at`, and `Temp (°C)`) with a list container to support multiple morning and evening heating schedules.

At this stage, it is purely the static frontend layout and CSS styling without the JavaScript state or ESP32-C3 server endpoints connected yet. Next, I will add the JavaScript logic for managing multiple schedules and write the ESP32-C3 firmware.
![](https://fabricate.hackclub-assets.com/d7dfef14c1e67acc54d15be3180272eb9dc3b77e97a053071e5bf379a7df465b/image-png/image.png)
![](https://fabricate.hackclub-assets.com/53dad0db6960e2dd3d474da182043be10253b6122866e5d65eea108eca8d7e1f/image-png/image.png)

**Total time spent: 1h 12m**

# November 29, 2026 (entry 3): Implemented alarm style schedules and ESP32 communication
<!-- fabricate:entry 4200 -->

Today I completed the frontend logic (`script.js`) and updated the HTML and CSS so the ThermoPad web interface is fully functional and ready to communicate with the ESP32-C3.

Key features implemented in this update:
- **Alarm-Style Multi-Schedule Manager:** Users can now create multiple heating windows with start/stop times, target temperatures (capped at 43 °C), and custom repeat days (`M` through `S` with quick presets for Weekdays, Weekend, and Every day).
- **Per-Schedule Controls & Manual Override:** Each schedule in the list can be toggled on/off individually or deleted, while the main heating switch and temperature slider allow instant manual overrides at any time.
- **ESP32-C3 API Integration & Local Fallback:** Added `fetch` handlers to send state changes (`/set`) and serialized schedules (`/schedules`) to the microcontroller, alongside a 2-second polling loop (`/status`) to display live sensor readings, system time, and safety cutoff warnings—with `localStorage` persistence for offline browser testing.

Next, I will write and flash the C++ firmware (`ThermoPad.ino`) to the ESP32-C3 SuperMini to connect the web interface to the NTC thermistor and relay hardware.
![](https://fabricate.hackclub-assets.com/d270679199a7e8f2566f0ca91aa1e6c25b008e6283887ae63a94c9f8040347fb/image-png/image.png)
![](https://fabricate.hackclub-assets.com/50de7f92e146149ba50ebaec7302f917f95724a817472241e422802b5daadc80/image-png/image.png)

**Total time spent: 1h 30m**

# November 29, 2026 (entry 4): Refined web UI, added weekday repeats, raised limit to 50°C
<!-- fabricate:entry 4208 -->

Today I refined the ThermoPad web interface (`index.html`, `style.css`, and `script.js`) to improve its visual polish, usability, and scheduling flexibility.

Key improvements in this session:
- **E-Ink & Ruler Aesthetic:** Redesigned the UI with adaptive light/dark theme variables (`--papier`, `--inkt`, `--warm`), a large tabular temperature readout (`4.75rem`) that changes color based on heating state, and a ruler-style temperature slider with tick marks.
- **Day-of-Week Schedule Repeats:** Upgraded the schedule creator with weekday selection buttons (`Mo`–`Su`) and quick presets (`Weekdays`, `Weekend`, `Every day`), plus one-time schedules when no days are selected.
- **Increased Maximum Temperature to 50 °C:** Raised the target temperature limit from 43 °C to 50 °C across the slider, schedule inputs, and validation logic—matching the warmth of a covered hot water bottle while keeping a hard thermal safety cutoff for sleep use.
- **Accessibility & Sync Stability:** Added proper ARIA switch/pressed attributes, inline form validation, offline status detection, slider input debouncing, and a 3-second grace window so background polling doesn't overwrite active user clicks.

Next, I will update the ESP32-C3 C++ firmware (`ThermoPad.ino`) to match the new 50 °C ceiling and day-of-week schedule format, then test the full system. 

![](https://fabricate.hackclub-assets.com/f693a0e94fba9991f09dbd05b0875632f3ad73e36dee0b0c2bce6e22c439b9ef/image-png/image.png)

**Total time spent: 1h 30m**

# November 30, 2026: Wrote ESP32 firmware, override logic, and secrets setup
<!-- fabricate:entry 4262 -->

Today I wrote, flashed, and tested the complete ESP32 firmware (`ThermoPad.ino`) and set up secure credential management for the repository.

Key progress in this session:
- **Complete ESP32 Firmware & Web Server:** Embedded the full e-ink web interface into `PROGMEM`, configured dual Wi-Fi (`WIFI_AP_STA`) with mDNS (`thermopad.local`) and CET/CEST NTP time sync, and implemented Steinhart-Hart NTC thermistor temperature readings with a 51 °C overheat cutoff and sensor-fault protection.
- **Smart Manual Override & Schedule Logic:** Built the state machine so turning the switch manually `On` keeps the pad heating regardless of schedule start times, while still automatically shutting off when an active schedule's stop time is reached. When switched `Off`, schedules trigger automatically at both start and stop times and save persistently in flash (`Preferences`).
- **Serial Monitor Diagnostics & Hardware Testing:** Added detailed `115200` baud logging for Wi-Fi connection, relay switching, schedule triggers, and safety cutoffs, and verified the full web UI and scheduling behavior live on an ESP32 DevKit V1.
- **GitHub Security Setup:** Separated Wi-Fi and hotspot credentials into `secrets.h`, added `secrets.example.h` as a public template, and configured `.gitignore` so private credentials never get pushed to GitHub.

Next, I will wire up the 10K NTC thermistor and 5V relay module to test real temperature feedback and design the 3D-printed enclosure in Fusion 360.
![](https://fabricate.hackclub-assets.com/7b2ad5007815f74721793130bb7eea506e61b09caa8a4bef94047f8bc7683bbd/image-png/image.png)

**Total time spent: 2h 30m**

# December 3, 2026: Designing the "Thermo Pad" 3D Enclosure
<!-- fabricate:entry 4576 -->

What I did:
Component & Dimension Research: Looked up the exact physical dimensions for the 5V 1-Channel Relay Module (50 × 26 × 18.5 mm), the ESP32-C3 Super Mini (22.5 × 18 mm), and a standard USB-C connector (allowing for a ~13 × 7.5 mm housing cutout so the plastic plug fits cleanly).   3D Modeling (CAD): Designed a custom two-piece 3D-printable enclosure in Autodesk Fusion for the Thermo Pad project:Main Case: Modeled a hollowed rectangular housing with a rear USB-C port cutout for power/data and raised "Thermo Pad" 3D text extruded on the top face.   Snap/Slide-Fit Lid: Designed a matching closing panel with a stepped inner lip so it slots tightly into the open side of the enclosure without needing screws.

![](https://fabricate.hackclub-assets.com/2d09eabb6e4e60c33502075928d3bf6fc2488cc21392dd4a840d40fc3300c885/image-png/Schermafbeelding%202026-12-03%20215317.png)
![](https://fabricate.hackclub-assets.com/f620cf9181f4c59f784acc39af5012146d9fb5dce21c16a6f16b7ca8355bb334/image-png/Schermafbeelding%202026-12-03%20215328.png)
![](https://fabricate.hackclub-assets.com/65ce4282f563348dfd7976906482db866159cdb0b7459211df545aa0562d756f/image-png/Schermafbeelding%202026-12-03%20215339.png)
![](https://fabricate.hackclub-assets.com/5d79409864eefaaf17cd5b85b007cb0213a97fc5d54b408403cef2776ad07757/image-png/Schermafbeelding%202026-12-03%20215348.png)

**Total time spent: 1h 30m**

# December 19, 2026: Resized case, added KCD11 switch and cleaned up repo
<!-- fabricate:entry 6912 -->

Put the whole thing together in Fusion with the breadboard, ESP32-C3, relay module, and KCD11 rocker switch to double check the fit. Good thing I did because the relay was sticking straight through the side wall.

Used Press Pull to make the case and lid wider so everything fits inside with room to spare. Also messed around with Align and Move for a while to get the breadboard flat on the bottom and the rocker switch lined up flush in its cutout on the side wall.

Exported the full Assembly.step and updated the STLs, then cleaned up the repo by putting the firmware and EasyEDA files into their own folders and updating the README.
![](https://fabricate.hackclub-assets.com/a313814e0f5527e9607e3b2dae7a8994ce1292f76fda1baa5a06bc417250a990/image-png/image.png)
![](https://fabricate.hackclub-assets.com/6f5ceb543e2fd6cfe6804ee771b34d0f72e1bd0fad8020860718d07775c6af8d/image-png/image.png)

**Total time spent: 3h**
