#include "sky.h"

#if HAS_SKY_DETAIL
#include <Arduino.h>
#include "Arduino_GFX_Library.h"
#include "clockzone.h"

using namespace skymath;

extern Arduino_Canvas *gfx;

static int forcedMinute_ = -1;
static int forcedWeather_ = -1;
static float forcedPhase_ = -1;
static int forcedMonth_ = 0, forcedDay_ = 0;
static int forcedBiome_ = -1;

static uint32_t lastTop_ = 0x0C1224, lastBottom_ = 0x1E2646;
static int16_t lastHorizon_ = LCD_HEIGHT / 2;

// What SKY? reports
static float shownMinute_ = 0, shownPhase_ = 0;
static WeatherNow shownWeather_ = {W_CLEAR, 1, 0};
static int shownMonth_ = 0, shownDay_ = 0;

// The arc the sun and the moon follow: from the left edge low over the hills to
// the right one, peaking under the status line.
static const int16_t kArcHalfWidth = 193, kArcPeakY = 150, kArcBaseAbove = 10;
static const int kSunR = 22, kMoonR = 18;

static uint32_t to888(uint16_t c) {
  const uint32_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
  return ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
}

static uint32_t skyAt(int y) {
  return mix888(lastTop_, lastBottom_, (float)y / lastHorizon_);
}

uint16_t skyBackdrop(int16_t y) { return to565(skyAt(y < lastHorizon_ ? y : lastHorizon_)); }

int skyForcedMinute() { return forcedMinute_; }
int skyForcedBiome() { return forcedBiome_; }
bool skyForced() { return forcedMinute_ >= 0 || forcedWeather_ >= 0 || forcedMonth_ || forcedBiome_ >= 0; }

// --- Stars -------------------------------------------------------------------------

struct Star {
  int16_t x, y;
  float bright, phase, speed;
  bool big;
};
static const int kStars = 54;
static Star stars_[kStars];
static int16_t starsFor_ = -1;  // the horizon they were placed for

static void placeStars(int16_t horizon) {
  uint32_t h = 0xC0FFEE;
  for (int n = 0; n < kStars;) {
    h = hash32(h + 1);
    const int x = 10 + (int)(h % (LCD_WIDTH - 20));
    const int y = 6 + (int)((h >> 12) % (uint32_t)(horizon - 46));
    const int dx = x - LCD_WIDTH / 2, dy = y - LCD_HEIGHT / 2;
    if (dx * dx + dy * dy > 222 * 222) continue;  // off the round panel
    Star &s = stars_[n++];
    s.x = x;
    s.y = y;
    s.bright = 0.45f + (float)((h >> 4) % 56) / 100.0f;
    s.phase = (float)((h >> 20) % 628) / 100.0f;
    s.speed = 0.0015f + (float)((h >> 8) % 30) / 10000.0f;
    s.big = n % 9 == 0;
  }
  starsFor_ = horizon;
}

static uint32_t shootStart_ = 0, shootNext_ = 0;
static int16_t shootX_, shootY_;
static int8_t shootDir_;

static void drawStars(float alpha, uint32_t now, int16_t horizon) {
  if (starsFor_ != horizon) placeStars(horizon);
  if (alpha < 0.03f) return;
  for (const Star &s : stars_) {
    const float a = alpha * s.bright * (0.55f + 0.45f * sinf(now * s.speed + s.phase));
    if (a < 0.06f) continue;
    const uint16_t c = to565(mix888(skyAt(s.y), 0xFFFFFF, a));
    if (s.big) {
      const int arm = a > 0.6f ? 3 : 2;
      gfx->fillRect(s.x - 1, s.y - 1, 2, 2, c);
      gfx->drawFastHLine(s.x - arm, s.y, arm * 2, c);
      gfx->drawFastVLine(s.x, s.y - arm, arm * 2, c);
    } else {
      gfx->fillRect(s.x, s.y, a > 0.5f ? 2 : 1, a > 0.5f ? 2 : 1, c);
    }
  }

  // now and then a shooting star, on clear nights
  if (alpha < 0.8f) return;
  if (!shootNext_) shootNext_ = now + 8000 + random(20000);
  if ((int32_t)(now - shootNext_) >= 0) {
    shootStart_ = now;
    shootNext_ = now + 15000 + random(30000);
    shootDir_ = random(2) ? 1 : -1;
    shootX_ = shootDir_ > 0 ? 70 + random(160) : 236 + random(160);
    shootY_ = 20 + random(70);
  }
  const uint32_t t = now - shootStart_;
  if (!shootStart_ || t > 650) return;
  const float hx = shootX_ + shootDir_ * 0.34f * t, hy = shootY_ + 0.12f * t;
  const float fade = t < 450 ? 1.0f : (650 - t) / 200.0f;
  for (int k = 0; k < 6; k++) {  // the tail, dimmer towards its end
    const float x0 = hx - shootDir_ * 9.0f * k, y0 = hy - 3.2f * k;
    const float x1 = x0 - shootDir_ * 9.0f, y1 = y0 - 3.2f;
    gfx->drawLine((int)x0, (int)y0, (int)x1, (int)y1, to565(mix888(skyAt((int)y0), 0xFFFFFF, fade * (1.0f - k / 6.0f))));
  }
  gfx->fillRect((int)hx - 1, (int)hy - 1, 2, 2, to565(mix888(skyAt((int)hy), 0xFFFFFF, fade)));
}

