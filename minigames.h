#pragma once
#include <stdint.h>
#include <stdlib.h>

// The P4 Knob's five minigames, picked from a menu on the play button. The
// first three train SPEED, the balloon DEFENCE and the rescue STRENGTH
// (Pet::miniResult):
//
//  - race: the pet runs a straight track against a rival. The knob sets its
//    speed in gears and the speed holds; the top two heat it up, and too long
//    there leaves it out of breath. A tap jumps rocks and puddles, as far as
//    the speed carries it.
//  - mole: Diglett pop out of a ring of holes; tap them before they hide, and
//    leave the Voltorb alone. A golden one is worth three.
//  - catcher: berries fall and the pet catches them, moved by the knob or a
//    finger. Missing a berry or catching a rock costs one of three lives.
//  - balloon: the pet hangs from a balloon that rises while the player blows
//    on the microphones and sinks when they stop. Stars score; a bird costs one
//    of three lives.
//  - rescue: a wild Pokemon is caught in a river's current, and the pet pulls
//    it out with a rope. The knob reels it in (or lets rope out the other way);
//    reeling tightens the rope, the current's surges pull on it by themselves,
//    and too tight snaps it.
//
// A round good enough (kStoneScore, a won race or a rescue) earns an evolution stone
// once a day per game (Pet::miniStone).
// Pure rules, no Arduino, covered by test/test_minigames.cpp; the sketch draws
// the games and passes the random numbers and the time in.

