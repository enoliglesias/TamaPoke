#pragma once
#include <stdint.h>
#include "dex.h"

// The league (HAS_ENCOUNTERS): eight leaders, one per type, beaten in order
// for their badges, the player's trainer rank. Each one lets a pet in from its
// own level and fields one Pokemon of its type at that level, trained more for
// each leader. Pure rules, covered by test/test_battle.cpp; the sketch runs the
// match with the battle (battle.h) and the badges live in the Pet.

namespace league {

constexpr uint8_t kLeaders = 8;
constexpr uint8_t kRanks = 6;  // from no badge to all eight

struct Leader {
  uint8_t type;  // PokeType
  uint16_t lv;   // the pet's level it asks for
  int16_t ace;   // the Pokemon it fields
};

inline const Leader &leader(uint8_t i) {
  static const Leader L[kLeaders] = {
    { T_ROCK, 10, 139 },     { T_WATER, 18, 130 },  { T_ELECTRIC, 26, 135 }, { T_GRASS, 34, 103 },
    { T_POISON, 42, 89 },    { T_PSYCHIC, 50, 97 }, { T_FIRE, 58, 38 },      { T_GROUND, 66, 105 },
  };
  return L[i < kLeaders ? i : kLeaders - 1];
}

// The next leader to beat with these `badges` (a bit each), kLeaders when all are.
inline uint8_t next(uint8_t badges) {
  uint8_t i = 0;
  while (i < kLeaders && (badges & (1 << i))) i++;
  return i;
}

// Whether a pet of level `petLv` may challenge leader `i`: the next one, once
// the pet has reached its level.
inline bool canChallenge(uint8_t badges, uint8_t i, uint16_t petLv) {
  return i < kLeaders && i == next(badges) && petLv >= leader(i).lv;
}

// Its Pokemon's level and training (each of ATK, DEF and SPE). The level is the
// one it asks for: its Pokemon is already a final form, so a pet that has just
// reached it has a fair match, and each level it gains on top tells.
inline uint16_t foeLevel(uint8_t i) { return leader(i).lv; }
inline uint8_t training(uint8_t i) {
  const uint16_t t = 20 + 8 * (i < kLeaders ? i : kLeaders - 1);
  return t > 100 ? 100 : (uint8_t)t;
}

// The trainer rank from the badges: 0 none, then one step for every two badges,
// and the last for all eight.
inline uint8_t rank(uint8_t badges) {
  uint8_t n = 0;
  for (uint8_t b = badges; b; b &= b - 1) n++;
  return n == kLeaders ? kRanks - 1 : (uint8_t)((n + 1) / 2);
}

}  // namespace league
