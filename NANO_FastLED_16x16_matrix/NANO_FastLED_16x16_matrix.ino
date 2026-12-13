#include "FastLED.h"

// NANO_FastLED_16x16_matrix - 16x16 effects show (Color Organ, corner & center effects)
// Original sketch backed up in ..\backup-NANO_FastLED_16x16_matrix\
// Kept from original: LED pin 5, WS2811 GRB, TypicalLEDStrip correction, 256 LEDs,
// button wired on D2 (INPUT_PULLUP) - short press = next effect.

#define NUM_LEDS 256
CRGB leds[NUM_LEDS];
#define PIN 5
#define BUTTON_PIN 2          // original set pinMode(2, INPUT_PULLUP); (#define BUTTON 36 was invalid on a Nano)

#define BRIGHTNESS 110        // global cap (original had none)
#define SERPENTINE 1          // 1 = zigzag rows (typical 16x16 panel), 0 = progressive rows

#define EFFECT_MS   18000UL   // time per effect
#define FADE_MS     700       // fade out / fade in length
#define PALETTE_MS  9000UL    // time per random palette

const uint8_t NUM_EFFECTS = 8;

// ---------------- Palettes (PROGMEM) ----------------
DEFINE_GRADIENT_PALETTE(gpCyan)      { 0,0,0,0,  80,0,40,70,  160,0,200,255,  220,120,255,255,  255,255,255,255 };
DEFINE_GRADIENT_PALETTE(gpAmber)     { 0,0,0,0,  80,60,20,0,  160,255,120,0,  220,255,190,40,  255,255,240,180 };
DEFINE_GRADIENT_PALETTE(gpFire)      { 0,0,0,0,  64,120,0,0,  128,230,40,0,  192,255,160,0,  255,255,255,180 };
DEFINE_GRADIENT_PALETTE(gpIce)       { 0,0,0,10,  70,0,20,90,  140,0,120,255,  200,0,255,230,  255,220,255,255 };
DEFINE_GRADIENT_PALETTE(gpMagma)     { 0,0,0,0,  60,40,0,0,  130,160,10,0,  190,255,70,0,  230,255,150,20,  255,255,230,120 };
DEFINE_GRADIENT_PALETTE(gpPlasma)    { 0,0,0,0,  64,60,0,120,  128,220,0,160,  192,255,40,200,  255,0,230,255 };
DEFINE_GRADIENT_PALETTE(gpOcean)     { 0,0,0,4,  80,0,10,60,  160,0,60,140,  220,0,160,200,  255,140,230,255 };
DEFINE_GRADIENT_PALETTE(gpGold)      { 0,0,0,0,  80,50,20,0,  160,200,120,0,  220,255,200,40,  255,255,250,200 };

const TProgmemRGBGradientPaletteRef PALETTES[] PROGMEM = {
  gpCyan, gpAmber, gpFire, gpIce, gpPlasma, gpMagma, gpOcean, gpGold
};
const uint8_t NUM_PALETTES = 8;

CRGBPalette16 currentPalette;
CRGBPalette16 targetPalette;
uint8_t palIdx = 0;

uint8_t effect = 0;
uint8_t nextEffect = 0;
uint32_t effectStart = 0, paletteStart = 0;
bool fadingOut = false;
uint8_t fadeLevel = 255;

uint8_t peaks[16];
uint8_t gHue = 0;

// ---------------- helpers ----------------
inline uint16_t XY(uint8_t x, uint8_t y) {
#if SERPENTINE
  return (y & 1) ? ((uint16_t)y * 16 + (15 - x)) : ((uint16_t)y * 16 + x);
#else
  return (uint16_t)y * 16 + x;
#endif
}

inline uint8_t dist8(int8_t dx, int8_t dy) {
  // octagonal approximation of sqrt(dx^2+dy^2), scaled ~x16
  uint8_t ax = abs(dx), ay = abs(dy);
  uint8_t mn = min(ax, ay), mx = max(ax, ay);
  return mx * 15 + mn * 7;
}

void pickNewPalette() {
  uint8_t n;
  do { n = random8(NUM_PALETTES); } while (n == palIdx);
  palIdx = n;
  targetPalette = CRGBPalette16((TProgmemRGBGradientPaletteRef)pgm_read_ptr(&PALETTES[palIdx]));
}

