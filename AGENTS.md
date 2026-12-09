# birdsong-box: rules for any coding agent

This is `AGENTS.md`; `CLAUDE.md` is a symlink to it (jimbo ADR-0165), so edit `AGENTS.md`. Start a session with
`npm run status`, then `HANDOFF.md` (open threads). How work flows: `jimbo-api/docs/conventions/ways-of-working.md`.

## What this repo is

## Rules

## Gotchas

- **`E i2c.master: this port has not been initialized` at boot is harmless.** It prints once during codec
  setup, and the speaker still plays (verified 9 Dec 2026). Don't chase it unless audio actually fails.
- **Flash and read serial without a TTY:** `pio run -t upload --upload-port /dev/cu.usbmodem*`, then read with
  pyserial from `~/.platformio/penv/bin/python`; `pio device monitor` needs an interactive terminal. The boot lines
  are gone by the time a reader attaches: pulse RTS to reset the chip, then read.
