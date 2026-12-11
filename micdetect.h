#pragma once
#include <stdint.h>

// Sound events from the level of the P4 Knob's microphones (HAS_MIC). The task
// that reads the ES7210 sums each 50 ms of sound into a Window (RMS and peak of
// the 16-bit samples) and the sketch feeds them here, in order.
//
// Measured on the board at 30 dB of gain, 20 cm away: silence sits at an RMS of
// 15-25; a voice at 300-700 with peaks of 1-2k; music from a phone at 100-400;
// a clap is one short spike that clips (32k) between quiet windows; a blow
// holds an RMS of 1500-7000 for as long as it lasts. So a blow is a loud stretch,
// a clap a lone spike, and any steady sound for a while is music (or a voice:
// the pet does not tell them apart).
//
// Pure rules, no Arduino: test/test_micdetect.cpp covers them.

namespace micdet {

constexpr uint16_t kWindowMs = 50;
constexpr uint16_t kBlowRms = 1000;     // a blow, and...
constexpr uint16_t kBlowMs = 600;       // ...this long, to tell it from a clap or a word
constexpr uint16_t kClapPeak = 8000;    // a clap clips; a voice stays far below
constexpr uint16_t kQuietRms = 300;     // the room around a clap
constexpr uint8_t kClapQuietWins = 4;   // quiet before the spike (200 ms)...
constexpr uint8_t kClapTailWins = 3;    // ...and again within this many after it
constexpr uint16_t kSoundRms = 80;      // anything over the room's hiss
constexpr uint16_t kMusicMs = 4500;     // steady sound this long is music
constexpr uint16_t kMusicGapMs = 1500;  // a pause this long ends it

struct Window {
  uint16_t rms, peak;
};

enum Event : uint8_t { EV_NONE, EV_CLAP, EV_BLOW, EV_MUSIC_ON, EV_MUSIC_OFF };

struct Detector {
  uint16_t lastRms = 0;
  uint16_t loudMs = 0;     // how long the RMS has stayed over kBlowRms
  bool blown = false;      // that stretch already gave its EV_BLOW
  uint8_t quietWins = 0;   // quiet windows in a row
  int8_t spikeAge = -1;    // windows since a clap's spike, -1 with none pending
  uint32_t soundMs = 0;    // steady sound so far (pauses shorter than kMusicGapMs included)
  uint16_t gapMs = 0;      // the current pause
  bool music = false;

  // The speaker or the vibration motor is going: their sound is not the room's.
  // The spike and the quiet before a clap start again; music keeps its count.
  void hold() {
    quietWins = 0;
    spikeAge = -1;
    loudMs = 0;
  }

  Event feed(Window w) {
    lastRms = w.rms;
    Event ev = EV_NONE;

    // a blow: a loud stretch, once per stretch
    if (w.rms >= kBlowRms) {
      loudMs += kWindowMs;
      if (loudMs >= kBlowMs && !blown) {
        blown = true;
        ev = EV_BLOW;
      }
    } else {
      loudMs = 0;
      if (w.rms < kQuietRms) blown = false;
    }

    // a clap: a spike after quiet, and quiet again right after it
    if (spikeAge >= 0) {
      if (w.rms < kQuietRms && loudMs == 0) {
        if (ev == EV_NONE) ev = EV_CLAP;
        spikeAge = -1;
      } else if (++spikeAge > kClapTailWins) {
        spikeAge = -1;  // it went on: a blow or a noise, not a clap
      }
    } else if (w.peak >= kClapPeak && quietWins >= kClapQuietWins) {
      spikeAge = 0;
    }
    quietWins = w.rms < kQuietRms ? (quietWins < 255 ? quietWins + 1 : 255) : 0;

    // music: steady sound for a while, over when it stops
    if (w.rms >= kSoundRms) {
      soundMs += kWindowMs + gapMs;
      gapMs = 0;
      if (!music && soundMs >= kMusicMs) {
        music = true;
        if (ev == EV_NONE) ev = EV_MUSIC_ON;
      }
    } else if (soundMs) {
      gapMs += kWindowMs;
      if (gapMs >= kMusicGapMs) {
        soundMs = 0;
        gapMs = 0;
        if (music) {
          music = false;
          if (ev == EV_NONE) ev = EV_MUSIC_OFF;
        }
      }
    }
    return ev;
  }

  // How hard it is blowing now, 0 to 1, for the balloon: nothing under a voice's
  // level, full at a strong blow's.
  float blow() const {
    if (lastRms <= 700) return 0.0f;
    const float b = (lastRms - 700) / 3300.0f;
    return b > 1.0f ? 1.0f : b;
  }
};

}  // namespace micdet
