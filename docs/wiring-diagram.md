# Wiring

Wired and working on 21 Dec 2026. No soldering: three jumper wires, metal pin into the box, socket end on the sensor.

Hold the open box from the back with the speaker at the top. The 2x6 header is then on the right, in the same order as
the label on the back cover:

| Row from the bottom | Left | Right |
|---|---|---|
| 6 | RXD | TXD |
| 5 | SDA | GP20 |
| 4 | SCL | GP19 |
| 3 | **GND** (green wire) | GP3 (also the green LED) |
| 2 | **3V3** (red wire) | **GP2** (blue wire) |
| 1 | VSYS (not 3.3 V: keep the sensor off it) | GP1 |

The AM312 sensor, held dome up, legs down, small parts facing you: **GND, OUT, VIN** from left to right. Green goes to
GND, blue to OUT, red to VIN.

## Battery socket

The empty cream socket below the header. From Waveshare's board photo: **+ is the lower pin, nearest the screw**, - is
the upper pin, nearest the header. The speaker plug above has the same order (black above red). Not yet checked against
the LiPo's plug, so no battery goes in until it is.

## In the outer case

The wires leave through the slot in the back cover. The sensor must see the room, and the 2000mAh LiPo probably won't
fit in the white box.
