#include "daylife.h"

#if HAS_SKY_DETAIL
#include <Arduino.h>
#include "Arduino_GFX_Library.h"

using namespace daylife;
using skymath::hash32;
using skymath::mix888;
using skymath::to565;

extern Arduino_Canvas *gfx;

// Everything here is a function of the time, like the clouds: nothing to keep
// between frames, and a frame skipped (a dimmed screen) costs nothing.

static float unit(uint32_t seed) { return (hash32(seed) & 0xFFFF) / 65535.0f; }

static uint32_t to888(uint16_t c) {
  const uint32_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
  return ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
}

// What is behind a point: the sky above the horizon, the soil below it.
static uint32_t behind(int y, int16_t horizon, uint16_t ground) {
  return to888(y < horizon ? skyBackdrop(y) : ground);
}

// --- Creatures ---------------------------------------------------------------------

// A 9x7 pixel sprite drawn at scale 2 from rows of characters: X wing, o its
// spot, b body, anything else clear.
static void drawSprite(const char *const *rows, int n, int x, int y, uint16_t wing, uint16_t spot, uint16_t body) {
  for (int r = 0; r < n; r++)
    for (int k = 0; rows[r][k]; k++) {
      const char c = rows[r][k];
      if (c == 'X' || c == 'o' || c == 'b')
        gfx->fillRect(x + k * 2, y + r * 2, 2, 2, c == 'X' ? wing : c == 'o' ? spot : body);
    }
}

// Two butterflies wander over the meadow on slow loops, flapping.
static void drawButterflies(uint32_t now) {
  static const char *const kOpen[7] = {"XX.....XX", "XoX...XoX", "XXXXbXXXX", ".XXXbXXX.",
                                       "..XXbXX..", ".XX.b.XX.", ".X.....X."};
  static const char *const kShut[7] = {"...X.X...", "...XXX...", "...XbX...", "...XbX...",
                                       "....b....", "....b....", "........."};
  static const uint16_t kWing[2] = {to565(0xFFD24A), to565(0xF4F0FF)};
  static const uint16_t kSpot[2] = {to565(0xE0702A), to565(0x7AA8E8)};
  static const uint16_t kBody = to565(0x4A3A2A);
  const float t = now / 1000.0f;
  for (int i = 0; i < 2; i++) {
    const int x = LCD_WIDTH / 2 + (int)(175 * sinf(t * 0.11f + i * 2.4f) + 22 * sinf(t * 0.83f + i));
    const int y = 200 + (int)(28 * sinf(t * 0.19f + i * 1.7f) + 9 * sinf(t * 1.7f + i * 3));
    const bool open = ((now + i * 97) / 150) % 2;
    drawSprite(open ? kOpen : kShut, 7, x - 9, y - 7, kWing[i], kSpot[i], kBody);
  }
}

// Fireflies drift low over the grass and glow on and off, each on its own beat.
static void drawFireflies(uint32_t now, int16_t horizon, uint16_t ground) {
  const float t = now / 1000.0f;
  const uint32_t core = 0xE8FF8C;
  for (int i = 0; i < 8; i++) {
    const int x = 40 + (int)((i * 53 + 23 * sinf(t * 0.31f + i * 1.3f) + t * (6 + i % 3)) ) % 386;
    const int y = horizon - 40 + (int)(60 * unit(i * 7 + 1) + 14 * sinf(t * 0.47f + i * 2.2f));
    float b = sinf(t * (1.1f + 0.13f * i) + i * 2.1f);
    if (b <= 0) continue;
    b *= b;
    const uint32_t bg = behind(y, horizon, ground);
    gfx->fillRect(x - 5, y - 5, 13, 13, to565(mix888(bg, core, 0.16f * b)));
    gfx->fillRect(x - 3, y - 3, 9, 9, to565(mix888(bg, core, 0.32f * b)));
    gfx->fillRect(x - 1, y - 1, 5, 5, to565(mix888(bg, core, 0.6f * b)));
    gfx->fillRect(x, y, 3, 3, to565(mix888(bg, core, 0.7f + 0.3f * b)));
  }
}

