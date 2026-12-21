/**
 * Birdsong Box - phase 3: walk in and a bird sings
 *
 * Board: Waveshare ESP32-S3-ePaper-1.54 V2 (speaker, codec and amp built in), AM312 motion sensor on GP2.
 *
 * What this does: the board is in deep sleep until the sensor sees someone. Then one bird sings, its clip looping with
 * no audible join, until nobody has moved for QUIET_SECONDS. It fades away and the board sleeps again.
 * The next visit gets the next bird. The BOOT button moves on to the next bird while one is singing.
 * Clips live in flash (LittleFS), listed in order in /clips.txt; audio/prepare_clips.py makes them.
 *
 * Every wake runs setup() from the top: deep sleep keeps nothing but the pins held below and what is in flash.
 * Serial prints "wake: pir", "playing: <species>", "played: <species>" once per bird, then "sleep".
 */

#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <vector>
#include "adpcm.h"
#include "config.h"

extern "C" {
#include "codec_board.h"
#include "codec_init.h"
#include "esp_codec_dev.h"
}

struct Clip {
    String file;
    String species;
};

static esp_codec_dev_handle_t speaker = NULL;
static std::vector<Clip> clips;
static const char *wakeReason = "power";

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

static void loadClipList() {
    File list = LittleFS.open("/clips.txt");
    while (list && list.available()) {
        String line = list.readStringUntil('\n');
        line.trim();
        const int bar = line.indexOf('|');
        if (bar > 0) clips.push_back({"/" + line.substring(0, bar), line.substring(bar + 1)});
    }
}

/** Find the sound inside a WAV file. Leaves the file at the first block; returns its size in bytes, 0 if unusable. */
static uint32_t openWav(File &wav, uint16_t &blockBytes) {
    uint8_t h[20];
    if (wav.read(h, 12) != 12 || memcmp(h, "RIFF", 4) != 0 || memcmp(h + 8, "WAVE", 4) != 0) return 0;
    bool formatOk = false;
    while (wav.read(h, 8) == 8) {
        uint32_t size;
        memcpy(&size, h + 4, 4);
        if (memcmp(h, "data", 4) == 0) return formatOk ? size : 0;
        const uint32_t next = wav.position() + size + (size & 1);
        if (memcmp(h, "fmt ", 4) == 0 && size >= 16 && wav.read(h, 16) == 16) {
            const uint16_t codec = h[0] | (h[1] << 8), channels = h[2] | (h[3] << 8);
            uint32_t rate;
            memcpy(&rate, h + 4, 4);
            blockBytes = h[12] | (h[13] << 8);
            formatOk = codec == 0x11 && channels == 1 && rate == SAMPLE_RATE && blockBytes > ADPCM_HEADER_BYTES;
        }
        wav.seek(next);
    }
    return 0;
}

static uint32_t framesIn(uint32_t ms) { return (uint64_t)SAMPLE_RATE * ms / 1000; }

/** Say why we woke, once the USB serial has reconnected (it drops in deep sleep, and the bird doesn't wait for it). */
static void announceWake() {
    static bool announced = false;
    if (announced || millis() < 2000) return;
    announced = true;
    Serial.printf("wake: %s\n", wakeReason);
}

enum SongEnd { WENT_QUIET, SKIPPED, TOO_LONG };

/** Loop one clip until the room goes quiet, BOOT is pressed or MAX_VISIT_SECONDS are up, fading in and out. */
static SongEnd sing(const Clip &clip) {
    File wav = LittleFS.open(clip.file);
    uint16_t blockBytes = 0;
    const uint32_t clipBytes = wav ? openWav(wav, blockBytes) : 0;
    if (clipBytes == 0) {
        Serial.printf("cannot play %s\n", clip.file.c_str());
        return WENT_QUIET;
    }
    const uint32_t clipStart = wav.position();

    std::vector<uint8_t> block(blockBytes);
    std::vector<int16_t> mono(adpcmSamplesInBlock(blockBytes));
    std::vector<int16_t> stereo(mono.size() * 2);  // the codec is fed the same sound on both sides

    const uint32_t fadeIn = framesIn(FADE_IN_MS);
    uint32_t fadeOut = framesIn(FADE_OUT_MS);
    uint32_t end = UINT32_MAX;  // in frames, like `frame`; set once we know the song is ending
    uint32_t frame = 0, lastMotion = 0, left = clipBytes, rounds = 0, roundStartedAt = millis();
    SongEnd why = WENT_QUIET;
    bool named = false;

    while (frame < end) {
        announceWake();
        if (!named && millis() >= 2000) {
            named = true;
            Serial.printf("playing: %s\n", clip.species.c_str());
        }
        if (digitalRead(PIN_PIR) == HIGH) lastMotion = frame;
        if (why != SKIPPED && digitalRead(PIN_BOOT_BUTTON) == LOW) {
            why = SKIPPED;
            fadeOut = framesIn(SKIP_FADE_MS);
            end = min(end, frame + fadeOut);
        } else if (end == UINT32_MAX) {
            if (frame >= framesIn(MAX_VISIT_SECONDS * 1000)) why = TOO_LONG;
            if (why == TOO_LONG || frame - lastMotion >= framesIn(QUIET_SECONDS * 1000)) end = frame + fadeOut;
        }
        const size_t got = wav.read(block.data(), min<uint32_t>(left, blockBytes));
        if (got == 0) break;
        left -= got;
        const size_t samples = adpcmDecodeBlock(block.data(), got, mono.data());
        for (size_t i = 0; i < samples; i++, frame++) {
            float gain = 1.0f;
            if (frame < fadeIn) gain = (float)frame / fadeIn;
            if (frame >= end) gain = 0.0f;
            else if (end - frame < fadeOut) gain = min(gain, (float)(end - frame) / fadeOut);
            stereo[i * 2] = stereo[i * 2 + 1] = (int16_t)(mono[i] * gain);
        }
        esp_codec_dev_write(speaker, stereo.data(), samples * 2 * sizeof(int16_t));

        if (left == 0) {  // all the way round: carry straight on from the top
            wav.seek(clipStart);
            left = clipBytes;
            rounds++;
            const float seconds = (millis() - roundStartedAt) / 1000.0f;
            roundStartedAt = millis();
            if (rounds == 1) Serial.printf("played: %s (%.1f s), looping\n", clip.species.c_str(), seconds);
            else Serial.printf("round %u: %.1f s\n", (unsigned)rounds, seconds);
        }
    }
    // Push the end of the sound out of the audio buffer with a little silence
    std::fill(stereo.begin(), stereo.end(), 0);
    for (int i = 0; i < 4; i++) esp_codec_dev_write(speaker, stereo.data(), stereo.size() * sizeof(int16_t));
    if (rounds == 0) Serial.printf("played: %s (not all the way round)\n", clip.species.c_str());
    Serial.println(why == SKIPPED ? "skipped" : why == TOO_LONG ? "stopped: too long" : "quiet");
    return why;
}

