---
doc: vision
version: v1
last-reviewed: 2026-12-09
review-cadence: at each phase done, and once after it is in mum's loo
purpose: Rationale only — why the Birdsong Box exists, who for, what it won't do, how we'd know it works.
not-for:
  - "Work. Tasks and features live in the Jimbo vault (project birdsong-box, BB)."
  - "Hardware choices and prices → hardware-options.md"
  - "How the firmware works → AGENTS.md, .claude/CLAUDE.md and the code."
---

# Vision

Claims carry a stable ID, evidence and confidence. **A claim earns its place only if being wrong would change what
we build.** Jimbo owns the project (handed 9 Dec 2026, jimbo ADR-0349); the hands on the hardware are Marvin's.

## Rubric

A proposal cites claim IDs. Citing nothing is a rejection.

1. Serves mum in the room (AUD-1, VAL-1).
2. Contradicts nothing in Out of scope.
3. Costs battery only where she would notice the difference (CON-1).
4. Leaves her nothing to set up, press or update (AUD-1).

## Audience

- **[AUD-1]**<a name="aud-1"></a> Mum, non-technical, the only user. Anything she has to configure or fix is a
  failure. — evidence: `.claude/CLAUDE.md` "Target user: non-technical" · conf: high
- **[AUD-2]**<a name="aud-2"></a> She already notices garden birds and names them with the Merlin app, so the
  species should be hers, not a generic list. — evidence: `.claude/CLAUDE.md` "Audio Files" · conf: med (her list is
  not gathered yet)

## Value

- **[VAL-1]**<a name="val-1"></a> Walk in, hear a bird, with nobody touching the box. — evidence: README · conf: high
- **[VAL-2]**<a name="val-2"></a> A gift from Marvin: it has to work on the day it is given, and keep working
  without him visiting. — evidence: a gift, needed in January 2027 (Marvin, 21 Dec) · conf: high

## Constraints

- **[CON-1]**<a name="con-1"></a> Battery only: the room has no socket. Deep sleep is the default state, and the
  battery latch costs ~2.5mA, so about 3 weeks a charge, an untested estimate. — evidence: `.claude/CLAUDE.md` · conf: high
- **[CON-2]**<a name="con-2"></a> No soldering: Marvin has no iron or multimeter, and the hardware was chosen on
  22 Nov so none is needed. — evidence: `docs/hardware-options.md` · conf: high

## Out of scope

- Mains power, an app, buttons or settings for mum, soldering.

## How we'd know it works

- It is in mum's loo in January 2027 (day not set yet).
- It lasts at least a week on one charge.
- It sings when someone moves, and stops when nobody does.
- She charges it over USB-C without help.
