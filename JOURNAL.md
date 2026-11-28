---
title: "ThermoPad"
author: "Matteo Delbroek"
description: "ThermoPad is a smart Wi-Fi enabled electric heating pad, powered by the ESP32-C3 SuperMini and safe 5V USB power. ThermoPad uses a 10K NTC thermistor (taped with Kapton) to continuously monitor surface temperature and to drive a 5V relay module for closed loop thermal control rather than just a plain unregulated heating pad. The ESP32-C3 also has a local web interface that allows the user to set a target temperature, monitor the heating status in real time and set an auto safety shut off timer. The electronics are housed in a custom 3d printed enclosure (designed in Fusion 360), with a physical SG90 servo driven analog dial on the top cover which rotates to give a quick visual indication of the current heating state and temperature."
created_at: "2026-11-28"
---

# March 20: Designed the PCB layout

Spent the day laying out traces in KiCad. Got the power section done
and started routing the signal lines. Ran into some clearance issues
with the USB connector footprint but found a workaround.

![pcb layout](images/pcb-v1.png)

**Total time spent: 4 hours**
