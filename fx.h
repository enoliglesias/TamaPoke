#pragma once
#include <stdint.h>
#include "board.h"

// Particles over the scene at the pet's key moments (P4 Knob: HAS_PARTICLES).
// A burst schedules its particles, some of them a little later, and fxDraw()
// moves and draws whatever is alive once per frame, on top of the pet and
// under the bottom panel. Positions are canvas pixels; times are millis().
// Boards without particles (HAS_PARTICLES 0) get empty versions.

enum FxBurst : uint8_t {
  FX_HEART,         // one heart rising from (x, y); call it again for a stream
  FX_EGG_CRACK,     // a few shell chips from a tap on the egg
  FX_HATCH,         // the shell flying apart, with sparkles
  FX_EVOLVE_GATHER, // motes drawn in towards (x, y); call it again while it lasts
  FX_EVOLVE_BURST,  // the sparkle burst that reveals the new form
  FX_SLEEP_Z,       // one Z floating up from a sleeping pet; call it again for a stream
  FX_WAKE,          // a little sparkle as the pet gets up in the morning
};

#if HAS_PARTICLES
void fxBurst(FxBurst kind, int16_t x, int16_t y, uint32_t now);
// Moves and draws the live particles. `groundY` is where shell chips bounce.
void fxDraw(uint32_t now, int16_t groundY);
#else
inline void fxBurst(FxBurst, int16_t, int16_t, uint32_t) {}
inline void fxDraw(uint32_t, int16_t) {}
#endif
