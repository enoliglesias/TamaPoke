#include "p4display.h"

#if defined(BOARD_P4_KNOB_175)
#include <string.h>
#include <driver/gpio.h>
#include <esp_lcd_panel_ops.h>

// Panel bring-up from Waveshare's board_display library for this board
// (examples/arduino/libraries/board_display, Apache-2.0): 1 lane at 480 Mbps,
// 16 MHz pixel clock, RGB565, and the timings and init commands below.
static const uint32_t kLaneMbps = 480;
static const uint32_t kPixelMhz = 16;

struct InitCmd {
  uint8_t cmd;
  uint8_t data[4];
  uint8_t len;
  uint16_t delayMs;
};

static const InitCmd kInit[] = {
  {0x36, {0x00}, 1, 0},                    // MADCTL: RGB order, no mirroring
  {0x3A, {0x55}, 1, 0},                    // COLMOD: 16 bits per pixel
  {0xFE, {0x20}, 1, 0},
  {0xF4, {0x5A}, 1, 0},
  {0xF5, {0x59}, 1, 0},
  {0xFE, {0x80}, 1, 0},
  {0x03, {0x00}, 1, 0},
  {0xFE, {0x00}, 1, 0},
  {0x35, {0x00}, 1, 0},                    // tearing effect line on
  {0x53, {0x20}, 1, 0},                    // brightness control on
  {0x51, {0x00}, 1, 0},                    // brightness 0 until the first frame
  {0x63, {0xAB}, 1, 0},
  {0x2A, {0x00, 0x06, 0x01, 0xD7}, 4, 0},  // columns 6..471: the glass starts at column 6
  {0x2B, {0x00, 0x00, 0x01, 0xD1}, 4, 0},  // rows 0..465
  {0x11, {0}, 0, 400},                     // SLPOUT
  {0x29, {0}, 0, 0},                       // DISPON
};

static const uint16_t kSleepSettleMs = 120;  // same as Arduino_CO5300

P4Co5300Dsi::P4Co5300Dsi(int16_t w, int16_t h) : Arduino_G(w, h) {}

bool P4Co5300Dsi::command(uint8_t cmd, const uint8_t *data, size_t len) {
  return io_ && esp_lcd_panel_io_tx_param(io_, cmd, data, len) == ESP_OK;
}

bool IRAM_ATTR P4Co5300Dsi::frameDone(esp_lcd_panel_handle_t, esp_lcd_dpi_panel_event_data_t *, void *ctx) {
  P4Co5300Dsi *self = static_cast<P4Co5300Dsi *>(ctx);
  self->refreshes_ = self->refreshes_ + 1;
  return false;
}

