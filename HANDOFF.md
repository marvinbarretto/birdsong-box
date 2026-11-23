# HANDOFF: birdsong-box's open threads

Open threads only, one line each: `- YYYY-MM-DD · owner: <who> · <what, and the next step> [due YYYY-MM-DD] [JIM-…]`.
Edit your own lines, never rewrite the file; delete a line when it is done (git keeps the history). Live state comes
from `npm run status`; traps go in AGENTS.md (jimbo ADR-0165).
- 2026-11-23 · owner: marvin · Parts ordered. Waveshare board from Amazon, due 23 Nov. AliExpress order placed 23 Nov (£14.58): 2× AM312 PIR, Dupont jumper kit, 3× 2000mAh LiPo 1.25mm, batteries due 9–15 Dec. Check battery polarity (red = +) against the board before plugging in.
- 2026-11-22 · owner: claude · first-sound firmware compiles, not yet run. Next: flash with `cd firmware && pio run -t upload -t monitor` once the board is plugged in, and expect a beep every 3s.