// ---------------- effects ----------------
// 0: Color Organ - 16 harmonic columns with falling peak dots (simulated multi-zone music)
void fxColorOrgan(uint32_t t) {
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  uint8_t tt = t >> 2;
  uint8_t beat = beatsin8(23, 120, 255);            // global "kick" pulse
  for (uint8_t x = 0; x < 16; x++) {
    uint8_t a = sin8(tt * 2 + x * 19);
    uint8_t b = sin8(tt * 3 + 255 - x * 31 + 60);
    uint8_t c = sin8(tt + x * 7 + (t >> 6));
    uint16_t v = ((uint16_t)a + b + c) / 3;          // 0..255
    // shape: bass heavier on the left, treble on the right, breathing
    v = scale8(v, beat);
    uint8_t env = 255 - scale8(abs((int8_t)(x * 16) - (int8_t)sin8(t >> 4)), 60);
    v = scale8(v, env);
    v = scale8(v, v);                                // exaggerate peaks
    uint8_t h = v >> 4;                              // 0..15 rows
    for (uint8_t i = 0; i < h; i++) {
      uint8_t y = 15 - i;
      leds[XY(x, y)] = ColorFromPalette(currentPalette, 40 + i * 14, 255);
    }
    if (h > peaks[x]) peaks[x] = h; else if (peaks[x] > 0 && ((t >> 5) & 1) && (x & 1) == ((t >> 6) & 1)) peaks[x]--;
    if (peaks[x] > 0) leds[XY(x, 15 - (peaks[x] - 1))] = ColorFromPalette(currentPalette, 255, 200);
  }
}

// 1: 4-Corner Interference Ripples
void fxCornerRipples(uint32_t t) {
  uint8_t p1 = t >> 2, p2 = t >> 3;
  for (uint8_t y = 0; y < 16; y++) {
    for (uint8_t x = 0; x < 16; x++) {
      uint8_t d0 = dist8(x * 16, y * 16) >> 4;
      uint8_t d1 = dist8((15 - x) * 16, y * 16) >> 4;
      uint8_t d2 = dist8(x * 16, (15 - y) * 16) >> 4;
      uint8_t d3 = dist8((15 - x) * 16, (15 - y) * 16) >> 4;
      uint8_t s = (sin8(d0 * 22 - p1) >> 1) + (sin8(d3 * 22 - p1) >> 1);
      s = scale8(s, 160) + scale8((sin8(d1 * 18 - p2) >> 1) + (sin8(d2 * 18 - p2) >> 1), 96);
      s = scale8(s, s);
      leds[XY(x, y)] = ColorFromPalette(currentPalette, s + gHue, s);
    }
  }
}

// 2: Corner-to-Corner Diagonal Sweeps
void fxDiagonalSweep(uint32_t t) {
  uint8_t p = t >> 3;
  uint8_t q = t >> 4;
  for (uint8_t y = 0; y < 16; y++) {
    for (uint8_t x = 0; x < 16; x++) {
      uint8_t dA = (x + y) * 8;             // diagonal from top-left corner
      uint8_t dB = (x + (15 - y)) * 8;      // diagonal from bottom-left corner
      uint8_t a = sin8(dA * 3 - p * 2);
      uint8_t b = sin8(dB * 3 + q * 2);
      a = scale8(a, a); b = scale8(b, b);
      uint8_t v = qadd8(a, scale8(b, 180));
      leds[XY(x, y)] = ColorFromPalette(currentPalette, (dA >> 1) + gHue + (b >> 2), v);
    }
  }
}

// 3: Rotating Pinwheel Beams (radiating from the corners/edges through the center)
void fxPinwheel(uint32_t t) {
  uint8_t rot = t >> 4;
  for (uint8_t y = 0; y < 16; y++) {
    for (uint8_t x = 0; x < 16; x++) {
      int8_t dx = (int8_t)(x * 2) - 15;
      int8_t dy = (int8_t)(y * 2) - 15;
      uint8_t ang = atan2_approx(dy, dx);              // 0..255 around center
      uint8_t r = dist8(dx * 8, dy * 8) >> 4;
      uint8_t w = sin8((uint8_t)(ang * 3) + rot * 2 - r * 3);  // 3 curved arms, spiral twist
      w = scale8(w, w);
      w = scale8(w, qadd8(r * 6, 60));                 // brighter toward corners
      leds[XY(x, y)] = ColorFromPalette(currentPalette, ang + gHue + r * 2, w);
    }
  }
}

