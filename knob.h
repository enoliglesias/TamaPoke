#pragma once
#include <stdint.h>
#include "board.h"

// Rotary knob (P4 Knob): two switches, one per direction, that close once per
// detent. There is no push switch, so a tap on the panel confirms instead.
//
// A task decodes the detents as they happen; the loop collects them with
// knobTakeSteps(). Boards without a knob (HAS_KNOB 0) get empty versions.

#if HAS_KNOB
void knobBegin();
// Detents since the last call: positive clockwise, negative counter-clockwise.
int knobTakeSteps();
// While true, each detent clicks the motor at once from the knob task, before
// the loop gets to it. The loop sets it when the screen on show uses the knob.
void knobSetTicks(bool on);
// millis() of the knob's last switch edge: a detent clicks loud enough for the
// microphones, so they ignore the moments after it.
uint32_t knobLastMoveMs();
#else
inline void knobBegin() {}
inline int knobTakeSteps() { return 0; }
inline void knobSetTicks(bool) {}
inline uint32_t knobLastMoveMs() { return 0; }
#endif
