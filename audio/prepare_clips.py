#!/usr/bin/env python3
"""Turn audio/clips.csv into the clips the board plays.

    python3 audio/prepare_clips.py            # dry run: what it would fetch and write
    python3 audio/prepare_clips.py --live     # fetch missing recordings, then convert
    python3 audio/prepare_clips.py --synthetic --live   # a made-up chirp instead, to test the board with no download

Recordings come from xeno-canto into audio/raw/ (kept, not in git). Clips go to firmware/data/, which
`pio run -t uploadfs` puts on the board, with clips.txt listing them in order as `<file>|<species>`.

Each clip is a loop with no audible join, so a bird can sing for as long as someone is in the room. It runs from the
row's start_s to near the end of the recording (end_s marks the best part, not the end of the loop). The join is put
where the bird is quiet, and the sound after the loop's end is blended into its start. Long silences are shortened, and
a loop that lost its bird is refused: the first blue tit was 12 s of the silence between two songs.

Format: mono IMA ADPCM at 24 kHz, 12 kB a second, where plain 16-bit WAV would be four times that and not fit the
4.9 MB kept for clips. 24 kHz keeps song up to 12 kHz. MP3 would be smaller but needs a decoder library.
"""
import argparse
import array
import csv
import math
import re
import subprocess
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RAW = ROOT / "audio" / "raw"
OUT = ROOT / "firmware" / "data"
RATE = 24000
BLEND_S = 1.0        # how long the end of the loop overlaps its start
SEARCH_S = 6.0       # how far from each end to look for a quiet moment to join at
MAX_LOOP_S = 60.0
MAX_GAP_S = 4        # a longer silence in the recording is cut down to this
GAP_LEVEL = 0.1      # silence: under this share (-20 dB) of the loudest second
KEEPS_SONG = 0.25    # the loop's loudest second must reach this share (-12 dB) of the recording's
BLOCK_SAMPLES = 2041  # one 1024-byte ADPCM block; a loop is whole blocks, or the encoder pads the end with silence


def slug(species):
    return re.sub(r"[^a-z0-9]+", "-", species.lower()).strip("-")


def fetch(xc_id, target):
    request = urllib.request.Request(f"https://xeno-canto.org/{xc_id}/download", headers={"User-Agent": "Mozilla/5.0"})
    part = target.with_suffix(".part")
    with urllib.request.urlopen(request, timeout=120) as response, part.open("wb") as f:
        while chunk := response.read(1 << 16):
            f.write(chunk)
    part.rename(target)