bool P4Co5300Dsi::begin(int32_t) {
  if (dpi_) return true;

  esp_ldo_channel_config_t ldo = {};
  ldo.chan_id = DSI_PHY_LDO_CHANNEL;
  ldo.voltage_mv = DSI_PHY_LDO_MV;
  if (esp_ldo_acquire_channel(&ldo, &phyLdo_) != ESP_OK) {
    Serial.println("DSI: PHY LDO not available");
    return false;
  }

  esp_lcd_dsi_bus_config_t busCfg = {};
  busCfg.bus_id = 0;
  busCfg.num_data_lanes = 1;
  // Not MIPI_DSI_PHY_CLK_SRC_DEFAULT: that legacy alias is PLL_F20M, which
  // chip revision 3 no longer accepts (the HAL asserts). XTAL is its default.
  busCfg.phy_clk_src = MIPI_DSI_PHY_PLLREF_CLK_SRC_DEFAULT;
  busCfg.lane_bit_rate_mbps = kLaneMbps;
  if (esp_lcd_new_dsi_bus(&busCfg, &bus_) != ESP_OK) {
    Serial.println("DSI: bus init failed");
    return false;
  }

  esp_lcd_dbi_io_config_t dbiCfg = {};
  dbiCfg.virtual_channel = 0;
  dbiCfg.lcd_cmd_bits = 8;
  dbiCfg.lcd_param_bits = 8;
  if (esp_lcd_new_panel_io_dbi(bus_, &dbiCfg, &io_) != ESP_OK) {
    Serial.println("DSI: command channel init failed");
    return false;
  }

  esp_lcd_dpi_panel_config_t dpiCfg = {};
  dpiCfg.virtual_channel = 0;
  dpiCfg.dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT;
  dpiCfg.dpi_clock_freq_mhz = kPixelMhz;
  dpiCfg.pixel_format = LCD_COLOR_PIXEL_FORMAT_RGB565;
  dpiCfg.num_fbs = 2;
  dpiCfg.video_timing.h_size = WIDTH;
  dpiCfg.video_timing.v_size = HEIGHT;
  dpiCfg.video_timing.hsync_pulse_width = 4;
  dpiCfg.video_timing.hsync_back_porch = 32;
  dpiCfg.video_timing.hsync_front_porch = 32;
  dpiCfg.video_timing.vsync_pulse_width = 4;
  dpiCfg.video_timing.vsync_back_porch = 12;
  dpiCfg.video_timing.vsync_front_porch = 18;
  if (esp_lcd_new_panel_dpi(bus_, &dpiCfg, &dpi_) != ESP_OK) {
    Serial.println("DSI: video panel init failed");
    dpi_ = nullptr;
    return false;
  }

  // Hardware reset, active low (timings from the CO5300 driver)
  gpio_reset_pin((gpio_num_t)LCD_RESET);
  gpio_set_direction((gpio_num_t)LCD_RESET, GPIO_MODE_OUTPUT);
  gpio_set_level((gpio_num_t)LCD_RESET, 1);
  delay(5);
  gpio_set_level((gpio_num_t)LCD_RESET, 0);
  delay(10);
  gpio_set_level((gpio_num_t)LCD_RESET, 1);
  delay(120);

  for (const InitCmd &c : kInit) {
    if (!command(c.cmd, c.len ? c.data : nullptr, c.len)) {
      Serial.printf("DSI: CO5300 command 0x%02X failed\n", c.cmd);
      return false;
    }
    if (c.delayMs) delay(c.delayMs);
  }

  esp_lcd_dpi_panel_event_callbacks_t cbs = {};
  cbs.on_frame_buf_complete = frameDone;
  if (esp_lcd_dpi_panel_register_event_callbacks(dpi_, &cbs, this) != ESP_OK ||
      esp_lcd_panel_init(dpi_) != ESP_OK) {
    Serial.println("DSI: video stream start failed");
    return false;
  }

  void *fb0 = nullptr, *fb1 = nullptr;
  if (esp_lcd_dpi_panel_get_frame_buffer(dpi_, 2, &fb0, &fb1) != ESP_OK || !fb0 || !fb1) {
    Serial.println("DSI: frame buffers missing");
    return false;
  }
  fbs_[0] = static_cast<uint16_t *>(fb0);
  fbs_[1] = static_cast<uint16_t *>(fb1);
  const size_t bytes = (size_t)WIDTH * HEIGHT * sizeof(uint16_t);
  for (uint16_t *fb : fbs_) {
    memset(fb, 0, bytes);
    esp_lcd_panel_draw_bitmap(dpi_, 0, 0, WIDTH, HEIGHT, fb);  // cache write-back only
  }
  esp_lcd_panel_draw_bitmap(dpi_, 0, 0, WIDTH, HEIGHT, fbs_[0]);
  shown_ = 0;
  switchedAt_ = refreshes_;
  return true;
}

void P4Co5300Dsi::draw16bitRGBBitmap(int16_t x, int16_t y, uint16_t *bitmap, int16_t w, int16_t h) {
  if (!fbs_[0] || !bitmap || w <= 0 || h <= 0) return;
  if (x != 0 || y != 0 || w != WIDTH || h != HEIGHT) {
    esp_lcd_panel_draw_bitmap(dpi_, x, y, x + w, y + h, bitmap);
    return;
  }
  // The buffer shown before the last switch is free once one refresh has ended
  // after that switch. Frames come every 30 ms or more and a refresh takes
  // ~17 ms, so this rarely waits; the timeout only guards a stalled stream.
  uint32_t t0 = millis();
  while (refreshes_ == switchedAt_ && millis() - t0 < 50) delay(1);
  uint8_t back = shown_ ^ 1;
  memcpy(fbs_[back], bitmap, (size_t)WIDTH * HEIGHT * sizeof(uint16_t));
  esp_lcd_panel_draw_bitmap(dpi_, 0, 0, WIDTH, HEIGHT, fbs_[back]);
  shown_ = back;
  switchedAt_ = refreshes_;
}

void P4Co5300Dsi::setBrightness(uint8_t brightness) {
  command(0x51, &brightness, 1);
}

void P4Co5300Dsi::displayOn() {
  command(0x29, nullptr, 0);
  delay(kSleepSettleMs);
  command(0x11, nullptr, 0);
  delay(kSleepSettleMs);
}

void P4Co5300Dsi::displayOff() {
  command(0x28, nullptr, 0);
  delay(kSleepSettleMs);
  command(0x10, nullptr, 0);
  delay(kSleepSettleMs);
}
#endif