// A flight of three crosses the sky every half minute or so, in a V, flapping.
static void drawBirds(uint32_t now, bool gulls) {
  const uint32_t kPeriod = 26000, kCross = 11000;
  const uint32_t n = now / kPeriod, in = now % kPeriod;
  if (in >= kCross) return;
  const bool rightward = n % 2;
  const float p = in / (float)kCross;
  const int x0 = rightward ? (int)(-40 + p * (LCD_WIDTH + 80)) : (int)(LCD_WIDTH + 40 - p * (LCD_WIDTH + 80));
  const int y0 = 128 + (int)(26 * unit(n * 3 + 5)) + (int)(5 * sinf(p * 9));
  const uint16_t col = gulls ? to565(0xF4F6F8) : to565(0x2C3240);
  const int back = rightward ? -1 : 1;  // the flock trails behind its leader
  for (int k = 0; k < 3; k++) {
    const int x = x0 + (k ? back * 18 : 0);
    const int y = y0 + (k == 1 ? -9 : k == 2 ? 9 : 0);
    const int wy = ((now + k * 130) / 220) % 2 ? -5 : 2;  // wings up, wings down
    for (int d = 0; d < 2; d++) {
      gfx->drawLine(x - 7, y + wy + d, x, y + d, col);
      gfx->drawLine(x, y + d, x + 7, y + wy + d, col);
    }
  }
}

// Now and then a fish leaps out of the sea and dives back in.
static void drawFish(uint32_t now, int16_t horizon, bool night) {
  const uint32_t kPeriod = 5200, kJump = 900;
  const uint32_t n = now / kPeriod, in = now % kPeriod;
  const int seaTop = horizon - 26;
  const int x0 = 50 + (int)(330 * unit(n * 11 + 3));
  const int dir = (hash32(n) & 1) ? 1 : -1;
  const uint16_t body = night ? to565(0x6C7C94) : to565(0xF09A4A);
  const uint16_t foam = night ? to565(0x5A7898) : to565(0xF0FAFF);
  // facing right; X body, e eye. Drawn at scale 2 and turned to face its way.
  static const char *const kFish[5] = {"X.....XXX.", "XX..XXXXXX", ".XXXXXXXeX", "XX..XXXXXX", "X.....XX.."};
  const int kLeap = 60;
  if (in < kJump) {
    const float p = in / (float)kJump;
    const int x = x0 + dir * (int)(p * kLeap);
    const int y = seaTop + 12 - (int)(44 * 4 * p * (1 - p));
    const int tilt = p < 0.4f ? -1 : p > 0.6f ? 1 : 0;  // nose up, level, nose down
    for (int r = 0; r < 5; r++)
      for (int k = 0; k < 10; k++) {
        const char c = kFish[r][k];
        if (c == '.') continue;
        const int px = x + (dir > 0 ? k - 5 : 4 - k) * 2, py = y + (r - 2) * 2 + tilt * (k - 5) / 2 * 2;
        gfx->fillRect(px, py, 2, 2, c == 'e' ? to565(0x10141C) : body);
      }
  }
  // a splash where it left the water and another where it goes back in
  for (int s = 0; s < 2; s++) {
    const int32_t dt = (int32_t)in - (s ? (int32_t)kJump - 80 : 0);
    if (dt < 0 || dt > 320) continue;
    const int sx = x0 + dir * (s ? kLeap : 0), r = 3 + dt / 40;
    gfx->fillRect(sx - r, seaTop + 10 - dt / 60, 3, 3, foam);
    gfx->fillRect(sx + r - 2, seaTop + 10 - dt / 60, 3, 3, foam);
    gfx->fillRect(sx - 1, seaTop + 6 - dt / 30, 3, 3, foam);
  }
}

// Sparks rise from the volcano's cracks, sway and fade into the sky.
static void drawEmbers(uint32_t now, int16_t horizon, bool night) {
  const uint32_t hot = 0xFFB040, cool = 0xE0402A;
  for (int i = 0; i < 9; i++) {
    const uint32_t kLife = 3600 + i * 170;
    const uint32_t cycle = (now + i * 911) / kLife, in = (now + i * 911) % kLife;
    const float p = in / (float)kLife;
    const int x = 60 + (int)(346 * unit(cycle * 13 + i)) + (int)(10 * sinf(p * 9 + i));
    const int y = horizon + 14 - (int)(p * (110 + 40 * unit(cycle * 5 + i)));
    const float fade = (1 - p) * (night ? 1.0f : 0.75f);
    const uint32_t bg = to888(skyBackdrop(y));
    gfx->fillRect(x, y, 3, 3, to565(mix888(bg, mix888(hot, cool, p), fade)));
  }
}

