#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <U8g2lib.h>
#include "panel.h"

class ST7305_U8g2 {
private:
  int _sck;
  int _mosi;
  int _dc;
  int _cs;
  int _rst;
  int _te; // The panel raises this pin at the start of each pass.
  SemaphoreHandle_t _frameStart = nullptr;
  volatile uint32_t _frameAt = 0;
  PanelFrame _frame;
  SPIClass *_spi = nullptr;
  U8G2 u8g2_wrapper;

  static void _onFrame(void *arg);
  void _show();
  void _cmd_data(uint8_t cmd, const uint8_t *data = nullptr, size_t len = 0);

  static uint8_t u8x8_d_st7305_custom(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr);
  static uint8_t u8x8_byte_custom(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr);

public:
  // Microseconds, for the status line.
  volatile uint32_t framePeriod = 0;
  uint32_t sendTime = 0, longestSend = 0, missedFrames = 0;
  ST7305_U8g2(int sck = 11, int mosi = 12, int dc = 5, int cs = 40, int rst = 41, int te = 6);
  ~ST7305_U8g2();

  // Only full-buffer mode (0) is supported.
  void begin(uint8_t tile_buf_height = 0, const u8g2_cb_t *rotation = U8G2_R0);
  void reset();
  void fullInit();
  // For deep sleep: keeps the picture at one pass a second. Starting up again wakes the panel.
  void rest();

  U8G2 *getU8g2()
  {
    return &u8g2_wrapper;
  }
};
