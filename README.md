# Butterfly FC AIO — Custom 4-Layer Ornithopter Flight Controller

![Status](https://img.shields.io/badge/Status-PCB%20Manufactured%20%7C%20Bring--up%20Next-blue)

A compact, custom-designed 4-layer Flight Controller PCB built specifically for a 1S-powered RC ornithopter ("RC Butterfly"), combining flight control, inertial sensing, external receiver connectivity, and high-current servo power regulation on a single board.

![PCB 3D Top View](images/pcb_top_3d.png)

## Background & Design Requirements
Standard off-the-shelf drone flight controllers are typically designed for brushless ESCs (3S–6S) and are too bulky for a lightweight micro RC ornithopter. Because flapping-wing actuation causes rapid, repetitive current spikes, a single-cell (1S) LiPo/LiHV battery easily suffers from voltage sag that can brown out a standard microcontroller or receiver.

To address this, the board was designed around the following requirements:
- **Compact Single-Board Integration:** Combines the MCU, IMU, dedicated servo power regulation, and receiver/servo solder pads into one lightweight PCB.
- **Power Integrity on 1S:** Dedicated boost stage generating a regulated `5V_SERVO` rail (with bulk decoupling) isolated from the clean `3.3V` rail powering the MCU, IMU, and external receiver.
- **Noise & EMI Mitigation:** Electrical and physical separation between high-current switching/servo paths and sensitive MEMS inertial sensors.
- **Pragmatic RF Architecture:** Uses an external serial ExpressLRS (ELRS) receiver over UART (CRSF) via dedicated solder pads, avoiding complex 2.4 GHz RF matching on the main board while keeping the receiver modular and replaceable.
- **Manufacturability & Debugging:** Designed for 4-layer fabrication and automated SMT assembly (JLCPCB) with exposed SWD, UART, and power test points for bring-up.

## Key Specifications & Architecture
- **Microcontroller:** STM32-series MCU with USB-C interface and dedicated ESD protection
- **Sensors:** Onboard IMU (accelerometer/gyroscope) over SPI
- **Radio Link:** External ExpressLRS (ELRS) receiver interface via UART (CRSF protocol)
- **Power Architecture:** 1S LiPo/LiHV input with dedicated voltage regulators separating noisy servo rails from clean digital/sensor logic rails
- **Actuation:** PWM outputs tailored for dual high-voltage micro servos

## 4-Layer PCB Stackup & Layout Decisions
A 4-layer stackup was selected over a 2-layer board to provide a continuous ground reference plane and low-inductance return paths within a tightly packed layout:

| Layer | Function | Design Rationale |
| :--- | :--- | :--- |
| **L1 (Top)** | Primary Components & Signal Routing | Houses the MCU, IMU, power stage, USB-C, and short SPI/UART traces. |
| **L2 (Inner 1)** | Solid Ground Plane (`GND`) | Provides an uninterrupted low-inductance return path and shields L1 signals from switching noise. |
| **L3 (Inner 2)** | Power Distribution (`VBAT`, `5V_SERVO`, `3V3`) | Separates high-current servo power routing from sensitive digital/sensor supply rails using wide copper pours. |
| **L4 (Bottom)** | Secondary Routing, Pads & Ground Pour | Carries low-speed control/PWM traces and solder pads while stitching remaining areas to `GND`. |

| L1 — Top (`F.Cu`) | L2 — Inner GND (`In1.Cu`) | L3 — Inner Power (`In2.Cu`) | L4 — Bottom (`B.Cu`) |
| :---: | :---: | :---: | :---: |
| ![L1 Top](images/layer_1_top.png) | ![L2 GND](images/layer_2_gnd.png) | ![L3 Power](images/layer_3_pwr.png) | ![L4 Bottom](images/layer_4_bottom.png) |

## Design Highlights
- **4-Layer Stackup:** Dedicated ground and power planes to minimize ground bounce from rapid flapping-wing servo current spikes and keep IMU measurements clean.
- **Serviceability & Debugging:** Exposed test points for power rails, SWD programming, and UART telemetry.
- **Schematics & Documentation:** Full schematic available as PDF in [`docs/VlinderAIO_Schematic.pdf`](docs/VlinderAIO_Schematic.pdf).

## Hardware Bring-Up & Verification Plan
- [ ] Visual inspection & short-circuit check across all power rails
- [ ] Current-limited power-on test (verifying `3.3V` and `5V_SERVO` rail regulation under no-load)
- [ ] USB-C enumeration & SWD firmware flashing
- [ ] IMU SPI communication & noise floor verification
- [ ] External ELRS receiver UART (CRSF) communication & servo PWM response under load
