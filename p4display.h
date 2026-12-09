#pragma once
#include "board.h"

#if defined(BOARD_P4_KNOB_175)
#include "Arduino_GFX_Library.h"
#include <esp_lcd_mipi_dsi.h>
#include <esp_lcd_panel_io.h>
#include <esp_ldo_regulator.h>

// CO5300 AMOLED on the ESP32-P4's MIPI-DSI (1 data lane). The DPI controller
// keeps streaming one of three screen-sized buffers in PSRAM and switches to
// another one at the end of the refresh in progress, so a frame is never shown
// half drawn. P4Canvas (below) draws straight into a buffer that is off screen,
// which saves copying each frame (7.8 ms of the 19.6 a frame took).
//
// The method names match Arduino_CO5300 (setBrightness, displayOn, displayOff),
// so the sketch's brightness and screen-lock code is shared with the S3 boards.
class P4Co5300Dsi : public Arduino_G {
public:
  P4Co5300Dsi(int16_t w, int16_t h);

  // Powers the DSI PHY, resets and initialises the panel and starts the video
  // stream (black). `speed` is ignored. Returns false, with the reason on
  // Serial, if any step fails; the object then draws nothing.
  bool begin(int32_t speed = GFX_NOT_DEFINED) override;

  // A full frame from elsewhere is copied into a free buffer and shown;
  // anything smaller is copied straight into the buffer on screen.
  void draw16bitRGBBitmap(int16_t x, int16_t y, uint16_t *bitmap, int16_t w, int16_t h) override;

  // Shows `fb`, one of the panel's buffers, from the next refresh on, and
  // returns a buffer that is off screen to draw the next frame in. Null before
  // begin() succeeds.
  uint16_t *present(uint16_t *fb);
  // The buffer to draw the next frame in: neither on screen nor about to be.
  // Waits, 50 ms at most, while the panel may still be reading it.
  uint16_t *freeBuffer();
  // The last frame presented (what is on screen, or will be at the next refresh)
  uint16_t *shownBuffer() const { return fbs_[shown_]; }

  // Not used by the canvas; kept empty so the class is concrete.
  void drawBitmap(int16_t, int16_t, uint8_t *, int16_t, int16_t, uint16_t, uint16_t) override {}
  void drawIndexedBitmap(int16_t, int16_t, uint8_t *, uint16_t *, int16_t, int16_t, int16_t) override {}
  void draw3bitRGBBitmap(int16_t, int16_t, uint8_t *, int16_t, int16_t) override {}
  void draw24bitRGBBitmap(int16_t, int16_t, uint8_t *, int16_t, int16_t) override {}

  void setBrightness(uint8_t brightness);  // CO5300 0x51, 0 = off
  void displayOn();                        // DISPON + SLPOUT, 240 ms of panel delays
  void displayOff();                       // DISPOFF + SLPIN, 240 ms of panel delays

  // Puts the panel to sleep and stops the video stream, freeing its buffers and
  // powering the DSI link down: the chip can then light-sleep, which it cannot
  // while the stream runs. resume() brings the link back and wakes the panel
  // (no reset: it kept its settings asleep); the buffers are new and black, so
  // the caller takes a fresh one with freeBuffer(). False if the link failed.
  void suspend();
  bool resume();
  bool suspended() const { return suspended_; }

private:
  bool command(uint8_t cmd, const uint8_t *data, size_t len);
  bool startLink();  // LDO, bus, command channel and video panel
  bool startStream();  // callbacks, stream start and buffers (black)
  static bool frameDone(esp_lcd_panel_handle_t panel, esp_lcd_dpi_panel_event_data_t *edata, void *ctx);

  esp_ldo_channel_handle_t phyLdo_ = nullptr;
  esp_lcd_dsi_bus_handle_t bus_ = nullptr;
  esp_lcd_panel_io_handle_t io_ = nullptr;
  esp_lcd_panel_handle_t dpi_ = nullptr;
  static const uint8_t kBuffers = 3;
  uint16_t *fbs_[kBuffers] = {nullptr, nullptr, nullptr};
  uint8_t shown_ = 0;                  // last buffer presented
  uint8_t prev_ = 1;                   // the one presented before it
  volatile uint32_t refreshes_ = 0;    // frames fully sent to the panel (ISR counter)
  uint32_t switchedAt_ = 0;            // refreshes_ when shown_ was presented
  uint32_t prevSwitchedAt_ = 0;        // refreshes_ when prev_ was presented
  bool suspended_ = false;
};

// Full-frame canvas for this panel: it draws into a free panel buffer and its
// flush only hands that buffer over. Each frame starts from a buffer drawn two
// frames before, so every screen must redraw the whole canvas before it
// flushes (all of the sketch's screens do). getFramebuffer() is the frame
// being drawn; the panel's shownBuffer() is the one on screen.
class P4Canvas : public Arduino_Canvas {
public:
  P4Canvas(int16_t w, int16_t h, P4Co5300Dsi *panel);
  ~P4Canvas();
  bool begin(int32_t speed = GFX_NOT_DEFINED) override;
  void flush(bool force_flush = false) override;
  // After the panel's resume(): its buffers changed, take a free one
  void rebind() { _framebuffer = panel_->freeBuffer(); }

private:
  P4Co5300Dsi *panel_;
};
#endif