// Bats flit across the night sky in jerky loops.
static void drawBats(uint32_t now) {
  const uint16_t col = to565(0x07060C);
  const float t = now / 1000.0f;
  for (int i = 0; i < 2; i++) {
    const int x = LCD_WIDTH / 2 + (int)(190 * sinf(t * 0.23f + i * 3.1f) + 18 * sinf(t * 3.1f + i));
    const int y = 150 + (int)(30 * sinf(t * 0.41f + i * 1.9f) + 8 * sinf(t * 5.3f + i * 2));
    const bool up = ((now + i * 70) / 110) % 2;
    gfx->fillRect(x - 2, y - 2, 5, 5, col);
    gfx->fillRect(x - 2, y - 4, 1, 2, col);  // ears
    gfx->fillRect(x + 2, y - 4, 1, 2, col);
    if (up) {
      gfx->fillTriangle(x - 2, y, x - 11, y - 6, x - 8, y + 2, col);
      gfx->fillTriangle(x + 2, y, x + 11, y - 6, x + 8, y + 2, col);
    } else {
      gfx->fillTriangle(x - 2, y, x - 11, y + 5, x - 6, y + 3, col);
      gfx->fillTriangle(x + 2, y, x + 11, y + 5, x + 6, y + 3, col);
    }
  }
}

// --- Special days ------------------------------------------------------------------

// A little fir on the hills with its star and twinkling lights.
static void drawChristmasTree(uint32_t now, int16_t horizon, bool dark) {
  const int x = 74, base = horizon + 2;
  const uint16_t green = dark ? to565(0x1E4A34) : to565(0x2E7D4A), trunk = to565(0x6A4428);
  gfx->fillRect(x - 4, base - 8, 9, 10, trunk);
  gfx->fillTriangle(x, base - 40, x - 26, base - 8, x + 26, base - 8, green);
  gfx->fillTriangle(x, base - 58, x - 20, base - 28, x + 20, base - 28, green);
  gfx->fillTriangle(x, base - 72, x - 13, base - 46, x + 13, base - 46, green);
  // the star
  const uint16_t gold = to565(0xFFD84A);
  gfx->fillRect(x - 1, base - 81, 3, 11, gold);
  gfx->fillRect(x - 5, base - 77, 11, 3, gold);
  gfx->fillRect(x - 3, base - 79, 7, 7, gold);
  // the lights
  static const int8_t kLights[][2] = {{-8, -62}, {6, -56}, {-12, -44}, {1, -40}, {13, -36},
                                      {-18, -22}, {-5, -18}, {9, -14}, {20, -12}};
  static const uint32_t kColours[] = {0xFF4A4A, 0xFFD84A, 0x5AB4FF, 0xFFFFFF};
  for (int i = 0; i < 9; i++) {
    const bool on = ((now / 450) + i * 3) % 4 != 0;
    const uint32_t c = kColours[(i + now / 1800) % 4];
    const int lx = x + kLights[i][0], ly = base + kLights[i][1];
    if (on && dark) gfx->fillRect(lx - 2, ly - 2, 7, 7, to565(mix888(to888(green), c, 0.35f)));
    gfx->fillRect(lx, ly, 3, 3, on ? to565(c) : to565(mix888(c, to888(green), 0.6f)));
  }
}

// Two jack-o'-lanterns on the hills; their faces glow after dark.
static void drawPumpkins(uint32_t now, int16_t horizon, bool dark) {
  const uint16_t orange = dark ? to565(0xB8561C) : to565(0xF0862A), rib = to565(0xA04A14);
  const uint16_t stem = to565(0x4E7A2E);
  const uint32_t glow = 0xFFD040;
  static const int kX[2] = {66, 404};
  for (int i = 0; i < 2; i++) {
    const int x = kX[i], y = horizon + 4 + i * 3, w = i ? 15 : 18, h = i ? 12 : 14;
    gfx->fillEllipse(x, y, w, h, orange);
    gfx->drawFastVLine(x - w / 2, y - h + 3, 2 * h - 6, rib);
    gfx->drawFastVLine(x + w / 2, y - h + 3, 2 * h - 6, rib);
    gfx->fillRect(x - 2, y - h - 5, 4, 6, stem);
    const float flicker = dark ? 0.75f + 0.25f * sinf(now * 0.011f + i * 2) : 0;
    const uint16_t face = dark ? to565(mix888(0x2A1406, glow, flicker)) : to565(0x3A1E0A);
    gfx->fillTriangle(x - 9, y - 1, x - 3, y - 1, x - 6, y - 7, face);  // eyes
    gfx->fillTriangle(x + 3, y - 1, x + 9, y - 1, x + 6, y - 7, face);
    gfx->fillRect(x - 9, y + 3, 18, 4, face);  // a jagged grin
    gfx->fillRect(x - 6, y + 3, 3, 2, orange);
    gfx->fillRect(x + 3, y + 3, 3, 2, orange);
    gfx->fillRect(x - 2, y + 5, 3, 2, orange);
  }
}

