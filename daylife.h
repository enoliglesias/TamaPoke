#pragma once
#include <stdint.h>

// The rules of the scene's day on the P4 Knob, as pure functions so the PC tests
// cover them (test/test_daylife.cpp): which creatures are out in each biome, the
// special dates and their decorations, and the pet's own day, drowsy in the
// evening and up with the sun. daylife.cpp draws the creatures and decorations.

namespace daylife {

// --- Special dates -----------------------------------------------------------------

enum Holiday : uint8_t { HOL_NONE, HOL_CHRISTMAS, HOL_VALENTINE, HOL_HALLOWEEN };

// Christmas from the 1st of December to Epiphany (the 6th of January),
// Valentine's Day, and Halloween's last week of October. `month` is 1..12.
inline Holiday holidayOn(int month, int day) {
  if (month == 12 || (month == 1 && day <= 6)) return HOL_CHRISTMAS;
  if (month == 2 && day == 14) return HOL_VALENTINE;
  if (month == 10 && day >= 25) return HOL_HALLOWEEN;
  return HOL_NONE;
}

// New Year's fireworks: from 20:00 on New Year's Eve until 2:00 on New Year's Day.
// `minute` of the day, 0..1439.
inline bool fireworksAt(int month, int day, int minute) {
  return (month == 12 && day == 31 && minute >= 20 * 60) || (month == 1 && day == 1 && minute < 2 * 60);
}

// --- Creatures ---------------------------------------------------------------------

enum Critter : uint8_t { CR_BUTTERFLY, CR_FIREFLY, CR_BIRD, CR_FISH, CR_EMBER, CR_BAT, CR_COUNT };
inline uint8_t critterBit(Critter c) { return (uint8_t)(1u << c); }

// Which creatures are out, one bit per Critter. `daylight` is the sky's, 0 at
// night .. 1 at noon; `wet` while it rains, snows or storms, when the ones with
// wings take shelter. In between day and night (dawn, dusk) nobody is out but
// the fish and the embers. Biomes: 0 meadow, 1 beach, 2 forest, 3 volcano,
// 4 mountain, 5 snowfield.
inline uint8_t crittersOut(uint8_t biome, float daylight, bool wet, Holiday h) {
  const bool day = daylight > 0.6f, night = daylight < 0.15f;
  uint8_t out = 0;
  switch (biome) {
    case 0:
      if (day) out |= critterBit(CR_BUTTERFLY) | critterBit(CR_BIRD);
      if (night) out |= critterBit(CR_FIREFLY);
      break;
    case 1:
      out |= critterBit(CR_FISH);
      if (day) out |= critterBit(CR_BIRD);
      break;
    case 2:
      if (day) out |= critterBit(CR_BUTTERFLY) | critterBit(CR_BIRD);
      if (night) out |= critterBit(CR_FIREFLY);
      break;
    case 3:
      out |= critterBit(CR_EMBER);
      break;
    case 4:
      if (day) out |= critterBit(CR_BIRD);
      if (night) out |= critterBit(CR_BAT);
      break;
    default:
      if (day) out |= critterBit(CR_BIRD);
      break;
  }
  if (h == HOL_HALLOWEEN && night) out |= critterBit(CR_BAT);
  const uint8_t wings = critterBit(CR_BUTTERFLY) | critterBit(CR_FIREFLY) | critterBit(CR_BIRD) | critterBit(CR_BAT);
  if (wet) out &= (uint8_t)~wings;
  return out;
}

// --- The pet's day -----------------------------------------------------------------

// From 20:00, the game's night, a pet still up nods off now and then; a
// sleepyhead (its nature) from 19:00.
inline bool drowsyHour(int hour, bool sleepyhead = false) {
  return hour >= (sleepyhead ? 19 : 20) || hour < 6;
}

// A pet put to bed at night gets up by itself in the morning, once the sun is up
// (7:00 to 11:00) and it has rested, when someone looks at it. A nap taken in
// the daytime is left alone. A sleepyhead stays in bed until 8:00 and wants more
// rest.
inline bool wakesUp(int hour, bool sleptAtNight, uint8_t energy, bool sleepyhead = false) {
  return sleptAtNight && hour >= (sleepyhead ? 8 : 7) && hour < 11 && energy >= (sleepyhead ? 80 : 60);
}

// --- The weather and the pet -------------------------------------------------------

// What the pet says about the weather, if anything.
enum WeatherTalk : uint8_t {
  WT_NONE, WT_LOVES_RAIN, WT_HATES_RAIN, WT_COLD, WT_LOVES_SNOW, WT_SCARED, WT_LOVES_STORM, WT_SUN
};
struct WeatherFeel {
  int8_t feel;   // +1 likes it, -1 dislikes it, 0 neither (Pet::feelWeather)
  uint8_t talk;  // WeatherTalk
};

// How a pet of type `type` (PokeType in dex.h) takes the weather (skymath::Weather:
// 0 clear, 1 cloudy, 2 rain, 3 snow, 4 storm). Water and grass love the rain that
// fire, rock and ground hate; ice loves the snow that leaves the rest cold; the
// thunder scares all but the electric ones, who love it; fire and grass enjoy a
// sunny day.
inline WeatherFeel weatherFeel(uint8_t type, uint8_t weather, bool daylight) {
  // PokeType values, repeated here so this header stays free of dex.h
  enum { NORMAL, FIRE, WATER, GRASS, ELECTRIC, ICE, FIGHTING, POISON, GROUND, PSYCHIC, BUG, ROCK, GHOST, DRAGON };
  switch (weather) {
    case 2:
      if (type == WATER || type == GRASS) return {1, WT_LOVES_RAIN};
      if (type == FIRE || type == ROCK || type == GROUND) return {-1, WT_HATES_RAIN};
      return {0, WT_NONE};
    case 3:
      if (type == ICE) return {1, WT_LOVES_SNOW};
      if (type == FIRE || type == GRASS || type == BUG || type == DRAGON) return {-1, WT_COLD};
      return {0, WT_COLD};
    case 4:
      if (type == ELECTRIC) return {1, WT_LOVES_STORM};
      return {-1, WT_SCARED};
    case 0:
      if (daylight && (type == FIRE || type == GRASS)) return {1, WT_SUN};
      return {0, WT_NONE};
    default:
      return {0, WT_NONE};
  }
}

}  // namespace daylife

#ifdef ARDUINO
#include "sky.h"
#if HAS_SKY_DETAIL
// The creatures, the special days' decorations and New Year's fireworks, drawn
// over the ground and under the weather and the pet. `ground` is the soil's
// colour this frame, for the glow of what flies low over it.
void lifeDraw(const SkyFrame &sky, uint8_t biome, uint32_t now, int16_t horizon, uint16_t ground);
#endif
#endif