// --- Sun and moon ------------------------------------------------------------------

static void halo(int x, int y, int r, uint32_t col, float k) {
  gfx->fillCircle(x, y, r, to565(mix888(skyAt(y), col, k)));
}

// orange low over the hills, pale yellow high up
static uint32_t sunColor(float alt) { return mix888(0xFF8A40, 0xFFF0B0, alt * 1.6f > 1 ? 1 : alt * 1.6f); }

static void drawSun(const Point &p, float path, float hide) {
  const float alt = sinf(path * 3.14159265f);
  const uint32_t col = sunColor(alt);
  const float vis = 1.0f - hide;
  static const uint8_t kRing[] = {26, 20, 14, 9, 5};
  for (int i = 0; i < 5; i++) halo(p.x, p.y, kSunR + kRing[i], col, (0.05f + 0.06f * i) * vis);
  gfx->fillCircle(p.x, p.y, kSunR, to565(mix888(skyAt(p.y), col, vis)));
}

// craters: centre offset and radius, on an 18 px moon
static const int8_t kCraters[][3] = {{-6, -5, 4}, {5, 4, 3}, {-2, 9, 2}, {7, -8, 2}, {-9, 5, 2}};

static void drawMoon(const Point &p, float phase, float hide) {
  const float lit = (1.0f - cosf(phase * 6.2831853f)) / 2;  // fraction of the disc lit
  const float vis = 1.0f - hide;
  const uint32_t moon = 0xE8EEF5, crater = 0xB4BECE;
  halo(p.x, p.y, kMoonR + 12, 0xC8D4F0, 0.08f * lit * vis);
  halo(p.x, p.y, kMoonR + 6, 0xC8D4F0, 0.16f * lit * vis);
  gfx->fillCircle(p.x, p.y, kMoonR, to565(mix888(skyAt(p.y), 0x8C98B4, 0.25f * vis)));  // earthshine
  const uint16_t moon565 = to565(mix888(skyAt(p.y), moon, vis)), crater565 = to565(mix888(skyAt(p.y), crater, vis));
  for (int dy = -kMoonR; dy <= kMoonR; dy++) {
    const float w = sqrtf((kMoonR + 0.5f) * (kMoonR + 0.5f) - dy * dy);
    float x0, x1;
    moonLitRow(phase, w, x0, x1);
    const int a = (int)lroundf(x0), b = (int)lroundf(x1);
    if (b <= a) continue;
    gfx->drawFastHLine(p.x + a, p.y + dy, b - a, moon565);
    for (const auto &c : kCraters) {  // the craters, only where the light falls
      const int cy = dy - c[1];
      if (cy < -c[2] || cy > c[2]) continue;
      const int cw = (int)sqrtf((float)(c[2] * c[2] - cy * cy));
      const int ca = max(a, c[0] - cw), cb = min(b, c[0] + cw + 1);
      if (cb > ca) gfx->drawFastHLine(p.x + ca, p.y + dy, cb - ca, crater565);
    }
  }
}

// --- Clouds ------------------------------------------------------------------------