// Valentine's Day: hearts drift up from the ground and fade into the sky.
static void drawHearts(uint32_t now, int16_t horizon) {
  static const char *const kHeart[6] = {".XX.XX.", "XXXXXXX", "XXXXXXX", ".XXXXX.", "..XXX..", "...X..."};
  const uint32_t pink = 0xFF6E9E;
  for (int i = 0; i < 5; i++) {
    const uint32_t kLife = 6500;
    const uint32_t cycle = (now + i * 1300) / kLife, in = (now + i * 1300) % kLife;
    const float p = in / (float)kLife;
    const int x = 40 + (int)(386 * unit(cycle * 17 + i)) + (int)(12 * sinf(p * 7 + i));
    const int y = horizon + 50 - (int)(p * 170);
    const float a = p < 0.15f ? p / 0.15f : (1 - p) / 0.85f;
    const uint16_t c = to565(mix888(to888(skyBackdrop(y)), pink, a));
    for (int r = 0; r < 6; r++)
      for (int k = 0; k < 7; k++)
        if (kHeart[r][k] == 'X') gfx->fillRect(x + k * 2, y + r * 2, 2, 2, c);
  }
}

// New Year: rockets rise and burst into rings of sparks that fall and fade.
static void drawFireworks(uint32_t now, int16_t horizon) {
  static const uint32_t kColours[] = {0xFF5A5A, 0xFFD84A, 0x6AD0FF, 0xB48CFF, 0x7CFF9A, 0xFFFFFF};
  for (int s = 0; s < 3; s++) {
    const uint32_t kPeriod = 2600;
    const uint32_t t = now + s * 870, n = t / kPeriod, in = t % kPeriod;
    const int bx = 70 + (int)(326 * unit(n * 31 + s)), by = 118 + (int)(50 * unit(n * 7 + s));
    const uint32_t col = kColours[hash32(n * 3 + s) % 6];
    if (in < 600) {  // the rocket's trail
      const float p = in / 600.0f;
      const int y = horizon - (int)((horizon - by) * p);
      gfx->fillRect(bx - 1, y, 3, 6, to565(mix888(to888(skyBackdrop(y)), 0xFFE8B0, 0.8f)));
      continue;
    }
    const float p = (in - 600) / 2000.0f;
    const float r = 62 * (1 - (1 - p) * (1 - p)), drop = 30 * p * p;
    const float fade = 1 - p;
    for (int k = 0; k < 20; k++) {
      const float a = k * 0.31416f;
      const int x = bx + (int)(cosf(a) * r), y = by + (int)(sinf(a) * r + drop);
      const uint32_t bg = to888(skyBackdrop(y));
      gfx->fillRect(x - 2, y - 2, 4, 4, to565(mix888(bg, col, fade)));
      const int tx = bx + (int)(cosf(a) * r * 0.8f), ty = by + (int)(sinf(a) * r * 0.8f + drop * 0.8f);
      gfx->fillRect(tx, ty, 2, 2, to565(mix888(bg, col, fade * 0.45f)));
    }
  }
}

void lifeDraw(const SkyFrame &sky, uint8_t biome, uint32_t now, int16_t horizon, uint16_t ground) {
  const Holiday hol = sky.month ? holidayOn(sky.month, sky.day) : HOL_NONE;
  const bool dark = sky.light.daylight < 0.5f;
  if (hol == HOL_CHRISTMAS) drawChristmasTree(now, horizon, dark);
  if (hol == HOL_HALLOWEEN) drawPumpkins(now, horizon, dark);

  const bool wet = sky.weather.kind >= skymath::W_RAIN && sky.weather.amount > 0.3f;
  const uint8_t out = crittersOut(biome, sky.light.daylight, wet, hol);
  if (out & critterBit(CR_FISH)) drawFish(now, horizon, dark);
  if (out & critterBit(CR_EMBER)) drawEmbers(now, horizon, dark);
  if (out & critterBit(CR_FIREFLY)) drawFireflies(now, horizon, ground);
  if (out & critterBit(CR_BUTTERFLY)) drawButterflies(now);
  if (out & critterBit(CR_BIRD)) drawBirds(now, biome == 1);
  if (out & critterBit(CR_BAT)) drawBats(now);

  if (hol == HOL_VALENTINE && !wet) drawHearts(now, horizon);
  if (sky.month && fireworksAt(sky.month, sky.day, sky.minute)) drawFireworks(now, horizon);
}
#endif
