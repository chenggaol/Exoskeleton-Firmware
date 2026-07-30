# Exoskeleton Firmware

Firmware for an EMG-controlled powered exoskeleton joint: surface EMG signals from an
agonist/antagonist muscle pair are turned into a real-time torque command, and a
field-oriented control (FOC) loop drives a BLDC actuator to track it. Runs on a custom
PCB pairing an STM32G431 motor-control MCU with a TI DRV8323 three-phase gate driver
and an ESP32 for wireless intent/enable signaling.

## System overview

```
 EMG electrodes (bicep / tricep)
        |  analog
        v
 [ EMGControl ]  --- envelope, deadband, agonist-antagonist net, slew limit ---> Iq target
        |
        v
 [ MotorControl / SimpleFOC ]  <---- rotor angle ---- AS5600 encoder (I2C)
        |          <---- phase currents ---- inline shunts + DRV8323 CSA (ADC)
        | SPI (config, fault status)
        v
 [ DRV8323 gate driver ] --- 6x PWM ---> 3-phase MOSFET bridge --- U/V/W ---> BLDC motor

 ESP32  <--- UART (framed intent/enable byte) --->  STM32  [ ESPComms ]
```

The STM32 owns the real-time control loop; the ESP32 is a companion processor for
wireless communication and is not in the current-control critical path.

## Hardware

- **MCU:** STM32G431CB (Arduino framework via PlatformIO)
- **Gate driver:** TI DRV8323, configured and fault-monitored over SPI
- **Power stage:** 6 MOSFETs forming three half-bridges, driven 6-PWM (independent high/low side control)
- **Current sense:** inline phase shunts, amplified by the DRV8323's on-chip CSA, read on 3 ADC channels
- **Position sensor:** AS5600 magnetic encoder over I2C
- **EMG input:** 2 analog channels (agonist/antagonist muscle pair)
- **Wireless link:** ESP32 companion module over UART
- **Wireless/comms:** UART-framed intent + enable byte protocol (see `ESPComms`)

## Firmware layout

| Path | Responsibility |
|---|---|
| `src/main.cpp` | Entry point — wires init order and the main control loop |
| `lib/Config` | Single source of truth for pin assignments and tunable constants |
| `lib/MotorControl` | SimpleFOC integration: driver/encoder/current-sense bring-up, FOC control mode, current-loop tuning |
| `lib/DRV8323` | Hand-written SPI driver for the gate driver IC (register read/write, CSA gain config, fault status/clear) |
| `lib/EMGControl` | EMG signal pipeline: baseline calibration, rectification, envelope filtering, deadband, agonist-antagonist mixing, slew-limited torque target |
| `lib/ESPComms` | Framed UART protocol for receiving intent/enable state from the ESP32 |
| `src/test.cpp` | Scratch space for hardware bring-up / diagnostic tests |

## Control pipeline

1. **EMG → torque target** — each channel is baseline-subtracted, rectified, and
   low-pass filtered into an activation envelope; envelopes below a noise deadband are
   zeroed. The net of agonist minus antagonist is scaled to a target quadrature current
   (`Iq`) and slew-rate limited so signal artifacts can't cause instant torque jumps.
2. **FOC current loop** — SimpleFOC transforms measured phase currents and rotor angle
   into the `Id`/`Iq` frame, runs a PI loop that holds `Id ≈ 0` and drives `Iq` to the
   EMG-derived target, then re-synthesizes the result into six PWM gate signals via
   space-vector modulation.
3. **Gate driver** — the DRV8323 is configured once at startup over SPI (6x PWM mode,
   CSA gain) and can be polled for fault status.

See `lib/EMGControl/EMGControl.h` and `lib/MotorControl/MotorControl.cpp` for the exact
parameters (pole pairs, shunt resistance, current limits, filter time constants).

## Building and flashing

This is a [PlatformIO](https://platformio.org/) project.

```
pio run                 # build
pio run -t upload       # flash over ST-Link
pio device monitor       # serial monitor (115200 baud)
```

Environment: `genericSTM32G431CB`, `framework = arduino`, `upload_protocol = stlink`.
External dependency: [`askuric/Simple FOC`](https://github.com/simplefoc/Arduino-FOC) (pinned in `platformio.ini`).

## Pin map (`lib/Config/Config.h`)

| Signal | Pin | Purpose |
|---|---|---|
| `TIM_CH1` / `TIM1_CH2` / `TIM1_CH3` | PA8 / PA9 / PA10 | High-side gate PWM (phase A/B/C) |
| `TIM_CH1N` / `TIM1_CH2N` / `TIM1_CH3N` | PB13 / PB14 / PB15 | Low-side gate PWM (phase A/B/C) |
| `ADC2_IN13/3/4` | PA5 / PA6 / PA7 | Phase current sense (DRV8323 CSA outputs) |
| `DRV_EN` | PB2 | DRV8323 driver enable |
| `CAL_DRV` | PB1 | DRV8323 current-sense offset calibration |
| `SPI1_MOSI/MISO/SCK`, `DRV8323_CS` | PB5 / PB4 / PB3 / PB6 | SPI to DRV8323 |
| `I2C1_SDA/SCL` | PB7 / PA15 | AS5600 encoder |
| `nFAULT` | PC13 | DRV8323 fault flag |
| `TX` / `RX` | PA2 / PA3 | UART to ESP32 |
| `ADC1_IN1/IN2` | PA0 / PA1 | EMG channels (agonist / antagonist) |
| `SWCLK` / `SWDIO` | PA14 / PA13 | SWD programming/debug |
| `ADC_PWR` | PB12 | Battery voltage monitor |

## Known limitations / open items

- `nFAULT` is defined but not currently read anywhere in firmware — DRV8323 faults are
  not yet detected or acted on at runtime.
- FOC current-loop PI gains and `EMG_MAX_VOLTAGE` are placeholder values that need
  tuning against the actual motor and electrode setup (flagged inline in `Config.h` /
  `MotorControl.cpp`).
- The EMG → torque mapping is a straight agonist-antagonist difference; it doesn't yet
  model co-contraction/joint stiffness or per-muscle strength asymmetry (see TODOs in
  `lib/EMGControl/EMGControl.h`).
- `src/improvements.txt` tracks a more detailed hardware bring-up audit (schematic vs.
  firmware cross-checks) worth reviewing before first power-on.
