# Birdsong Box Project

## Context
Battery-powered motion-activated birdsong player, a gift for mum's downstairs loo, needed in January 2027, day not set yet
(no socket, has WiFi). Target user: non-technical. Full hardware research and decisions:
`docs/hardware-options.md`.

Hardware (chosen 22 Nov 2026, no soldering):
- Waveshare ESP32-S3-ePaper-1.54 **V2**: ESP32-S3, 8MB flash, 8MB octal PSRAM, ES8311 codec,
  NS4150B amp, speaker, 1.54" e-paper, LiPo charger on board.
- AM312 PIR on the 2x6 header via jumper wires.
- 2000mAh LiPo with a 1.25mm JST plug (check +/- against the board's marks before plugging in).

## Tech Stack
- PlatformIO, Arduino core 3.x via pioarduino (pinned in `firmware/platformio.ini`)
- C++ (Arduino style). Codec driver vendored from Waveshare's demo in `firmware/lib/waveshare_codec`.

## Code Style
- Keep it simple
- Comment pin assignments and magic numbers
- Prefer readability over cleverness
- Use meaningful variable names

## Hardware Constraints
- Battery powered - prioritise deep sleep.
- GPIO17 HIGH holds the battery latch; set it first, and hold it through deep sleep
  (`rtc_gpio_hold_en`). The latch costs ~2.5mA in sleep, so about 3 weeks a charge (an untested
  estimate; the least it must last is a week).
- GPIO42 LOW powers the audio chips; GPIO6 LOW powers the e-paper (both active low).
- PIR must be on an RTC GPIO (0-21) to wake from deep sleep.
- WiFi only for a short nightly sync with a hard timeout; ignore PIR wakes around it.

## Pin Assignments
See `firmware/include/config.h`. Codec I2S/I2C pins: `firmware/lib/waveshare_codec/src/codec_board/board_cfg.h`.

## Development Phases
1. First sound: beep from the built-in speaker (`firmware/src/main.cpp`): done, heard on the board 9 Dec
2. Play a real birdsong clip from flash: done, heard on the board 19 Dec. Ten birds, each a seamless loop made by
   `audio/prepare_clips.py`, at full volume
3. PIR wake from deep sleep: done, seen on the board 21 Dec. One bird per visit, until 30 s after the last movement
4. Battery power + battery reading
5. OTA updates, then nightly WiFi sync (battery report)
6. E-paper (bird name), enclosure

## Audio Files
- Source: xeno-canto.org (UK garden birds), ideally the species from mum's Merlin app.
- 8MB flash holds roughly 10 minutes of audio; the TF card slot is the fallback.
