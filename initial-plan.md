# Birdsong Box - Project Plan

A battery-powered motion-activated birdsong player as a gift for mum's downstairs toilet.

---

## Shopping List (UK Sources)

### Core Components

| Component | Source | Price | Link |
|-----------|--------|-------|------|
| ESP32 DevKit | The Pi Hut | ~£8-10 | [Espressif ESP32 Dev Board](https://thepihut.com/products/espressif-esp32-development-board-developer-edition) |
| DFPlayer Mini MP3 | Amazon UK | ~£7.49 (3-pack) | [AZDelivery DFPlayer 3-pack](https://www.amazon.co.uk/AZDelivery-DFPlayer-Module-Arduino-including/dp/B07Z5D7T63) |
| HC-SR501 PIR Sensor | Bitsbox | £1.82 | [Bitsbox PIR](https://www.bitsboxuk.com/index.php?main_page=product_info&products_id=2782) |
| 3W 4Ω Speaker | Amazon UK | ~£6.99 | [CQRobot Speaker](https://www.amazon.co.uk/CQRobot-Speaker-Interface-Electronic-Projects-3-Watt-4-Ohm-2-54mm-Dupont-Interface/dp/B0822XCPT8) |
| TP4056 USB-C Charger | Amazon UK | ~£5 (5-pack) | [TP4056 Charger Modules](https://www.amazon.co.uk/TP4056-Lithium-Charging-Protection-Function/dp/B07BSVS842) |
| 18650 Battery | Amazon UK | ~£8-12 | Search "18650 battery protected" |
| 18650 Battery Holder | eBay UK | ~£2 | [eBay Listing](https://www.ebay.co.uk/itm/185632996739) |
| MicroSD Card 8GB | Amazon UK | ~£5 | Any brand |

### Misc Components

| Component | Source | Price | Notes |
|-----------|--------|-------|-------|
| Dupont jumper wires | Amazon/Pi Hut | ~£3 | Female-to-female pack |
| Mini breadboard | Amazon/Pi Hut | ~£2 | For prototyping |
| Toggle switch | Amazon | ~£2 | On/off power |
| 1K resistor (optional) | Any | ~£1 | For DFPlayer serial line |

### Totals

- **Essential components:** ~£45-55
- **With shipping/extras:** ~£55-65
- **3D printing filament:** ~£5

---

## Audio Sources

Download UK garden bird songs from:
- [Xeno-canto](https://xeno-canto.org) - Creative Commons licensed
- [Internet Archive UK Birdsong Collection](https://archive.org/details/xenocanto-londonwav-20120109) - Pre-curated UK species
- [BBC Sound Effects](https://sound-effects.bbcrewind.co.uk/) - Search "bird"

**Target:** 10-15 tracks, 4-5 minutes each = ~1 hour total variety

---

## Project Structure

**Location:** `~/development/birdsong-box`

```
birdsong-box/
├── .claude/
│   ├── settings.json          # Claude Code agent configs
│   └── CLAUDE.md              # Project-specific instructions
├── firmware/
│   ├── platformio.ini         # PlatformIO config
│   ├── src/
│   │   └── main.cpp           # Main firmware code
│   └── include/
│       └── config.h           # Pin definitions, settings
├── enclosure/
│   ├── birdsong-box.scad      # OpenSCAD source
│   └── stl/                   # Export STLs for printing
├── audio/
│   ├── raw/                   # Original downloads
│   └── processed/             # Renamed MP3s for SD card
├── docs/
│   ├── wiring-diagram.md      # Connection guide
│   └── setup-guide.md         # Instructions for mum
└── README.md
```

---

## Claude Code Configuration

### Project CLAUDE.md

Create `birdsong-box/.claude/CLAUDE.md`:

```markdown
# Birdsong Box Project

## Context
Battery-powered motion-activated birdsong player.
Hardware: ESP32, HC-SR501 PIR, DFPlayer Mini, 18650 battery.
Target user: Non-technical (gift for mum).

## Tech Stack
- PlatformIO with Arduino framework
- ESP32 DevKit V1
- C++ (Arduino style)

## Code Style
- Keep it simple - this is ~150 lines of code max
- Comment pin assignments and magic numbers
- Prefer readability over cleverness
- Use meaningful variable names

## Hardware Constraints
- Battery powered - prioritise deep sleep
- PIR wakes from deep sleep via interrupt
- DFPlayer uses Software Serial (pins 16, 17)
- Audio plays for duration of track, then sleeps

## Key Libraries
- DFRobotDFPlayerMini (for audio)
- ESP32 deep sleep APIs (built-in)
```

### Custom Agents

Create these in `.claude/settings.json`:

```json
{
  "agents": {
    "embedded-expert": {
      "description": "ESP32/Arduino firmware development",
      "prompt": "You are an embedded systems expert specializing in ESP32 and Arduino/PlatformIO development. You help with firmware code, deep sleep implementation, serial communication debugging, and power optimization. Context: Building a battery-powered motion-triggered audio player using ESP32, HC-SR501 PIR sensor, and DFPlayer Mini MP3 module. Keep code simple and well-commented for a developer new to embedded systems."
    },
    "hardware-advisor": {
      "description": "Electronics wiring and component help",
      "prompt": "You are a hobbyist electronics advisor helping a software developer new to hardware. Explain wiring connections, component selection, voltage/current concepts, and common debugging steps. Be practical and visual - describe what to connect where. The project uses: ESP32 DevKit, HC-SR501 PIR sensor, DFPlayer Mini, TP4056 charger, 18650 battery, 3W speaker."
    },
    "enclosure-designer": {
      "description": "3D printable enclosure design",
      "prompt": "You help design simple 3D-printable enclosures using OpenSCAD. Priorities: functional over aesthetic (user's mum will decorate), easy to print without supports, accessible internals for debugging, proper ventilation, speaker grille, and sensor window. The enclosure needs to fit: ESP32 dev board, small breadboard or perfboard, 18650 battery holder, and have openings for PIR sensor dome, speaker, USB charging port, and power switch."
    }
  }
}
```

---

## Development Phases

### Phase 1: Environment Setup
- [ ] Install VS Code + PlatformIO extension
- [ ] Create new PlatformIO project (ESP32 Dev Module)
- [ ] Flash "blink" example to verify toolchain works
- [ ] Order components (do this first - shipping takes time)

### Phase 2: Component Testing (Breadboard)
- [ ] Test DFPlayer Mini standalone (play a sound)
- [ ] Test PIR sensor (serial print on motion)
- [ ] Combine: motion triggers audio playback
- [ ] Add random track selection

### Phase 3: Power Management
- [ ] Implement ESP32 deep sleep
- [ ] Configure PIR as wake source (ext0 interrupt)
- [ ] Test sleep → wake → play → sleep cycle
- [ ] Wire up battery + TP4056 charger
- [ ] Test charging and runtime

### Phase 4: Audio Preparation
- [ ] Download bird songs from xeno-canto
- [ ] Trim/normalize audio (Audacity)
- [ ] Convert to MP3, rename as 001.mp3, 002.mp3, etc.
- [ ] Copy to SD card root

### Phase 5: Enclosure
- [ ] Design in OpenSCAD (or simple project box)
- [ ] Print and test fit
- [ ] Assemble final unit

### Phase 6: Polish & Gifting
- [ ] Write simple "how to use" card for mum
- [ ] Test in actual bathroom environment
- [ ] Full charge before gifting

---

## Wiring Summary

```
ESP32 DevKit          DFPlayer Mini
─────────────         ─────────────
GPIO16 (TX2) ───────► RX (via 1K resistor)
GPIO17 (RX2) ◄─────── TX
3.3V ────────────────► VCC
GND ─────────────────► GND
                       SPK_1 ───► Speaker +
                       SPK_2 ───► Speaker -

ESP32 DevKit          HC-SR501 PIR
─────────────         ────────────
GPIO33 ◄───────────── OUT (signal)
                       VCC ──► 3.3V or 5V (from battery)
                       GND ──► GND

TP4056 Charger        18650 Holder
──────────────        ────────────
B+ ◄─────────────────► + (red)
B- ◄─────────────────► - (black)
OUT+ ────────────────► ESP32 VIN
OUT- ────────────────► ESP32 GND

Power Switch: In series with OUT+ line
```

---

## Quick Reference Commands

```bash
# Build firmware
pio run

# Upload to ESP32
pio run --target upload

# Monitor serial output
pio device monitor --baud 115200

# Clean build
pio run --target clean
```

---

## Estimated Effort

| Phase | Time (for beginner) |
|-------|---------------------|
| Setup + first blink | 2-3 hours |
| DFPlayer working | 2-4 hours |
| PIR integration | 1-2 hours |
| Deep sleep + power | 3-4 hours |
| Audio prep | 1-2 hours |
| Enclosure | 2-4 hours |
| **Total** | **~2 weekends** |

The fiddliest part will be DFPlayer serial communication - if it doesn't work immediately, don't panic, it's a known quirk.

---

## Next Steps

1. Order components today (shipping = learning time)
2. Install PlatformIO while waiting
3. When parts arrive, start with blink test
4. Work through phases sequentially
