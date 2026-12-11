#include "framework.h"
#include "../micdetect.h"
#include "mic_samples.h"

using micdet::Detector;
using micdet::Event;

// Feeds `ms` of the same window and returns the first event it gave (EV_NONE if none).
static Event feedFor(Detector &d, uint32_t ms, uint16_t rms, uint16_t peak, uint16_t lo = 0, uint8_t jump = 0) {
  Event first = micdet::EV_NONE;
  for (uint32_t t = 0; t < ms; t += micdet::kWindowMs) {
    const Event e = d.feed({ rms, peak, lo, jump });
    if (e != micdet::EV_NONE && first == micdet::EV_NONE) first = e;
  }
  return first;
}

struct Heard {
  int claps = 0, blows = 0, musicOn = 0, musicOff = 0;
  int firstMusicWin = -1;  // window of the first EV_MUSIC_ON, within its replay
};

// Replays recorded windows like the sketch does: with `holdOnInput`, a detent or
// a touch holds the detector for kInputMuteMs.
static void replay(Detector &d, const MicSample *s, int n, Heard &h, bool holdOnInput = true) {
  int muteWins = 0;
  for (int i = 0; i < n; i++) {
    if (holdOnInput && s[i].input) muteWins = micdet::kInputMuteMs / micdet::kWindowMs;
    if (muteWins > 0) {
      muteWins--;
      d.hold();
      continue;
    }
    switch (d.feed({ s[i].rms, s[i].peak, s[i].lo, s[i].jump })) {
      case micdet::EV_CLAP: h.claps++; break;
      case micdet::EV_BLOW: h.blows++; break;
      case micdet::EV_MUSIC_ON:
        if (!h.musicOn) h.firstMusicWin = i;
        h.musicOn++;
        break;
      case micdet::EV_MUSIC_OFF: h.musicOff++; break;
      default: break;
    }
  }
}
#define COUNT(arr) ((int)(sizeof(arr) / sizeof(arr[0])))

TEST(Mic, TheQuietRoomGivesNothing) {
  Detector d;
  Heard h;
  for (int i = 0; i < 5; i++) replay(d, kSilence, COUNT(kSilence), h);
  CHECK_EQ(h.claps + h.blows + h.musicOn, 0);
}

TEST(Mic, ADoubleClapCallsIt) {
  Detector d;
  Heard h;
  replay(d, kSilence, COUNT(kSilence), h);
  replay(d, kDoubleClap, COUNT(kDoubleClap), h);
  CHECK_EQ(h.claps, 1);
}

TEST(Mic, OneClapIsNotEnough) {
  Detector d;
  Heard h;
  replay(d, kSilence, COUNT(kSilence), h);
  replay(d, kSingleClap, COUNT(kSingleClap), h);
  CHECK_EQ(h.claps, 0);
}

TEST(Mic, TwoClapsASecondApartAreNotADoubleClap) {
  Detector d;
  Heard h;
  replay(d, kSingleClap, COUNT(kSingleClap), h);
  replay(d, kSingleClap, COUNT(kSingleClap), h);  // 1.4 s after the first
  CHECK_EQ(h.claps, 0);
}

TEST(Mic, KnocksOnTheTableAreNoClaps) {
  Detector d;
  Heard h;
  replay(d, kSilence, COUNT(kSilence), h);
  replay(d, kKnocks, COUNT(kKnocks), h);
  CHECK_EQ(h.claps, 0);
}

TEST(Mic, TheKnobSoundsLikeClapsSoItsDetentsHoldTheDetector) {
  Detector raw, held;
  Heard hRaw, hHeld;
  replay(raw, kKnob, COUNT(kKnob), hRaw, false);
  replay(held, kKnob, COUNT(kKnob), hHeld, true);
  CHECK(hRaw.claps > 0);
  CHECK_EQ(hHeld.claps, 0);
}

TEST(Mic, HoldForgetsAClapHalfWayThroughADouble) {
  Detector d;
  Heard h;
  replay(d, kSilence, COUNT(kSilence), h);
  replay(d, kDoubleClap, 10, h);  // the first clap and its ring
  d.hold();                       // the speaker beeped between the two
  replay(d, kDoubleClap + 10, COUNT(kDoubleClap) - 10, h);
  CHECK_EQ(h.claps, 0);
}

