# Hardware options

## Chosen: the connected box (22 Nov 2026, advisor-reviewed)

Battery powered (no socket in the loo), syncs over WiFi once a night, audio stored on the
board's own flash, no SD card. A gift, needed in January 2027.

### No-solder alternative (Marvin has no soldering iron, 22 Nov)

**Waveshare ESP32-S3-ePaper-1.54.** Waveshare docs: docs.waveshare.com/ESP32-S3-ePaper-1.54.

What's on the board:
- **Chip:** ESP32-S3. V2 has 8MB flash and 8MB PSRAM; V1 has 4MB and 2MB. V2 has been
  phasing in since 1 Nov 2025.
- **Display:** 1.54" e-paper, built in.
- **Audio:** ES8311 codec, a speaker on an MX1.25 plug, a microphone.
- **Power:** MX1.25 battery plug and charger (sold with or without a battery), power button.
- **Other:** TF card slot, PCF85063 RTC (an example wakes the board on its alarm), 2×6 female
  header for expansion.
- **Arduino examples:** ADC, SD, WiFi, battery and power button, audio, RTC sleep.

Price: Waveshare $15.99–22.99, AliExpress about £15–20, Amazon B0GV417JB7 £21.11.

The AM312 PIR plugs into the female header with jumper wires, so nothing needs soldering.

**Verdict: rejected for battery life (22 Nov).** Checked against the V2 schematic
(`04_Hardware/Schematics/ESP32-S3-Touch-ePaper-1.54-Schematic.pdf`, ESP32-S3-PICO-1-N8R8) and
Waveshare's V2 `12_RTC_Sleep_Test` code.

What passes:
- **Motion-sensor wake.** Header J1 has IO1, IO2 and IO3, all RTC GPIOs. The PIR can wake the
  board via ext0 (active high).
- **Battery level.** BAT_ADC is on IO4, through a 200k/200k divider (about 10µA).
- **Codec and amp power off in sleep.** PAVCC is switched by AO3401 Q6 (PA_EN, GPIO42, active low).
- **Screen power off in sleep.** EPD3V3 is switched by Q2 (GPIO6, active low).
- **Regulator.** The 3V3 regulator is an MP1605 buck, 11µA quiescent typical (MPS datasheet).

What fails:
- **The battery latch draws about 2.5mA in sleep (calculated, not measured).** Battery power
  reaches the board through AO3401 Q4. Q4 stays on only while PWR is held or GPIO17
  (BAT_Control) drives 8050 NPN T2 through R64 (1kΩ). Waveshare's own deep-sleep code calls
  `rtc_gpio_hold_en(vbat_power_pin)` to keep GPIO17 high. The base current is
  (3.3 − 0.65)/1k ≈ 2.5mA, about 60mAh a day before any playback.
- **Battery life.** An untested estimate: about 3 weeks on 2000mAh, around a week on the small bundled battery. The
  bundled battery's capacity isn't published anywhere.

Other findings:
- **SD card supply is unswitched.** TF1's VDD is wired straight to 3V3.
- **Flash is 8MB on V2,** so about 4MB is left for audio (about 10 minutes).
- **The docs' pin table disagrees with the schematic.** The table shows PA_EN on IO18; in the
  schematic IO18 is BAT_KEY and PA_EN is IO42.
- **Possible workaround (not pursued).** Feed a 3×AA pack into VSYS on header J1, which skips
  the latch. But it loses the battery reading, risks USB back-feeding the cells, and needs a
  connector. Too hacky for a gift.

**Superseded (22 Nov, later the same day).** Marvin: no kit yet, cheapest way to get it working,
charging overnight every so often is OK. That brings the Waveshare back on its own battery
socket, accepting the ~2.5mA floor:

- **Battery life:** about 100mAh a day (60 floor + ~35 playback, estimate), so about 3 weeks on
  2000mAh. Untested; the least it must last is a week.
