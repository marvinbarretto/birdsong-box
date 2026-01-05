# Wiring Diagram

## Overview

```
┌─────────────────┐      ┌─────────────────┐
│   ESP32 DevKit  │      │  DFPlayer Mini  │
│                 │      │                 │
│  GPIO16 (TX2) ──┼──────┼─► RX            │
│  GPIO17 (RX2) ◄─┼──────┼── TX            │
│           3.3V ─┼──────┼─► VCC           │
│            GND ─┼──────┼─► GND           │
│                 │      │                 │
│                 │      │  SPK_1 ─────────┼──► Speaker +
│                 │      │  SPK_2 ─────────┼──► Speaker -
└────────┬────────┘      └─────────────────┘
         │
         │ GPIO33
         │
┌────────▼────────┐
│   HC-SR501 PIR  │
│                 │
│  OUT ───────────┼──► GPIO33
│  VCC ───────────┼──► 5V (from TP4056 OUT+)
│  GND ───────────┼──► GND
└─────────────────┘
```

## Power Circuit

```
┌─────────────────┐      ┌─────────────────┐      ┌─────────────────┐
│  USB Cable      │      │  TP4056 Module  │      │  18650 Battery  │
│                 │      │                 │      │    Holder       │
│  USB ───────────┼─────►│ USB IN          │      │                 │
│                 │      │                 │      │                 │
│                 │      │  B+ ────────────┼──────┼─► + (red)       │
│                 │      │  B- ────────────┼──────┼─► - (black)     │
│                 │      │                 │      │                 │
│                 │      │  OUT+ ──────────┼──┬───┼─► Switch ──► ESP32 VIN
│                 │      │  OUT- ──────────┼──┼───┼─► ESP32 GND
└─────────────────┘      └─────────────────┘  │   └─────────────────┘
                                              │
                                              └──► PIR VCC
```

## Pin Reference

| ESP32 Pin | Connected To | Notes |
|-----------|--------------|-------|
| GPIO16 | DFPlayer RX | Add 1K resistor in series (recommended) |
| GPIO17 | DFPlayer TX | Direct connection |
| GPIO33 | PIR OUT | Interrupt-capable for wake |
| 3.3V | DFPlayer VCC | Power for MP3 module |
| VIN | TP4056 OUT+ | Via power switch |
| GND | Common ground | All components share ground |

## DFPlayer Mini Pinout

```
        ┌─────────────┐
    VCC │ 1        16 │ BUSY
     RX │ 2        15 │ USB-
     TX │ 3        14 │ USB+
  DAC_R │ 4        13 │ ADKEY2
  DAC_L │ 5        12 │ ADKEY1
  SPK_1 │ 6        11 │ IO2
    GND │ 7        10 │ GND
  SPK_2 │ 8         9 │ IO1
        └─────────────┘
```

## HC-SR501 PIR Pinout

```
        ┌─────────────────┐
        │  ◯  Fresnel    │
        │     Lens       │
        ├─────────────────┤
        │ [POT] [POT]    │  ← Sensitivity & Time adjust
        │                │
        │  VCC OUT GND   │  ← 3 pins
        └──┬───┬───┬─────┘
           │   │   │
          5V  Sig GND
```

## Notes

1. **1K Resistor on DFPlayer RX**: The ESP32 outputs 3.3V logic, DFPlayer expects 3.3V but some clones are sensitive. A 1K resistor protects both.

2. **PIR Power**: The HC-SR501 needs 5V-20V. Use the TP4056 OUT+ (battery voltage, ~3.7-4.2V) or VIN. It will work at 3.3V but may be less sensitive.

3. **Common Ground**: All GND connections must be tied together.

4. **Power Switch**: Place in series with OUT+ from TP4056 to ESP32 VIN. This cuts all power when off.