namespace race {

// The track runs left to right, in pixels at the screen's scale. The knob sets
// the pet's speed in gears, and the speed holds; the two top gears are the red
// zone, which heats it up: too long there and it is out of breath. A tap jumps,
// as far as the speed carries it: rocks need a little speed, puddles more.
constexpr float kLength = 6500.0f;
constexpr int kGears = 6;
constexpr int kRedFrom = 5;          // gears 5 and 6
constexpr int kTiredGear = 2;        // where an overheated pet is held
constexpr float kAccel = 4.0f;       // share of the gap to the gear's speed closed per second
constexpr float kHeatUp5 = 0.14f;    // heat per second in gear 5 (full after ~7 s)
constexpr float kHeatUp6 = 0.26f;    // and in gear 6 (~4 s)
constexpr float kCool = 0.25f;       // heat lost per second outside the red zone
constexpr float kCooled = 0.3f;      // out of breath until the heat is down to this
constexpr uint32_t kAirMs = 650;     // a jump's time in the air, at any speed
constexpr uint32_t kStumbleMs = 900;
constexpr float kFoot = 10.0f;       // half the runner's width, which must clear an obstacle
constexpr uint8_t kMaxObstacles = 20;
constexpr float kRivalShare = 0.6f; // of the pet's top speed, against an equal

enum Kind : uint8_t { ROCK, PUDDLE };
struct Obstacle {
  float at;      // where it starts
  uint8_t kind;
};
inline float widthOf(uint8_t kind) { return kind == PUDDLE ? 100.0f : 24.0f; }

struct Runner {
  float pos = 0;            // distance run
  float v = 0;              // pixels per second
  int8_t gear = 0;          // 0 (standing) .. kGears
  float heat = 0;           // 0..1
  bool tired = false;       // overheated: held at kTiredGear until cooled
  uint32_t airMs = 0;       // time left in the air
  uint32_t stumbleMs = 0;   // time left tripped
  uint8_t next = 0;         // the first obstacle not yet behind it
};

// The speed in the top gear, from the pet's SPEED stat: training shows.
inline float topSpeed(uint16_t speStat) {
  const float t = 300.0f + speStat / 3.0f;
  return t > 400.0f ? 400.0f : t;
}

// The knob: `detents` gears up (clockwise) or down. Ignored while out of breath.
inline void shift(Runner &r, int detents) {
  if (r.tired) return;
  int g = r.gear + detents;
  r.gear = (int8_t)(g < 0 ? 0 : (g > kGears ? kGears : g));
}

// A tap: a jump, if it runs on the ground. Returns whether it jumped.
inline bool jump(Runner &r) {
  if (r.airMs || r.stumbleMs || r.v < 1.0f) return false;
  r.airMs = kAirMs;
  return true;
}

// Whether a jump now would land with `o` right in the middle of it (a player's
// best timing; the tests and nothing else use it).
inline bool shouldJump(const Runner &r, const Obstacle &o) {
  if (r.airMs || r.stumbleMs || r.pos + kFoot > o.at) return false;
  return o.at + widthOf(o.kind) / 2 - r.pos <= r.v * kAirMs / 2000.0f;
}

// The runner after `dtMs` with `top` its top speed, on a track with `n`
// obstacles in order. Returns true if it tripped over one (it stops, drops to
// gear 1 and walks on past it after kStumbleMs).
inline bool step(Runner &r, uint32_t dtMs, float top, const Obstacle *obs, uint8_t n) {
  const float dt = dtMs / 1000.0f;
  if (r.gear >= kRedFrom && !r.tired) r.heat += (r.gear >= kGears ? kHeatUp6 : kHeatUp5) * dt;
  else r.heat -= kCool * dt;
  if (r.heat < 0) r.heat = 0;
  if (r.heat >= 1.0f) {
    r.heat = 1.0f;
    r.tired = true;
  }
  if (r.tired) {
    r.gear = kTiredGear;
    if (r.heat <= kCooled) r.tired = false;
  }
  if (!r.airMs) {  // in the air it keeps the speed it took off with
    const float target = r.stumbleMs ? 0.0f : top * r.gear / kGears;
    const float k = kAccel * dt > 1.0f ? 1.0f : kAccel * dt;
    r.v += (target - r.v) * k;
  }
  r.pos += r.v * dt;
  r.airMs = r.airMs > dtMs ? r.airMs - dtMs : 0;
  r.stumbleMs = r.stumbleMs > dtMs ? r.stumbleMs - dtMs : 0;
  while (r.next < n && r.pos - kFoot >= obs[r.next].at + widthOf(obs[r.next].kind)) r.next++;
  if (r.next >= n || r.airMs || r.stumbleMs) return false;
  const Obstacle &o = obs[r.next];
  if (r.pos + kFoot <= o.at) return false;
  r.next++;  // tripped: once over it is enough
  r.v = 0;
  r.gear = r.tired ? kTiredGear : 1;
  r.stumbleMs = kStumbleMs;
  return true;
}

// The obstacles of a lane, in order: 350-650 px apart, the first at 600 or
// more and the last well before the finish; puddles (if asked) one in three.
// Returns how many, at most `max`.
inline uint8_t layout(uint32_t rnd, Obstacle *out, uint8_t max, bool puddles) {
  uint32_t x = rnd | 1;
  float at = 600.0f;
  uint8_t n = 0;
  while (n < max) {
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    const uint8_t kind = puddles && x % 3 == 0 ? PUDDLE : ROCK;
    if (at + widthOf(kind) > kLength - 300.0f) break;
    out[n++] = { at, kind };
    at += 350.0f + (x >> 8) % 301;
  }
  return n;
}

// The rival's steady pace: kRivalShare of the pet's top speed against an equal
// (gear 4 beats it; the red zone makes up for a trip), from 85% to 120% of that
// by the stats.
inline float rivalPace(uint16_t rivalSpe, uint16_t petSpe) {
  float k = petSpe ? (float)rivalSpe / petSpe : 1.0f;
  k = k < 0.85f ? 0.85f : (k > 1.2f ? 1.2f : k);
  return kRivalShare * topSpeed(petSpe) * k;
}

// The rival's speed at `pos`: its pace with a little sway, and a push near the
// finish so a lead is never safe.
inline float rivalSpeed(float pace, float pos, uint32_t ms) {
  const float sway = 1.0f + 0.08f * ((ms / 700) % 3 == 0 ? -1 : 1);
  const float push = pos > kLength * 0.85f ? 1.1f : 1.0f;
  return pace * sway * push;
}

// Whether the rival trips over its obstacle `i` (one in seven or so), so it can
// be caught too.
inline bool rivalTrips(uint32_t rnd, uint8_t i) {
  uint32_t x = (rnd ^ (0x9E3779B9u * (i + 1))) | 1;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  return x % 100 < 15;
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

constexpr uint16_t kStoneScore = 25;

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

constexpr uint16_t kStoneScore = 20;

}  // namespace catcher

namespace balloon {

constexpr uint32_t kRoundMs = 45000;
constexpr uint8_t kLives = 3;
constexpr float kTop = 110.0f, kBottom = 300.0f;  // the balloon's centre on the screen
constexpr float kFall = 160.0f;   // px/s^2 down with no blowing
constexpr float kLift = 480.0f;   // px/s^2 up at a full blow
constexpr float kMaxV = 170.0f;
constexpr float kHangTop = 46.0f, kHangBottom = 190.0f;  // the balloon and the pet under it, from the centre
constexpr float kHalfW = 46.0f;
constexpr uint16_t kStoneScore = 10;
enum Kind : uint8_t { STAR, BIRD };

// One step of the balloon for `blow` (0 to 1): the fall, the lift, and the top
// and bottom it cannot pass, where it stops.
inline void step(float &y, float &v, float blow, uint32_t dtMs) {
  const float dt = dtMs / 1000.0f;
  v += (kFall - kLift * blow) * dt;
  if (v > kMaxV) v = kMaxV;
  if (v < -kMaxV) v = -kMaxV;
  y += v * dt;
  if (y < kTop) { y = kTop; v = 0; }
  if (y > kBottom) { y = kBottom; v = 0; }
}

// Time to the next thing and its speed in px/s: from 1100 to 600 ms and from
// 110 to 210 as the round goes on.
inline uint32_t gapMs(uint32_t elapsed) {
  const uint32_t e = elapsed > kRoundMs ? kRoundMs : elapsed;
  return 1100 - 500 * e / kRoundMs;
}
inline float speed(uint32_t elapsed) {
  const uint32_t e = elapsed > kRoundMs ? kRoundMs : elapsed;
  return 110.0f + 100.0f * e / kRoundMs;
}

// What comes: a bird one time in four at first, two in five by the end.
inline uint8_t kindOf(uint32_t rnd, uint32_t elapsed) {
  const uint32_t e = elapsed > kRoundMs ? kRoundMs : elapsed;
  return rnd % 100 < 25 + 15 * e / kRoundMs ? BIRD : STAR;
}

// The height it comes at: anywhere the balloon or the pet can reach.
inline float rowY(uint32_t rnd) {
  const float lo = kTop - kHangTop + 20.0f, hi = kBottom + kHangBottom - 20.0f;
  return lo + (float)(rnd % 1000) / 999.0f * (hi - lo);
}

// Whether a thing at (tx, ty) touches the balloon or the pet hanging from it,
// centred at (bx, by).
inline bool touches(float bx, float by, float tx, float ty) {
  return tx > bx - kHalfW && tx < bx + kHalfW && ty > by - kHangTop && ty < by + kHangBottom;
}

inline uint8_t effort(uint16_t score) { return score * 2 > 255 ? 255 : (uint8_t)(score * 2); }

}  // namespace balloon

namespace rescue {

// Distances in metres from the pet's bank, tension from 0 (slack) to 1 (it
// snaps). The current takes the Pokemon out all the time and more in a surge;
// the rope sheds tension on its own, and a surge strains it by itself.
constexpr float kStart = 10.0f;      // out this far when the round starts
constexpr float kFar = 20.0f;        // out this far, it climbs out on the far bank
constexpr float kReel = 0.12f;       // metres per detent, in or out
constexpr float kDrift = 0.3f;       // m/s the current takes it out
constexpr float kSurgeDrift = 0.8f;  // and in a surge
constexpr float kPull = 0.04f;       // tension per detent reeled in
constexpr float kSurgePull = 0.12f;  // per detent reeled in against a surge
constexpr float kLetOut = 0.12f;     // tension shed per detent let out
constexpr float kStrain = 0.6f;      // tension per second a surge adds by itself
constexpr float kEase = 0.4f;        // tension the rope sheds per second
constexpr float kTight = 0.8f;       // from here the gauge is red
constexpr uint32_t kCalmMs = 3000;   // no surge in the first seconds

struct Rope {
  float dist = kStart;
  float tension = 0;
  bool snapped = false;
};

inline void tighten(Rope &r, float by) {
  r.tension += by;
  if (r.tension < 0) r.tension = 0;
  if (r.tension >= 1) {
    r.tension = 1;
    r.snapped = true;
  }
}

// The knob: `detents` reeled in (clockwise) or, negative, let out. Nothing
// once the rope has snapped.
inline void reel(Rope &r, int detents, bool surge) {
  if (r.snapped || detents == 0) return;
  r.dist -= detents * kReel;
  if (r.dist < 0) r.dist = 0;
  if (r.dist > kFar) r.dist = kFar;
  tighten(r, detents > 0 ? detents * (surge ? kSurgePull : kPull) : detents * kLetOut);
}

// The rope after `dtMs`: the current's pull, and the tension it sheds or, in
// a surge, gains. Nothing once it is over.
inline void step(Rope &r, uint32_t dtMs, bool surge) {
  if (r.snapped || r.dist <= 0) return;
  const float dt = dtMs / 1000.0f;
  r.dist += (surge ? kSurgeDrift : kDrift) * dt;
  if (r.dist > kFar) r.dist = kFar;
  tighten(r, ((surge ? kStrain : 0) - kEase) * dt);
}

inline bool safe(const Rope &r) { return !r.snapped && r.dist <= 0; }
inline bool gone(const Rope &r) { return r.snapped || r.dist >= kFar; }

// The calm before the next surge, and how long that surge lasts.
inline uint32_t surgeGapMs(uint32_t rnd) { return 2500 + rnd % 2501; }
inline uint32_t surgeLenMs(uint32_t rnd) { return 900 + (rnd >> 12) % 601; }

// How hard the round worked the pet (Pet::miniResult): a rescue is worth more,
// and a miss counts how close it got.
inline uint8_t effort(bool won, float dist) {
  if (won) return 18;
  const float got = dist >= kStart ? 0 : (kStart - dist) / kStart;
  return (uint8_t)(4 + 10 * got);
}

}  // namespace rescue