struct CloudDef {
  int16_t offset;  // where it starts along its loop
  int16_t y;
  uint8_t scale;   // tenths
  uint8_t speed;   // px per 10 s
};
// The first two are out on clear days; the rest join as the cloud thickens.
// They keep under the status line, out of the way of the text at the top.
static const CloudDef kClouds[] = {
    {0, 150, 10, 120},  {260, 186, 8, 90},  {130, 132, 7, 70}, {390, 170, 12, 150},
    {60, 198, 11, 170}, {320, 140, 9, 110}, {200, 162, 6, 60},
};

static void puff(int x, int y, float s, uint16_t c) {
  gfx->fillRoundRect(x - (int)(30 * s), y - (int)(4 * s), (int)(60 * s), (int)(15 * s), (int)(7 * s), c);
  gfx->fillCircle(x - (int)(14 * s), y - (int)(3 * s), (int)(11 * s), c);
  gfx->fillCircle(x + (int)(2 * s), y - (int)(9 * s), (int)(14 * s), c);
  gfx->fillCircle(x + (int)(17 * s), y - (int)(2 * s), (int)(10 * s), c);
}

static void drawClouds(const SkyFrame &f, uint32_t now) {
  static const uint8_t kCount[W_COUNT] = {2, 5, 7, 6, 7};
  const int n = kCount[f.weather.kind];
  const Light &L = f.light;
  uint32_t lit = mix888(mix888(f.bottom, 0x8890B0, 0.35f), 0xFFFFFF, L.daylight);
  lit = mix888(lit, 0xFFB088, L.warm * 0.55f);
  const uint32_t heavy = mix888(0x2A3040, f.weather.kind == W_STORM ? 0x5A606C : 0x9AA0AA, L.daylight);
  lit = mix888(lit, heavy, f.overcast * 0.9f);
  lit = mix888(lit, 0xF0F0FF, f.flash * 0.6f);
  const uint16_t litC = to565(lit), shadeC = to565(mix888(lit, 0x404858, 0.28f));
  const int loop = LCD_WIDTH + 160;
  for (int i = 0; i < n; i++) {
    const CloudDef &c = kClouds[i];
    const int x = (int)((c.offset + (uint64_t)now * c.speed / 10000) % loop) - 80;
    const float s = c.scale / 10.0f;
    puff(x, c.y + 3, s, shadeC);  // the underside, a little darker
    puff(x, c.y, s, litC);
  }
}

// --- The sky -----------------------------------------------------------------------

static uint32_t boltAt_ = 0, boltNext_ = 0, boltSeed_ = 0;

