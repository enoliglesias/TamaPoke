#include "framework.h"
#include "../minigames.h"

// ---------------------------------------------------------------- race
// Runs `ms` with no obstacles, in steps of 50 ms.
static void runFor(race::Runner &r, uint32_t ms, float top) {
  for (uint32_t t = 0; t < ms; t += 50) race::step(r, 50, top, nullptr, 0);
}

TEST(Race, TheKnobShiftsGearsAndTheSpeedFollows) {
  race::Runner r;
  race::shift(r, -3);
  CHECK_EQ((int)r.gear, 0);
  race::shift(r, 2);
  CHECK_EQ((int)r.gear, 2);
  runFor(r, 3000, 240);
  CHECK_RANGE(r.v, 75.0f, 81.0f);  // gear 2 of 6 at a top of 240
  race::shift(r, 2);
  runFor(r, 3000, 240);
  CHECK_RANGE(r.v, 155.0f, 161.0f);
  race::shift(r, 9);
  CHECK_EQ((int)r.gear, race::kGears);
  race::shift(r, -9);
  runFor(r, 3000, 240);
  CHECK(r.v < 1.0f);  // gear 0 stops it
}

TEST(Race, TrainingRaisesTheTopSpeed) {
  CHECK(race::topSpeed(200) > race::topSpeed(50));
  CHECK_EQ(race::topSpeed(0), 300.0f);
  CHECK_EQ(race::topSpeed(9999), 400.0f);
}

TEST(Race, OnlyTheRedZoneHeatsAndTooLongTiresIt) {
  race::Runner r;
  race::shift(r, race::kRedFrom - 1);
  runFor(r, 20000, 240);
  CHECK_EQ(r.heat, 0.0f);
  race::shift(r, 9);  // top gear
  runFor(r, 2000, 240);
  CHECK(r.heat > 0.3f && !r.tired);
  runFor(r, 3000, 240);
  CHECK(r.tired);
  CHECK_EQ((int)r.gear, race::kTiredGear);
  race::shift(r, 4);  // the knob does nothing while tired
  CHECK_EQ((int)r.gear, race::kTiredGear);
  runFor(r, 4000, 240);  // cooled down: it obeys again
  CHECK(!r.tired);
  race::shift(r, 1);
  CHECK_EQ((int)r.gear, race::kTiredGear + 1);
}

TEST(Race, ARockTripsItUnlessItJumps) {
  const race::Obstacle rock[1] = { { 300.0f, race::ROCK } };
  race::Runner r;
  race::shift(r, 3);
  bool hit = false;
  for (int i = 0; i < 200 && !hit && r.pos < 400; i++) hit = race::step(r, 50, 240, rock, 1);
  CHECK(hit);
  CHECK(r.v < 1.0f && r.stumbleMs > 0);
  CHECK_EQ((int)r.gear, 1);
  // the same rock does not trip it twice: it walks on past
  bool again = false;
  for (int i = 0; i < 200 && r.pos < 400; i++) again |= race::step(r, 50, 240, rock, 1);
  CHECK(!again);
  CHECK(r.pos >= 400);

  race::Runner j;
  race::shift(j, 3);
  runFor(j, 3000, 240);
  j.pos = 0;
  bool jHit = false;
  for (int i = 0; i < 200 && j.pos < 400; i++) {
    if (race::shouldJump(j, rock[0])) race::jump(j);
    jHit |= race::step(j, 50, 240, rock, 1);
  }
  CHECK(!jHit);
}

TEST(Race, AJumpGoesAsFarAsTheSpeed) {
  const race::Obstacle puddle[1] = { { 400.0f, race::PUDDLE } };
  for (int gear = 2; gear <= race::kGears; gear += 4) {
    race::Runner r;
    race::shift(r, gear);
    runFor(r, 3000, 240);
    r.pos = 0;
    r.heat = 0;  // a fresh start at that speed
    bool hit = false;
    for (int i = 0; i < 400 && r.pos < 600; i++) {
      if (race::shouldJump(r, puddle[0])) race::jump(r);
      hit |= race::step(r, 50, 240, puddle, 1);
    }
    CHECK_MSG(hit == (gear == 2), "a puddle is cleared at speed only");
  }
  race::Runner still;
  CHECK(!race::jump(still));  // standing, it does not jump
}

