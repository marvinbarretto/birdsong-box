/**
 * Birdsong Box - first sound test
 *
 * Board: Waveshare ESP32-S3-ePaper-1.54 V2 (speaker, codec and amp built in).
 *
 * What this does: powers the audio chips, starts the ES8311 codec with
 * Waveshare's own driver, then plays a short beep every 3 seconds and prints
 * the battery reading over USB serial.
 *
 * Pass: you hear a beep and see "beep" lines in the serial monitor.
 * Next phase: play a real birdsong clip, then PIR wake, then deep sleep.
 */

#include <Arduino.h>
#include <math.h>
#include "config.h"

extern "C" {
#include "codec_board.h"
#include "codec_init.h"
#include "esp_codec_dev.h"
}

static esp_codec_dev_handle_t speaker = NULL;

// Stereo 16-bit samples for one chunk of tone
static int16_t toneBuffer[256 * 2];

static bool startAudio() {
    pinMode(PIN_AUDIO_POWER, OUTPUT);
    digitalWrite(PIN_AUDIO_POWER, LOW);  // active low: audio chips on
    delay(50);                           // let the codec power up

    set_codec_board_type("S3_ePaper_1_54");  // pins come from board_cfg.h
    codec_init_cfg_t cfg = {};
    cfg.in_mode = CODEC_I2S_MODE_STD;
    cfg.out_mode = CODEC_I2S_MODE_STD;
    cfg.in_use_tdm = false;
    cfg.reuse_dev = false;
    if (init_codec(&cfg) != 0) {
        Serial.println("Codec init failed");
        return false;
    }

    speaker = get_playback_handle();
    if (speaker == NULL) {
        Serial.println("No playback handle");
        return false;
    }
    esp_codec_dev_set_out_vol(speaker, AUDIO_VOLUME);

    esp_codec_dev_sample_info_t format = {};
    format.sample_rate = SAMPLE_RATE;
    format.channel = 2;
    format.bits_per_sample = 16;
    if (esp_codec_dev_open(speaker, &format) != ESP_CODEC_DEV_OK) {
        Serial.println("Could not open speaker");
        return false;
    }
    return true;
}

static void playTone(int frequencyHz, int durationMs) {
    const int frames = 256;
    const int totalFrames = SAMPLE_RATE * durationMs / 1000;
    const float step = 2.0f * PI * frequencyHz / SAMPLE_RATE;
    float phase = 0;

    for (int done = 0; done < totalFrames; done += frames) {
        for (int i = 0; i < frames; i++) {
            int16_t sample = (int16_t)(sinf(phase) * 12000);  // ~37% of full scale
            toneBuffer[i * 2] = sample;      // left
            toneBuffer[i * 2 + 1] = sample;  // right
            phase += step;
            if (phase > 2.0f * PI) phase -= 2.0f * PI;
        }
        esp_codec_dev_write(speaker, toneBuffer, sizeof(toneBuffer));
    }
}

void setup() {
    pinMode(PIN_BATTERY_HOLD, OUTPUT);
    digitalWrite(PIN_BATTERY_HOLD, HIGH);  // stay on when running from the LiPo

    Serial.begin(115200);
    delay(1500);  // give the USB serial time to connect
    Serial.println();
    Serial.println("Birdsong Box - first sound test");
    Serial.printf("PSRAM: %u bytes\n", (unsigned)ESP.getPsramSize());

    if (!startAudio()) {
        Serial.println("Audio did not start. Check the speaker plug.");
    }
}

void loop() {
    if (speaker != NULL) {
        playTone(TEST_TONE_HZ, TEST_TONE_MS);
    }
    // Raw ADC reading in millivolts at the pin; the divider ratio is checked later
    Serial.printf("beep - battery pin: %u mV\n", (unsigned)analogReadMilliVolts(PIN_BATTERY_ADC));
    delay(3000);
}