SkyFrame skyDrawBack(uint8_t biome, uint32_t now, bool night, uint32_t epoch, int16_t horizon) {
  struct tm t = {};
  bool clock = clockLocalTime(epoch, t);
  if (clock && forcedMonth_) {  // SKYDATE: the same time on another day of the year
    epoch = clockCivilEpoch(t.tm_year + 1900, forcedMonth_, forcedDay_, t.tm_hour, t.tm_min, t.tm_sec);
    clock = clockLocalTime(epoch, t);
  }
  const float clockMinute = forcedMinute_ >= 0 ? forcedMinute_
                            : clock ? t.tm_hour * 60 + t.tm_min + t.tm_sec / 60.0f : 13 * 60;
  float minute = clockMinute;
  // the pet asleep in the daytime: the sky of late evening, as with the lights out
  // (a time fixed with SKY is shown as it is)
  if (night && sunPath(minute) >= 0 && forcedMinute_ < 0) minute = 22 * 60 + 30;

  SkyFrame f;
  f.light = lightAt(minute);
  f.minute = (int16_t)minute;
  f.month = clock ? t.tm_mon + 1 : 0;
  f.day = clock ? t.tm_mday : 0;
  if (clock) {  // the weather goes by the real time, lights out or not
    const uint32_t local = clockLocalDay(epoch) * 1440 + (uint32_t)clockMinute;
    f.weather = weatherAt(local, biome, t.tm_mon + 1);
  } else {
    f.weather = {W_CLEAR, 1, 0};
  }
  if (forcedWeather_ >= 0) f.weather = {(Weather)forcedWeather_, 1, 120};
  f.overcast = overcastOf(f.weather);

  // lightning: a double flicker every 6 to 18 s while the storm is at its height
  f.flash = 0;
  if (f.weather.kind == W_STORM && f.weather.amount > 0.5f) {
    if (!boltNext_) boltNext_ = now + 3000 + random(6000);
    if ((int32_t)(now - boltNext_) >= 0) {
      boltAt_ = now;
      boltSeed_ = random(0x7FFFFFFF);
      boltNext_ = now + 6000 + random(12000);
    }
    const uint32_t dt = now - boltAt_;
    if (boltAt_) f.flash = dt < 90 ? 1.0f : dt < 160 ? 0.0f : dt < 260 ? 0.6f : 0.0f;
  }

  f.top = overcast888(f.light.top, f.overcast);
  f.bottom = overcast888(f.light.bottom, f.overcast);
  f.top = mix888(f.top, 0xE8E4FF, f.flash * 0.55f);
  f.bottom = mix888(f.bottom, 0xE8E4FF, f.flash * 0.45f);
  lastTop_ = f.top;
  lastBottom_ = f.bottom;
  lastHorizon_ = horizon;
  shownMinute_ = minute;
  shownWeather_ = f.weather;
  shownMonth_ = f.month;
  shownDay_ = f.day;

  for (int y = 0; y < horizon; y += 4)
    gfx->fillRect(0, y, LCD_WIDTH, min(4, horizon - y), to565(skyAt(y + 2)));

  float starAlpha = f.light.stars * (1.0f - f.overcast * 1.4f);
  drawStars(starAlpha < 0 ? 0 : starAlpha, now, horizon);

  // the sun shows through thin cloud and hides behind thick
  const float hide = f.overcast * 1.6f > 1 ? 1 : f.overcast * 1.6f;
  f.orbUp = false;
  const float sp = sunPath(minute), mp = moonPath(minute);
  const float phase = forcedPhase_ >= 0 ? forcedPhase_ : clock ? moonPhase(epoch) : 0.5f;
  shownPhase_ = phase;
  if (hide < 1) {
    if (sp >= 0) {
      const Point p = arcPoint(sp, LCD_WIDTH / 2, kArcHalfWidth, horizon - kArcBaseAbove, kArcPeakY);
      drawSun(p, sp, hide);
      f.orbUp = true;
      f.orbX = p.x;
      f.orbColor = sunColor(sinf(sp * 3.14159265f));
    } else if (mp >= 0) {
      const Point p = arcPoint(mp, LCD_WIDTH / 2, kArcHalfWidth, horizon - kArcBaseAbove, kArcPeakY);
      drawMoon(p, phase, hide);
      const float lit = (1.0f - cosf(phase * 6.2831853f)) / 2;
      f.orbUp = lit > 0.25f;
      f.orbX = p.x;
      f.orbColor = mix888(f.bottom, 0xD8E0F0, lit * 0.8f);
    }
  }

  drawClouds(f, now);
  return f;
}

// --- The ground --------------------------------------------------------------------

uint16_t skyTint(const SkyFrame &f, uint16_t day565) {
  const uint32_t day = to888(day565);
  uint32_t c = mix888(mix888(day, 0x161C30, 9 / 16.0f), day, f.light.daylight);
  c = mix888(c, 0xFF9A60, f.light.warm * 0.18f);
  c = overcast888(c, f.overcast * 0.5f);
  c = mix888(c, 0xE8E4FF, f.flash * 0.3f);
  return to565(c);
}

uint16_t skyGround(const SkyFrame &f, uint16_t day565) {
  uint32_t c = to888(skyTint(f, day565));
  const WeatherNow &w = f.weather;
  if (w.kind == W_RAIN || w.kind == W_STORM) c = mix888(c, 0x202838, 0.2f * w.amount);
  if (w.kind == W_SNOW) {  // settles over an hour and a half
    const float cover = (w.minuteIn / 90.0f > 1 ? 1 : w.minuteIn / 90.0f) * 0.7f * w.amount;
    c = mix888(c, mix888(0x3A4466, 0xF2F6FC, f.light.daylight), cover);
  }
  return to565(c);
}

void skyDrawGlint(const SkyFrame &f, uint32_t now, int16_t y0, int16_t y1) {
  if (!f.orbUp) return;
  const uint16_t c = to565(f.orbColor);
  for (int y = y0 + 3, k = 0; y < y1; y += 5, k++) {
    const int w = 6 + (y - y0) / 2;  // wider towards the shore
    const int dx = (int)(6 * sinf(now * 0.004f + k * 1.7f));
    gfx->drawFastHLine(f.orbX - w / 2 + dx, y, w, c);
  }
}