TEST(Mic, MusicMakesItDanceWithinSixSeconds) {
  Detector d;
  Heard h;
  replay(d, kSilence, COUNT(kSilence), h);
  replay(d, kMusic, COUNT(kMusic), h);
  CHECK_EQ(h.musicOn, 1);
  CHECK_RANGE(h.firstMusicWin, 3000 / micdet::kWindowMs, 6000 / micdet::kWindowMs);
  CHECK(d.music);
}

TEST(Mic, HeavyMetalMakesItDanceToo) {
  Detector d;
  Heard h;
  replay(d, kSilence, COUNT(kSilence), h);
  replay(d, kMetal, COUNT(kMetal), h);
  CHECK_EQ(h.musicOn, 1);
  CHECK_RANGE(h.firstMusicWin, 0, 12000 / micdet::kWindowMs);  // its drums make it slower
}

TEST(Mic, AQuieterPassageKeepsItDancing) {
  Detector d;
  Heard h;
  replay(d, kMusic, COUNT(kMusic), h);
  replay(d, kMusicSoft, COUNT(kMusicSoft), h);
  CHECK_EQ(h.musicOn, 1);
  CHECK_EQ(h.musicOff, 0);
}

TEST(Mic, APauseEndsTheDance) {
  Detector d;
  Heard h;
  replay(d, kMusic, COUNT(kMusic), h);
  replay(d, kSilence, COUNT(kSilence), h);
  CHECK_EQ(h.musicOff, 1);
  CHECK(!d.music);
}

TEST(Mic, AVoiceIsNotMusic) {
  Detector d;
  Heard h;
  replay(d, kVoice, COUNT(kVoice), h);
  replay(d, kVoice, COUNT(kVoice), h);
  replay(d, kVoiceLoud, COUNT(kVoiceLoud), h);
  replay(d, kVoiceLoud, COUNT(kVoiceLoud), h);
  CHECK_EQ(h.musicOn, 0);
  CHECK_EQ(h.claps, 0);
}

TEST(Mic, ATvShowIsNotMusic) {
  Detector d;
  Heard h;
  replay(d, kTv, COUNT(kTv), h);
  replay(d, kTv, COUNT(kTv), h);
  CHECK_EQ(h.musicOn, 0);
  CHECK_EQ(h.claps, 0);
}

TEST(Mic, AFaintSteadyHumIsNotMusic) {
  Detector d;
  CHECK_EQ((int)feedFor(d, 10000, 120, 400, 110), (int)micdet::EV_NONE);  // under the music level
}

TEST(Mic, ABlowIsALoudStretchNotAClap) {
  Detector d;
  feedFor(d, 500, 20, 80, 15);
  CHECK_EQ((int)feedFor(d, 500, 3000, 20000, 2500), (int)micdet::EV_NONE);  // not long enough yet
  CHECK_EQ((int)feedFor(d, 200, 3000, 20000, 2500), (int)micdet::EV_BLOW);
  CHECK_EQ((int)feedFor(d, 1000, 3000, 20000, 2500), (int)micdet::EV_NONE);  // once per blow
  CHECK_EQ((int)feedFor(d, 300, 20, 80, 15), (int)micdet::EV_NONE);          // and its end is no clap
  CHECK_EQ((int)feedFor(d, 800, 2500, 15000, 2000), (int)micdet::EV_BLOW);   // the next one
}

TEST(Mic, AVoiceIsNoBlow) {
  Detector d;
  CHECK_EQ((int)feedFor(d, 3000, 700, 2000, 300), (int)micdet::EV_NONE);
  CHECK_EQ(d.blow(), 0.0f);
}

TEST(Mic, TheBlowLevelGrowsWithTheSound) {
  Detector d;
  d.feed({ 700, 2000, 500, 10 });
  CHECK_EQ(d.blow(), 0.0f);
  d.feed({ 2350, 9000, 1800, 10 });
  CHECK_RANGE(d.blow(), 0.45f, 0.55f);
  d.feed({ 9000, 32767, 7000, 10 });
  CHECK_EQ(d.blow(), 1.0f);
}
