// Stub "display" that accepts every call the firmware makes on the OLED
// and does nothing. Lets us build without any Wire/I2C traffic when the
// board has no OLED (see DISABLE_DISPLAY in config.h).
#ifndef DISPLAY_STUB_H
#define DISPLAY_STUB_H

#include <Arduino.h>

// Colors / SSD1306 constants normally pulled in from Adafruit_GFX.h / Adafruit_SSD1306.h
#ifndef WHITE
#define WHITE 0xFFFF
#define BLACK 0x0000
#endif
#define SSD1306_SETCOMPINS   0xDA
#define SSD1306_SETMULTIPLEX 0xA8
#define SSD1306_DISPLAYON    0xAF
#define SSD1306_DISPLAYOFF   0xAE
#define SSD1306_SWITCHCAPVCC 0x2

class NullDisplay
{
public:
  bool begin(uint8_t, uint8_t) { return true; }
  void clearDisplay() {}
  void display() {}
  void setCursor(int16_t, int16_t) {}
  void setTextSize(uint8_t) {}
  void setTextColor(int) {}
  void setTextColor(int, int) {}
  void setTextWrap(bool) {}
  void fillScreen(uint16_t) {}
  void fillRect(int16_t, int16_t, int16_t, int16_t, uint16_t) {}
  void drawFastVLine(int16_t, int16_t, int16_t, uint16_t) {}
  void drawFastHLine(int16_t, int16_t, int16_t, uint16_t) {}
  void drawBitmap(int16_t, int16_t, const uint8_t *, int16_t, int16_t, uint16_t) {}
  void ssd1306_command(uint8_t) {}

  size_t write(uint8_t) { return 1; }

  void print(const char *) {}
  void print(const String &) {}
  void print(char) {}
  void print(int) {}
  void print(unsigned int) {}
  void print(long) {}
  void print(unsigned long) {}
  void print(double, int = 2) {}

  void println() {}
  void println(const char *) {}
  void println(const String &) {}
  void println(char) {}
  void println(int) {}
  void println(unsigned int) {}
  void println(long) {}
  void println(unsigned long) {}
  void println(double, int = 2) {}
};

#endif // DISPLAY_STUB_H
