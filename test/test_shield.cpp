#include "framework.h"
#include "../shield.h"

using namespace shield;

TEST(Shield, MeetsWhatComesWithinItsArc) {
  CHECK(blocks(0, 0, 24));
  CHECK(blocks(0, 24, 24));
  CHECK(!blocks(0, 25, 24));
  CHECK(blocks(-90, -70, 24));
  CHECK(!blocks(-90, -70, 16));
  CHECK(blocks(175, -175, 16));  // across the bottom: angles wrap
  CHECK_EQ(wrapDeg(190), -170);
  CHECK_EQ(wrapDeg(-180), 180);
}

TEST(Shield, NarrowsAsTheRoundGoesOn) {
  CHECK_EQ(halfArc(0), kArcStart);
  CHECK_EQ(halfArc(3), kArcStart);
  CHECK_EQ(halfArc(4), kArcStart - 1);
  CHECK_EQ(halfArc(1000), kArcMin);
  // the knob stops every 15 degrees: the narrowest shield still meets any rock
  for (int deg = -kReach; deg <= kReach; deg++) {
    int steps = (deg >= 0 ? deg + kKnobStep / 2 : deg - kKnobStep / 2) / kKnobStep;
    CHECK(blocks(shieldFromKnob(0, steps), deg, kArcMin));
  }
}

TEST(Shield, FollowsTheFinger) {
  CHECK_EQ(shieldFromTouch(0, -100), 0);
  CHECK_EQ(shieldFromTouch(100, 0), 90);
  CHECK_EQ(shieldFromTouch(-100, 0), -90);
  CHECK_EQ(shieldFromTouch(100, -100), 45);
  CHECK_EQ(shieldFromTouch(100, 100), kReach);  // below: as far as the rocks come
  CHECK_EQ(shieldFromTouch(0, 0), 0);
}

TEST(Shield, TheKnobTurnsItInSteps) {
  CHECK_EQ(shieldFromKnob(0, 2), 30);
  CHECK_EQ(shieldFromKnob(0, -3), -45);
  CHECK_EQ(shieldFromKnob(90, 5), kReach);
  CHECK_EQ(shieldFromKnob(-90, -5), -kReach);
}

TEST(Shield, RocksComeFromAboveAndNeverTwiceFromTheSamePlace) {
  int last = 999;
  for (uint32_t i = 0; i < 2000; i++) {
    const Rock r = next((uint16_t)(i % 60), i * 2654435761u, last);
    CHECK_RANGE((int)r.deg, -kReach, kReach);
    if (last != 999) CHECK(abs(r.deg - last) >= 40);
    last = r.deg;
  }
}

TEST(Shield, TheRoundGetsHarder) {
  CHECK(next(30, 7, 999).speed > next(0, 7, 999).speed);
  CHECK(next(30, 7, 999).warnMs < next(0, 7, 999).warnMs);
  CHECK_EQ(next(500, 7, 999).speed, (uint16_t)320);
  CHECK_EQ(next(500, 7, 999).warnMs, (uint16_t)300);
}
