/**
 * Birdsong Box - pin and setting definitions
 *
 * Board: Waveshare ESP32-S3-ePaper-1.54 V2.
 * Pins checked against Waveshare's own demo (user_config.h, board_cfg.h in
 * 08_Audio_Test) and the V2 schematic. Codec pins (I2S, I2C) live in the
 * vendored driver's board table: lib/waveshare_codec/src/codec_board/board_cfg.h.
 */

#ifndef CONFIG_H
#define CONFIG_H

// ===========================================
// POWER SWITCHES ON THE BOARD
// ===========================================

// Battery latch. HIGH keeps the battery connected when running off the LiPo.
// Drive it HIGH first thing, or the board switches itself off on battery.
#define PIN_BATTERY_HOLD      17

// Audio power (ES8311 codec + NS4150B amp). Active LOW: LOW = on.
#define PIN_AUDIO_POWER       42

// E-paper power. Active LOW: LOW = on.
#define PIN_EPAPER_POWER      6

// ===========================================
// BUTTONS AND SENSING
// ===========================================

#define PIN_BOOT_BUTTON       0   // also a deep-sleep wake source
#define PIN_POWER_BUTTON      18
#define PIN_BATTERY_ADC       4   // battery voltage through a divider

// PIR motion sensor (AM312) OUT pin, wired to the 2x6 header.
// Must be an RTC GPIO (0-21) to wake from deep sleep. The header offers GP1, GP2 and GP3 (back label, 9 Dec),
// but GP3 also drives the on-board LED, so the PIR goes on GP2. Wire: PIR VCC -> 3V3, GND -> GND, OUT -> GP2.
#define PIN_PIR               2

// ===========================================
// AUDIO
// ===========================================

#define AUDIO_VOLUME          100    // 0-100
#define SAMPLE_RATE           24000  // audio/prepare_clips.py writes every clip at this rate

// How a visit sounds: one bird loops until nobody has moved for QUIET_SECONDS, then fades away
#ifndef QUIET_SECONDS                // a test build can shorten it: PLATFORMIO_BUILD_FLAGS=-DQUIET_SECONDS=10
#define QUIET_SECONDS         30     // 2 minutes would mostly sing to an empty room, at the cost of the battery
#endif
#define MAX_VISIT_SECONDS     900    // stop anyway after this, in case the sensor sticks on...
#define REST_SECONDS          600    // ...and then ignore the sensor for this long
#define POWER_UP_SECONDS      10     // awake after power-up: the sensor settles, and new firmware can be uploaded
#define FADE_IN_MS            500
#define FADE_OUT_MS           4000
#define SKIP_FADE_MS          300    // when BOOT is pressed for the next bird

#endif // CONFIG_H