// cheap integer atan2 -> 0..255
uint8_t atan2_approx(int8_t y, int8_t x) {
  uint8_t ax = abs(x), ay = abs(y);
  uint8_t a;
  if (ax >= ay) a = ay ? (uint8_t)(((uint16_t)ay * 32) / ax) : 0;
  else          a = 64 - (uint8_t)(((uint16_t)ax * 32) / ay);
  if (x < 0) a = 128 - a;
  if (y < 0) a = (uint8_t)(0 - a);
  return a;
}

// 4: Center Radial Shockwave Rings
void fxShockwave(uint32_t t) {
  uint8_t p = t >> 2;
  uint8_t pulse = beatsin8(15, 160, 255);
  for (uint8_t y = 0; y < 16; y++) {
    for (uint8_t x = 0; x < 16; x++) {
      int8_t dx = (int8_t)(x * 2) - 15;
      int8_t dy = (int8_t)(y * 2) - 15;
      uint8_t r = dist8(dx * 8, dy * 8) >> 3;         // ~0..170
      uint8_t w = sin8(r * 5 - p * 2);
      w = scale8(w, w); w = scale8(w, w);              // narrow bright rings
      uint8_t core = qsub8(255, r * 3);                 // glowing core
      core = scale8(core, pulse) >> 1;
      uint8_t v = qadd8(w, core);
      leds[XY(x, y)] = ColorFromPalette(currentPalette, r + gHue, v);
    }
  }
}

// 5: Expanding Diamond / Warp Tunnel from center
void fxDiamond(uint32_t t) {
  uint8_t p = t >> 3;
  for (uint8_t y = 0; y < 16; y++) {
    for (uint8_t x = 0; x < 16; x++) {
      uint8_t ax = abs((int8_t)(x * 2) - 15);
      uint8_t ay = abs((int8_t)(y * 2) - 15);
      uint8_t d = ax + ay;                             // diamond distance 0..30
      uint8_t w = sin8(d * 24 - p * 3);
      w = scale8(w, w);
      // warp streaks: angular modulation
      uint8_t ang = atan2_approx((int8_t)(y * 2) - 15, (int8_t)(x * 2) - 15);
      uint8_t streak = sin8(ang * 4 + (t >> 5));
      w = scale8(w, 150 + (streak >> 1));
      leds[XY(x, y)] = ColorFromPalette(currentPalette, d * 8 - p + gHue, w);
    }
  }
}

// 6: Center Core Starburst / Vortex
void fxVortex(uint32_t t) {
  uint8_t rot = t >> 4;
  uint8_t p = t >> 3;
  for (uint8_t y = 0; y < 16; y++) {
    for (uint8_t x = 0; x < 16; x++) {
      int8_t dx = (int8_t)(x * 2) - 15;
      int8_t dy = (int8_t)(y * 2) - 15;
      uint8_t ang = atan2_approx(dy, dx);
      uint8_t r = dist8(dx * 8, dy * 8) >> 4;
      uint8_t rays = sin8(ang * 6 - rot * 3 + r * 5);  // 6 arms spiralling outward
      rays = scale8(rays, rays);
      uint8_t ring = sin8(r * 20 - p * 2);
      ring = scale8(ring, ring);
      uint8_t v = scale8(rays, 120 + (ring >> 1)) + (ring >> 2);
      v = qadd8(v, qsub8(120, r * 12));                 // hot core
      leds[XY(x, y)] = ColorFromPalette(currentPalette, ang + r * 4 + gHue, v);
    }
  }
}

