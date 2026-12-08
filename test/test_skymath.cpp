#include "framework.h"
#include "../clockzone.h"
#include "../skymath.h"

using namespace skymath;

TEST(SkyMath, LightMatchesItsKeysAndWrapsAtMidnight) {
  for (const LightKey &k : kLightKeys) {
    if (k.minute >= 1440) continue;
    const Light l = lightAt(k.minute);
    CHECK_EQ(l.top, k.top);
    CHECK_EQ(l.bottom, k.bottom);
  }
  CHECK_EQ(lightAt(1440 + 600).top, lightAt(600).top);
  CHECK_EQ(lightAt(-60).top, lightAt(1380).top);
}

TEST(SkyMath, LightChangesGraduallyThroughTheDay) {
  // no jump between two minutes bigger than a few steps of one channel
  for (int m = 0; m < 1440; m++) {
    const uint32_t a = lightAt(m).top, b = lightAt(m + 1).top;
    for (int sh = 0; sh <= 16; sh += 8) {
      const int d = (int)((a >> sh) & 0xFF) - (int)((b >> sh) & 0xFF);
      CHECK(d <= 4 && d >= -4);
    }
  }
}

TEST(SkyMath, StarsOnlyInTheDarkAndDaylightAtNoon) {
  CHECK(lightAt(0).stars > 0.99f);
  CHECK(lightAt(3 * 60).stars > 0.99f);
  CHECK(lightAt(12 * 60).stars < 0.01f);
  CHECK(lightAt(12 * 60).daylight > 0.99f);
  CHECK(lightAt(2 * 60).daylight < 0.01f);
  CHECK(lightAt(7 * 60).warm > 0.9f);
  CHECK(lightAt(18 * 60 + 30).warm > 0.9f);
}

TEST(SkyMath, SunByDayMoonByNight) {
  CHECK(sunPath(5 * 60) < 0);
  CHECK(sunPath(6 * 60) == 0.0f);
  CHECK(sunPath(13 * 60) > 0.49f && sunPath(13 * 60) < 0.51f);
  CHECK(sunPath(20 * 60) < 0);
  CHECK(moonPath(12 * 60) < 0);
  CHECK(moonPath(20 * 60) == 0.0f);
  CHECK(moonPath(1 * 60) > 0.49f && moonPath(1 * 60) < 0.51f);
  CHECK(moonPath(5 * 60 + 59) > 0.99f);
  for (int m = 0; m < 1440; m++) CHECK((sunPath(m) >= 0) != (moonPath(m) >= 0));
}

TEST(SkyMath, ArcStaysBetweenItsBaseAndPeak) {
  for (float t = 0; t <= 1.0f; t += 0.05f) {
    const Point p = arcPoint(t, 233, 193, 222, 150);
    CHECK(p.y >= 150 && p.y <= 222);
    CHECK(p.x >= 40 && p.x <= 426);
  }
  CHECK_EQ(arcPoint(0.5f, 233, 193, 222, 150).y, 150);
  CHECK_EQ(arcPoint(0.5f, 233, 193, 222, 150).x, 233);
}

static bool near(float a, float b, float tol) {
  float d = a - b;
  if (d > 0.5f) d -= 1.0f;
  if (d < -0.5f) d += 1.0f;
  return d < tol && d > -tol;
}

TEST(SkyMath, MoonPhaseOnKnownDates) {
  CHECK(near(moonPhase(clockCivilEpoch(2000, 1, 6, 18, 14, 0)), 0.0f, 0.01f));
  CHECK(near(moonPhase(clockCivilEpoch(2024, 4, 8, 18, 21, 0)), 0.0f, 0.03f));   // the eclipse's new moon
  CHECK(near(moonPhase(clockCivilEpoch(2024, 1, 25, 17, 54, 0)), 0.5f, 0.03f));  // full moon
  CHECK(near(moonPhase(clockCivilEpoch(2026, 1, 3, 10, 3, 0)), 0.5f, 0.03f));    // full moon
}