- **Charging:** the ETA6098 charge current is set by ISET R35 = 820k, which is 0.2A. A full
  charge of 2000mAh takes about 10–12h, i.e. overnight from any USB-C phone charger.
- **The SD card's idle draw is small next to the 2.5mA floor,** so use a card for the library.
  The ESP32 owns the card here, so the nightly sync can write new clips to it.
- **Basket (about £31–36):**
  - Waveshare board, Amazon B0GV417JB7, £21.11, next day. The listing says "8MB Flash and
    8MB PSRAM", so it's V2.
  - AM312 PIR ×2, AliExpress 32948972482, ~£1.24, Nov 26–29.
  - Male-to-female jumper wires, about £1–6.
  - 2000mAh LiPo with a JST 1.25mm plug, 3-pack, AliExpress 1005001703237636, £7.87,
    Dec 8–14.
  - A microSD card from a drawer, or about £3–7.
- **Check battery polarity before plugging in.** JST 1.25 polarity isn't standard. Compare red
  and black against the +/− marking by the board's battery socket.
- AliExpress sells the board for about £15.30 (Dec 4–12), but the listing doesn't say V1 or V2.

### Verified facts behind the choice

- **The audio library needs an S3.** ESP32-audioI2S README: "only works on multi-core chips like
  ESP32-S3 … PSRAM is required! It does not work on the ESP32-S2, ESP32-C3". It's tested with
  the MAX98357A.
- **Board: Seeed XIAO ESP32-S3 Plus.** 16MB flash, 8MB PSRAM, LiPo charger built in. Deep sleep
  is 33.5µA at 3.8V (Seeed wiki); the plain S3 is 14µA with 8MB flash. Avoid the S3 Sense: it
  draws 3mA in deep sleep with its expansion board fitted.
- **No battery voltage pin.** Seeed wiki: "we cannot get the battery voltage at the software level".
  Add a divider (2 × 1MΩ plus a 100nF capacitor) into an ADC pin. Drain is about 2µA.
- **Wake pins:** D0–D5 (GPIO1–6) and D8–D10 (GPIO7–9) are RTC GPIOs, so they can wake the chip
  (ext0/ext1). D6/D7 (GPIO43/44) cannot.
- **The 3V3 regulator supplies up to 700mA.** Power the amp straight from the battery, not from 3V3.

### Storage sum (estimate)

- **Flash budget:** 16MB minus two OTA app slots (~2MB each) leaves about 12MB for LittleFS.
- **How much audio that holds:** mono MP3 at 48–64kbps (6–8kB/s) gives about 25–33 minutes,
  or 20–30 clips of 60–90s.
- **The nightly sync can swap clips,** so the library is not capped by flash.
- **Dropping the SD card** removes its sleep drain and the cheap 5V reader modules (regulator
  plus level shifter).

### Basket (prices and delivery checked 22 Nov)

| Part | Where | Item | Price | Delivery |
|---|---|---|---|---|
| Seeed XIAO ESP32-S3 Plus | AliExpress | 1005010296211598 | £9.98 | Nov 28–29 |
| MAX98357A I2S amp (×2) | AliExpress | 1005007003802663 | ~£1 each | Nov 26–29 |
| AM312 PIR (×2) | AliExpress | 32948972482 | ~£0.62 each | Nov 26–29 |
| 3W 4Ω speaker | AliExpress | 1005008267342362 (pick the 4Ω variant) | £4.21 | Nov 28–29 |
| WeAct 1.54" e-paper (optional, for a later feature) | AliExpress | 1005006291142235 | £3.37 | not checked |
| EEMB 2000mAh LiPo | Amazon UK | B08214DJLJ | £12.99 | next day |
| Fallback: AZDelivery DFPlayer 3-pack + 8GB microSD | Amazon UK | B07Z5D7T63, B0H2YM4FM7 | £3.99 + £6.99 | next day |
| Resistors (1MΩ), 100nF caps, slide switch, wire | Amazon UK or a drawer | n/a | ~£5–10 | next day |

