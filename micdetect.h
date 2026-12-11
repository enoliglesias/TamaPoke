#pragma once
#include <stdint.h>
#include <string.h>
#include <algorithm>

// Sound events from the level of the P4 Knob's microphones (HAS_MIC). The task
// that reads the ES7210 sums each 50 ms of sound into a Window (RMS and peak of
// the 16-bit samples, and the RMS of its quietest 10 ms) and the sketch feeds
// them here, in order.
//
// Recorded on the board at 30 dB of gain, on a table (test/mic_samples.h):
// - the room sits at an RMS of 40-55;
// - a clap clips (32k) and jumps from the room to 6-10k RMS within 10 ms, then
//   rings down over 150 ms; a double clap puts two of them 190-240 ms apart;
// - a knock on the table can clip too, but dies within one window;
// - the knob's detents are a burst of clipping clicks, as loud as a clap: the
//   sketch holds the detector while the knob turns or a finger touches;
// - a voice (1000-3000 RMS up close) and a TV show (150-250) stop between words
//   and start again at once: in 4 s, 19 or more windows have a 10 ms stretch
//   under half the usual level, and 13 or more jump by over half from one 10 ms
//   to the next;
// - music (500-2500) flows: a handful of each, though heavy metal's drums can
//   give it as many as a voice for a few seconds;
// - a blow holds an RMS of 1500-7000 for as long as it lasts.
//
// Pure rules, no Arduino: test/test_micdetect.cpp covers them.

namespace micdet {

constexpr uint16_t kWindowMs = 50;
constexpr uint16_t kBlowRms = 1000;      // a blow, and...
constexpr uint16_t kBlowMs = 600;        // ...this long, to tell it from a clap or a word
constexpr uint16_t kQuietRms = 300;      // a blow is over under this
constexpr uint16_t kClapPeak = 16000;    // a clap's window clips or nearly...
constexpr uint16_t kClapRms = 2500;      // ...is loud all through...
constexpr uint8_t kClapRise = 3;         // ...and this many times the window before
constexpr uint8_t kClapRingPct = 18;     // the next window keeps this much of it: a knock dies
constexpr uint16_t kDoubleMinMs = 100;   // the second clap of a double clap comes after...
constexpr uint16_t kDoubleMaxMs = 700;   // ...and within this of the first
constexpr uint16_t kInputMuteMs = 500;   // the sketch holds the detector this long after a detent or touch
constexpr uint8_t kMusicWins = 80;       // music is judged over the last 4 s...
constexpr uint16_t kMusicRms = 150;      // ...whose median is over this...
constexpr uint8_t kMusicDipPct = 50;     // ...with at most kMusicDips windows whose quietest
constexpr uint8_t kMusicDips = 8;        // 10 ms fall under this share of the median...
constexpr uint8_t kMusicJumpPct = 50;    // ...and at most kMusicJumps windows with a jump
constexpr uint8_t kMusicJumps = 10;      // over this (see Window::jump)
constexpr uint16_t kSoundRms = 80;       // anything over the room's hiss
constexpr uint16_t kMusicGapMs = 1500;   // a pause this long ends the dance

struct Window {
  uint16_t rms, peak;
  uint16_t lo;   // RMS of the quietest 10 ms in the window
  uint8_t jump;  // biggest change between two 10 ms RMS in a row, percent of their mean
};

enum Event : uint8_t { EV_NONE, EV_CLAP, EV_BLOW, EV_MUSIC_ON, EV_MUSIC_OFF };

struct Detector {
  uint16_t lastRms = 0;
  uint16_t loudMs = 0;     // how long the RMS has stayed over kBlowRms
  bool blown = false;      // that stretch already gave its EV_BLOW
  uint16_t prevRms = 0;    // the window before, for a clap's rise
  uint16_t ringRms = 0;    // a clap-like window waiting for its ring, 0 with none
  int16_t ringGapMs = -1;  // from the clap before to that one, -1 with none
  int16_t sinceClapMs = -1;  // since the last clap, -1 with none in reach
  uint16_t rmsLog[kMusicWins] = {};
  uint16_t loLog[kMusicWins] = {};
  uint8_t jumpLog[kMusicWins] = {};
  uint8_t logged = 0, logAt = 0;
  uint16_t gapMs = 0;      // the current pause
  bool music = false;

  // The speaker, the vibration motor, the knob or a finger is making sound: it
  // is not the room's. A clap in progress is forgotten; music keeps its log.
  void hold() {
    prevRms = UINT16_MAX;  // nothing right after rises from it
    ringRms = 0;
    sinceClapMs = -1;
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

    // a double clap: two loud, sudden windows that ring, close together
    if (sinceClapMs >= 0) {
      sinceClapMs += kWindowMs;
      if (sinceClapMs > kDoubleMaxMs + kWindowMs) sinceClapMs = -1;
    }
    if (ringRms) {
      if ((uint32_t)w.rms * 100 >= (uint32_t)ringRms * kClapRingPct) {
        if (ringGapMs >= (int16_t)kDoubleMinMs && ringGapMs <= (int16_t)kDoubleMaxMs) {
          if (ev == EV_NONE) ev = EV_CLAP;
          sinceClapMs = -1;
        } else {
          sinceClapMs = kWindowMs;  // the first one: its window was the one before
        }
      }
      ringRms = 0;
    }
    if (w.peak >= kClapPeak && w.rms >= kClapRms && (uint32_t)w.rms >= (uint32_t)prevRms * kClapRise) {
      ringRms = w.rms;
      ringGapMs = sinceClapMs;
    }
    prevRms = w.rms;

    // music: sound over the last 4 s that hardly ever stops or leaps, until a pause
    rmsLog[logAt] = w.rms;
    loLog[logAt] = w.lo;
    jumpLog[logAt] = w.jump;
    logAt = (uint8_t)((logAt + 1) % kMusicWins);
    if (logged < kMusicWins) logged++;
    if (w.rms >= kSoundRms) {
      gapMs = 0;
    } else if (gapMs < kMusicGapMs) {
      gapMs += kWindowMs;
    }
    if (logged == kMusicWins) {
      uint16_t sorted[kMusicWins];
      memcpy(sorted, rmsLog, sizeof(sorted));
      std::nth_element(sorted, sorted + kMusicWins / 2, sorted + kMusicWins);
      const uint32_t median = sorted[kMusicWins / 2];
      uint8_t dips = 0, jumps = 0;
      for (uint8_t i = 0; i < kMusicWins; i++) {
        if ((uint32_t)loLog[i] * 100 < median * kMusicDipPct) dips++;
        if (jumpLog[i] > kMusicJumpPct) jumps++;
      }
      if (!music && median >= kMusicRms && dips <= kMusicDips && jumps <= kMusicJumps) {
        music = true;
        if (ev == EV_NONE) ev = EV_MUSIC_ON;
      } else if (music && (gapMs >= kMusicGapMs || median < kMusicRms)) {
        music = false;
        if (ev == EV_NONE) ev = EV_MUSIC_OFF;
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
