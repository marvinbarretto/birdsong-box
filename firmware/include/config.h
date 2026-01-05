#ifndef CONFIG_H
#define CONFIG_H

// ===========================================
// Pin Definitions
// ===========================================

// DFPlayer Mini (Serial2)
#define DFPLAYER_RX_PIN 16  // ESP32 TX2 -> DFPlayer RX (use 1K resistor)
#define DFPLAYER_TX_PIN 17  // ESP32 RX2 <- DFPlayer TX

// PIR Motion Sensor
#define PIR_PIN 33          // HC-SR501 OUT signal (also wake-up capable)

// Optional: Status LED (built-in on most ESP32 dev boards)
#define LED_PIN 2

// ===========================================
// Audio Settings
// ===========================================

#define VOLUME 25           // 0-30, start conservative for small bathroom
#define NUM_TRACKS 10       // Number of MP3 files on SD card (001.mp3 to 010.mp3)

// ===========================================
// Timing Settings
// ===========================================

#define DEBOUNCE_MS 3000    // Ignore re-triggers for 3 seconds after motion
#define PLAY_TIMEOUT_MS 300000  // Max play time before sleep (5 mins safety)

// ===========================================
// Power Settings
// ===========================================

#define SLEEP_AFTER_PLAY true   // Go to deep sleep after track finishes
#define WAKE_PIN_MODE ESP_EXT0_WAKEUP_MODE  // ext0 = single GPIO wake

#endif // CONFIG_H
