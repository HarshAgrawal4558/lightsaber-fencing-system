Lightsaber Fencing System

A real-time electronic scoring system for lightsaber fencing. Capacitive sensors in multi-zone vests detect hits, and custom firmware plays synchronized audio feedback.

Overview-
Two fencers wear vests divided into scoring zones. When a saber touches a zone, the system detects the contact, identifies the zone, and responds with sound and a score update. The design goals were low latency and few false positives.

Features:
Capacitive hit detection across multiple vest zones
Real-time scoring with low-latency response
Integrated audio subsystem for hit and saber sound effects
Tunable detection thresholds to reduce false triggers

System Architecture
 Vest sensors ──► Hit detection ──► Firmware ──► Audio output
 (multi-zone)     (capacitive)      (scoring)    (hit/saber sounds)

The system has three subsystems:
Hardware: capacitive sensing electrodes, vest wiring, and supporting circuitry.
Firmware: sensor sampling, debouncing, zone identification, and scoring logic.
Audio: sound playback triggered by hit events.
Hardware
Microcontroller: <MCU model>
Sensing: capacitive touch electrodes, one per scoring zone
Audio: <amplifier / speaker / DFPlayer / etc.>
Design tools: <KiCad / Altium>

A full bill of materials is in hardware/BOM.md.

Repository Structure
lightsaber-fencing-system/
├── firmware/      # Microcontroller source code
├── hardware/      # Schematics, PCB layouts, BOM
├── docs/          # Photos, demo media, design notes
└── README.md

Getting Started
Prerequisites
<Toolchain, e.g. Code Composer Studio / PlatformIO / Arduino IDE>
<Programmer / debugger>

Build and Flash
bash
# Replace with your actual build steps
cd firmware
make
make flash

Calibration
Power on the system with both vests worn and no saber contact.
Run the calibration routine to record the baseline capacitance for each zone.
Adjust the detection threshold in firmware/config.h if needed.

Design Notes
False-positive reduction: <e.g. debouncing, threshold tuning, shielding, filtering>
Latency reduction: <e.g. protocol changes, interrupt-driven sampling, buffering>

Future Work
Wireless link between vests and a central scoring unit
Visual scoreboard or LED feedback
Additional scoring zones and game modes
