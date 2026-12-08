#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../clockzone.h"
#include "../pet.h"
#include <cstring>

// Every test leaves the zone unset again (the default the rest of the suite runs in).
static void unsetZone() { mockNvsReset(); clockZoneBegin(); }

TEST(ClockZone, NoSettingIsUtcPassThrough) {
  unsetZone();
  CHECK_EQ(std::string(clockZoneName()), std::string(""));
  CHECK_EQ(std::string(getenv("TZ")), std::string("UTC0"));
  CHECK(clockZoneSelfTest());
  // Same arithmetic the firmware used before timezones existed.
  for (uint32_t e : { clockCivilEpoch(2026, 11, 10, 12, 36, 7), clockCivilEpoch(2026, 7, 1, 23, 59, 59),
                      clockCivilEpoch(2027, 1, 1, 0, 0, 0) }) {
    struct tm t = {};
    CHECK(clockLocalTime(e, t));
    CHECK_EQ((uint32_t)t.tm_hour, (e / 3600) % 24);
    CHECK_EQ((uint32_t)t.tm_min, (e / 60) % 60);
    CHECK_EQ(clockLocalDay(e), e / 86400);
  }
}
TEST(ClockZone, SavedZoneAppliesAndSurvivesRestart) {
  unsetZone();
  CHECK(clockZoneSet("JST-9"));
  const uint32_t e = clockCivilEpoch(2026, 11, 10, 12, 36, 7);
  struct tm t = {};
  CHECK(clockLocalTime(e, t));
  CHECK_EQ(t.tm_hour, 21);
  CHECK(clockZoneSelfTest());
  CHECK_EQ((uint32_t)mktime(&t), e);
  // "Reboot": the zone comes back from NVS.
  setenv("TZ", "UTC0", 1); tzset();
  clockZoneBegin();
  CHECK_EQ(std::string(clockZoneName()), std::string("JST-9"));
  clockZoneClear();
  CHECK_EQ(std::string(clockZoneName()), std::string(""));
  CHECK(clockLocalTime(e, t));
  CHECK_EQ(t.tm_hour, 12);
  unsetZone();
}
TEST(ClockZone, RejectsBadZoneStrings) {
  unsetZone();
  CHECK(!clockZoneSet(""));
  CHECK(!clockZoneSet("JST -9"));
  CHECK(!clockZoneSet("ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ"));
  CHECK_EQ(std::string(clockZoneName()), std::string(""));
}
TEST(ClockZone, CtsSubtractsPhoneOffsetExactlyOnce) {
  unsetZone();
  CHECK(clockZoneSet("JST-9"));
  uint32_t e = clockCtsUtc(clockCivilEpoch(2026, 11, 10, 21, 36, 7), 36, 0);
  CHECK_EQ(e, clockCivilEpoch(2026, 11, 10, 12, 36, 7));
  struct tm t = {};
  CHECK(clockLocalTime(e, t));
  CHECK_EQ(t.tm_hour, 21);
  unsetZone();
}
TEST(ClockZone, DailyBoundaryIsActiveZoneMidnight) {
  unsetZone();
  CHECK(clockZoneSet("CET-1CEST,M3.5.0,M10.5.0/3"));
  CHECK(clockZoneSelfTest());
  struct tm t = {};
  t.tm_year = 126; t.tm_mon = 10; t.tm_mday = 10;
  t.tm_hour = 23; t.tm_min = 59; t.tm_sec = 59; t.tm_isdst = -1;
  uint32_t before = (uint32_t)mktime(&t);
  uint32_t after = before + 1;
  CHECK_EQ(clockLocalDay(after), clockLocalDay(before) + 1);
  unsetZone();
}
TEST(ClockZone, RepeatedResyncDoesNotReplayLiveAge) {
  unsetZone();
  Pet p; p.begin(); p.chooseStarter(4);
  uint32_t e = clockCivilEpoch(2026, 11, 10, 12, 0, 0);
  p.setClock(e);
  uint32_t age = p.ageMinutes;
  mockAdvanceMillis(3 * 60000);
  p.update(millis());
  CHECK_EQ(p.ageMinutes, age + 3);
  p.syncClock(e + 180);
  CHECK_EQ(p.ageMinutes, age + 3);
  p.syncClock(e + 180);
  CHECK_EQ(p.ageMinutes, age + 3);
  // Only an additional real UTC advance applies catch-up.
  p.syncClock(e + 780);
  CHECK_EQ(p.ageMinutes, age + 13);
}
TEST(ClockZone, TimezoneChangeDoesNotChangeEpochOrAge) {
  unsetZone();
  Pet p; p.begin(); p.chooseStarter(4);
  uint32_t e = clockCivilEpoch(2026, 11, 10, 12, 0, 0);
  p.setClock(e);
  uint32_t age = p.ageMinutes;
  CHECK(clockZoneSet("JST-9"));
  p.syncClock(e);
  CHECK_EQ(p.ageMinutes, age);
  CHECK_EQ(p.lastSeenEpoch, e);
  unsetZone();
}

