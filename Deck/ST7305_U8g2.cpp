#include "ST7305_U8g2.h"

#define SPI_CLK 24000000
#define ST7305_TILE_WIDTH 38
#define ST7305_TILE_HEIGHT 50
#define ST7305_BUFFER_ROW_BYTES (ST7305_TILE_WIDTH * 8)

static ST7305_U8g2 *g_lcd_instance = nullptr;

static u8x8_display_info_t st7305_display_info = {
  /* chip_enable_level = */ 0,
  /* chip_disable_level = */ 1,
  /* post_chip_enable_wait_ns = */ 0,
  /* pre_chip_disable_wait_ns = */ 0,
  /* reset_pulse_width_ms = */ 20,
  /* post_reset_wait_ms = */ 50,
  /* sda_setup_time_ns = */ 0,
  /* sck_pulse_width_ns = */ 0,
  /* sck_clock_hz = */ SPI_CLK,
  /* spi_mode = */ 0,
  /* i2c_bus_clock_100kHz = */ 4,
  /* data_setup_time_ns = */ 0,
  /* write_pulse_width_ns = */ 0,
  /* tile_width = */ ST7305_TILE_WIDTH,
  /* tile_height = */ ST7305_TILE_HEIGHT,
  /* default_x_offset = */ 0,
  /* flip_mode_x_offset = */ 0,
  /* pixel_width = */ 300,
  /* pixel_height = */ 400
};

ST7305_U8g2::ST7305_U8g2(int sck, int mosi, int dc, int cs, int rst, int te)
  : _sck(sck), _mosi(mosi), _dc(dc), _cs(cs), _rst(rst), _te(te)
{
  _spi = new SPIClass(HSPI);
  g_lcd_instance = this;
}

ST7305_U8g2::~ST7305_U8g2()
{
  if (_spi) {
    _spi->end();
    delete _spi;
  }
  if (g_lcd_instance == this) {
    g_lcd_instance = nullptr;
  }
}

// Holds the bus only while sending. Changing the processor speed waits for it.
void ST7305_U8g2::_cmd_data(uint8_t cmd, const uint8_t *data, size_t len)
{
  _spi->beginTransaction(SPISettings(SPI_CLK, MSBFIRST, SPI_MODE0));
  digitalWrite(_dc, LOW);
  digitalWrite(_cs, LOW);
  _spi->transfer(cmd);
  if (len > 0) {
    digitalWrite(_dc, HIGH);
    _spi->transferBytes(data, nullptr, len);
  }
  digitalWrite(_cs, HIGH);
  _spi->endTransaction();
}

void IRAM_ATTR ST7305_U8g2::_onFrame(void *arg)
{
  auto *self = (ST7305_U8g2 *)arg;
  uint32_t now = micros();
  self->framePeriod = now - self->_frameAt;
  self->_frameAt = now;
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(self->_frameStart, &woken);
  portYIELD_FROM_ISR(woken);
}

// Sends the changed lines in one go, just as the panel starts a new pass, so no
// pass shows half of the old picture and half of the new one.
void ST7305_U8g2::_show()
{
  if (_frame.first > _frame.last) {
    return;
  }
  const uint8_t columns[] = {0x12, 0x2A};
  const uint8_t rows[] = {(uint8_t)_frame.first, (uint8_t)_frame.last};
  _cmd_data(0x2A, columns, sizeof(columns));
  _cmd_data(0x2B, rows, sizeof(rows));
  if (_frameStart) {
    xSemaphoreTake(_frameStart, 0);
    if (xSemaphoreTake(_frameStart, pdMS_TO_TICKS(70)) != pdTRUE) {
      missedFrames++; // No signal. Draw anyway.
    }
  }
  uint32_t start = micros();
  size_t size = (size_t)(_frame.last - _frame.first + 1) * PanelFrame::width;
  _cmd_data(0x2C, _frame.bytes + _frame.first * PanelFrame::width, size);
  sendTime = micros() - start;
  if (sendTime > longestSend) {
    longestSend = sendTime;
  }
  _frame.sent();
}

void ST7305_U8g2::rest(bool keepPicture)
{
  delay(40); // Let the panel show the last picture.
  _cmd_data(keepPicture ? 0x39 : 0x10); // One pass a second, or fully off.
  delay(100);
}

void ST7305_U8g2::reset()
{
  digitalWrite(_rst, HIGH);
  delay(50);
  digitalWrite(_rst, LOW);
  delay(20);
  digitalWrite(_rst, HIGH);
  delay(50);
}

uint8_t ST7305_U8g2::u8x8_byte_custom(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr)
{
  (void)u8x8;
  (void)arg_int;
  (void)arg_ptr;

  switch (msg) {
    case U8X8_MSG_BYTE_INIT:
    case U8X8_MSG_BYTE_START_TRANSFER:
    case U8X8_MSG_BYTE_END_TRANSFER:
    case U8X8_MSG_BYTE_SET_DC:
    case U8X8_MSG_BYTE_SEND:
    default:
      return 1;
  }
}

