#pragma once
#include <Arduino.h>
#include "U8glib/U8glib.h"
#include "Russian.h"
#include "../ControllerPins.h"

// Биты 0–3 всегда соответствуют D4–D7, в том числе в тесте кнопок.
enum Key : uint8_t {
  LEFT_KEY  = 1U << (PAD_LEFT - 4),
  RIGHT_KEY = 1U << (PAD_RIGHT - 4),
  UP_KEY    = 1U << (PAD_UP - 4),
  DOWN_KEY  = 1U << (PAD_DOWN - 4),
  OK_KEY    = 1U << (PAD_OK - 4)
};

class UnoPad {
  uint8_t raw = 0, stable = 0;
  uint8_t pending = 0;
  uint32_t pressedAt = 0;
  uint32_t changedAt[4] = {};

  uint8_t readKeys() const {
    uint8_t mask = 0;
    for (uint8_t i = 0; i < 4; ++i)
      if (digitalRead(4 + i) == LOW) mask |= 1 << i;
    return mask;
  }

  // Запоминаем новые нажатия даже во время вывода очередной страницы ST7920.
  void sample(uint32_t now) {
    const uint8_t current = readKeys();
    for (uint8_t i = 0; i < 4; ++i) {
      const uint8_t bitMask = 1 << i;
      if ((current ^ raw) & bitMask) changedAt[i] = now;
      if (((current ^ stable) & bitMask) && now - changedAt[i] >= 25) {
        stable ^= bitMask;
        if (stable & bitMask) {
          pending |= bitMask;
          pressedAt = now;
        }
      }
    }
    raw = current;
  }

public:
  U8GLIB_ST7920_128X64_4X lcd;

  UnoPad() : lcd(10) {}  // аппаратный SPI, D10 — CS

  void begin() {
    for (uint8_t pin = 4; pin <= 7; ++pin) pinMode(pin, INPUT_PULLUP);
    raw = stable = readKeys();
    pending = 0;
  }

  // Вызывать в каждом loop(). Одно событие после 25 мс устойчивого нажатия.
  uint8_t poll(uint32_t now) {
    sample(now);
    const uint8_t pressed = pending;
    pending = 0;
    return pressed;
  }

  uint32_t lastPressTime() const { return pressedAt; }
  uint8_t held() const { return stable; }

  // U8glib вызывает draw несколько раз на кадр. Менять игру можно только вне draw.
  void render(void (*draw)()) {
    lcd.firstPage();
    do {
      sample(millis());
      lcd.setDefaultForegroundColor();
      lcd.setFont(u8g_font_6x10r);
      lcd.setFontPosTop();
      draw();
      sample(millis());
    } while (lcd.nextPage());
  }

  void text(uint8_t x, uint8_t y, const __FlashStringHelper* s, uint8_t scale = 1) {
    drawRussian(lcd, x, y, s, scale);
  }
};