TEST(SkyMath, MoonRowLightsTheRightSide) {
  float x0, x1;
  moonLitRow(0.0f, 10, x0, x1);  // new: nothing lit
  CHECK(x1 - x0 < 0.01f);
  moonLitRow(0.25f, 10, x0, x1);  // first quarter: the right half
  CHECK(x0 > -0.01f && x0 < 0.01f);
  CHECK_EQ(x1, 10.0f);
  moonLitRow(0.5f, 10, x0, x1);  // full
  CHECK(x0 < -9.99f && x1 > 9.99f);
  moonLitRow(0.75f, 10, x0, x1);  // last quarter: the left half
  CHECK_EQ(x0, -10.0f);
  CHECK(x1 > -0.01f && x1 < 0.01f);
}

TEST(SkyMath, WeatherFollowsTheBiome) {
  int counts[6][W_COUNT] = {};
  for (uint32_t slot = 0; slot < 6000; slot++)
    for (uint8_t b = 0; b < 6; b++) counts[b][weatherForSlot(slot, b, 7)]++;
  // volcano: never wet; snowfield: snow and never rain; beach: never snow
  CHECK_EQ(counts[3][W_RAIN] + counts[3][W_SNOW] + counts[3][W_STORM], 0);
  CHECK_EQ(counts[5][W_RAIN] + counts[5][W_STORM], 0);
  CHECK(counts[5][W_SNOW] > 2500);
  CHECK_EQ(counts[1][W_SNOW], 0);
  // in July the meadow rains and does not snow; about half of its slots are clear
  CHECK_EQ(counts[0][W_SNOW], 0);
  CHECK(counts[0][W_RAIN] > 900 && counts[0][W_RAIN] < 1500);
  CHECK(counts[0][W_CLEAR] > 2700 && counts[0][W_CLEAR] < 3300);
}

TEST(SkyMath, WinterBringsSnowToTheMeadow) {
  int snow = 0, rain = 0;
  for (uint32_t slot = 0; slot < 6000; slot++) {
    const Weather w = weatherForSlot(slot, 0, 1);
    snow += w == W_SNOW;
    rain += w == W_RAIN || w == W_STORM;
  }
  CHECK(snow > 500);
  CHECK(rain > 500);
}

TEST(SkyMath, WeatherIsStableAndRampsAtItsEnds) {
  // the same minute always gives the same weather
  CHECK_EQ(weatherAt(123456, 0, 5).kind, weatherAt(123456, 0, 5).kind);
  // find a wet slot that follows a dry one and check the ramp
  for (uint32_t slot = 1; slot < 500; slot++) {
    if (weatherForSlot(slot, 0, 7) != W_RAIN || weatherForSlot(slot - 1, 0, 7) == W_RAIN) continue;
    const uint32_t start = slot * kSlotMinutes;
    CHECK(weatherAt(start, 0, 7).amount < 0.01f);
    CHECK(weatherAt(start + 10, 0, 7).amount > 0.49f && weatherAt(start + 10, 0, 7).amount < 0.51f);
    CHECK_EQ(weatherAt(start + 60, 0, 7).amount, 1.0f);
    CHECK_EQ(weatherAt(start + 60, 0, 7).minuteIn, 60);
    return;
  }
  CHECK(false);  // no such slot: the odds table changed
}

TEST(SkyMath, OvercastGreysWithoutBrightening) {
  const uint32_t sky = 0x7FC0EC;
  const uint32_t grey = overcast888(sky, 1.0f);
  const int r = (grey >> 16) & 0xFF, g = (grey >> 8) & 0xFF, b = grey & 0xFF;
  CHECK(r - g < 20 && g - r < 20 && b - g < 30);  // nearly grey
  CHECK(b < 0xEC);
  CHECK_EQ(overcast888(sky, 0.0f), sky);
}
