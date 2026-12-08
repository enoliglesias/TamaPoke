#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

// Network epochs are UTC Unix seconds. The timezone only affects how they are
// shown (scene hour, clock screen) and where the pet's day starts.
//
// With no timezone set, nothing changes: TZ is UTC0 (the ESP32 default anyway),
// so a clock set by hand on the clock screen shows exactly that time, as before.
// A timezone can be set two ways (POSIX TZ strings, e.g. "JST-9" or
// "CET-1CEST,M3.5.0,M10.5.0/3"; the sign is reversed: JST-9 is UTC+9):
//   - at run time over serial: "TZ <posix>" (saved in NVS), "TZCLR", "TZ?"
//   - at build time: -DTAMAPOKE_TZ='"JST-9"' in compiler.cpp.extra_flags
// The NVS setting wins over the build-time one.
constexpr uint32_t clockCivilEpoch(int year, int mon, int day, int hour, int min, int sec) {
  int y = year - (mon <= 2);
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153u * (unsigned)(mon + (mon > 2 ? -3 : 9)) + 2u) / 5u + (unsigned)day - 1u;
  const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
  const int64_t days = (int64_t)era * 146097 + (int64_t)doe - 719468;
  const int64_t s = days * 86400 + (int64_t)hour * 3600 + (int64_t)min * 60 + sec;
  return (s < 0 || s > 0xFFFFFFFFLL) ? 0 : (uint32_t)s;
}

// Apply the configured timezone (NVS, else TAMAPOKE_TZ, else UTC0 = as before).
// Call first in setup(), before any civil-time use.
void clockZoneBegin();
// Active POSIX TZ string, or "" when none is set (UTC pass-through).
const char *clockZoneName();
// Save and apply a timezone (false if the string is empty, too long or bad).
bool clockZoneSet(const char *tz);
// Forget the saved timezone and go back to the build default (or none).
void clockZoneClear();
// TZ / TZ? / TZCLR / TZ <posix>; true if the line was a timezone command.
#ifdef ARDUINO
#include <Arduino.h>
bool clockZoneSerialCommand(const String &line);
#endif

inline bool clockLocalTime(uint32_t e, struct tm &out) {
  time_t t = e;
  return e && localtime_r(&t, &out) != nullptr;
}
inline uint32_t clockLocalDay(uint32_t e) {
  struct tm t = {};
  if (!clockLocalTime(e, t)) return 0;
  return clockCivilEpoch(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, 0, 0, 0) / 86400;
}
// Given a phone's local civil fields and explicit LTI offsets in 15-minute
// units, convert to UTC independent of this board's TZ. Never use mktime here.
constexpr uint32_t clockCtsUtc(uint32_t localCivilEpoch, int tz15, int dst15) {
  const int64_t e = (int64_t)localCivilEpoch - (int64_t)(tz15 + dst15) * 900;
  return e <= 0 || e > 0xFFFFFFFFLL ? 0 : (uint32_t)e;
}
// Live time is already accounted by millis()/Pet::update. Only a real epoch
// advance beyond the running anchor is offline time (never a TZ offset).
constexpr uint32_t clockOfflineMinutes(uint32_t anchor, uint32_t now, uint32_t liveMs) {
  const uint64_t expected = (uint64_t)anchor + liveMs / 1000;
  return anchor && now > expected ? (uint32_t)((now - expected) / 60) : 0;
}

// A network or phone time is only believed inside a window: from the firmware's
// build date up to kClockMaxAheadSec after it. A date far in the future would
// otherwise age the pet by the maximum catch-up in one go.
constexpr uint32_t kClockMaxAheadSec = 5u * 365u * 86400u;
constexpr bool clockEpochInWindow(uint32_t e, uint32_t floor) {
  return e >= floor && e - floor <= kClockMaxAheadSec;
}

// Clock screen: the local date and time it edits, field by field.
enum ClockField : uint8_t { CF_HOUR, CF_MIN, CF_DAY, CF_MON, CF_YEAR, CF_COUNT };
struct ClockFields {
  int year, mon, day, hour, min;  // mon and day from 1
};
// Years the screen offers: the firmware is newer than the first, and the 32-bit
// epoch ends in 2106.
constexpr int kClockFirstYear = 2025, kClockLastYear = 2099;

constexpr bool clockLeapYear(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
constexpr int clockDaysInMonth(int year, int mon) {
  return mon == 2 ? (clockLeapYear(year) ? 29 : 28) : (mon == 4 || mon == 6 || mon == 9 || mon == 11) ? 30 : 31;
}

// Turns one field by `steps`. The time and the day and month wrap round; the
// year stops at its ends; a day past the end of the month (31 into April, the
// 29th of February out of a leap year) drops to the month's last.
inline void clockStepField(ClockFields &f, uint8_t field, int steps) {
  auto wrap = [](int v, int lo, int n) { return ((v - lo) % n + n) % n + lo; };
  switch (field) {
    case CF_HOUR: f.hour = wrap(f.hour + steps, 0, 24); break;
    case CF_MIN: f.min = wrap(f.min + steps, 0, 60); break;
    case CF_DAY: f.day = wrap(f.day + steps, 1, clockDaysInMonth(f.year, f.mon)); break;
    case CF_MON: f.mon = wrap(f.mon + steps, 1, 12); break;
    case CF_YEAR: {
      const int y = f.year + steps;
      f.year = y < kClockFirstYear ? kClockFirstYear : y > kClockLastYear ? kClockLastYear : y;
      break;
    }
  }
  const int last = clockDaysInMonth(f.year, f.mon);
  if (f.day > last) f.day = last;
}

// Fields <-> epoch. `e` is the current epoch, or 0 when none is known yet (boards
// without an RTC before their first sync): the screen then starts on the first
// day it offers, so OK always sets a real date and can always close.
inline void clockEditFields(uint32_t e, ClockFields &f) {
  struct tm local = {};
  if (!clockLocalTime(e, local)) {
    f = { kClockFirstYear, 1, 1, 0, 0 };
    return;
  }
  f = { local.tm_year + 1900, local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min };
  if (f.year < kClockFirstYear || f.year > kClockLastYear) {
    f.year = f.year < kClockFirstYear ? kClockFirstYear : kClockLastYear;
    clockStepField(f, CF_YEAR, 0);  // the 29th of February of a year that has none
  }
}
inline uint32_t clockEditEpoch(const ClockFields &f) {
  struct tm local = {};
  local.tm_year = f.year - 1900; local.tm_mon = f.mon - 1; local.tm_mday = f.day;
  local.tm_hour = f.hour; local.tm_min = f.min; local.tm_isdst = -1;
  time_t converted = mktime(&local);
  if (converted > 0 && (uint64_t)converted <= 0xFFFFFFFFULL) return (uint32_t)converted;
  return clockCivilEpoch(f.year, f.mon, f.day, f.hour, f.min, 0);
}

// Runtime check of libc's TZ/localtime/mktime in the actual ESP32 build.
bool clockZoneSelfTest();
