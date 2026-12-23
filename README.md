# Butterfly FC AIO — Custom 4-Layer Ornithopter Flight Controller

![Status](https://img.shields.io/badge/Status-Bench%20Validated%20%7C%20Flight%20Tuning-orange)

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
- **Microcontroller:** `STM32G431CBUx` (UFQFPN48) running on `16 MHz` HSI (`HSI48` for USB-CDC on `COM12` at `115200` baud) with dedicated ESD protection
- **Sensors:** Tokmas `ICM-42688-P` IMU (accelerometer/gyroscope) over `SPI1` (Mode 3, CS `PA4`) with axis remapping and filtered roll/pitch output
- **Radio Link:** External Flywoo TCXO 2.4G ELRS EL24E receiver over `USART1` (`PA9` TX / `PA10` RX with internal pull-up), `DMA1_Channel1` Circular mode, `400000 bps` (CRSF)
- **Power Architecture & Sensing:** 1S LiPo/LiHV input with isolated servo/logic rails plus `ADC1_IN3` (`PA2`) battery sensing via a `1:2` voltage divider (`3.3 V` reference, calibration & smoothing)
- **Actuation:** Dual `50 Hz` PWM outputs (`TIM3` CH1/CH2 on `PB4`/`PB5`, `1500 µs` center, ±`55°` mixer clamp) tailored for high-voltage micro servos
- **Status Indicator:** Onboard LED on `PB9` (`100 ms` blink when `< 3500 mV`, `250 ms` no ELRS link, `500 ms` link OK)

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

## Firmware Architecture (`firmware/`)
Modular bare-metal HAL firmware with a fixed `50 Hz` (`20 ms`) control loop and `5 Hz` (`200 ms`) USB-CDC telemetry. Only project source files, `CMakeLists.txt`, and the CubeMX `.ioc` file are tracked (`Drivers/` and `Middlewares/` can be regenerated from the `.ioc` file in STM32CubeMX/CubeIDE).

| Module | Peripheral / Pins | Function |
| :--- | :--- | :--- |
| `imu.c/.h` | `SPI1` (Mode 3, CS `PA4`) | ICM-42688-P initialization, axis rotation, filtered roll/pitch estimate |
| `servo.c/.h` | `TIM3` CH1/CH2 (`PB4`/`PB5`) | `50 Hz` PWM servo driver (`1500 µs` center) |
| `crsf.c/.h` | `USART1` (`PA9`/`PA10`), `DMA1_CH1` | Circular DMA CRSF parser, CRC-8 (`0xD5`), 16× 11-bit channels (AETR), `CH5 > 1500` arm, `500 ms` failsafe timeout |
| `flight.c/.h` | — | Sinusoidal phase-accumulator flapping mixer with roll/pitch IMU stabilization |
| `main.c` | `ADC1_IN3` (`PA2`), `USB-CDC`, `PB9` | Loop scheduler, battery divider readout/smoothing, telemetry logging, LED status |

## Hardware Bring-Up & Verification
- [x] Current-limited bench power-on & rail monitoring (`3983–3989 mV` idle vs. `3976–3979 mV` flapping on bench PSU; ~`10 mV` sag)
- [x] USB-C enumeration (`COM12`, `115200` baud via `HSI48`) & SWD firmware flashing
- [x] IMU `SPI1` communication (`ICM-42688-P`, Mode 3) & roll/pitch tracking (quantitative noise-floor check pending)
- [x] External ELRS receiver UART (`USART1` CRSF DMA) & dual servo PWM response under load (`ELRS:1`, `ARM` toggles `CH5:191` ↔ `1792`, mixer verified to `-55°` clamp)
- [ ] Visual/short-circuit record & real 1S LiPo voltage-sag test under flapping load
- [ ] Mechanical clearance check at `±55°` and live RF-off failsafe test (`~0.5 s` disarm)

<img src="images/butterfly_assembled.jpg" alt="Assembled RC Butterfly Ornithopter" width="380" />

### Debugging Highlight: `USART1` Noise Errors & `BRR` Sweep
Although the Flywoo EL24E reported an active RF link (solid blue LED), the standard `420000 bps` setting (`BRR = 38`, `421052 bps` at `16 MHz`) produced recurring `ISR:4` (Noise Error) flags and dropped bytes with `bit 7 = 0`. A firmware `BRR` sweep (`34–41`) isolated the valid operating window:

| `BRR` | Effective Baud (`16 MHz`) | `E` (`link_ok`) | `ISR` Error | Result |
| :---: | :---: | :---: | :---: | :--- |
| `34–37` | `432432–470588 bps` | `0` | `0x6` (`FE + NE`) | Corrupted frames |
| `38` | `421052 bps` | `0` | `0x4` (`NE`) | Dropped bytes (`b7 = 0`) |
| `39–41` | `390243–410256 bps` | `1` | `0x0` | Clean CRSF frames |

Setting `USART1` to **`400000 bps` (`BRR = 40`)** centers the UART inside the error-free window. *(Open check: measure single-bit width on `PA10` with an oscilloscope — `2.50 µs` vs. `2.38 µs` — to confirm whether the ~4.8% offset stems from receiver baud rate or `HSI16` clock drift.)*

Other resolved bring-up catches:
- **CubeMX pinout:** `USART1_TX` defaulted to `PC4`; reassigned to `PA9` with internal pull-up enabled on `PA10`.
- **Apparent servo asymmetry:** Traced to active IMU stabilization reacting to board tilt from USB/power cables; confirmed symmetrical flapping after temporarily setting stabilization gains to `0.0f`.

## Early Flight Test Notes & Next Steps
- **Powered hand test:** Felt bouncy with little net upward lift — likely due to the symmetric sine stroke, wing flex/stiffness, and servo speed limits near `6 Hz` at `50 Hz` PWM.
- **Unpowered glide test (`T = 0`):** Exhibited a tail slide after a forward toss, indicating an aft center of gravity (CG) and/or excessive tail-up trim.

<img src="images/butterfly_flap_demo.gif" alt="RC Butterfly Flapping Test" width="320" />

**Roadmap:**
- [ ] Move CG forward to ~25–30% behind the leading edge and verify a stable unpowered forward glide
- [ ] Repeat powered throws (`25–40%` throttle) and evaluate reducing max flapping frequency (e.g., `4 Hz`)
- [ ] Implement an asymmetric flapping profile in `flight.c` (faster downstroke, slower upstroke)
- [ ] Measure `PA10` bit timing on an oscilloscope and add optional CRSF `VBAT` telemetry & servo trim
