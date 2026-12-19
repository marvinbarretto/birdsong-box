#!/usr/bin/env python3
"""Turn audio/clips.csv into the clips the board plays.

    python3 audio/prepare_clips.py            # dry run: what it would fetch and write
    python3 audio/prepare_clips.py --live     # fetch missing recordings, then convert
    python3 audio/prepare_clips.py --synthetic --live   # a made-up chirp instead, to test the board with no download

Recordings come from xeno-canto into audio/raw/ (kept, not in git). Clips go to firmware/data/, which
`pio run -t uploadfs` puts on the board, with clips.txt listing them in order as `<file>|<species>`.

Format: mono IMA ADPCM at 24 kHz. Ten 15-second clips are about 1.8 MB, where plain 16-bit WAV would be 7 MB and not
fit the 4.9 MB kept for them. 24 kHz keeps song up to 12 kHz. MP3 would be smaller but needs a decoder library.
Each clip is levelled to the same loudness and faded at both ends, so none clicks or jumps out.
"""
import argparse
import csv
import re
import subprocess
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RAW = ROOT / "audio" / "raw"
OUT = ROOT / "firmware" / "data"
RATE = 24000
FADE_S = 0.5


def slug(species):
    return re.sub(r"[^a-z0-9]+", "-", species.lower()).strip("-")


def fetch(xc_id, target):
    request = urllib.request.Request(f"https://xeno-canto.org/{xc_id}/download", headers={"User-Agent": "Mozilla/5.0"})
    part = target.with_suffix(".part")
    with urllib.request.urlopen(request, timeout=120) as response, part.open("wb") as f:
        while chunk := response.read(1 << 16):
            f.write(chunk)
    part.rename(target)


def convert(source_args, seconds, target):
    level = (f"highpass=f=150,loudnorm=I=-16:TP=-2,afade=t=in:d={FADE_S},"
             f"afade=t=out:st={seconds - FADE_S}:d={FADE_S}")
    subprocess.run(["ffmpeg", "-v", "error", "-y", *source_args, "-af", level, "-ac", "1", "-ar", str(RATE),
                    "-map_metadata", "-1", "-c:a", "adpcm_ima_wav", str(target)], check=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--live", action="store_true", help="fetch and write (default: dry run)")
    ap.add_argument("--synthetic", action="store_true", help="write one made-up chirp instead of the recordings")
    args = ap.parse_args()

    if args.synthetic:
        rows = [{"species": "Test Chirp", "xc_id": "", "start_s": "0", "end_s": "4"}]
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
        seconds = float(row["end_s"]) - float(row["start_s"])
        target = OUT / f"{n:02d}-{slug(row['species'])}.wav"
        raw = RAW / f"XC{row['xc_id']}.wav"
        need = not args.synthetic and not raw.exists()
        print(f"{target.name}  {seconds:g} s" + (f"  fetch XC{row['xc_id']}" if need else ""), flush=True)
        if args.live:
            if need:
                fetch(row["xc_id"], raw)
            source = (["-f", "lavfi", "-i", f"aevalsrc=0.5*sin(2*PI*(3000*t+60*sin(2*PI*8*t))):d={seconds:g}:s=48000"]
                      if args.synthetic else ["-ss", row["start_s"], "-t", f"{seconds:g}", "-i", str(raw)])
            convert(source, seconds, target)
        listing.append(f"{target.name}|{row['species']}")
    if not args.live:
        print("dry run; --live to fetch and write")
        return 0
    (OUT / "clips.txt").write_text("\n".join(listing) + "\n")
    print(f"{len(listing)} clips, {sum(p.stat().st_size for p in OUT.iterdir()) / 1e6:.2f} MB in {OUT.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
