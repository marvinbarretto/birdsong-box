#!/usr/bin/env python3
"""Print what the board says over USB, without needing a terminal.

    firmware/tools/read-serial.py --reset              # restart the board, read until it has played a clip
    firmware/tools/read-serial.py --seconds 30 --until ''   # just listen for 30 s

Exits 0 once a line starts with --until (default "played: "), 1 if none does in time.
Uses the pyserial inside PlatformIO's own Python.
"""
import argparse
import glob
import os
import sys
import time

try:
    import serial
except ImportError:
    penv = os.path.expanduser("~/.platformio/penv/bin/python")
    if os.path.realpath(sys.prefix) == os.path.realpath(os.path.dirname(os.path.dirname(penv))) or not os.path.exists(penv):
        sys.exit("read-serial: no pyserial; install PlatformIO")
    os.execv(penv, [penv, *sys.argv])


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--port", help="default: the only /dev/cu.usbmodem*")
    ap.add_argument("--reset", action="store_true", help="restart the board first")
    ap.add_argument("--seconds", type=float, default=45)
    ap.add_argument("--until", default="played: ", help="stop at a line starting with this; '' reads to the end")
    args = ap.parse_args()
    ports = [args.port] if args.port else glob.glob("/dev/cu.usbmodem*")
    if len(ports) != 1:
        sys.exit(f"read-serial: expected one board, found {ports or 'none'}; pass --port")

    board = serial.Serial(ports[0], 115200, timeout=0.5)
    if args.reset:
        board.dtr = False
        board.rts = True
        time.sleep(0.1)
        board.rts = False
    end = time.monotonic() + args.seconds
    while time.monotonic() < end:
        try:
            line = board.readline().decode(errors="replace").rstrip()
        except serial.SerialException:  # the port drops for a moment while the board restarts
            time.sleep(0.3)
            board = serial.Serial(ports[0], 115200, timeout=0.5)
            continue
        if line:
            print(line, flush=True)
            if args.until and line.startswith(args.until):
                return 0
    return 1 if args.until else 0


if __name__ == "__main__":
    sys.exit(main())
