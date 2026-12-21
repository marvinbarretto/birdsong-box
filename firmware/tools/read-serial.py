#!/usr/bin/env python3
"""Print what the board says over USB, without needing a terminal.

    firmware/tools/read-serial.py --until sleep        # wave at the sensor, read one whole visit
    firmware/tools/read-serial.py --reset              # restart the board, read until it has played a clip
    firmware/tools/read-serial.py --seconds 30 --until ''   # just listen for 30 s

The board's USB vanishes while it is in deep sleep, so this waits for it to come back.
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
    ap.add_argument("--seconds", type=float, default=90)
    ap.add_argument("--until", default="played: ", help="stop at a line starting with this; '' reads to the end")
    args = ap.parse_args()
    end = time.monotonic() + args.seconds

    def connect():
        """Open the port, waiting for the board to wake if it is asleep. None if time runs out."""
        while time.monotonic() < end:
            ports = [args.port] if args.port else glob.glob("/dev/cu.usbmodem*")
            if len(ports) > 1:
                sys.exit(f"read-serial: expected one board, found {ports}; pass --port")
            try:
                if ports:
                    return serial.Serial(ports[0], 115200, timeout=0.5)
            except (serial.SerialException, OSError):
                pass
            time.sleep(0.05)
        return None

    board = connect()
    if board and args.reset:
        board.dtr = False
        board.rts = True
        time.sleep(0.1)
        board.rts = False
    while board and time.monotonic() < end:
        try:
            line = board.readline().decode(errors="replace").rstrip()
        except (serial.SerialException, OSError):  # the port drops when the board restarts or sleeps
            board.close()
            board = connect()
            continue
        if line:
            print(line, flush=True)
            if args.until and line.startswith(args.until):
                return 0
    return 1 if args.until else 0


if __name__ == "__main__":
    sys.exit(main())
