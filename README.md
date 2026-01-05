# Birdsong Box

A battery-powered, motion-activated birdsong player. Walk into the room, hear birds.

## Hardware

- ESP32 DevKit
- HC-SR501 PIR motion sensor
- DFPlayer Mini MP3 module
- 3W 4Ω speaker
- 18650 Li-ion battery
- TP4056 USB charger module

## Quick Start

### 1. Install PlatformIO

```bash
# Install VS Code, then add PlatformIO extension
# Or use CLI: pip install platformio
```

### 2. Build & Upload

```bash
cd firmware
pio run                      # Build
pio run --target upload      # Flash to ESP32
pio device monitor           # View serial output
```

### 3. Prepare Audio

1. Download bird songs from [xeno-canto.org](https://xeno-canto.org)
2. Convert to MP3 (128kbps is fine)
3. Rename as `001.mp3`, `002.mp3`, etc.
4. Copy to SD card root directory
5. Insert SD card into DFPlayer Mini

## Development Phases

- [x] Phase 1: Blink test
- [ ] Phase 2: DFPlayer audio test
- [ ] Phase 3: PIR motion detection
- [ ] Phase 4: Deep sleep + wake
- [ ] Phase 5: Battery power
- [ ] Phase 6: Enclosure

## Wiring

See [docs/wiring-diagram.md](docs/wiring-diagram.md) for full pinout.

## Project Structure

```
birdsong-box/
├── firmware/          # PlatformIO project
│   ├── src/main.cpp   # Main code
│   └── include/       # Config header
├── enclosure/         # 3D print files
├── audio/             # Bird song MP3s
└── docs/              # Wiring, setup guides
```

## Charging

Plug any USB cable into the TP4056 module. Red LED = charging, Blue = full.
Battery lasts ~1-2 weeks between charges depending on bathroom traffic.

## License

Personal project. Bird recordings from xeno-canto are CC-licensed - check individual tracks.
