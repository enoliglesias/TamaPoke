#pragma once
#include <math.h>
#include <stdint.h>

// The sky's arithmetic for the P4 Knob's scene (sky.cpp draws it): colours
// through the day, where the sun and the moon are, the moon's phase and the
// weather. Pure functions of the time, the date and the biome, so the PC tests
// cover them (test/test_skymath.cpp).

namespace skymath {

// --- Colours: 0xRRGGBB, mixed in 8 bits and only then turned into RGB565 -----------

inline uint32_t mix888(uint32_t a, uint32_t b, float t) {
  if (t <= 0) return a;
  if (t >= 1) return b;
  uint32_t out = 0;
  for (int sh = 0; sh <= 16; sh += 8) {
    const float ca = (float)((a >> sh) & 0xFF), cb = (float)((b >> sh) & 0xFF);
    out |= (uint32_t)(ca + (cb - ca) * t + 0.5f) << sh;
  }
  return out;
}

inline uint16_t to565(uint32_t c) {
  return (uint16_t)((((c >> 16) & 0xF8) << 8) | (((c >> 8) & 0xFC) << 3) | ((c & 0xFF) >> 3));
}

// Greyer and a little darker, `k` 0..1: the sky under cloud.
inline uint32_t overcast888(uint32_t c, float k) {
  const float r = (float)((c >> 16) & 0xFF), g = (float)((c >> 8) & 0xFF), b = (float)(c & 0xFF);
  const float l = (0.30f * r + 0.59f * g + 0.11f * b) * (1.0f - 0.3f * k);
  const uint32_t grey = ((uint32_t)l << 16) | ((uint32_t)l << 8) | (uint32_t)l;
  return mix888(c, grey, k * 0.85f);
}

// --- The day's light ---------------------------------------------------------------

struct Light {
  uint32_t top, bottom;  // sky at the top of the screen and at the horizon
  float stars;           // 0..1, how much the stars show
  float daylight;        // 0 at night .. 1 at noon
  float warm;            // 0..1, the orange of sunrise and sunset
};

struct LightKey {
  uint16_t minute;  // of the day
  uint32_t top, bottom;
  uint8_t stars, daylight, warm;  // 0..255
};

// Night until 5:00, dawn around 7:00, day from 8:30, sunset at 18:30 and night
// again from 21:30. The game's own night (the dark panel, the pet's bedtime)
// runs from 20:00 to 6:00, inside the dark half of this.
static const LightKey kLightKeys[] = {
    {0, 0x0C1224, 0x1E2646, 255, 0, 0},
    {300, 0x0C1224, 0x1E2646, 255, 0, 0},
    {360, 0x2A2F5E, 0x9C6A8A, 150, 70, 120},
    {420, 0xD16A86, 0xF3B87C, 0, 180, 255},
    {510, 0x8FC8EA, 0xECEBD8, 0, 255, 40},
    {720, 0x7FC0EC, 0xD6ECEA, 0, 255, 0},
    {990, 0x8CBDE2, 0xF0DFB6, 0, 255, 60},
    {1110, 0xC75A4A, 0xF0AE64, 0, 190, 255},
    {1170, 0x6A3E72, 0xD2785E, 60, 110, 200},
    {1230, 0x1C1D44, 0x3E3463, 200, 30, 60},
    {1290, 0x0C1224, 0x1E2646, 255, 0, 0},
    {1440, 0x0C1224, 0x1E2646, 255, 0, 0},
};

// `minute` of the day, 0..1439 (larger values wrap).
inline Light lightAt(float minute) {
  minute = fmodf(minute, 1440.0f);
  if (minute < 0) minute += 1440.0f;
  const int n = sizeof(kLightKeys) / sizeof(kLightKeys[0]);
  int i = 0;
  while (i < n - 2 && minute >= kLightKeys[i + 1].minute) i++;
  const LightKey &a = kLightKeys[i], &b = kLightKeys[i + 1];
  const float t = (minute - a.minute) / (float)(b.minute - a.minute);
  Light l;
  l.top = mix888(a.top, b.top, t);
  l.bottom = mix888(a.bottom, b.bottom, t);
  l.stars = (a.stars + (b.stars - a.stars) * t) / 255.0f;
  l.daylight = (a.daylight + (b.daylight - a.daylight) * t) / 255.0f;
  l.warm = (a.warm + (b.warm - a.warm) * t) / 255.0f;
  return l;
}

// --- Sun and moon ------------------------------------------------------------------

static const int kSunRise = 360, kSunSet = 1200;  // 6:00 and 20:00, the game's day

// How far along its path the sun is, 0 at sunrise .. 1 at sunset; < 0 when down.
inline float sunPath(float minute) {
  if (minute < kSunRise || minute >= kSunSet) return -1;
  return (minute - kSunRise) / (float)(kSunSet - kSunRise);
}

// The same for the moon, which crosses the sky through the night.
inline float moonPath(float minute) {
  const float m = fmodf(minute - kSunSet + 1440.0f, 1440.0f);
  const float span = 1440.0f - (kSunSet - kSunRise);
  return m < span ? m / span : -1;
}

struct Point {
  int16_t x, y;
};

// A low arc from the left edge to the right one, peaking at `peakY`, so the
// sun and the moon stay under the name and status lines at the top.
inline Point arcPoint(float path, int16_t cx, int16_t halfWidth, int16_t baseY, int16_t peakY) {
  const float a = path * 3.14159265f;
  Point p;
  p.x = (int16_t)(cx - halfWidth * cosf(a));
  p.y = (int16_t)(baseY - (baseY - peakY) * sinf(a));
  return p;
}

// Moon phase from a UTC Unix time: 0 new, 0.25 first quarter, 0.5 full,
// 0.75 last quarter. Mean lunation from the new moon of 2000-01-06 18:14 UTC,
// within about half a day of the real one.
inline float moonPhase(uint32_t utc) {
  const double kNewMoon2000 = 947182440.0, kSynodic = 29.530588853 * 86400.0;
  double p = fmod(((double)utc - kNewMoon2000) / kSynodic, 1.0);
  if (p < 0) p += 1.0;
  return (float)p;
}

// The lit part of one row of the moon's disc, as offsets from its centre, for
// a row `w` pixels wide on each side. Waxing, the right side is lit (as seen
// from the northern hemisphere); waning, the left.
inline void moonLitRow(float phase, float w, float &x0, float &x1) {
  const float c = cosf(phase * 6.2831853f);
  if (phase < 0.5f) {
    x0 = w * c;
    x1 = w;
  } else {
    x0 = -w;
    x1 = -w * c;
  }
}

// --- Weather -----------------------------------------------------------------------

enum Weather : uint8_t { W_CLEAR, W_CLOUDY, W_RAIN, W_SNOW, W_STORM, W_COUNT };

inline uint32_t hash32(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7FEB352Du;
  x ^= x >> 15;
  x *= 0x846CA68Bu;
  x ^= x >> 16;
  return x;
}

static const int kSlotMinutes = 240;  // the weather holds for four hours

// Percent chances of clear, cloudy and wet weather in each biome; the rest are storms.
static const uint8_t kWeatherOdds[6][3] = {
    {50, 25, 20},  // meadow
    {65, 20, 10},  // beach
    {40, 30, 25},  // forest
    {60, 40, 0},   // volcano: dry, and cloud is the ash
    {40, 30, 25},  // mountain
    {25, 25, 50},  // snow
};

// Rain or snow? The snowfield always snows, the mountain from November to
// March, the meadow and the forest about half the time in winter. The beach
// and the volcano never do.
inline bool snowsIn(uint8_t biome, int month, uint32_t roll) {
  const bool winter = month == 12 || month <= 2;
  switch (biome) {
    case 5: return true;
    case 4: return month >= 11 || month <= 3;
    case 0:
    case 2: return winter && (roll & 1);
    default: return false;
  }
}

// The weather of one four-hour slot (local minutes since the epoch / 240).
// `month` is 1..12.
inline Weather weatherForSlot(uint32_t slot, uint8_t biome, int month) {
  if (biome > 5) biome = 0;
  const uint32_t h = hash32(slot * 2654435761u + 0x5EED);
  const int roll = (int)(h % 100);
  const uint8_t *odds = kWeatherOdds[biome];
  if (roll < odds[0]) return W_CLEAR;
  if (roll < odds[0] + odds[1]) return W_CLOUDY;
  const bool snow = snowsIn(biome, month, h >> 8);
  if (roll < odds[0] + odds[1] + odds[2]) return snow ? W_SNOW : W_RAIN;
  return snow ? W_SNOW : W_STORM;  // a winter storm comes down as heavy snow
}

struct WeatherNow {
  Weather kind;
  float amount;    // 0..1: it builds up and dies down over 20 minutes at the slot's ends
  int minuteIn;    // minutes since this weather began (for snow settling on the ground)
};

inline WeatherNow weatherAt(uint32_t localMinutes, uint8_t biome, int month) {
  const uint32_t slot = localMinutes / kSlotMinutes;
  const int m = (int)(localMinutes % kSlotMinutes);
  WeatherNow w;
  w.kind = weatherForSlot(slot, biome, month);
  w.amount = 1.0f;
  w.minuteIn = m;
  const float ramp = 20.0f;
  if (slot > 0 && weatherForSlot(slot - 1, biome, month) != w.kind) {
    if (m < ramp) w.amount = m / ramp;
  } else if (slot > 0) {
    w.minuteIn = m + kSlotMinutes;  // it was already falling the slot before
  }
  if (weatherForSlot(slot + 1, biome, month) != w.kind) {
    const float left = (float)(kSlotMinutes - m);
    if (left < ramp && left / ramp < w.amount) w.amount = left / ramp;
  }
  if (w.kind == W_CLEAR) w.amount = 1.0f;
  return w;
}

// How heavy the cloud is: the sky greys by this much and the sun hides above 0.5.
inline float overcastOf(const WeatherNow &w) {
  static const float k[W_COUNT] = {0.0f, 0.35f, 0.6f, 0.45f, 0.8f};
  return k[w.kind] * w.amount;
}

}  // namespace skymath
