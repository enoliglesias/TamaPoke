#include "framework.h"
#include "../minigames.h"

// ---------------------------------------------------------------- race
TEST(Race, SpinningRunsAndTrainingShows) {
  race::Runner r;
  for (int i = 0; i < 20; i++) race::step(r, 1, 100, race::boostOf(100));  // 10 detents a second
  CHECK(r.pos > 50);
  CHECK(!r.tired);
  CHECK(race::boostOf(200) > race::boostOf(50));
  CHECK(race::boostOf(9999) <= 24.0f);
}

TEST(Race, StandingStillSlowsDown) {
  race::Runner r;
  r.v = 150;
  for (int i = 0; i < 30; i++) race::step(r, 0, 100, 15);
  CHECK(r.v < 5);
}

TEST(Race, SpinningWithoutAPauseRunsOutOfBreath) {
  race::Runner r;
  int t = 0;
  while (!r.tired && t < 100) {
    race::step(r, 4, 100, 16);  // 40 detents a second
    t++;
  }
  CHECK(r.tired);
  CHECK(r.v <= race::kTiredSpeed);
  race::step(r, 4, 100, 16);  // spinning on does nothing while out of breath
  CHECK(r.v <= race::kTiredSpeed);
  for (int i = 0; i < 40; i++) race::step(r, 0, 100, 16);  // a rest brings it back
  CHECK(!r.tired);
}

TEST(Race, AStrongSteadyPaceBeatsAnEqualRival) {
  // 10 detents a second with a fair SPEED stat finishes before a rival of the same SPEED
  race::Runner r;
  uint32_t ms = 0;
  while (r.pos < race::kLength && ms < 60000) {
    race::step(r, 1, 100, race::boostOf(150));
    ms += 100;
  }
  const float rivalMs = race::kLength / race::rivalPace(150, 150) * 1000;
  CHECK(ms < rivalMs);
  // and lazy turning (3 a second) loses
  race::Runner lazy;
  ms = 0;
  while (lazy.pos < race::kLength && ms < 60000) {
    race::step(lazy, (ms / 100) % 3 == 0 ? 1 : 0, 100, race::boostOf(150));
    ms += 100;
  }
  CHECK(ms > rivalMs);
}

TEST(Race, TheRivalsPaceFollowsTheStats) {
  CHECK_EQ(race::rivalPace(100, 100), 120.0f);
  CHECK(race::rivalPace(120, 100) > 120.0f);
  CHECK_EQ(race::rivalPace(500, 100), 150.0f);
  CHECK_EQ(race::rivalPace(10, 100), 96.0f);
  CHECK(race::rivalSpeed(100, race::kLength - 10, 0) > race::rivalSpeed(100, 10, 0));
}

TEST(Race, RocksAreSpreadAndCrossedOncePerLap) {
  for (uint32_t i = 0; i < 500; i++) {
    int16_t r[race::kRocks];
    race::rocks(i * 2654435761u, r);
    CHECK_RANGE((int)r[0], 30, 330);
    CHECK_RANGE((int)r[2], 30, 330);
    CHECK(r[1] - r[0] >= 50 && r[2] - r[1] >= 50);
  }
  CHECK(race::crosses(30, 50, 40));
  CHECK(race::crosses(395, 405, 40));  // second lap
  CHECK(!race::crosses(41, 60, 40));
  CHECK(!race::crosses(10, 20, 40));
}

TEST(Race, AWinWorksItMoreThanALoss) {
  CHECK(race::effort(true, race::kLength) > race::effort(false, race::kLength - 1));
  CHECK(race::effort(false, race::kLength / 2) > race::effort(false, 0));
}

// ---------------------------------------------------------------- mole
TEST(Mole, GetsQuickerAsTheRoundGoesOn) {
  CHECK_EQ(mole::gapMs(0), 950u);
  CHECK_EQ(mole::gapMs(mole::kRoundMs), 450u);
  CHECK_EQ(mole::upMs(0), 1200u);
  CHECK_EQ(mole::upMs(99999), 600u);
}

TEST(Mole, MostlyDiglettSomeVoltorbAFewGolden) {
  int n[3] = {};
  for (uint32_t i = 0; i < 1200; i++) n[mole::kindOf(i)]++;
  CHECK_EQ(n[mole::GOLDEN], 100);
  CHECK_EQ(n[mole::VOLTORB], 200);
  CHECK_EQ(n[mole::DIGLETT], 900);
}

TEST(Mole, PopsOnlyFromFreeHoles) {
  for (uint32_t i = 0; i < 300; i++) {
    const uint8_t busy = (uint8_t)(i * 37);
    const int8_t h = mole::freeHole(busy, i);
    if (busy == 0xFF) CHECK_EQ(h, (int8_t)-1);
    else CHECK(h >= 0 && h < mole::kHoles && !(busy & (1 << h)));
  }
}

TEST(Mole, PointsAndCombos) {
  CHECK_EQ(mole::points(mole::DIGLETT, 0), 1);
  CHECK_EQ(mole::points(mole::DIGLETT, 5), 2);
  CHECK_EQ(mole::points(mole::GOLDEN, 0), 3);
  CHECK_EQ(mole::points(mole::VOLTORB, 9), -3);
  CHECK_EQ(mole::effort(30), (uint8_t)15);
  CHECK_EQ(mole::effort(9999), (uint8_t)255);
}

// ---------------------------------------------------------------- catcher
TEST(Catcher, GetsQuickerAndRockier) {
  CHECK_EQ(catcher::gapMs(0), 1000u);
  CHECK_EQ(catcher::gapMs(47), 436u);
  CHECK_EQ(catcher::gapMs(500), 420u);
  CHECK_EQ(catcher::speed(0), 120.0f);
  CHECK_EQ(catcher::speed(500), 300.0f);
  int early = 0, late = 0;
  for (uint32_t i = 0; i < 2000; i++) {
    early += catcher::kindOf(i * 2654435761u, 0) == catcher::ROCK;
    late += catcher::kindOf(i * 2654435761u, 60) == catcher::ROCK;
  }
  CHECK(late > early * 2);
}

TEST(Catcher, DropsStayInReachAndAwayFromTheLastOne) {
  int last = 0;
  for (uint32_t i = 0; i < 3000; i++) {
    const int x = catcher::dropX(i * 2654435761u, last);
    CHECK_RANGE(x, -catcher::kReach, catcher::kReach);
    CHECK(abs(x - last) >= 50);
    last = x;
  }
}

TEST(Catcher, CatchingAndRewards) {
  CHECK(catcher::caught(10, -30));
  CHECK(!catcher::caught(10, -40));
  CHECK_EQ(catcher::points(catcher::CANDY), 3);
  CHECK_EQ(catcher::points(catcher::ROCK), 0);
  CHECK_EQ(catcher::food(9), (uint8_t)2);
  CHECK_EQ(catcher::food(500), (uint8_t)15);
}
