"""The board's ADPCM decoder (firmware/include/adpcm.h) against ffmpeg's, on a synthetic chirp.

Needs ffmpeg and a C++ compiler:  python3 -m unittest discover -s audio
"""
import array
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

HARNESS = r"""
#include <cstdio>
#include <cstring>
#include <vector>
#include "adpcm.h"
int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "rb");
    std::vector<uint8_t> wav;
    for (int c; (c = fgetc(f)) != EOF;) wav.push_back((uint8_t)c);
    size_t align = 0;
    for (size_t at = 12; at + 8 <= wav.size();) {
        uint32_t size; memcpy(&size, &wav[at + 4], 4);
        if (!memcmp(&wav[at], "fmt ", 4)) align = wav[at + 20] | (wav[at + 21] << 8);
        if (!memcmp(&wav[at], "data", 4)) {
            std::vector<int16_t> out(adpcmSamplesInBlock(align));
            for (size_t p = at + 8, end = p + size; p < end; p += align) {
                size_t n = adpcmDecodeBlock(&wav[p], end - p < align ? end - p : align, out.data());
                fwrite(out.data(), 2, n, stdout);
            }
            return 0;
        }
        at += 8 + size + (size & 1);
    }
    return 1;
}
"""


class Adpcm(unittest.TestCase):
    def test_matches_ffmpeg_sample_for_sample(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            wav, src, exe = tmp / "chirp.wav", tmp / "t.cpp", tmp / "t"
            subprocess.run(
                ["ffmpeg", "-v", "error", "-f", "lavfi", "-i",
                 "aevalsrc=0.7*sin(2*PI*(2000+1500*sin(2*PI*6*t))*t):d=2:s=24000",
                 "-c:a", "adpcm_ima_wav", str(wav)], check=True)
            src.write_text(HARNESS)
            subprocess.run(["c++", "-std=c++17", "-I", str(ROOT / "firmware/include"), str(src), "-o", str(exe)], check=True)
            ours = subprocess.run([str(exe), str(wav)], check=True, capture_output=True).stdout
            theirs = subprocess.run(
                ["ffmpeg", "-v", "error", "-i", str(wav), "-f", "s16le", "-"], check=True, capture_output=True).stdout
            self.assertGreater(len(theirs), 90000)
            self.assertEqual(array.array("h", ours), array.array("h", theirs))


if __name__ == "__main__":
    unittest.main()
