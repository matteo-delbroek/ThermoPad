---
title: "ThermoPad"
github: "https://github.com/matteo-delbroek/ThermoPad"
description: "ThermoPad is a WiFi-controlled smart electric heating pad with an ESP32-C3 SuperMini and 5V USB power source.\n\nRegular USB-powered heating pads do not have temperature control and either overheat or cool down randomly. I am developing a new product, ThermoPad, which is going to use closed loop thermal control to address the problem – a 10K NTC thermistor glued to the heating pad surface using Kapton tape will turn a 5V relay module on/off to keep it at a particular warmness level.\n\nThe ESP32-C3 runs a local web interface to show current temperatures, adjust a target temperature level, and configure an automatic shutdown timer in case something goes wrong. All components will be enclosed in a custom made 3D printed housing using Fusion 360 software."
created_at: "2026-11-28"
total_time: "4h 36m"
---

# November 28, 2026: Planned 5V circuit and created the BOM

## November 28, 2026: Planning the circuit and putting together the BOM

Today I started planning out ThermoPad and figuring out what parts I actually need to make a normal USB heating pad smart and safe to use. Most cheap USB pads just stay on constantly without knowing how hot they are getting, so the main goal is adding real temperature feedback and a simple web interface to control it.

I spent some time comparing parts on Amazon and double-checking how everything will get powered. Since the carbon fiber heating pad runs on 5V USB, I decided to run the whole setup off a single 5V supply (my 30W GaN charger) to keep the wiring clean and avoid needing extra boost converters or separate batteries:

- **Controller:** ESP32-C3 SuperMini for built-in Wi-Fi and its small footprint so it fits in a compact 3D-printed case.
- **Switching:** A 5V 1-channel relay module with an optocoupler to switch the heating pad on and off safely without pulling high current through the ESP32 pins.
- **Temperature sensing:** A 10K NTC thermistor probe paired with a 10K ohm resistor as a voltage divider, held directly against the heating pad with Kapton tape so it stays put when it warms up.

Everything came out to €35.81 total, which fits nicely inside the Tier 4 grant budget. Next step is drawing up the wiring diagram and starting on the 3D-printed enclosure in Fusion.

![](https://fabricate.hackclub-assets.com/99bbd7f63c3ea5b8567a336858226c4cdda95ed47ff3934c5e9d77e60c7a2621/image-png/image.png)

**Total time spent: 1h 42m**

# November 28, 2026: Built and tested the wiring in Wokwi

Before drawing the final schematic in EasyEDA, I put together the circuit in Wokwi to double-check my pinout and make sure the relay switches properly from the ESP32-C3.

Since Wokwi does not have a dedicated heating pad component, I wired a red LED with a 220-ohm resistor across the relay's COM and NO terminals to represent the 5V heating load. One detail I noticed while wiring it up is that Wokwi's NTC module already includes an onboard 10K pull-up resistor, whereas my physical 2-wire NTC probe will need an external 10K resistor on the 3.3V rail to form the voltage divider on `GPIO 0`.

I ran a quick test sketch toggling `GPIO 5` every two seconds to verify that the optocoupler relay triggers cleanly on a 3.3V logic signal without resetting the board. Next up is drawing the full schematic in EasyEDA including the external 10K voltage divider resistor for the real hardware.
![](https://fabricate.hackclub-assets.com/2cb21a2479f0c7078d1e458b4a21a9311656735d441932c654757f835e414bd9/image-png/image.png)

![](https://fabricate.hackclub-assets.com/0ee0eb380b47434586409a645af60121d8c8c18cfe3a601eef44f520bd780e97/image-png/image.png)

**Total time spent: 42m**

# November 28, 2026: Completed EasyEDA schematic and finalized Fabricate BOM

After verifying the pinout in Wokwi, I drew the complete hardware schematic for ThermoPad in EasyEDA Standard and exported it for the repository documentation.

In the schematic, I included the external 10K voltage divider resistor on the 3.3V rail connected to `GPIO0` for the 2-wire 10K NTC thermistor probe, alongside the 5V optocoupler relay driven by `GPIO5` to switch the 5V heating pad cleanly. While putting the schematic together, I also updated and finalized the Bill of Materials directly in Fabricate with accurate component entries and purchase links so everything matches the exact hardware design.

Next up is writing the full ESP32-C3 firmware to read temperatures via the Steinhart-Hart equation, enforce safety cutoffs, and host the local web interface.
![](https://fabricate.hackclub-assets.com/0983174baed28a78ea62540b83d8c6e3eafb194c4cdd6ee470cb6b3c754f2e3a/image-png/image.png)

![](https://fabricate.hackclub-assets.com/da321f27bfc08b9a4215108e5c6bab7a944f550b38540528e37fcaac442578dc/image-png/Schematic_ThermoPad_2026-11-28.png)

**Total time spent: 1h 30m**

# November 29, 2026: Planned bedtime timer concept and added wire to BOM

Today I spent time thinking through how ThermoPad will actually be used in practice, specifically how to use it safely under a pillowcase before going to sleep without wasting power all night.

To keep the electronics cool and accessible, I decided that the 3D-printed enclosure with the ESP32-C3 SuperMini and relay will stay on the nightstand while a longer cable runs to the heating pad and NTC sensor under the pillow. I selected and added 22 AWG 2-conductor flexible wire to the Bill of Materials so the extension can safely handle the 5V current without voltage drop.

I also planned out the timer and alarm features I want to build into the future web interface: using NTP time over Wi-Fi (with a browser fallback), the user will be able to set a cutoff time like 22:00 so the relay cuts power completely once asleep, preventing overnight energy waste while staying within strict temperature safety limits. Next, I will start coding the firmware and building this web interface.

![](https://fabricate.hackclub-assets.com/a667fe27efc7d76aee0c5a0708bec78664a177cc6d005081d20cb720ea248076/image-png/Schermafbeelding%202026-11-29%20095751.png)
![](https://fabricate.hackclub-assets.com/a0a34ef18510118995b0a35668f7d85da1ba8acdb761f842d600f3bf191e8497/image-png/Schermafbeelding%202026-11-29%20095757.png)

**Total time spent: 42m**
