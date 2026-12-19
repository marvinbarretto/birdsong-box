/**
 * IMA ADPCM, as ffmpeg's adpcm_ima_wav writes it, mono: 4 bits a sample, a quarter of the size of plain WAV.
 * Plain C++ with no Arduino in it, so audio/test_adpcm.py can check it on the Mac against ffmpeg's own decoder.
 *
 * Each block starts with 4 bytes: the first sample (int16), the step index (uint8) and an unused byte.
 * After that, each byte holds two samples, low half first.
 */
#ifndef ADPCM_H
#define ADPCM_H

#include <stddef.h>
#include <stdint.h>

static const int ADPCM_HEADER_BYTES = 4;

static const int16_t ADPCM_STEPS[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
    118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
    1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894,
    6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
    32767};
static const int8_t ADPCM_INDEX_CHANGE[8] = {-1, -1, -1, -1, 2, 4, 6, 8};

inline int adpcmClamp(int value, int low, int high) { return value < low ? low : (value > high ? high : value); }

/** Samples held by a block of this many bytes. */
inline size_t adpcmSamplesInBlock(size_t bytes) {
    return bytes < (size_t)ADPCM_HEADER_BYTES ? 0 : (bytes - ADPCM_HEADER_BYTES) * 2 + 1;
}

/** Decode one block into `out`, which must hold adpcmSamplesInBlock(bytes). Returns how many it wrote. */
inline size_t adpcmDecodeBlock(const uint8_t *block, size_t bytes, int16_t *out) {
    if (bytes < (size_t)ADPCM_HEADER_BYTES) return 0;
    int sample = (int16_t)(block[0] | (block[1] << 8));
    int index = adpcmClamp(block[2], 0, 88);
    size_t written = 0;
    out[written++] = (int16_t)sample;

    for (size_t i = ADPCM_HEADER_BYTES; i < bytes; i++) {
        for (int shift = 0; shift <= 4; shift += 4) {
            const int code = (block[i] >> shift) & 0x0F;
            const int step = ADPCM_STEPS[index];
            int change = step >> 3;
            if (code & 1) change += step >> 2;
            if (code & 2) change += step >> 1;
            if (code & 4) change += step;
            sample = adpcmClamp((code & 8) ? sample - change : sample + change, -32768, 32767);
            index = adpcmClamp(index + ADPCM_INDEX_CHANGE[code & 7], 0, 88);
            out[written++] = (int16_t)sample;
        }
    }
    return written;
}

#endif // ADPCM_H
