#pragma once
#include <stdint.h>
#include <stdlib.h>

// The P4 Knob's three minigames, picked from a menu on the play button. All of
// them train SPEED (Pet::miniResult):
//
//  - race: the pet runs laps round the edge of the screen against a rival. The
//    knob is its legs: each detent pushes it on, but it runs out of breath if
//    spun without a pause. A tap jumps the rocks on the track.
//  - mole: Diglett pop out of a ring of holes; tap them before they hide, and
//    leave the Voltorb alone. A golden one is worth three.
//  - catcher: berries fall and the pet catches them, moved by the knob or a
//    finger. Missing a berry or catching a rock costs one of three lives.
//
// Pure rules, no Arduino, covered by test/test_minigames.cpp; the sketch draws
// the games and passes the random numbers and the time in.

namespace race {

constexpr int kLaps = 3;
constexpr float kLength = 360.0f * kLaps;  // degrees round the track
constexpr float kDrain = 1.6f;    // breath per detent
constexpr float kRegen = 12.0f;   // breath back per second, always
constexpr float kRested = 35.0f;  // out of breath until it has this much back
constexpr float kDrag = 1.2f;     // share of the speed lost per second
constexpr float kTopSpeed = 170.0f;
constexpr float kTiredSpeed = 45.0f;
constexpr uint8_t kRocks = 3;

struct Runner {
  float pos = 0;          // degrees run, 0..kLength
  float v = 0;            // degrees per second
  float breath = 100;     // 0..100
  bool tired = false;     // ran out of breath: slow until kRested
};

// Degrees per second a detent adds, from the pet's SPEED stat: training shows.
inline float boostOf(uint16_t speStat) {
  const float b = 12.0f + speStat / 20.0f;
  return b > 24.0f ? 24.0f : b;
}

// The pet runner after `dtMs` with `detents` turned in that time.
inline void step(Runner &r, int detents, uint32_t dtMs, float boost) {
  const float dt = dtMs / 1000.0f;
  if (detents < 0) detents = -detents;  // either way round runs
  if (detents && !r.tired) {
    r.v += detents * boost;
    r.breath -= detents * kDrain;
  }
  if (r.breath <= 0) {
    r.breath = 0;
    r.tired = true;
  }
  r.breath += kRegen * dt;
  if (r.breath > 100) r.breath = 100;
  if (r.tired && r.breath >= kRested) r.tired = false;
  r.v -= r.v * kDrag * dt;
  const float top = r.tired ? kTiredSpeed : kTopSpeed;
  if (r.v > top) r.v = top;
  if (r.v < 0) r.v = 0;
  r.pos += r.v * dt;
  if (r.pos > kLength) r.pos = kLength;
}

// The rival's steady pace, from both SPEED stats: 120 degrees a second against
// an equal (beaten by about ten detents a second, kept up), between 96 and 150.
inline float rivalPace(uint16_t rivalSpe, uint16_t petSpe) {
  float k = petSpe ? (float)rivalSpe / petSpe : 1.0f;
  k = k < 0.8f ? 0.8f : (k > 1.25f ? 1.25f : k);
  return 120.0f * k;
}

// The rival's speed at `pos`: its pace with a little sway, and a push on the
// last lap so a lead is never safe.
inline float rivalSpeed(float pace, float pos, uint32_t ms) {
  const float sway = 1.0f + 0.08f * ((ms / 700) % 3 == 0 ? -1 : 1);
  const float push = pos > kLength - 360.0f ? 1.1f : 1.0f;
  return pace * sway * push;
}

// The rocks on the pet's lane, at three angles at least 70 degrees apart and
// clear of the start (30..330).
inline void rocks(uint32_t rnd, int16_t out[kRocks]) {
  out[0] = (int16_t)(40 + rnd % 60);            // 40..99
  out[1] = (int16_t)(150 + (rnd >> 8) % 60);    // 150..209
  out[2] = (int16_t)(260 + (rnd >> 16) % 60);   // 260..319
}

// Whether running from `before` to `after` crossed the rock at `deg` on some lap.
inline bool crosses(float before, float after, int16_t deg) {
  for (int lap = 0; lap < kLaps; lap++) {
    const float at = deg + 360.0f * lap;
    if (before < at && after >= at) return true;
  }
  return false;
}

// How hard the round worked the pet (Pet::miniResult): a win is worth more,
// and a loss counts the distance run.
inline uint8_t effort(bool won, float pos) {
  return won ? 18 : (uint8_t)(4 + 10 * pos / kLength);
}

}  // namespace race

