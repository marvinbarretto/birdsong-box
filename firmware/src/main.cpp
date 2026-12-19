/**
 * Birdsong Box - phase 2: play a real bird
 *
 * Board: Waveshare ESP32-S3-ePaper-1.54 V2 (speaker, codec and amp built in).
 *
 * What this does: at power-up one bird sings for SING_SECONDS, its clip looping with no audible join, then fades away.
 * The next power-up plays the next bird. The BOOT button moves on to the next bird at any time.
 * Clips live in flash (LittleFS), listed in order in /clips.txt; audio/prepare_clips.py makes them.
 *
 * Pass: you hear a bird, and serial prints "played: <species>" once a clip has gone all the way round.
 * Next phase: the motion sensor wakes the board instead of the power-up.
 */

#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>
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

/**
 * Loop one clip until SING_SECONDS are up or BOOT is pressed, fading in and out.
 * Returns true if BOOT ended it, so the caller can move on to the next bird.
 */
static bool sing(const Clip &clip) {
    File wav = LittleFS.open(clip.file);
    uint16_t blockBytes = 0;
    const uint32_t clipBytes = wav ? openWav(wav, blockBytes) : 0;
    if (clipBytes == 0) {
        Serial.printf("cannot play %s\n", clip.file.c_str());
        return false;
    }
    const uint32_t clipStart = wav.position();
    Serial.printf("playing: %s\n", clip.species.c_str());

    std::vector<uint8_t> block(blockBytes);
    std::vector<int16_t> mono(adpcmSamplesInBlock(blockBytes));
    std::vector<int16_t> stereo(mono.size() * 2);  // the codec is fed the same sound on both sides

    const uint32_t fadeIn = framesIn(FADE_IN_MS);
    uint32_t fadeOut = framesIn(FADE_OUT_MS);
    uint32_t end = SING_SECONDS * SAMPLE_RATE;  // in frames, like `frame`
    uint32_t frame = 0, left = clipBytes, rounds = 0, roundStartedAt = millis();
    bool skipped = false;

    while (frame < end) {
        if (!skipped && digitalRead(PIN_BOOT_BUTTON) == LOW) {
            skipped = true;
            fadeOut = framesIn(SKIP_FADE_MS);
            end = min(end, frame + fadeOut);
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
    Serial.println(skipped ? "skipped" : "finished");
    return skipped;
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
static void visit() {
    if (speaker == NULL || clips.empty()) return;
    while (sing(nextClip())) {
        while (digitalRead(PIN_BOOT_BUTTON) == LOW) delay(20);  // one press, one bird
    }
}

void setup() {
    pinMode(PIN_BATTERY_HOLD, OUTPUT);
    digitalWrite(PIN_BATTERY_HOLD, HIGH);  // stay on when running from the LiPo
    pinMode(PIN_BOOT_BUTTON, INPUT_PULLUP);

    Serial.begin(115200);
    delay(1500);  // give the USB serial time to connect
    Serial.println();
    Serial.println("Birdsong Box");

    if (!LittleFS.begin()) Serial.println("No clips on the board: run pio run -t uploadfs");
    loadClipList();
    Serial.printf("%u clips\n", (unsigned)clips.size());

    if (!startAudio()) Serial.println("Audio did not start. Check the speaker plug.");
    visit();
}

void loop() {
    if (digitalRead(PIN_BOOT_BUTTON) == LOW) visit();
    delay(20);
}