- **Don't use AliExpress DFPlayer 1005003507359948:** it delivers Dec 12–14.
- **Total:** about £40–50, including the fallback parts and spares.

### Firmware notes for later

- **Hold the amp's shutdown pin low during sleep** (GPIO hold), or it wakes up.
- **Hard timeout on the WiFi connect.**
- **Ignore PIR wakes during and just after a sync,** because the radio can false-trigger the PIR.
- **Build updates over WiFi (OTA) first,** and test them before the box leaves the house.
- **Pin budget:** I2S 3 + amp shutdown 1 + PIR 1 (RTC pin) + battery ADC 1 + e-paper 6 = 12
  of the Plus's 18 GPIOs.

---

Research from 22 Nov 2026: Amazon UK prices on the day, plus estimates where marked.
Nothing here has been bought or chosen yet.

## Why the original parts list is weak

- **Battery life of days, not weeks (estimate).** In deep sleep the ESP32 DevKit V1 keeps its
  AMS1117 regulator, USB-serial chip and power LED running, and the DFPlayer is always on.
  Together that's tens of mA idle, so an 18650 lasts about a week doing nothing.
- **No 5V supply on battery.** The HC-SR501 needs 4.5V or more, but TP4056 OUT+ is the raw cell
  voltage, 3.7–4.2V. The DevKit's VIN regulator also needs about 1V of headroom that it doesn't get.

## Why the parts cost more than a finished box

- **Multipacks.** You pay for 5 PIRs, 3 DFPlayers and 12 MOSFETs and use one of each.
- **Dev boards are built for flexibility.** They carry USB, regulators and headers. A commercial
  bird box is one mass-produced board with a pre-loaded sound chip.
- **Amazon UK retail prices.** The same parts on AliExpress cost roughly half, with 1–3 weeks'
  delivery (estimate).

Route C costs about £46 per unit (about £65 for the cart). The XIAO, battery, speaker and SD card
are most of that.

## Merlin

Merlin (Cornell Lab) is a closed app: no public API, no plugins. You can't integrate into it, but
you can build around it:

1. **Her Merlin list becomes the playlist.** The SD card carries xeno-canto recordings of the
   species she has actually identified. Manual and free.
2. **Merlin becomes the other half of a game.** The box plays a bird, she holds up her phone, and
   Merlin's Sound ID names it. This needs clean single-species recordings (xeno-canto quality A).
3. **BirdNET is the open cousin.** Same lab, open source, non-commercial licence. BirdNET-Pi
   identifies real birds in a garden around the clock. Real integration is possible here.
   Related: the eBird API 2.0 gives recent sightings by area (free key).

## The decisions

| Decision | Options |
|---|---|
| Sounds | Generic built-in · your chosen UK birds · her Merlin list · what's being seen locally now (eBird) · what visited her garden today (BirdNET) |
| Power | 3×AAA: swapped like a TV remote, months between swaps if the DFPlayer is power-cut · LiPo + USB-C: weeks to months per charge · USB mains: no limits, enables WiFi, but needs a socket in the loo |
| Case | Gut a bought box · 3D print · project box |
| Extras | Species name on e-ink after each song (+£11–21, holds its image unpowered) · Merlin quiz card (free) |

## Packages

