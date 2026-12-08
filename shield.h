#pragma once
#include <stdint.h>
#include <stdlib.h>

// The shield game on the P4 Knob: rocks fly at the pet from above and from the
// sides, and the knob (or a finger) turns a shield round it to meet them. Each
// block trains the defence; three rocks through and the round is over. A mark
// on the rim shows where the next rock will come from, so it is fair.
//
// Pure rules in degrees, 0 straight up and growing clockwise; the sketch draws
// it. test/test_shield.cpp covers them.

namespace shield {

constexpr int kArcStart = 24;    // the shield covers 48 degrees at first...
constexpr int kArcMin = 16;      // ...and narrows to 32: past half a detent, so any rock can be met
constexpr int kKnobStep = 15;    // degrees per detent
constexpr int kReach = 100;      // rocks come from -100..100 degrees (never from below)
constexpr uint8_t kLives = 3;

// An angle brought into -179..180.
inline int wrapDeg(int a) {
  a %= 360;
  if (a > 180) a -= 360;
  if (a <= -180) a += 360;
  return a;
}

// Half the shield's arc for the `n`-th rock (from 0): a degree narrower every
// four rocks, down to kArcMin.
inline int halfArc(uint16_t n) {
  const int a = kArcStart - n / 4;
  return a < kArcMin ? kArcMin : a;
}

// Whether a shield at `shieldDeg`, `half` degrees each side, meets a rock
// coming from `rockDeg`.
inline bool blocks(int shieldDeg, int rockDeg, int half) {
  return abs(wrapDeg(rockDeg - shieldDeg)) <= half;
}

// The shield where a finger touches, from the pet's centre (dx right, dy down),
// kept within the reach of the rocks.
inline int shieldFromTouch(int dx, int dy) {
  if (dx == 0 && dy >= 0) return 0;
  // atan2 without float: the octant and a linear guess are plenty for 15-degree aim
  const int ax = abs(dx), ay = abs(dy);
  int deg = ax >= ay ? 45 * ay / (ax ? ax : 1) : 90 - 45 * ax / (ay ? ay : 1);  // 0..90 from the horizontal
  deg = dy <= 0 ? 90 - deg : 90 + deg;  // from straight up, on the right
  if (dx < 0) deg = -deg;
  return deg > kReach ? kReach : deg < -kReach ? -kReach : deg;
}

// The shield after `steps` detents of the knob, kept within reach.
inline int shieldFromKnob(int deg, int steps) {
  const int d = deg + steps * kKnobStep;
  return d > kReach ? kReach : d < -kReach ? -kReach : d;
}

struct Rock {
  int16_t deg;      // where it comes from
  uint16_t speed;   // pixels per second
  uint16_t warnMs;  // how long its mark shows before it sets off
};

// The `n`-th rock (from 0): quicker and with less warning as the round goes on,
// and never from within 40 degrees of the last one, so the shield has to move.
inline Rock next(uint16_t n, uint32_t rnd, int lastDeg) {
  Rock r;
  // the reach without the 79 degrees round the last one: a part on each side
  const int lo1 = -kReach, hi1 = lastDeg - 40 < kReach ? lastDeg - 40 : kReach;
  const int lo2 = lastDeg + 40 > -kReach ? lastDeg + 40 : -kReach, hi2 = kReach;
  const int n1 = hi1 >= lo1 ? hi1 - lo1 + 1 : 0, n2 = hi2 >= lo2 ? hi2 - lo2 + 1 : 0;
  const int k = (int)(rnd % (uint32_t)(n1 + n2));
  r.deg = (int16_t)(k < n1 ? lo1 + k : lo2 + (k - n1));
  const uint32_t sp = 130u + 8u * n;
  r.speed = (uint16_t)(sp > 320 ? 320 : sp);
  const int warn = 800 - 20 * (int)n;
  r.warnMs = (uint16_t)(warn < 300 ? 300 : warn);
  return r;
}

}  // namespace shield
