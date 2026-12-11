#include "framework.h"
#include "../battle.h"
#include "../league.h"

using namespace battle;

TEST(Battle, TypesMatter) {
  CHECK_EQ(typeQuarters(T_WATER, T_FIRE), (uint8_t)8);
  CHECK_EQ(typeQuarters(T_FIRE, T_WATER), (uint8_t)2);
  CHECK_EQ(typeQuarters(T_ELECTRIC, T_WATER), (uint8_t)8);
  CHECK_EQ(typeQuarters(T_ELECTRIC, T_GROUND), (uint8_t)2);  // weak, never nothing
  CHECK_EQ(typeQuarters(T_NORMAL, T_NORMAL), (uint8_t)4);
}

TEST(Battle, GuardingTakesTheEdgeOffAndChargesTheNextBlow) {
  const Fighter a = make(25, 17, 100, 10, 3, 5), d = make(19, 15, 100, 7, 7, 7);
  const uint16_t plain = damage(a, d, false, false, 15);
  CHECK(plain > 0);
  CHECK(damage(a, d, true, false, 15) <= plain / 4 + 1);
  CHECK(damage(a, d, false, true, 15) > plain);
  CHECK(damage(a, d, false, false, 0) <= plain);  // the roll only spreads it
  CHECK(damage(make(129, 2, 90, 0, 0, 0), make(76, 60, 110, 100, 100, 100), true, false, 0) >= 1);
}

TEST(Battle, AFairFightTakesAFewTurns) {
  // Pikachu at 17 against a Rattata of its level: neither falls in one blow
  const Fighter p = make(25, 17, 100, 10, 3, 5), w = make(19, 17, 100, 8, 8, 8);
  const uint16_t toWild = damage(p, w, false, false, 8), toPet = damage(w, p, false, false, 8);
  CHECK_RANGE((int)((w.maxHp + toWild - 1) / toWild), 2, 6);
  CHECK_RANGE((int)((p.maxHp + toPet - 1) / toPet), 2, 6);
}

TEST(Battle, TrainingWins) {
  const Fighter fresh = make(25, 17, 100, 0, 0, 0), trained = make(25, 17, 100, 60, 60, 60);
  const Fighter w = make(19, 17, 100, 8, 8, 8);
  CHECK(damage(trained, w, false, false, 8) > damage(fresh, w, false, false, 8));
  CHECK(damage(w, trained, false, false, 8) < damage(w, fresh, false, false, 8));
  CHECK(petFirst(trained, w, 0));
}

TEST(Battle, SpeedDecidesWhoGoesFirst) {
  Fighter a = make(25, 10, 100, 0, 0, 0), b = make(19, 10, 100, 0, 0, 0);
  a.spe = 50;
  b.spe = 60;
  CHECK(!petFirst(a, b, 1));
  b.spe = 50;
  CHECK(petFirst(a, b, 1));  // a tie: the coin
  CHECK(!petFirst(a, b, 0));
}

TEST(Battle, TheWildOneGuardsSometimesButNotTwice) {
  int guards = 0;
  for (uint32_t r = 0; r < 100; r++) guards += wildGuards(false, r);
  CHECK_EQ(guards, 20);
  for (uint32_t r = 0; r < 100; r++) CHECK(!wildGuards(true, r));
}

TEST(Battle, WhoComesByBelongsToTheBiome) {
  for (uint32_t r = 0; r < 500; r++) {
    for (uint8_t biome = 0; biome < 6; biome++) {
      const int16_t d = wildPick(biome, 20, r * 7919u);
      if (!d) continue;
      CHECK_EQ(DEX_TBL[d].biome, biome);
      CHECK(DEX_TBL[d].rarity != R_LEGENDARIO);
    }
  }
  CHECK(wildPick(0, 5, 3) != 0);  // the meadow always has someone
}

TEST(Battle, EvolvedOnesOnlyPastTheirLevel) {
  for (uint32_t r = 0; r < 2000; r++) {
    const int16_t d = wildPick(0, 5, r * 2654435761u);
    CHECK(DEX_TBL[d].rarity != R_EVO);  // at level 5 nobody has evolved yet
  }
  bool sawEvolved = false;
  for (uint32_t r = 0; r < 4000 && !sawEvolved; r++)
    sawEvolved = DEX_TBL[wildPick(0, 60, r * 2654435761u)].rarity == R_EVO;
  CHECK(sawEvolved);
}

TEST(Battle, TheWildLevelIsCloseToThePets) {
  for (uint32_t r = 0; r < 100; r++) {
    CHECK_RANGE((int)wildLevel(20, r), 16, 22);
    CHECK(wildLevel(1, r) >= 2);
    CHECK(wildTraining(20, r) <= 20);
  }
}

