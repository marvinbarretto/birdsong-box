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
- DFPlayer uses Serial2 (pins 16, 17)
- Audio plays for duration of track, then sleeps

## Key Libraries
- DFRobotDFPlayerMini (for audio)
- ESP32 deep sleep APIs (built-in)

## Pin Assignments
See `firmware/include/config.h` for all pin definitions.

## Development Phases
1. Blink test (verify toolchain)
2. DFPlayer standalone test
3. PIR integration
4. Deep sleep + wake
5. Battery power
6. Enclosure

## Audio Files
- Place MP3s in SD card root as 001.mp3, 002.mp3, etc.
- Target: 10-15 tracks, 4-5 mins each
- Source: xeno-canto.org (UK garden birds)
