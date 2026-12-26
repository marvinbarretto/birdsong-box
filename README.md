# Birdsong Box

A battery-powered, motion-activated birdsong player. Walk into the room, hear birds.

## Hardware

Chosen 22 Nov 2026, no soldering (full research: `docs/hardware-options.md`):

- Waveshare ESP32-S3-ePaper-1.54 V2: ESP32-S3, 8MB flash, 8MB PSRAM, ES8311 codec, amp and speaker, 1.54" e-paper,
  LiPo charger on board
- AM312 PIR motion sensor on the header (GP2)
- 2000mAh LiPo with a 1.25mm JST plug

Why it exists and how we'd know it works: `docs/vision.md`. Owned by Jimbo (project `birdsong-box`).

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

### 3. Audio

Clips from [xeno-canto.org](https://xeno-canto.org) (UK garden birds, ideally the species from mum's Merlin app), stored
in the board's 8MB flash (roughly 10 minutes of audio); the TF card slot is the fallback. `audio/prepare_clips.py`
makes them from `audio/clips.csv`; `pio run -t uploadfs` puts them on the board.

## Development Phases

- [x] Phase 1: First sound from the built-in speaker (heard 9 Dec 2026)
- [x] Phase 2: Play a real birdsong clip from flash (heard 19 Dec 2026)
- [x] Phase 3: PIR wake from deep sleep (21 Dec 2026)
- [ ] Phase 4: Battery power and battery reading
- [ ] Phase 5: OTA updates, then a nightly WiFi sync (battery report)
- [ ] Phase 6: E-paper (bird name), enclosure

## Pins

`firmware/include/config.h`; the codec's I2S/I2C pins are in `firmware/lib/waveshare_codec/src/codec_board/board_cfg.h`.
The sensor's three wires and the battery socket: `docs/wiring-diagram.md`.

## Charging

USB-C into the board, which charges the LiPo. The battery latch costs ~2.5mA in sleep, so a charge is estimated at about
3 weeks. That is untested; the least it must last is a week.

## License

Personal project. Bird recordings from xeno-canto are CC-licensed - check individual tracks.