// ---------- review follow-ups ----------
TEST(ClockZone, TimeWindowRejectsPastAndFarFuture) {
  const uint32_t floor = clockCivilEpoch(2026, 11, 10, 0, 0, 0);
  CHECK(clockEpochInWindow(floor, floor));
  CHECK(clockEpochInWindow(floor + 86400, floor));
  CHECK(clockEpochInWindow(floor + kClockMaxAheadSec, floor));
  CHECK(!clockEpochInWindow(floor - 1, floor));
  CHECK(!clockEpochInWindow(floor + kClockMaxAheadSec + 1, floor));
  CHECK(!clockEpochInWindow(0xFFFFFFFFu, floor));  // year 2106: would age the pet at the catch-up cap
  CHECK(!clockEpochInWindow(0, floor));
}
TEST(ClockZone, ClockEditWithoutAnyTimeStartsOnARealDate) {
  unsetZone();
  // A board with no RTC and nothing saved yet has no base time: OK must still work.
  ClockFields f = { 0, 0, 0, 0, 0 };
  clockEditFields(0, f);
  CHECK_EQ(f.year, kClockFirstYear); CHECK_EQ(f.mon, 1); CHECK_EQ(f.day, 1);
  CHECK_EQ(f.hour, 0); CHECK_EQ(f.min, 0);
  f.hour = 14; f.min = 30;
  CHECK_EQ(clockEditEpoch(f), clockCivilEpoch(kClockFirstYear, 1, 1, 14, 30, 0));
  // a time from before the first year offered (a clock that started at 1970)
  clockEditFields(14u * 3600u + 30u * 60u, f);
  CHECK_EQ(f.year, kClockFirstYear); CHECK_EQ(f.hour, 14); CHECK_EQ(f.min, 30);
}
TEST(ClockZone, ClockEditRoundTripsTheLocalDateAndTime) {
  unsetZone();
  const uint32_t base = clockCivilEpoch(2026, 11, 10, 12, 36, 7);
  ClockFields f = {};
  clockEditFields(base, f);
  CHECK_EQ(f.year, 2026); CHECK_EQ(f.mon, 11); CHECK_EQ(f.day, 10);
  CHECK_EQ(f.hour, 12); CHECK_EQ(f.min, 36);
  f.hour = 8; f.min = 5;
  CHECK_EQ(clockEditEpoch(f), clockCivilEpoch(2026, 11, 10, 8, 5, 0));
  f.year = 2027; f.mon = 2; f.day = 3;
  CHECK_EQ(clockEditEpoch(f), clockCivilEpoch(2027, 2, 3, 8, 5, 0));
  // With JST the fields are local, and the result is UTC.
  CHECK(clockZoneSet("JST-9"));
  clockEditFields(base, f);  // 21:36 JST on 2026-11-10
  CHECK_EQ(f.day, 10); CHECK_EQ(f.hour, 21); CHECK_EQ(f.min, 36);
  f.day = 11; f.hour = 8; f.min = 5;
  CHECK_EQ(clockEditEpoch(f), clockCivilEpoch(2026, 11, 10, 23, 5, 0));
  unsetZone();
}
TEST(ClockZone, ClockFieldsWrapAndKeepTheDayInItsMonth) {
  ClockFields f = { 2026, 1, 31, 23, 59 };
  clockStepField(f, CF_MIN, 1);
  CHECK_EQ(f.min, 0); CHECK_EQ(f.hour, 23);  // each field turns on its own
  clockStepField(f, CF_HOUR, 1);
  CHECK_EQ(f.hour, 0);
  clockStepField(f, CF_HOUR, -1);
  CHECK_EQ(f.hour, 23);
  clockStepField(f, CF_DAY, 1);
  CHECK_EQ(f.day, 1); CHECK_EQ(f.mon, 1);
  clockStepField(f, CF_DAY, -1);
  CHECK_EQ(f.day, 31);
  clockStepField(f, CF_MON, 1);  // 31 January -> February: the 28th
  CHECK_EQ(f.mon, 2); CHECK_EQ(f.day, 28);
  clockStepField(f, CF_MON, -2);
  CHECK_EQ(f.mon, 12); CHECK_EQ(f.year, 2026);  // the month wraps without moving the year
  f = { 2028, 2, 29, 0, 0 };
  clockStepField(f, CF_YEAR, 1);  // out of a leap year
  CHECK_EQ(f.year, 2029); CHECK_EQ(f.day, 28);
  clockStepField(f, CF_YEAR, -100);
  CHECK_EQ(f.year, kClockFirstYear);
  clockStepField(f, CF_YEAR, 1000);
  CHECK_EQ(f.year, kClockLastYear);
  CHECK_EQ(clockDaysInMonth(2000, 2), 29);
  CHECK_EQ(clockDaysInMonth(2100, 2), 28);
  CHECK_EQ(clockDaysInMonth(2026, 4), 30);
  CHECK_EQ(clockDaysInMonth(2026, 12), 31);
}