TEST(Battle, ACriticalBlowHitsHarderOneTimeInSixteen) {
  const Fighter a = make(25, 17, 100, 10, 3, 5), d = make(19, 15, 100, 7, 7, 7);
  CHECK(damage(a, d, false, false, 15, true) > damage(a, d, false, false, 15));
  CHECK(damage(a, d, true, false, 15, true) >= 1);
  int crits = 0;
  for (uint32_t i = 0; i < 1600; i++) crits += critical(i * 2654435761u) ? 1 : 0;
  CHECK_RANGE(crits, 60, 140);
}

TEST(Battle, SparringRivalsComeFromEveryBiome) {
  bool biome[6] = {};
  for (uint32_t i = 0; i < 600; i++) {
    const int16_t d = sparPick(20, i * 2654435761u);
    CHECK_RANGE((int)d, 1, DEX_COUNT);
    CHECK(DEX_TBL[d].rarity != R_LEGENDARIO);
    biome[DEX_TBL[d].biome] = true;
  }
  for (bool b : biome) CHECK(b);
}

TEST(Battle, AWinningStreakBringsStrongerRivals) {
  CHECK_EQ(sparLevel(20, 0, 7), wildLevel(20, 7));
  CHECK_EQ(sparLevel(20, 3, 7), (uint16_t)(wildLevel(20, 7) + 6));
  CHECK_EQ(sparLevel(20, 50, 7), (uint16_t)(wildLevel(20, 7) + 12));  // the climb stops at six
}

TEST(Battle, HowItFoughtPicksTheStatAWinTrains) {
  CHECK_EQ(styleOf(3, 1, 0, 0, 0, 0), (uint8_t)STYLE_ATK);
  CHECK_EQ(styleOf(1, 2, 0, 0, 0, 0), (uint8_t)STYLE_DEF);
  CHECK_EQ(styleOf(1, 0, 2, 0, 0, 0), (uint8_t)STYLE_SPE);
  CHECK_EQ(styleOf(2, 2, 2, 50, 10, 30), (uint8_t)STYLE_DEF);  // a tie: the least trained
  CHECK_EQ(styleOf(0, 0, 0, 0, 0, 0), (uint8_t)STYLE_NONE);
}

// ---------------------------------------------------------------- the league
TEST(League, EachLeaderFieldsOneOfItsOwnType) {
  for (uint8_t i = 0; i < league::kLeaders; i++) {
    const league::Leader &l = league::leader(i);
    CHECK(l.ace >= 1 && l.ace <= DEX_COUNT);
    CHECK_EQ((int)DEX_TBL[l.ace].type, (int)l.type);
    for (uint8_t j = 0; j < i; j++) CHECK(league::leader(j).type != l.type);
  }
}

TEST(League, LeadersComeInOrderEachFromItsLevel) {
  CHECK_EQ((int)league::next(0), 0);
  CHECK_EQ((int)league::next(0x01), 1);
  CHECK_EQ((int)league::next(0x7F), 7);
  CHECK_EQ((int)league::next(0xFF), (int)league::kLeaders);  // all beaten
  const uint16_t lv0 = league::leader(0).lv;
  CHECK(!league::canChallenge(0, 0, lv0 - 1));
  CHECK(league::canChallenge(0, 0, lv0));
  CHECK(!league::canChallenge(0x00, 1, 999));  // the first one first
  CHECK(!league::canChallenge(0x01, 0, 999));  // and never twice
  CHECK(league::canChallenge(0x01, 1, 999));
  CHECK(!league::canChallenge(0xFF, league::kLeaders, 999));
}

TEST(League, EachLeaderIsTougherThanTheLast) {
  for (uint8_t i = 1; i < league::kLeaders; i++) {
    CHECK(league::leader(i).lv > league::leader(i - 1).lv);
    CHECK(league::foeLevel(i) > league::foeLevel(i - 1));
    CHECK(league::training(i) >= league::training(i - 1));
  }
  CHECK(league::foeLevel(0) > league::leader(0).lv);  // a little above the pet it lets in
  CHECK(league::training(league::kLeaders - 1) <= 100);
}

TEST(League, TheRankGrowsWithTheBadges) {
  CHECK_EQ((int)league::rank(0x00), 0);
  CHECK_EQ((int)league::rank(0x01), 1);
  CHECK_EQ((int)league::rank(0x03), 1);
  CHECK_EQ((int)league::rank(0x07), 2);
  CHECK_EQ((int)league::rank(0x0F), 2);
  CHECK_EQ((int)league::rank(0x1F), 3);
  CHECK_EQ((int)league::rank(0x3F), 3);
  CHECK_EQ((int)league::rank(0x7F), 4);
  CHECK_EQ((int)league::rank(0xFF), (int)league::kRanks - 1);
}
