#pragma once
#include "board.h"

#if defined(BOARD_P4_KNOB_175)
#include "Arduino_GFX_Library.h"
#include <esp_lcd_mipi_dsi.h>
#include <esp_lcd_panel_io.h>
#include <esp_ldo_regulator.h>

// CO5300 AMOLED on the ESP32-P4's MIPI-DSI (1 data lane), used as the output of
// the full-frame Arduino_Canvas. The DPI controller keeps streaming one of two
// screen-sized buffers in PSRAM; flush copies the canvas into the other one and
// hands it to the controller, which switches at the end of the refresh in
// progress, so a frame is never shown half drawn.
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

  // Full frames (the canvas flush) are double-buffered; anything else is
  // copied straight into the buffer on screen.
  void draw16bitRGBBitmap(int16_t x, int16_t y, uint16_t *bitmap, int16_t w, int16_t h) override;

  // Not used by Arduino_Canvas::flush(); kept empty so the class is concrete.
  void drawBitmap(int16_t, int16_t, uint8_t *, int16_t, int16_t, uint16_t, uint16_t) override {}
  void drawIndexedBitmap(int16_t, int16_t, uint8_t *, uint16_t *, int16_t, int16_t, int16_t) override {}
  void draw3bitRGBBitmap(int16_t, int16_t, uint8_t *, int16_t, int16_t) override {}
  void draw24bitRGBBitmap(int16_t, int16_t, uint8_t *, int16_t, int16_t) override {}

  void setBrightness(uint8_t brightness);  // CO5300 0x51, 0 = off
  void displayOn();                        // DISPON + SLPOUT, 240 ms of panel delays
  void displayOff();                       // DISPOFF + SLPIN, 240 ms of panel delays

private:
  bool command(uint8_t cmd, const uint8_t *data, size_t len);
  static bool frameDone(esp_lcd_panel_handle_t panel, esp_lcd_dpi_panel_event_data_t *edata, void *ctx);

  esp_ldo_channel_handle_t phyLdo_ = nullptr;
  esp_lcd_dsi_bus_handle_t bus_ = nullptr;
  esp_lcd_panel_io_handle_t io_ = nullptr;
  esp_lcd_panel_handle_t dpi_ = nullptr;
  uint16_t *fbs_[2] = {nullptr, nullptr};
  uint8_t shown_ = 0;                  // buffer the controller streams (or will after the switch)
  volatile uint32_t refreshes_ = 0;    // frames fully sent to the panel (ISR counter)
  uint32_t switchedAt_ = 0;            // refreshes_ right after the last buffer switch
};
#endif
