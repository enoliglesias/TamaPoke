#pragma once
#include <stdint.h>
#include "board.h"
#include "skymath.h"

// The scene's sky on the P4 Knob (HAS_SKY_DETAIL): colours that follow the
// clock minute by minute, the sun and the moon (in its real phase) crossing on
// a low arc under the name, twinkling stars with the odd shooting star, drifting
// clouds, and a weather of the day per biome and season: cloud, rain, snow or a
// storm. skymath.h does the arithmetic; this draws it.
//
// drawScene() calls skyDrawBack() for everything above the horizon, tints the
// ground with skyGround()/skyTint(), and calls skyDrawWeather() once the ground
// is down, so the rain and the snow fall behind the pet.

struct SkyFrame {
  skymath::Light light;         // the hour's light, before the cloud
  uint32_t top, bottom;         // the sky as drawn, 0xRRGGBB
  skymath::WeatherNow weather;
  float overcast;               // 0..1
  float flash;                  // lightning, 0..1
  bool orbUp;                   // sun or moon above the horizon and not hidden by cloud
  int16_t orbX;
  uint32_t orbColor;
  int16_t minute;               // of the day, as shown (lights out in the daytime: late evening)
  uint8_t month, day;           // the date shown, 1-based; 0 with no clock
};

#if HAS_SKY_DETAIL
#ifdef ARDUINO
#include <Arduino.h>
// SKY [<h>[:<mm>] [<weather 0-4>] [<moon phase 0-1>]] fixes the scene's time,
// weather (0 clear, 1 cloudy, 2 rain, 3 snow, 4 storm) and moon for tests and
// screenshots; SKY alone goes back to the clock; SKY? prints what is shown.
// SKYDATE <month> <day> shows another date (the season, the moon, the special
// days) and SKYDATE alone goes back to the clock's. The clock itself is untouched.
// SKYBIOME <0-5> draws another biome's landscape, and SKYBIOME alone the pet's.
bool skySerialCommand(const String &line);
#endif
// `night` is the game's night (the pet asleep or the hours of darkness): in the
// daytime it shows the sky of late evening. `epoch` is UTC (0 = no clock).
SkyFrame skyDrawBack(uint8_t biome, uint32_t now, bool night, uint32_t epoch, int16_t horizon);
// A daytime colour as the hour, the cloud and the lightning light it.
uint16_t skyTint(const SkyFrame &sky, uint16_t day565);
// The same for the ground, which also darkens with rain and whitens under settling snow.
uint16_t skyGround(const SkyFrame &sky, uint16_t day565);
// The sun's or the moon's path of light on the sea, between rows y0 and y1.
void skyDrawGlint(const SkyFrame &sky, uint32_t now, int16_t y0, int16_t y1);
// Rain with its splashes and puddles, snow, and the lightning bolt.
void skyDrawWeather(const SkyFrame &sky, uint32_t now, int16_t horizon, int16_t groundY);
// The sky's colour at row y in the last frame, for things that fade into it.
uint16_t skyBackdrop(int16_t y);
// Minute of the day fixed by SKY, or -1 to follow the clock.
int skyForcedMinute();
// Biome fixed by SKYBIOME, or -1 for the pet's own.
int skyForcedBiome();
// Whether SKY, SKYDATE or SKYBIOME has fixed anything: what is shown is a test,
// not the pet's real day.
bool skyForced();
#endif