/** The next bird in the list. Its place is kept in flash, so it survives the power going off. */
static const Clip &nextClip() {
    Preferences saved;
    saved.begin("birdsong", false);
    const uint32_t index = saved.getUInt("next", 0) % clips.size();
    saved.putUInt("next", (index + 1) % clips.size());
    saved.end();
    return clips[index];
}

/** One visit: a bird sings, and BOOT moves on to the next one. */
static SongEnd visit() {
    if (speaker == NULL || clips.empty()) return WENT_QUIET;
    SongEnd why;
    while ((why = sing(nextClip())) == SKIPPED) {
        while (digitalRead(PIN_BOOT_BUTTON) == LOW) delay(20);  // one press, one bird
    }
    return why;
}

/** Everything off until the sensor sees someone. Never returns: the next wake starts again at setup(). */
static void sleepUntilMotion(bool restFirst) {
    if (speaker != NULL) esp_codec_dev_close(speaker);
    digitalWrite(PIN_AUDIO_POWER, HIGH);  // off; a pull-up on the board keeps it off in deep sleep

    if (restFirst) {
        esp_sleep_enable_timer_wakeup(REST_SECONDS * 1000000ULL);
    } else {
        rtc_gpio_pullup_dis((gpio_num_t)PIN_PIR);
        rtc_gpio_pulldown_en((gpio_num_t)PIN_PIR);  // a loose wire reads as "nobody there"
        esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_PIR, HIGH);
    }
    rtc_gpio_hold_en((gpio_num_t)PIN_BATTERY_HOLD);  // keep the battery connected while asleep

    Serial.println(restFirst ? "sleep (resting)" : "sleep");
    Serial.flush();
    delay(100);  // let the last line out over USB
    esp_deep_sleep_start();
}

void setup() {
    pinMode(PIN_BATTERY_HOLD, OUTPUT);
    digitalWrite(PIN_BATTERY_HOLD, HIGH);  // stay on when running from the LiPo
    rtc_gpio_hold_dis((gpio_num_t)PIN_BATTERY_HOLD);
    pinMode(PIN_AUDIO_POWER, OUTPUT);
    digitalWrite(PIN_AUDIO_POWER, HIGH);  // off until a bird sings
    pinMode(PIN_BOOT_BUTTON, INPUT_PULLUP);
    rtc_gpio_deinit((gpio_num_t)PIN_PIR);  // deep sleep hands the pin to the RTC; take it back
    pinMode(PIN_PIR, INPUT_PULLDOWN);

    Serial.begin(115200);
    Serial.setTxTimeoutMs(0);  // never hold up the sound waiting for a computer to listen

    const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    if (cause == ESP_SLEEP_WAKEUP_TIMER) sleepUntilMotion(false);  // the rest is over
    if (cause != ESP_SLEEP_WAKEUP_EXT0) {
        delay(2000);  // give the USB serial time to connect
        announceWake();
        delay(POWER_UP_SECONDS * 1000 - 2000);
        sleepUntilMotion(false);
    }

    wakeReason = "pir";
    if (!LittleFS.begin()) Serial.println("No clips on the board: run pio run -t uploadfs");
    loadClipList();
    if (!startAudio()) Serial.println("Audio did not start. Check the speaker plug.");
    sleepUntilMotion(visit() == TOO_LONG);
}

void loop() {}  // never reached