namespace mole {

constexpr uint8_t kHoles = 8;
constexpr uint32_t kRoundMs = 30000;
constexpr uint8_t kMaxUp = 3;  // at most this many out at once
enum Kind : uint8_t { DIGLETT, GOLDEN, VOLTORB };

// Time to the next pop and how long one stays up: both shrink as the round
// goes on, from 950 to 450 ms and from 1200 to 600 ms.
inline uint32_t gapMs(uint32_t elapsed) {
  const uint32_t e = elapsed > kRoundMs ? kRoundMs : elapsed;
  return 950 - 500 * e / kRoundMs;
}
inline uint32_t upMs(uint32_t elapsed) {
  const uint32_t e = elapsed > kRoundMs ? kRoundMs : elapsed;
  return 1200 - 600 * e / kRoundMs;
}

// What pops out: a Voltorb one time in six, a golden Diglett one in twelve.
inline uint8_t kindOf(uint32_t rnd) {
  const uint32_t k = rnd % 12;
  return k == 0 ? GOLDEN : (k <= 2 ? VOLTORB : DIGLETT);
}

// A free hole (not in `busy`, a bit per hole), or -1 if all are taken.
inline int8_t freeHole(uint8_t busy, uint32_t rnd) {
  uint8_t n = 0, free[kHoles];
  for (uint8_t h = 0; h < kHoles; h++)
    if (!(busy & (1 << h))) free[n++] = h;
  return n ? (int8_t)free[rnd % n] : -1;
}

// Points for a tap on `kind` with `combo` hits in a row before it: a Diglett
// is 1, 2 from five in a row; a golden one 3; a Voltorb takes 3 away.
inline int points(uint8_t kind, uint8_t combo) {
  if (kind == VOLTORB) return -3;
  if (kind == GOLDEN) return 3;
  return combo >= 5 ? 2 : 1;
}

inline uint8_t effort(uint16_t score) { return score / 2 > 255 ? 255 : (uint8_t)(score / 2); }

}  // namespace mole

namespace catcher {

constexpr uint8_t kLives = 3;
constexpr int kReach = 140;  // drops fall within this of the centre
constexpr int kHands = 44;   // caught within this of the pet's middle
enum Kind : uint8_t { RED, BLUE, GREEN, CANDY, ROCK };

// Time to the next drop and its speed in pixels a second, as more fall: from
// 1000 to 420 ms and from 120 to 300.
inline uint32_t gapMs(uint16_t n) {
  return n >= 48 ? 420 : 1000 - 12u * n;
}
inline float speed(uint16_t n) {
  const float s = 120.0f + 4.0f * n;
  return s > 300.0f ? 300.0f : s;
}

// What falls: rocks more often as it goes on (from one in ten to one in four),
// a candy one in fifteen, berries the rest.
inline uint8_t kindOf(uint32_t rnd, uint16_t n) {
  const uint32_t rockIn100 = 10 + (n > 30 ? 15 : n / 2);
  if (rnd % 100 < rockIn100) return ROCK;
  if ((rnd >> 8) % 15 == 0) return CANDY;
  return (uint8_t)((rnd >> 12) % 3);  // RED, BLUE or GREEN
}

// Where it falls, from the centre: anywhere in reach, but never right where
// the last one did, so each one is a move.
inline int dropX(uint32_t rnd, int lastX) {
  int x = (int)(rnd % (2 * kReach + 1)) - kReach;
  if (abs(x - lastX) < 50) x = x + (x < lastX ? -60 : 60);
  if (x > kReach) x -= 2 * 60 + 10;
  if (x < -kReach) x += 2 * 60 + 10;
  return x;
}

inline bool caught(int dropX, int petX) { return abs(dropX - petX) <= kHands; }

inline int points(uint8_t kind) { return kind == CANDY ? 3 : (kind == ROCK ? 0 : 1); }

inline uint8_t effort(uint16_t score) { return score / 2 > 255 ? 255 : (uint8_t)(score / 2); }

// Fullness from a round: a berry is food after all (a point per four, up to 15).
inline uint8_t food(uint16_t berries) { return berries / 4 > 15 ? 15 : (uint8_t)(berries / 4); }

}  // namespace catcher
