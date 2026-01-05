/**
 * Birdsong Box - Motion-activated audio player
 *
 * Hardware:
 * - ESP32 DevKit
 * - HC-SR501 PIR sensor
 * - DFPlayer Mini MP3 module
 * - 18650 battery + TP4056 charger
 *
 * Behaviour:
 * 1. Sleep (ultra low power)
 * 2. PIR detects motion -> wake up
 * 3. Play random birdsong track
 * 4. Return to sleep
 */

#include <Arduino.h>
#include "config.h"

// ===========================================
// PHASE 1: Blink Test
// ===========================================
// Start here to verify your ESP32 and toolchain work.
// Once this works, move on to Phase 2.

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("=================================");
    Serial.println("  Birdsong Box - Blink Test");
    Serial.println("=================================");
    Serial.println();

    pinMode(LED_PIN, OUTPUT);

    Serial.println("If you see the LED blinking, your setup works!");
    Serial.println("Next step: Test the DFPlayer Mini");
}

void loop() {
    digitalWrite(LED_PIN, HIGH);
    Serial.println("LED ON");
    delay(500);

    digitalWrite(LED_PIN, LOW);
    Serial.println("LED OFF");
    delay(500);
}

// ===========================================
// PHASE 2: DFPlayer Test (uncomment when ready)
// ===========================================
/*
#include <DFRobotDFPlayerMini.h>

HardwareSerial dfSerial(2);  // Use UART2
DFRobotDFPlayerMini dfPlayer;

void setup() {
    Serial.begin(115200);
    dfSerial.begin(9600, SERIAL_8N1, DFPLAYER_TX_PIN, DFPLAYER_RX_PIN);

    Serial.println("Initializing DFPlayer...");

    if (!dfPlayer.begin(dfSerial)) {
        Serial.println("DFPlayer init failed! Check wiring.");
        while(true);
    }

    Serial.println("DFPlayer ready!");
    dfPlayer.volume(VOLUME);
    dfPlayer.play(1);  // Play 001.mp3
    Serial.println("Playing track 1...");
}

void loop() {
    // Nothing to do - just plays once
    delay(1000);
}
*/

// ===========================================
// PHASE 3: Full Implementation (uncomment when ready)
// ===========================================
/*
#include <DFRobotDFPlayerMini.h>

HardwareSerial dfSerial(2);
DFRobotDFPlayerMini dfPlayer;

void goToSleep() {
    Serial.println("Going to deep sleep...");
    delay(100);

    // Configure PIR pin as wake source
    esp_sleep_enable_ext0_wakeup((gpio_num_t)PIR_PIN, HIGH);

    esp_deep_sleep_start();
}

void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println();
    Serial.println("Birdsong Box woke up!");

    // Check wake reason
    esp_sleep_wakeup_cause_t wakeReason = esp_sleep_get_wakeup_cause();
    if (wakeReason == ESP_SLEEP_WAKEUP_EXT0) {
        Serial.println("Woken by PIR motion sensor");
    } else {
        Serial.println("First boot or reset");
    }

    // Initialize DFPlayer
    dfSerial.begin(9600, SERIAL_8N1, DFPLAYER_TX_PIN, DFPLAYER_RX_PIN);
    delay(500);

    if (!dfPlayer.begin(dfSerial)) {
        Serial.println("DFPlayer init failed!");
        goToSleep();  // Sleep and try again on next motion
    }

    dfPlayer.volume(VOLUME);

    // Pick random track
    int track = random(1, NUM_TRACKS + 1);
    Serial.printf("Playing track %d\n", track);
    dfPlayer.play(track);

    // Wait for track to finish (poll DFPlayer status)
    delay(2000);  // Give it time to start

    unsigned long startTime = millis();
    while (dfPlayer.readState() != -1) {  // -1 = not playing
        if (millis() - startTime > PLAY_TIMEOUT_MS) {
            Serial.println("Play timeout, stopping");
            dfPlayer.stop();
            break;
        }
        delay(500);
    }

    Serial.println("Track finished");
    delay(DEBOUNCE_MS);  // Wait before allowing re-trigger

    goToSleep();
}

void loop() {
    // Never reached - we sleep after setup()
}
*/
