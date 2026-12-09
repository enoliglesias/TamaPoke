#pragma once
#include <stdint.h>
#include "board.h"

// Vibration motor (P4 Knob: a DRV8837 on two GPIOs). Patterns run from an
// esp_timer, so a call returns at once and never blocks the loop. A new effect
// replaces the one playing, except that a knob tick never cuts a longer effect.
//
// Boards without a motor (HAS_HAPTIC 0) get empty inline versions, so the
// sketch calls these everywhere without #if.

enum HapticFx : uint8_t {
  HFX_TICK,           // one knob detent that moved something
  HFX_TAP,            // a ball hit in the minigame
  HFX_HEART,          // petting: a two-beat heartbeat
  HFX_EGG_CRACK,      // a tap on the egg
  HFX_HATCH,          // the egg breaks open
  HFX_ALERT_HUNGRY,   // FOOD dropped low
  HFX_ALERT_EVOLVE,   // ready to evolve
  HFX_ALERT_RUNAWAY,  // about to run away
};

#define HAPTIC_LEVELS 4  // 0 off, 1 light, 2 medium, 3 strong

#if HAS_HAPTIC
void hapticBegin();                // pins, timer guard and the saved level
void hapticPlay(HapticFx fx);      // nothing at level 0
void hapticPulse(uint16_t onMs);   // one kick of onMs (scaled by level), for ramps
uint8_t hapticLevel();
void hapticSetLevel(uint8_t level);  // 0..HAPTIC_LEVELS-1, saved in NVS
bool hapticBusy();                 // a pattern or its guard tail is running: no light sleep
#else
inline void hapticBegin() {}
inline void hapticPlay(HapticFx) {}
inline void hapticPulse(uint16_t) {}
inline uint8_t hapticLevel() { return 0; }
inline void hapticSetLevel(uint8_t) {}
inline bool hapticBusy() { return false; }
#endif