// --- Weather -----------------------------------------------------------------------

static void boltSegment(int x0, int y0, int x1, int y1, uint16_t core, uint16_t glow) {
  gfx->drawLine(x0 - 2, y0, x1 - 2, y1, glow);
  gfx->drawLine(x0 + 2, y0, x1 + 2, y1, glow);
  for (int k = -1; k <= 1; k++) gfx->drawLine(x0 + k, y0, x1 + k, y1, core);
}

// A zigzag from the top of the sky down to the hills, with two forks.
static void drawBolt(int16_t horizon) {
  uint32_t h = boltSeed_ | 1;  // never 0, which hash32 keeps at 0
  const int top = 40, bottom = horizon - 8, steps = 9;
  const int x0 = 110 + (int)(h % (uint32_t)(LCD_WIDTH - 220)), drift = (int)((h >> 8) % 81) - 40;
  const uint16_t core = to565(0xFFFFFF), glow = to565(mix888(lastTop_, 0xC8B8FF, 0.6f));
  int x = x0, y = top;
  for (int i = 1; i <= steps; i++) {
    h = hash32(h + 0x9E3779B9u);
    const int ny = top + (bottom - top) * i / steps;
    const int nx = x0 + drift * i / steps + (i < steps ? (int)(h % 29) - 14 : 0);
    boltSegment(x, y, nx, ny, core, glow);
    if (i == 3 || i == 6) {
      const int fx = nx + ((h >> 8) & 1 ? 1 : -1) * (18 + (int)((h >> 9) % 14)), fy = ny + 16 + (int)((h >> 12) % 12);
      gfx->drawLine(nx, ny, fx, fy, core);
      gfx->drawLine(nx + 1, ny, fx + 1, fy, glow);
    }
    x = nx;
    y = ny;
  }
}

static void drawRain(const SkyFrame &f, uint32_t now, int16_t horizon, int16_t groundY) {
  const WeatherNow &w = f.weather;
  const int n = (int)((w.kind == W_STORM ? 120 : 75) * w.amount);
  const uint16_t drop = to565(mix888(mix888(f.bottom, 0x8AA0C0, 0.5f), mix888(f.bottom, 0xEEF4FA, 0.6f), f.light.daylight));
  const uint16_t splash = to565(mix888(mix888(f.bottom, 0x8AA0C0, 0.6f), 0xFFFFFF, f.light.daylight * 0.7f));

  // puddles that catch the sky
  if (w.amount > 0.3f) {
    const uint16_t pool = to565(mix888(mix888(f.top, f.bottom, 0.5f), 0x101820, 0.3f));
    gfx->fillEllipse(110, groundY - 16, 30, 4, pool);
    gfx->fillEllipse(318, groundY - 36, 22, 3, pool);
    gfx->fillEllipse(392, groundY - 8, 20, 3, pool);
  }

  const float slant = 0.22f;
  for (int i = 0; i < n; i++) {
    const uint32_t h = hash32(i * 7919u + 11);
    const int speed = 520 + (int)(h % 260);                       // px/s
    const int len = 9 + (int)((h >> 9) % 7);
    const int land = horizon + 4 + (int)((h >> 13) % (uint32_t)(groundY + 4 - horizon));
    const int fallMs = (land + 30) * 1000 / speed, period = fallMs + 160;
    const int t = (int)((now + (h >> 3)) % (uint32_t)period);
    const int x0 = (int)((h >> 17) % (uint32_t)(LCD_WIDTH + 70));
    if (t < fallMs) {
      const int y = -30 + t * speed / 1000;
      const int x = x0 - (int)(slant * y);
      gfx->drawLine(x, y, x + (int)(slant * len), y - len, drop);
    } else {  // the splash: two drops kicked out to the sides
      const int x = x0 - (int)(slant * land), s = 2 + (t - fallMs) / 40;
      gfx->drawPixel(x - s, land - 1 - s / 2, splash);
      gfx->drawPixel(x + s, land - 1 - s / 2, splash);
      if (t - fallMs < 60) gfx->drawFastHLine(x - 2, land, 5, splash);
    }
  }
}

