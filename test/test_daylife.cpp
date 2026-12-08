#include "framework.h"
#include "../daylife.h"

using namespace daylife;

TEST(DayLife, ChristmasRunsFromDecemberToEpiphany) {
  CHECK_EQ(holidayOn(12, 1), HOL_CHRISTMAS);
  CHECK_EQ(holidayOn(12, 25), HOL_CHRISTMAS);
  CHECK_EQ(holidayOn(1, 1), HOL_CHRISTMAS);
  CHECK_EQ(holidayOn(1, 6), HOL_CHRISTMAS);
  CHECK_EQ(holidayOn(1, 7), HOL_NONE);
  CHECK_EQ(holidayOn(11, 30), HOL_NONE);
}

TEST(DayLife, ValentineAndHalloween) {
  CHECK_EQ(holidayOn(2, 14), HOL_VALENTINE);
  CHECK_EQ(holidayOn(2, 13), HOL_NONE);
  CHECK_EQ(holidayOn(10, 24), HOL_NONE);
  CHECK_EQ(holidayOn(10, 25), HOL_HALLOWEEN);
  CHECK_EQ(holidayOn(10, 31), HOL_HALLOWEEN);
  CHECK_EQ(holidayOn(11, 1), HOL_NONE);
}

TEST(DayLife, FireworksOnlyAroundMidnightOfNewYear) {
  CHECK(!fireworksAt(12, 31, 19 * 60 + 59));
  CHECK(fireworksAt(12, 31, 20 * 60));
  CHECK(fireworksAt(12, 31, 23 * 60 + 59));
  CHECK(fireworksAt(1, 1, 0));
  CHECK(fireworksAt(1, 1, 119));
  CHECK(!fireworksAt(1, 1, 120));
  CHECK(!fireworksAt(12, 30, 23 * 60));
}

TEST(DayLife, ButterfliesByDayFirefliesByNight) {
  CHECK(crittersOut(0, 1.0f, false, HOL_NONE) & critterBit(CR_BUTTERFLY));
  CHECK(!(crittersOut(0, 1.0f, false, HOL_NONE) & critterBit(CR_FIREFLY)));
  CHECK(crittersOut(0, 0.0f, false, HOL_NONE) & critterBit(CR_FIREFLY));
  CHECK(!(crittersOut(0, 0.0f, false, HOL_NONE) & critterBit(CR_BUTTERFLY)));
  CHECK(crittersOut(2, 0.0f, false, HOL_NONE) & critterBit(CR_FIREFLY));
  // at dusk the day's creatures have gone and the night's are not out yet
  CHECK_EQ(crittersOut(0, 0.4f, false, HOL_NONE), 0);
}

TEST(DayLife, EachBiomeHasItsOwn) {
  CHECK(crittersOut(1, 0.0f, false, HOL_NONE) & critterBit(CR_FISH));
  CHECK(crittersOut(1, 1.0f, false, HOL_NONE) & critterBit(CR_BIRD));
  CHECK(crittersOut(3, 1.0f, false, HOL_NONE) & critterBit(CR_EMBER));
  CHECK(crittersOut(3, 0.0f, false, HOL_NONE) & critterBit(CR_EMBER));
  CHECK(crittersOut(4, 0.0f, false, HOL_NONE) & critterBit(CR_BAT));
  CHECK(!(crittersOut(5, 0.0f, false, HOL_NONE) & critterBit(CR_BAT)));
  for (uint8_t b = 0; b < 6; b++) CHECK(!(crittersOut(b, 1.0f, false, HOL_NONE) & critterBit(CR_FIREFLY)));
}

TEST(DayLife, RainSendsTheWingsToShelter) {
  for (uint8_t b = 0; b < 6; b++) {
    const uint8_t day = crittersOut(b, 1.0f, true, HOL_NONE), night = crittersOut(b, 0.0f, true, HOL_HALLOWEEN);
    CHECK(!(day & (critterBit(CR_BUTTERFLY) | critterBit(CR_BIRD))));
    CHECK(!(night & (critterBit(CR_FIREFLY) | critterBit(CR_BAT))));
  }
  CHECK(crittersOut(1, 1.0f, true, HOL_NONE) & critterBit(CR_FISH));  // the fish do not mind
}

TEST(DayLife, HalloweenNightsHaveBats) {
  for (uint8_t b = 0; b < 6; b++) CHECK(crittersOut(b, 0.0f, false, HOL_HALLOWEEN) & critterBit(CR_BAT));
  CHECK(!(crittersOut(0, 1.0f, false, HOL_HALLOWEEN) & critterBit(CR_BAT)));
}

TEST(DayLife, DrowsyFromEightInTheEvening) {
  CHECK(!drowsyHour(19));
  CHECK(drowsyHour(20));
  CHECK(drowsyHour(23));
  CHECK(drowsyHour(3));
  CHECK(!drowsyHour(6));
  CHECK(!drowsyHour(13));
}

TEST(DayLife, UpWithTheSunButNotFromANap) {
  CHECK(wakesUp(7, true, 100));
  CHECK(wakesUp(10, true, 60));
  CHECK(!wakesUp(6, true, 100));   // the sun is not up yet
  CHECK(!wakesUp(11, true, 100));  // late: whoever put it to bed lets it sleep
  CHECK(!wakesUp(8, true, 59));    // not rested yet
  CHECK(!wakesUp(8, false, 100));  // a daytime nap
}

TEST(DayLife, ASleepyheadKeepsItsOwnHours) {
  CHECK(!drowsyHour(19));
  CHECK(drowsyHour(19, true));
  CHECK(wakesUp(7, true, 70));
  CHECK(!wakesUp(7, true, 100, true));  // still in bed at 7
  CHECK(!wakesUp(9, true, 70, true));   // and wants more rest
  CHECK(wakesUp(9, true, 80, true));
}

TEST(DayLife, EachTypeTakesTheWeatherItsWay) {
  enum { NORMAL, FIRE, WATER, GRASS, ELECTRIC, ICE };
  CHECK_EQ(weatherFeel(WATER, 2, true).feel, 1);
  CHECK_EQ(weatherFeel(WATER, 2, true).talk, WT_LOVES_RAIN);
  CHECK_EQ(weatherFeel(FIRE, 2, true).feel, -1);
  CHECK_EQ(weatherFeel(NORMAL, 2, true).talk, WT_NONE);
  CHECK_EQ(weatherFeel(ICE, 3, true).talk, WT_LOVES_SNOW);
  CHECK_EQ(weatherFeel(NORMAL, 3, true).talk, WT_COLD);
  CHECK_EQ(weatherFeel(NORMAL, 3, true).feel, 0);  // cold, but it does not mind
  CHECK_EQ(weatherFeel(ELECTRIC, 4, false).talk, WT_LOVES_STORM);
  CHECK_EQ(weatherFeel(ELECTRIC, 4, false).feel, 1);
  CHECK_EQ(weatherFeel(NORMAL, 4, false).talk, WT_SCARED);
  CHECK_EQ(weatherFeel(FIRE, 0, true).talk, WT_SUN);
  CHECK_EQ(weatherFeel(FIRE, 0, false).talk, WT_NONE);  // no sun at night
  CHECK_EQ(weatherFeel(GRASS, 1, true).talk, WT_NONE);  // a grey day is nothing
}