def make_loop(samples, rate=RATE):
    """Cut a seamless loop: its last sample runs on into its first. Returns (loop, start, length) in samples."""
    blend, hop = int(BLEND_S * rate), rate // 50
    search = min(int(SEARCH_S * rate), len(samples) // 4)
    energy = [0.0]  # running total, so the energy of any window is one subtraction
    for at in range(0, len(samples) - hop + 1, hop):
        energy.append(energy[-1] + sum(v * v for v in samples[at:at + hop]))

    def loudness(at):
        first = at // hop
        last = min(first + blend // hop, len(energy) - 1)
        return energy[last] - energy[first]

    start = min(range(0, search, hop), key=loudness)
    latest = min(len(samples) - blend, start + int(MAX_LOOP_S * rate))
    end = min(range(max(latest - search, start + blend), latest + 1, hop), key=loudness)
    length = (end - start) // BLOCK_SAMPLES * BLOCK_SAMPLES
    loop = array.array("h", samples[start:start + length])
    for i in range(min(blend, length)):
        angle = (i / blend) * math.pi / 2  # equal power: no dip in the background sound half way through
        mixed = samples[start + i] * math.sin(angle) + samples[start + length + i] * math.cos(angle)
        loop[i] = max(-32768, min(32767, round(mixed)))
    return loop, start, length


def loudest_second(samples, rate=RATE):
    """The RMS level of the loudest whole second."""
    return max((math.sqrt(sum(v * v for v in samples[at:at + rate]) / rate)
                for at in range(0, max(1, len(samples) - rate + 1), rate // 2)), default=0.0)


def keeps_song(loop, samples):
    """False if the loop was cut from a stretch where the bird is silent."""
    return loudest_second(loop) >= KEEPS_SONG * loudest_second(samples)


def shorten_gaps(samples, rate=RATE):
    """Cut the middle out of every silence longer than MAX_GAP_S, blending the two sides over a tenth of a second."""
    hop = rate // 10
    quiet = GAP_LEVEL * loudest_second(samples, rate)
    kept, gap = array.array("h"), array.array("h")

    def close_gap():
        extra = len(gap) - MAX_GAP_S * rate
        if extra > 0:
            half = MAX_GAP_S * rate // 2
            before, after = gap[:half], gap[half + extra:]
            for i in range(hop):  # the sound that followed `before` fades into the start of `after`
                after[i] = round(gap[half + i] * (1 - i / hop) + after[i] * i / hop)
            kept.extend(before + after)
        else:
            kept.extend(gap)

    for at in range(0, len(samples), hop):
        piece = samples[at:at + hop]
        if math.sqrt(sum(v * v for v in piece) / len(piece)) < quiet:
            gap.extend(piece)
        else:
            close_gap()
            gap = array.array("h")
            kept.extend(piece)
    close_gap()
    return kept


def convert(source_args, target):
    """Level the recording, cut the loop, write it. Returns the loop's length in seconds."""
    pcm = subprocess.run(["ffmpeg", "-v", "error", *source_args, "-af", "highpass=f=150,loudnorm=I=-16:TP=-2",
                          "-ac", "1", "-ar", str(RATE), "-f", "s16le", "-"], check=True, capture_output=True).stdout
    samples = shorten_gaps(array.array("h", pcm))
    loop, _, length = make_loop(samples)
    if not keeps_song(loop, samples):
        sys.exit(f"{target.name}: the loop missed the bird; change its start_s in audio/clips.csv")
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "s16le", "-ar", str(RATE), "-ac", "1", "-i", "-",
                    "-c:a", "adpcm_ima_wav", "-block_size", "1024", str(target)], check=True, input=loop.tobytes())
    return length / RATE


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--live", action="store_true", help="fetch and write (default: dry run)")
    ap.add_argument("--synthetic", action="store_true", help="write one made-up chirp instead of the recordings")
    args = ap.parse_args()

    if args.synthetic:
        rows = [{"species": "Test Chirp", "xc_id": "", "start_s": "0"}]
    else:
        with (ROOT / "audio" / "clips.csv").open() as f:
            rows = list(csv.DictReader(f))
    if args.live:
        RAW.mkdir(parents=True, exist_ok=True)
        OUT.mkdir(parents=True, exist_ok=True)
        for old in [*OUT.glob("*.wav"), *OUT.glob("clips.txt")]:
            old.unlink()

    listing = []
    for n, row in enumerate(rows, 1):
        target = OUT / f"{n:02d}-{slug(row['species'])}.wav"
        raw = RAW / f"XC{row['xc_id']}.wav"
        need = not args.synthetic and not raw.exists()
        note = f"fetch XC{row['xc_id']}" if need else ""
        if args.live:
            if need:
                fetch(row["xc_id"], raw)
            source = (["-f", "lavfi", "-i", f"aevalsrc=0.5*sin(2*PI*(3000*t+60*sin(2*PI*8*t))):d=12:s=48000"]
                      if args.synthetic else ["-ss", row["start_s"], "-i", str(raw)])
            note = f"{convert(source, target):.1f} s loop"
        print(f"{target.name}  {note}", flush=True)
        listing.append(f"{target.name}|{row['species']}")
    if not args.live:
        print("dry run; --live to fetch and write")
        return 0
    (OUT / "clips.txt").write_text("\n".join(listing) + "\n")
    print(f"{len(listing)} clips, {sum(p.stat().st_size for p in OUT.iterdir()) / 1e6:.2f} MB in {OUT.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