static void drawSnow(const SkyFrame &f, uint32_t now, int16_t horizon, int16_t groundY) {
  const int n = (int)(80 * f.weather.amount);
  const uint16_t flake = to565(mix888(0xB8C4E0, 0xFFFFFF, f.light.daylight));
  for (int i = 0; i < n; i++) {
    const uint32_t h = hash32(i * 104729u + 7);
    const int speed = 24 + (int)(h % 34);  // px/s, the big flakes nearer and quicker
    const int size = 2 + (int)((h >> 8) % 3);
    const int land = horizon + 4 + (int)((h >> 13) % (uint32_t)(groundY + 4 - horizon));
    const int period = (land + 12) * 1000 / speed;
    const int t = (int)((now + (h >> 3)) % (uint32_t)period);
    const int y = -12 + t * speed / 1000;
    const float sway = (6 + (h >> 11) % 10) * sinf(now * (0.0011f + ((h >> 5) % 8) * 0.0002f) + (h % 628) / 100.0f);
    const int x = (int)((h >> 17) % (uint32_t)LCD_WIDTH) + (int)sway;
    if (size == 4) {
      gfx->fillRect(x - 1, y, 3, 1, flake);
      gfx->fillRect(x, y - 1, 1, 3, flake);
      gfx->fillRect(x - 2, y, 1, 1, flake);
      gfx->fillRect(x + 2, y, 1, 1, flake);
    } else {
      gfx->fillRect(x, y, size, size, flake);
    }
  }
}

void skyDrawWeather(const SkyFrame &f, uint32_t now, int16_t horizon, int16_t groundY) {
  switch (f.weather.kind) {
    case W_RAIN:
    case W_STORM:
      drawRain(f, now, horizon, groundY);
      break;
    case W_SNOW:
      drawSnow(f, now, horizon, groundY);
      break;
    default:
      break;
  }
  if (f.flash > 0.5f) drawBolt(horizon);
}

// --- Serial ------------------------------------------------------------------------

bool skySerialCommand(const String &line) {
  if (line == "SKY?") {
    static const char *const kNames[W_COUNT] = {"clear", "cloudy", "rain", "snow", "storm"};
    Serial.printf("SKY %02d:%02d %s %.2f moon=%.3f date=%02d-%02d%s\n", (int)shownMinute_ / 60,
                  (int)shownMinute_ % 60, kNames[shownWeather_.kind], shownWeather_.amount, shownPhase_,
                  shownMonth_, shownDay_,
                  forcedMinute_ >= 0 || forcedWeather_ >= 0 || forcedPhase_ >= 0 || forcedMonth_ ? " (fixed)" : "");
    return true;
  }
  if (line == "SKYBIOME" || line.startsWith("SKYBIOME ")) {
    const int b = line.length() > 9 ? line.substring(9).toInt() : -1;
    if (b > 5) {
      Serial.println("ERR");
      return true;
    }
    forcedBiome_ = b;
    Serial.println("DONE");
    return true;
  }
  if (line == "SKYDATE" || line.startsWith("SKYDATE ")) {
    int m = 0, d = 0;
    if (line.length() > 8 && (sscanf(line.c_str() + 8, "%d %d", &m, &d) != 2 || m < 1 || m > 12 || d < 1 ||
                              d > clockDaysInMonth(2028, m))) {
      Serial.println("ERR");
      return true;
    }
    forcedMonth_ = m;
    forcedDay_ = d;
    Serial.println("DONE");
    return true;
  }
  if (line != "SKY" && !line.startsWith("SKY ")) return false;
  forcedMinute_ = forcedWeather_ = -1;
  forcedPhase_ = -1;
  if (line.length() > 4) {
    int h = 0, m = 0, w = -1;
    float p = -1;
    const char *s = line.c_str() + 4;
    if (sscanf(s, "%d:%d %d %f", &h, &m, &w, &p) < 2) {
      m = 0;
      w = -1;
      p = -1;
      if (sscanf(s, "%d %d %f", &h, &w, &p) < 1) {
        Serial.println("ERR");
        return true;
      }
    }
    if (h < 0 || h > 23 || m < 0 || m > 59 || w >= W_COUNT || p > 1) {
      Serial.println("ERR");
      return true;
    }
    forcedMinute_ = h * 60 + m;
    forcedWeather_ = w;
    forcedPhase_ = p;
  }
  Serial.println("DONE");
  return true;
}

#endif
