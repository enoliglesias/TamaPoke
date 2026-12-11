#include "framework.h"
#include "../micdetect.h"

using micdet::Detector;
using micdet::Event;

// Feeds `ms` of the same window and returns the first event it gave (EV_NONE if none).
static Event feedFor(Detector &d, uint32_t ms, uint16_t rms, uint16_t peak) {
  Event first = micdet::EV_NONE;
  for (uint32_t t = 0; t < ms; t += micdet::kWindowMs) {
    const Event e = d.feed({ rms, peak });
    if (e != micdet::EV_NONE && first == micdet::EV_NONE) first = e;
  }
  return first;
}

TEST(Mic, SilenceGivesNothing) {
  Detector d;
  CHECK_EQ((int)feedFor(d, 20000, 20, 80), (int)micdet::EV_NONE);
}

TEST(Mic, AClapIsALoneSpike) {
  Detector d;
  feedFor(d, 500, 20, 80);
  CHECK_EQ((int)d.feed({ 2500, 32767 }), (int)micdet::EV_NONE);
  CHECK_EQ((int)d.feed({ 400, 1500 }), (int)micdet::EV_NONE);  // its echo
  CHECK_EQ((int)d.feed({ 60, 200 }), (int)micdet::EV_CLAP);
  // a second one a moment later counts too, once the room is quiet again
  feedFor(d, 300, 20, 80);
  d.feed({ 1800, 30000 });
  CHECK_EQ((int)feedFor(d, 200, 30, 90), (int)micdet::EV_CLAP);
}

TEST(Mic, NoClapWithoutQuietBefore) {
  Detector d;
  feedFor(d, 2000, 500, 1500);  // talking
  d.feed({ 2500, 32767 });
  CHECK_EQ((int)feedFor(d, 300, 20, 80), (int)micdet::EV_NONE);
}

TEST(Mic, ABlowIsALoudStretchNotAClap) {
  Detector d;
  feedFor(d, 500, 20, 80);
  CHECK_EQ((int)feedFor(d, 500, 3000, 20000), (int)micdet::EV_NONE);  // not long enough yet
  CHECK_EQ((int)feedFor(d, 200, 3000, 20000), (int)micdet::EV_BLOW);
  CHECK_EQ((int)feedFor(d, 1000, 3000, 20000), (int)micdet::EV_NONE);  // once per blow
  CHECK_EQ((int)feedFor(d, 300, 20, 80), (int)micdet::EV_NONE);     // and its end is no clap
  CHECK_EQ((int)feedFor(d, 800, 2500, 15000), (int)micdet::EV_BLOW);  // the next one
}

TEST(Mic, AVoiceIsNoBlow) {
  Detector d;
  CHECK_EQ((int)feedFor(d, 3000, 700, 2000), (int)micdet::EV_NONE);
  CHECK_EQ(d.blow(), 0.0f);
}

TEST(Mic, SteadySoundIsMusicUntilItStops) {
  Detector d;
  CHECK_EQ((int)feedFor(d, 3500, 200, 900), (int)micdet::EV_NONE);
  feedFor(d, 500, 30, 90);  // a short pause does not reset it
  CHECK_EQ((int)feedFor(d, 400, 250, 900), (int)micdet::EV_NONE);  // 4.4 s: not yet
  CHECK_EQ((int)feedFor(d, 200, 250, 900), (int)micdet::EV_MUSIC_ON);  // dancing within 5 s
  CHECK(d.music);
  CHECK_EQ((int)feedFor(d, 1000, 30, 90), (int)micdet::EV_NONE);
  CHECK_EQ((int)feedFor(d, 600, 30, 90), (int)micdet::EV_MUSIC_OFF);
  CHECK(!d.music);
}

TEST(Mic, HoldForgetsTheQuietBeforeAClap) {
  Detector d;
  feedFor(d, 500, 20, 80);
  d.hold();  // the speaker beeped
  d.feed({ 2500, 32767 });
  CHECK_EQ((int)feedFor(d, 300, 20, 80), (int)micdet::EV_NONE);
}

TEST(Mic, TheBlowLevelGrowsWithTheSound) {
  Detector d;
  d.feed({ 700, 2000 });
  CHECK_EQ(d.blow(), 0.0f);
  d.feed({ 2350, 9000 });
  CHECK_RANGE(d.blow(), 0.45f, 0.55f);
  d.feed({ 9000, 32767 });
  CHECK_EQ(d.blow(), 1.0f);
}