uint8_t ST7305_U8g2::u8x8_d_st7305_custom(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr)
{
  (void)arg_int;

  if (!g_lcd_instance) {
    return 0;
  }

  switch (msg) {
    case U8X8_MSG_DISPLAY_SETUP_MEMORY:
      u8x8_d_helper_display_setup_memory(u8x8, &st7305_display_info);
      break;

    case U8X8_MSG_DISPLAY_INIT:
      g_lcd_instance->fullInit();
      break;

    case U8X8_MSG_DISPLAY_DRAW_TILE: {
      u8x8_tile_t *tile = (u8x8_tile_t *)arg_ptr;
      // Only whole bands are drawn, so the picture is kept until it is complete.
      g_lcd_instance->_frame.pack(tile->y_pos, tile->tile_ptr);
      break;
    }

    case U8X8_MSG_DISPLAY_REFRESH:
      g_lcd_instance->_show();
      break;

    default:
      return 0;
  }

  return 1;
}

void ST7305_U8g2::begin(uint8_t tile_buf_height, const u8g2_cb_t *rotation)
{
  pinMode(_dc, OUTPUT);
  pinMode(_cs, OUTPUT);
  pinMode(_rst, OUTPUT);
  digitalWrite(_cs, HIGH);
  digitalWrite(_dc, HIGH);
  digitalWrite(_rst, HIGH);

  _spi->begin(_sck, -1, _mosi, -1);

  u8g2_t *u = u8g2_wrapper.getU8g2();
  u8x8_Setup(u8g2_GetU8x8(u), u8x8_d_st7305_custom, u8x8_dummy_cb, u8x8_byte_custom, u8x8_dummy_cb);

  uint8_t tbh = tile_buf_height == 0 ? ST7305_TILE_HEIGHT : tile_buf_height;
  if (tbh > ST7305_TILE_HEIGHT) {
    tbh = ST7305_TILE_HEIGHT;
  }

  // Fixed storage, so the display cannot fail to start for lack of memory.
  static uint8_t buffer[ST7305_BUFFER_ROW_BYTES * ST7305_TILE_HEIGHT];
  u8g2_SetupBuffer(u, buffer, tbh, u8g2_ll_hvline_vertical_top_lsb, rotation);
  u8g2_InitDisplay(u);
  u8g2_SetPowerSave(u, 0);

  _frameStart = xSemaphoreCreateBinary();
  if (_frameStart) {
    pinMode(_te, INPUT);
    attachInterruptArg(_te, _onFrame, this, RISING);
  }
}

void ST7305_U8g2::fullInit()
{
  reset();

  const uint8_t d6[] = {0x17, 0x02};
  const uint8_t d1[] = {0x01};
  const uint8_t c0[] = {0x11, 0x04};
  const uint8_t c1[] = {0x69, 0x69, 0x69, 0x69};
  const uint8_t c2[] = {0x19, 0x19, 0x19, 0x19};
  const uint8_t c4[] = {0x4B, 0x4B, 0x4B, 0x4B};
  const uint8_t d8[] = {0x80, 0xE9};
  const uint8_t b2[] = {0x02}; // 26 passes a second. At 51 (0x12) black text looks gray.
  const uint8_t b3[] = {0xE5, 0xF6, 0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45};
  const uint8_t b4[] = {0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45};
  const uint8_t g_timing[] = {0x32, 0x03, 0x1F};
  const uint8_t b7[] = {0x13};
  const uint8_t b0[] = {0x64};
  const uint8_t c9[] = {0x00};
  const uint8_t m36[] = {0x48};
  const uint8_t m3a[] = {0x11};
  const uint8_t b9[] = {0x20};
  const uint8_t b8[] = {0x29};
  const uint8_t win_a[] = {0x12, 0x2A};
  const uint8_t win_b[] = {0x00, 0xC7};
  const uint8_t m35[] = {0x00};
  const uint8_t d0[] = {0xFF};

  _cmd_data(0xD6, d6, sizeof(d6));
  _cmd_data(0xD1, d1, sizeof(d1));
  _cmd_data(0xC0, c0, sizeof(c0));
  _cmd_data(0xC1, c1, sizeof(c1));
  _cmd_data(0xC2, c2, sizeof(c2));
  _cmd_data(0xC4, c4, sizeof(c4));
  _cmd_data(0xC5, c2, sizeof(c2));
  _cmd_data(0xD8, d8, sizeof(d8));
  _cmd_data(0xB2, b2, sizeof(b2));
  _cmd_data(0xB3, b3, sizeof(b3));
  _cmd_data(0xB4, b4, sizeof(b4));
  _cmd_data(0x62, g_timing, sizeof(g_timing));
  _cmd_data(0xB7, b7, sizeof(b7));
  _cmd_data(0xB0, b0, sizeof(b0));
  _cmd_data(0x11);
  delay(120);
  _cmd_data(0xC9, c9, sizeof(c9));
  _cmd_data(0x36, m36, sizeof(m36));
  _cmd_data(0x3A, m3a, sizeof(m3a));
  _cmd_data(0xB9, b9, sizeof(b9));
  _cmd_data(0xB8, b8, sizeof(b8));
  _cmd_data(0x21);
  _cmd_data(0x2A, win_a, sizeof(win_a));
  _cmd_data(0x2B, win_b, sizeof(win_b));
  _cmd_data(0x35, m35, sizeof(m35));
  _cmd_data(0xD0, d0, sizeof(d0));
  _cmd_data(0x38);
  _cmd_data(0x29);
}