TEST(Race, TheTrackIsLaidOutInOrder) {
  for (uint32_t i = 0; i < 300; i++) {
    race::Obstacle o[race::kMaxObstacles];
    const uint8_t n = race::layout(i * 2654435761u, o, race::kMaxObstacles, true);
    CHECK(n >= 8 && n <= race::kMaxObstacles);
    CHECK(o[0].at >= 600.0f);
    CHECK(o[n - 1].at + race::widthOf(o[n - 1].kind) <= race::kLength - 300.0f);
    for (uint8_t k = 1; k < n; k++) CHECK(o[k].at - o[k - 1].at >= 350.0f);
    const uint8_t m = race::layout(i * 2654435761u, o, race::kMaxObstacles, false);
    for (uint8_t k = 0; k < m; k++) CHECK_EQ((int)o[k].kind, (int)race::ROCK);
  }
}

TEST(Race, TheRivalsPaceFollowsTheStats) {
  const float top = race::topSpeed(100);
  CHECK_EQ(race::rivalPace(100, 100), race::kRivalShare * top);
  CHECK(race::rivalPace(120, 100) > race::rivalPace(100, 100));
  CHECK_EQ(race::rivalPace(500, 100), race::kRivalShare * top * 1.2f);
  CHECK_EQ(race::rivalPace(10, 100), race::kRivalShare * top * 0.85f);
  CHECK(race::rivalSpeed(100, race::kLength - 10, 0) > race::rivalSpeed(100, 10, 0));
}

// The finish time of a pet run by a simple player: shifting between gears lo
// and hi by the heat, up to hi for a puddle, jumping each obstacle in time.
static float finishMs(int lo, int hi, float top, const race::Obstacle *o, uint8_t n) {
  race::Runner r;
  race::shift(r, lo);
  uint32_t ms = 0;
  while (r.pos < race::kLength && ms < 120000) {
    const race::Obstacle *next = r.next < n ? &o[r.next] : nullptr;
    const bool puddleAhead = next && next->kind == race::PUDDLE && next->at - r.pos < 500;
    if (!r.tired) {
      const int want = r.heat > 0.85f ? lo : (puddleAhead || r.heat < 0.4f ? hi : r.gear);
      race::shift(r, want - r.gear);
    }
    if (next && race::shouldJump(r, *next)) race::jump(r);
    race::step(r, 50, top, o, n);
    ms += 50;
  }
  return (float)ms;
}

TEST(Race, GearFourBeatsAnEqualRivalAndASteadyJogDoesNot) {
  const float top = race::topSpeed(100);
  const float rivalMs = race::kLength / race::rivalPace(100, 100) * 1000;
  int wins = 0, burstWins = 0, jogWins = 0;
  for (uint32_t i = 0; i < 20; i++) {
    race::Obstacle o[race::kMaxObstacles];
    const uint8_t n = race::layout(i * 2654435761u + 7, o, race::kMaxObstacles, true);
    wins += finishMs(4, 4, top, o, n) < rivalMs;
    burstWins += finishMs(4, 5, top, o, n) < rivalMs * 0.9f;  // the red zone wins by more
    jogWins += finishMs(3, 3, top, o, n) < rivalMs;
  }
  CHECK_EQ(wins, 20);
  CHECK(burstWins >= 18);
  CHECK_EQ(jogWins, 0);
}