| # | Package | Sounds | Power | Parts | Cost | Effort | Main risk |
|---|---|---|---|---|---|---|---|
| 0 | Buy Rodukee box (B0FF52MX9W) or Acemall (B0FB31YRRG) | Generic, 9 presets | 3×AAA | none | £16–20 | none | Not UK birds, nothing of you in it |
| 1 | Buy a box and gut it | Her Merlin list | 3×AAA | Box + XIAO ESP32-C3 + DFPlayer + SD + MOSFET | ~£45 | 1 weekend | Internals unknown until opened |
| 2 | Build from scratch (route C) | Her Merlin list | LiPo, USB-C | XIAO C3, AM312, DFPlayer, CQRobot speaker, EEMB 2000mAh, IRLZ44N | ~£46/unit, ~£65 cart | 2 weekends + a case | Case quality |
| 3 | 1 or 2 plus e-ink name | as 1/2 | as 1/2 | + Waveshare 1.54" e-paper (B071HW4Z6N £10.99), or the ESP32-S3 1.54" e-paper board (B0GV417JB7 £21.11) | +£11–21 | +1 day | Fits the case? |
| 4 | WiFi "what's around now" | eBird sightings near her, from a library of ~50 UK species | USB mains | ESP32-S3 N16R8 (~£9) + MAX98357A I2S amp (~£3) + speaker + SD | ~£25–30 + plug | 2–3 weekends | Needs a socket and her WiFi |
| 5 | BirdNET-Pi garden listener + loo box plays today's visitors | Her real garden | Mains | Pi 4/5 (buy from The Pi Hut: Amazon lists a Zero 2 W at £54 and a Pi 5 at £138, both inflated) + USB mic (£6–15) + package 4 | ~£100–130 | A project, not a gift weekend | Outdoor mic, upkeep |

Package 5 also gives her a web page of her garden birds, which may be the better gift on its own.

## Constraints (from Marvin, 22 Nov)

She has WiFi, but there is no socket in the loo, so the box must run on batteries.

## WiFi on battery

WiFi is fine on battery if the box connects only briefly. Once a day it wakes on a timer,
connects for about 5 seconds and goes back to sleep. That costs under 1mAh a day (estimate),
against 2000mAh in the battery. What the daily sync makes possible:

- **Battery-low message to Marvin** (Telegram), so mum never has to think about it.
- **Play count**: shows the box is being used.
- **Firmware updates over WiFi**: fix bugs without visiting.
- **eBird "what's around now"**: the daily sync picks from the local library. Package 4 works on battery.
- **BirdNET-Pi**: the listener needs mains, but it can sit in another room by a window. The loo
  box collects "today's visitors" on its nightly sync. Package 5 works with a battery loo box.
- **Changing the sound library remotely** needs the ESP32 to own the SD card. The DFPlayer's
  SD card can't be written by the ESP32, so this means dropping the DFPlayer for an I2S amp:
  ESP32-S3 + MAX98357A + microSD module. The MAX98357A has a shutdown pin, which replaces the
  MOSFET. The cost is more firmware (decoding MP3 on the ESP32).

Streaming audio over WiFi on battery is the one thing that doesn't work.

## AliExpress prices (22 Nov 2026, GBP)

Ignore the £0.99 and £1.43 "Welcome deal" prices: they're first-order only and usually one item.

| Part | AliExpress | Amazon UK |
|---|---|---|
| Seeed XIAO ESP32-C3 | £6–10 | £14.40 |
| DFPlayer Mini | ~£1.59 (1,000+ sold) | £1.33 each in the AZDelivery 3-pack |
| AM312 PIR | ~£0.62–1 | £1.78 each in a 5-pack |
| 3W 4Ω speaker | £1–4 | £6.99 |
| 2000mAh LiPo (103450, JST) | £4.70–7.40 (low sales, ships slower) | £12.99 (EEMB) |
| 1.54" e-paper (WeAct) | £3.37 (5,000+ sold) | £10.99 |
| AO3401 P-MOSFET | ~£1 for 10 | none suitable |
| Bird chirping box with motion sensor | £8–16 | £16–20 |

- **AO3401 is surface-mount (SOT-23).** Hard for a beginner to solder without an adapter board.
- **Package 2 from AliExpress:** about £25 with e-ink, against about £46 per unit from Amazon.
- **Package 1 from AliExpress:** about £20–28.
- **Delivery:** usually 1–2 weeks to the UK (estimate). UK VAT is included at checkout.
