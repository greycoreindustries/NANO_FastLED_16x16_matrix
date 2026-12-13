# NANO_FastLED_16x16_matrix

A looping effects show for a **16x16 WS2811 LED matrix** driven by an **Arduino Nano (ATmega328P)**, built with [FastLED](https://github.com/FastLED/FastLED).

Eight effects rotate every 18 seconds with smooth fade transitions, and eight color palettes cross-blend at random every 9 seconds and on every effect change.

## Wiring

| Matrix / part | Arduino Nano |
|---|---|
| LED data in | **D5** |
| +5V | 5V (use a supply sized for 256 LEDs, and tie grounds together) |
| GND | GND |
| Optional button (other leg to GND) | **D2** (uses the internal pull-up) |

- LED type: WS2811, color order **GRB**, 256 LEDs.
- Layout: **serpentine** (zigzag) rows by default. If every other row looks mirrored, set `#define SERPENTINE 0` near the top of the sketch.
- Brightness is capped at `BRIGHTNESS 110` to keep current draw reasonable.
- A short press of the optional D2 button skips to the next effect.

## Effects

1. **Color Organ** - 16 harmonic columns with falling peak dots (simulated music, no microphone needed)
2. **4-Corner Interference Ripples**
3. **Corner-to-Corner Diagonal Sweeps**
4. **Rotating Pinwheel Beams**
5. **Center Radial Shockwave Rings**
6. **Expanding Diamond / Warp Tunnel**
7. **Center Core Starburst / Vortex**
8. **2D Fire** - rising flames across the grid, tinted by the active palette

## Palettes (randomly cycling)

Cyan, Amber, Fire, Ice / Cyber-Cyan, Plasma / Synthwave, Magma / Ember, Deep Ocean, Solar Gold.

## Upload with Arduino IDE

1. Install the **FastLED** library from **Tools > Manage Libraries...**.
2. Open `NANO_FastLED_16x16_matrix/NANO_FastLED_16x16_matrix.ino`.
3. Select **Tools > Board > Arduino AVR Boards > Arduino Nano** and **Processor > ATmega328P** (pick *ATmega328P (Old Bootloader)* if uploads time out on clone boards).
4. Pick your Nano's port under **Tools > Port**, then click **Upload**.

## License

MIT