TEST(Race, OneTripStillLeavesTimeToWin) {
  // gear 4 all the way, but tripping over the first rock: the red zone catches up
  const float top = race::topSpeed(100);
  const float rivalMs = race::kLength / race::rivalPace(100, 100) * 1000;
  const race::Obstacle rock[1] = { { 600.0f, race::ROCK } };
  CHECK(finishMs(4, 5, top, rock, 0) < rivalMs);
  race::Runner r;
  race::shift(r, 4);
  uint32_t ms = 0;
  while (r.pos < race::kLength && ms < 120000) {  // no jumping: it trips
    if (!r.tired) race::shift(r, (r.heat > 0.85f ? 4 : (r.heat < 0.4f ? 5 : r.gear)) - r.gear);
    race::step(r, 50, top, rock, 1);
    ms += 50;
  }
  CHECK(ms < rivalMs);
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

// ---------------------------------------------------------------- balloon
TEST(Balloon, BlowingLiftsAndStoppingSinks) {
  float y = 250, v = 0;
  for (int i = 0; i < 20; i++) balloon::step(y, v, 1.0f, 50);
  CHECK(y < 200);
  for (int i = 0; i < 100; i++) balloon::step(y, v, 1.0f, 50);
  CHECK_EQ(y, balloon::kTop);  // it stops at the top
  for (int i = 0; i < 100; i++) balloon::step(y, v, 0.0f, 50);
  CHECK_EQ(y, balloon::kBottom);
  CHECK_EQ(v, 0.0f);
  // a gentle blow holds it about level
  float h = 200, hv = 0;
  for (int i = 0; i < 40; i++) balloon::step(h, hv, balloon::kFall / balloon::kLift, 50);
  CHECK_RANGE(h, 199.0f, 201.0f);
}

TEST(Balloon, GetsQuickerAndBirdier) {
  CHECK(balloon::gapMs(0) > balloon::gapMs(balloon::kRoundMs));
  CHECK(balloon::speed(0) < balloon::speed(balloon::kRoundMs));
  int birds0 = 0, birds1 = 0;
  for (uint32_t r = 0; r < 1000; r++) {
    birds0 += balloon::kindOf(r * 7919u, 0) == balloon::BIRD;
    birds1 += balloon::kindOf(r * 7919u, balloon::kRoundMs) == balloon::BIRD;
  }
  CHECK_RANGE(birds0, 200, 300);
  CHECK_RANGE(birds1, 350, 450);
}

TEST(Balloon, ThingsComeWithinReachAndTouchTheBalloonOrThePet) {
  for (uint32_t r = 0; r < 2000; r += 37) {
    const float y = balloon::rowY(r);
    CHECK(y > balloon::kTop - balloon::kHangTop && y < balloon::kBottom + balloon::kHangBottom);
  }
  CHECK(balloon::touches(200, 200, 210, 170));   // the balloon
  CHECK(balloon::touches(200, 200, 190, 360));   // the pet under it
  CHECK(!balloon::touches(200, 200, 260, 200));  // beside it
  CHECK(!balloon::touches(200, 200, 200, 120));  // over it
}

// ---------------------------------------------------------------- rescue
// A round with surges on the board's schedule, in steps of 50 ms. Each step the
// player reels `calm` or `inSurge` detents a second (negative lets rope out),
// and lets one detent out whenever the tension passes `easeAt`. Returns the
// tenths of a second it took to end, the rope as it ended in `r`.
static uint32_t playRescue(rescue::Rope &r, float calm, float inSurge, float easeAt, uint32_t seed) {
  uint32_t rnd = seed, t = 0;
  auto next = [&rnd]() { return rnd = rnd * 1664525u + 1013904223u; };
  uint32_t at = rescue::kCalmMs + rescue::surgeGapMs(next()), end = at + rescue::surgeLenMs(next());
  float owed = 0;
  for (; t < 120000 && !rescue::safe(r) && !rescue::gone(r); t += 50) {
    if (t >= end) {
      at = t + rescue::surgeGapMs(next());
      end = at + rescue::surgeLenMs(next());
    }
    const bool surge = t >= at;
    owed += (surge ? inSurge : calm) * 0.05f;
    const int whole = (int)owed;
    owed -= whole;
    rescue::reel(r, whole, surge);
    if (r.tension > easeAt) rescue::reel(r, -1, surge);
    rescue::step(r, 50, surge);
  }
  return t / 100;
}

TEST(Rescue, ReelingBringsItInAndTheCurrentTakesItOut) {
  rescue::Rope r;
  CHECK_EQ(r.dist, rescue::kStart);
  rescue::reel(r, 5, false);
  CHECK_RANGE(r.dist, rescue::kStart - 5 * rescue::kReel - 0.001f, rescue::kStart - 5 * rescue::kReel + 0.001f);
  const float d = r.dist;
  rescue::step(r, 1000, false);
  CHECK_RANGE(r.dist, d + rescue::kDrift - 0.001f, d + rescue::kDrift + 0.001f);
  rescue::Rope s;
  rescue::step(s, 1000, true);
  CHECK(s.dist - rescue::kStart > rescue::kDrift);  // a surge carries it further
}

TEST(Rescue, ReelingTightensTheRopeAndItEasesWhenLeftAlone) {
  rescue::Rope r;
  rescue::reel(r, 10, false);
  CHECK(r.tension > 0.3f);
  const float t = r.tension;
  rescue::step(r, 500, false);
  CHECK(r.tension < t);
  rescue::step(r, 5000, false);
  CHECK_EQ(r.tension, 0.0f);
  CHECK(!r.snapped);
}

TEST(Rescue, LettingRopeOutLoosensItButGivesGround) {
  rescue::Rope r;
  rescue::reel(r, 10, false);
  const float t = r.tension, d = r.dist;
  rescue::reel(r, -2, false);
  CHECK(r.tension < t);
  CHECK(r.dist > d);
  rescue::reel(r, -50, false);
  CHECK_EQ(r.tension, 0.0f);
  CHECK(r.dist <= rescue::kFar);
}

TEST(Rescue, ASurgeStrainsTheRopeOnItsOwnAndReelingInOneSnapsIt) {
  rescue::Rope r;
  rescue::step(r, 1000, true);
  CHECK(r.tension > 0.0f);  // nobody reels, and still it pulls
  rescue::Rope s, c;
  rescue::reel(s, 4, true);
  rescue::reel(c, 4, false);
  CHECK(s.tension > c.tension);  // reeling against the surge costs more
  rescue::reel(s, 20, true);
  CHECK(s.snapped);
  CHECK(rescue::gone(s));
  CHECK(!rescue::safe(s));
  const float d = s.dist;
  rescue::reel(s, 10, false);  // a snapped rope reels nothing
  rescue::step(s, 1000, false);
  CHECK_EQ(s.dist, d);
}

TEST(Rescue, SurgesComeEveryFewSecondsAndLastAboutOne) {
  for (uint32_t k = 0; k < 500; k++) {
    const uint32_t rnd = k * 2654435761u;
    CHECK_RANGE(rescue::surgeGapMs(rnd), 2500u, 5000u);
    CHECK_RANGE(rescue::surgeLenMs(rnd), 900u, 1500u);
  }
}

TEST(Rescue, APatientPlayerBringsItHome) {
  for (uint32_t seed = 1; seed <= 20; seed++) {
    rescue::Rope r;
    const uint32_t tenths = playRescue(r, 8, 0, 0.7f, seed);
    CHECK(rescue::safe(r));
    CHECK(tenths <= 450);
  }
}

TEST(Rescue, AQuickHandThatEasesOffInTheSurgesIsFaster) {
  uint32_t slow = 0, quick = 0;
  for (uint32_t seed = 1; seed <= 20; seed++) {
    rescue::Rope a, b;
    slow += playRescue(a, 8, 0, 0.7f, seed);
    quick += playRescue(b, 12, -2, 0.7f, seed);
    CHECK(rescue::safe(b));
  }
  CHECK(quick * 10 < slow * 7);
}

TEST(Rescue, ReelingFlatOutSnapsTheRope) {
  for (uint32_t seed = 1; seed <= 20; seed++) {
    rescue::Rope r;
    playRescue(r, 16, 16, 2.0f, seed);
    CHECK(r.snapped);
  }
}

TEST(Rescue, LeftAloneItReachesTheFarBank) {
  rescue::Rope r;
  const uint32_t tenths = playRescue(r, 0, 0, 2.0f, 7);
  CHECK(rescue::gone(r));
  CHECK(!r.snapped);
  CHECK_EQ(r.dist, rescue::kFar);
  CHECK(tenths <= 400);
}

TEST(Rescue, ARescueWorksThePetHarderThanAMiss) {
  CHECK(rescue::effort(true, 0) > rescue::effort(false, 1.0f));
  CHECK(rescue::effort(false, 2.0f) > rescue::effort(false, rescue::kStart));
  CHECK_EQ(rescue::effort(false, rescue::kFar), rescue::effort(false, rescue::kStart));
}