// 7: 2D Fire (kept from the original's Fire / customFire, now palette-tinted & rising properly)
uint8_t heat[16][16];   // [x][y], y=0 bottom
void fxFire(uint32_t t) {
  for (uint8_t x = 0; x < 16; x++) {
    for (uint8_t y = 0; y < 16; y++) heat[x][y] = qsub8(heat[x][y], random8(0, 22));
    for (uint8_t y = 15; y >= 2; y--) heat[x][y] = ((uint16_t)heat[x][y - 1] * 2 + heat[x][y - 2]) / 3;
    if (random8() < 110) {
      uint8_t y = random8(2);
      heat[x][y] = qadd8(heat[x][y], random8(170, 255));
    }
    // sideways diffusion
    for (uint8_t y = 0; y < 16; y++) {
      uint8_t l = heat[(x + 15) & 15][y], rr = heat[(x + 1) & 15][y];
      heat[x][y] = ((uint16_t)heat[x][y] * 2 + ((l + rr) >> 1)) / 3;
    }
    for (uint8_t y = 0; y < 16; y++) {
      uint8_t h = heat[x][y];
      leds[XY(x, 15 - y)] = ColorFromPalette(currentPalette, h, h);
    }
  }
}

void renderEffect(uint8_t e, uint32_t t) {
  switch (e) {
    case 0: fxColorOrgan(t); break;
    case 1: fxCornerRipples(t); break;
    case 2: fxDiagonalSweep(t); break;
    case 3: fxPinwheel(t); break;
    case 4: fxShockwave(t); break;
    case 5: fxDiamond(t); break;
    case 6: fxVortex(t); break;
    default: fxFire(t); break;
  }
}

void startSwitch(uint8_t n) {
  nextEffect = n % NUM_EFFECTS;
  fadingOut = true;
}

// ---------------- setup / loop ----------------
void setup() {
  FastLED.addLeds<WS2811, PIN, GRB>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
  FastLED.setBrightness(BRIGHTNESS);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  random16_set_seed(analogRead(A0) ^ (analogRead(A1) << 5) ^ 0xACE1);
  palIdx = random8(NUM_PALETTES);
  currentPalette = CRGBPalette16((TProgmemRGBGradientPaletteRef)pgm_read_ptr(&PALETTES[palIdx]));
  targetPalette = currentPalette;
  effect = random8(NUM_EFFECTS);
  effectStart = paletteStart = millis();
}

void loop() {
  uint32_t now = millis();
  static uint32_t lastFrame = 0;
  if (now - lastFrame < 16) return;       // ~60 fps cap
  lastFrame = now;

  // button: short press -> next effect (debounced)
  static bool btnPrev = true;
  static uint32_t btnTime = 0;
  bool btn = digitalRead(BUTTON_PIN);
  if (btnPrev && !btn && now - btnTime > 250 && !fadingOut) { startSwitch(effect + 1); btnTime = now; }
  btnPrev = btn;

  // auto-cycle effects
  if (!fadingOut && now - effectStart > EFFECT_MS) startSwitch(effect + 1);

  // smooth fade out / in transition
  static uint32_t fadeT = 0;
  uint16_t step = (uint32_t)255 * (now - fadeT) / FADE_MS;
  if (fadingOut) {
    if (step > 0) { fadeT = now; fadeLevel = qsub8(fadeLevel, max((uint16_t)1, step)); }
    if (fadeLevel == 0) {
      fadingOut = false;
      effect = nextEffect;
      effectStart = now;
      memset(peaks, 0, sizeof(peaks));
      memset(heat, 0, sizeof(heat));
      pickNewPalette();                   // new random palette with each effect change
    }
  } else if (fadeLevel < 255) {
    if (step > 0) { fadeT = now; fadeLevel = qadd8(fadeLevel, max((uint16_t)1, step)); }
  } else fadeT = now;

  // random palette cycling in between
  if (now - paletteStart > PALETTE_MS) { paletteStart = now; pickNewPalette(); }

  EVERY_N_MILLISECONDS(20) { nblendPaletteTowardPalette(currentPalette, targetPalette, 10); }
  EVERY_N_MILLISECONDS(60) { gHue++; }

  renderEffect(effect, now);
  if (fadeLevel < 255) nscale8(leds, NUM_LEDS, fadeLevel);
  FastLED.show();
}
