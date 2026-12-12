#pragma once
#include <stdint.h>
#include "dex.h"

// Wild encounters on the P4 Knob (HAS_ENCOUNTERS): now and then a Pokemon of
// the scene's biome comes by, and a tap on it starts a short battle. The pet's
// training decides it: speed who strikes first, attack how hard, defence how
// much it takes. Each turn the player picks attack or guard; a guard takes the
// edge off the next blow and makes the pet's next attack stronger.
//
// Pure rules, no Arduino: test/test_battle.cpp covers them. The sketch draws
// the battle and passes the random numbers in, so the tests can choose them.

namespace battle {

struct Fighter {
  int16_t dex;
  uint16_t lv;
  uint16_t atk, def, spe;
  uint16_t hp, maxHp;
  uint8_t type;  // PokeType
};

// Hit points from the species' base and the level: from about 30 to 120.
inline uint16_t maxHpOf(uint8_t baseHp, uint16_t lv) {
  const uint32_t hp = 20u + baseHp / 2u + lv / 2u;
  return hp > 999 ? 999 : (uint16_t)hp;
}

// How well a move of type `a` lands on type `d`, in quarters: 6 is strong (half
// as much again), 3 weak (three quarters), 4 normal. Softer than the games'
// double and half: a pet has only its own type to fight with, and a chart that
// swung four times either way left some leaders out of reach whatever the
// level. A small first-generation chart: only the well-known pairs.
inline uint8_t typeQuarters(uint8_t a, uint8_t d) {
  struct Pair { uint8_t a, d, q; };
  static const Pair P[] = {
    {T_FIRE, T_GRASS, 8},    {T_FIRE, T_BUG, 8},       {T_FIRE, T_ICE, 8},
    {T_FIRE, T_WATER, 2},    {T_FIRE, T_ROCK, 2},      {T_FIRE, T_FIRE, 2},
    {T_WATER, T_FIRE, 8},    {T_WATER, T_GROUND, 8},   {T_WATER, T_ROCK, 8},
    {T_WATER, T_GRASS, 2},   {T_WATER, T_WATER, 2},
    {T_GRASS, T_WATER, 8},   {T_GRASS, T_GROUND, 8},   {T_GRASS, T_ROCK, 8},
    {T_GRASS, T_FIRE, 2},    {T_GRASS, T_BUG, 2},      {T_GRASS, T_GRASS, 2},
    {T_ELECTRIC, T_WATER, 8}, {T_ELECTRIC, T_GRASS, 2}, {T_ELECTRIC, T_GROUND, 1},
    {T_ICE, T_GRASS, 8},     {T_ICE, T_GROUND, 8},     {T_ICE, T_DRAGON, 8},
    {T_ICE, T_FIRE, 2},      {T_ICE, T_WATER, 2},
    {T_FIGHTING, T_NORMAL, 8}, {T_FIGHTING, T_ROCK, 8}, {T_FIGHTING, T_ICE, 8},
    {T_FIGHTING, T_PSYCHIC, 2}, {T_FIGHTING, T_GHOST, 1},
    {T_GROUND, T_FIRE, 8},   {T_GROUND, T_ELECTRIC, 8}, {T_GROUND, T_ROCK, 8},
    {T_GROUND, T_GRASS, 2},
    {T_ROCK, T_FIRE, 8},     {T_ROCK, T_ICE, 8},       {T_ROCK, T_BUG, 8},
    {T_PSYCHIC, T_FIGHTING, 8}, {T_PSYCHIC, T_POISON, 8},
    {T_BUG, T_GRASS, 8},     {T_BUG, T_PSYCHIC, 8},    {T_BUG, T_FIRE, 2},
    {T_POISON, T_GRASS, 8},  {T_POISON, T_BUG, 8},     {T_POISON, T_GROUND, 2},
    {T_GHOST, T_GHOST, 8},   {T_GHOST, T_NORMAL, 1},   {T_NORMAL, T_GHOST, 1},
    {T_NORMAL, T_ROCK, 2},   {T_DRAGON, T_DRAGON, 8},
  };
  for (const Pair &p : P)
    if (p.a == a && p.d == d) return p.q == 8 ? 6 : 3;  // "no effect" is only weak here: no dead turns
  return 4;
}

// How much a level gap changes a blow, in thirtieths: a thirtieth more for each
// level the attacker is above, up to double at 30, and a thirtieth less for
// each one below, down to half at 15. The level has to show: a pet far above
// a foe should win even when the types are against it.
inline uint16_t levelThirtieths(uint16_t atkLv, uint16_t defLv) {
  int gap = (int)atkLv - (int)defLv;
  if (gap > 30) gap = 30;
  if (gap < -15) gap = -15;
  return (uint16_t)(30 + gap);
}

// The damage of one blow, scaled by the level gap and the types. `roll` 0..15
// gives the usual spread (85..100 %);
// `guarded` the defender is guarding (a quarter gets through), `charged` the
// attacker guarded last turn (half as much again), `crit` a critical blow (half
// as much again, on top). At least 1.
inline uint16_t damage(const Fighter &a, const Fighter &d, bool guarded, bool charged, uint8_t roll,
                       bool crit = false) {
  uint32_t dmg = (uint32_t)a.atk * 14u / ((uint32_t)d.def + 30u) + 3u + a.lv / 8u;
  dmg = dmg * levelThirtieths(a.lv, d.lv) / 30u;
  dmg = dmg * typeQuarters(a.type, d.type) / 4u;
  dmg = dmg * (85u + (roll & 15u)) / 100u;
  if (charged) dmg = dmg * 3u / 2u;
  if (crit) dmg = dmg * 3u / 2u;
  if (guarded) dmg /= 4u;
  return dmg < 1 ? 1 : (uint16_t)(dmg > 999 ? 999 : dmg);
}

// Who strikes first: the quicker one, and a coin (`coin` & 1) on a tie.
inline bool petFirst(const Fighter &pet, const Fighter &wild, uint32_t coin) {
  if (pet.spe != wild.spe) return pet.spe > wild.spe;
  return coin & 1;
}

// The wild one guards about one turn in five, never twice in a row.
inline bool wildGuards(bool guardedLast, uint32_t rnd) {
  return !guardedLast && rnd % 5 == 0;
}

// The wild one's level: a little under the pet's to a little over, at least 2.
// Centred a touch above the pet so that, with the level gap counting, a wild
// battle is still about even.
inline uint16_t wildLevel(uint16_t petLv, uint32_t rnd) {
  const int lv = (int)petLv * (85 + (int)(rnd % 31)) / 100;  // 85..115 %
  return lv < 2 ? 2 : (lv > 999 ? 999 : (uint16_t)lv);
}

// One blow in sixteen is critical.
inline bool critical(uint32_t rnd) { return rnd % 16 == 0; }

// A sparring rival's level: a wild one's, two more for each win in a row (up
// to six), so a streak keeps getting harder.
inline uint16_t sparLevel(uint16_t petLv, uint8_t streak, uint32_t rnd) {
  const uint32_t lv = wildLevel(petLv, rnd) + 2u * (streak > 6 ? 6 : streak);
  return lv > 999 ? 999 : (uint16_t)lv;
}

// How the pet fought, for the stat a win trains most: blows that landed
// (attack), blows it guarded (defence) or turns it struck first (speed). The
// most counted wins; on a tie the stat with less training, so it evens out.
// STYLE_NONE when nothing was counted.
enum Style : uint8_t { STYLE_ATK, STYLE_DEF, STYLE_SPE, STYLE_NONE };
inline uint8_t styleOf(uint8_t hits, uint8_t guards, uint8_t firsts, uint8_t trAtk, uint8_t trDef, uint8_t trSpe) {
  const uint8_t pts[3] = { hits, guards, firsts }, tr[3] = { trAtk, trDef, trSpe };
  uint8_t best = STYLE_NONE;
  for (uint8_t i = 0; i < 3; i++) {
    if (!pts[i]) continue;
    if (best == STYLE_NONE || pts[i] > pts[best] || (pts[i] == pts[best] && tr[i] < tr[best])) best = i;
  }
  return best;
}

// Training for a wild one: as much as a pet of its level might have.
inline uint8_t wildTraining(uint16_t lv, uint32_t rnd) {
  const uint32_t t = rnd % (lv + 1u);
  return t > 100 ? 100 : (uint8_t)t;
}

// Who comes by: a first-stage species of the biome, as an egg could hatch
// (never a legendary). Evolved forms come too once the pet is past their level,
// one time in four. 0 if the biome has none.
inline int16_t wildPick(uint8_t biome, uint16_t petLv, uint32_t rnd) {
  int16_t cand[80];
  int n = 0;
  const bool evolved = (rnd >> 16) % 4 == 0;
  for (int16_t d = 1; d <= DEX_COUNT && n < 80; d++) {
    const DexEntry &e = DEX_TBL[d];
    if (e.biome != biome || e.rarity == R_LEGENDARIO) continue;
    bool ok = e.rarity == R_COMUN || e.rarity == R_RARO;
    if (!ok && evolved) {  // an evolved form: its own level has to be reached
      for (int16_t b = 1; b <= DEX_COUNT; b++)
        if (DEX_TBL[b].evolvesTo == d) {
          ok = petLv >= DEX_TBL[b].evolveLevel && DEX_TBL[b].evolveLevel > 0;
          break;
        }
    }
    if (ok) cand[n++] = d;
  }
  return n ? cand[(rnd & 0xFFFF) % n] : 0;
}

// A sparring rival, called from the card: any biome's, so the Pokedex fills
// with ones the scene never brings. 0 if none.
inline int16_t sparPick(uint16_t petLv, uint32_t rnd) {
  for (uint8_t k = 0; k < 6; k++) {  // a biome with nobody for this level: the next one
    const int16_t d = wildPick((uint8_t)((rnd + k) % 6), petLv, rnd >> 3);
    if (d) return d;
  }
  return 0;
}

// A fighter at full health from a species, level, genes (100 = average) and training.
inline Fighter make(int16_t dex, uint16_t lv, uint8_t gene, uint8_t trAtk, uint8_t trDef, uint8_t trSpe) {
  const DexEntry &e = DEX_TBL[dex];
  Fighter f;
  f.dex = dex;
  f.lv = lv;
  f.atk = (uint16_t)(e.bAtk * gene / 100 + lv + trAtk);
  f.def = (uint16_t)(e.bDef * gene / 100 + lv + trDef);
  f.spe = (uint16_t)(e.bSpe * gene / 100 + lv + trSpe);
  f.hp = f.maxHp = maxHpOf(e.bHp, lv);
  f.type = e.type;
  return f;
}

}  // namespace battle
