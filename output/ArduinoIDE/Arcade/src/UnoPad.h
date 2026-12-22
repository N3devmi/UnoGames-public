#pragma once
#include <Arduino.h>
#include "U8glib/U8glib.h"
#include "Russian.h"
#include "../ControllerPins.h"

// В poll() и held() биты 0–3 всегда соответствуют D4–D7. Меняются только роли.
struct PadLayout {
  uint8_t left, right, up, down;
  uint8_t ok() const { return up; }
};

constexpr PadLayout defaultLayout = {
  1U << (PAD_LEFT - 4), 1U << (PAD_RIGHT - 4),
  1U << (PAD_UP - 4),   1U << (PAD_DOWN - 4)
};

inline uint8_t pinIndex(uint8_t mask) {
  uint8_t index = 0;
  while (mask >>= 1) ++index;
  return index;
}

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
  PadLayout buttons = defaultLayout;
  bool darkTheme = false;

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
  bool debouncing() const { return raw != stable; }

  // Отбрасываем события отрисовки, сохраняя фронт следующего нажатия после кадра.
  void clearPending() { pending = 0; }

  // U8glib вызывает draw несколько раз на кадр. Менять игру можно только вне draw.
  void render(void (*draw)()) {
    lcd.firstPage();
    do {
      sample(millis());
      lcd.setDefaultForegroundColor();
      lcd.setFont(u8g_font_6x10r);
      lcd.setFontPosTop();
      draw();
      if (darkTheme) {
        // ST7920 4X отправляет по 32 строки. Инвертируем готовую страницу на месте.
        const auto* page = static_cast<const u8g_pb_t*>(lcd.getU8g()->dev->dev_mem);
        auto* pixels = static_cast<uint8_t*>(page->buf);
        const uint16_t bytes = (page->width / 8) * page->p.page_height;
        for (uint16_t i = 0; i < bytes; ++i) pixels[i] ^= 0xff;
      }
      sample(millis());
    } while (lcd.nextPage());
  }

  void text(uint8_t x, uint8_t y, const __FlashStringHelper* s, uint8_t scale = 1) {
    // Учитываем и отпускание между быстрыми нажатиями при долгой отрисовке страницы.
    sample(millis());
    drawRussian(lcd, x, y, s, scale);
  }

  void keyLabel(uint8_t x, uint8_t y, uint8_t mask, const __FlashStringHelper* action = nullptr) {
    const char label[] = {'D', char('4' + pinIndex(mask)), 0};
    lcd.drawStr(x, y - (y > 0), label);
    if (action) text(x + 18, y, action);
  }

  // Поле 12×9. Стрелки рисуем пикселями, в шрифте дисплея их нет.
  void buttonIcon(uint8_t x, uint8_t y, uint8_t mask, const PadLayout& layout) {
    if (mask == layout.ok()) {
      text(x,y+1,F("ОК"));
    } else if (mask == layout.down) {
      lcd.drawBox(x+4,y,3,5);
      for (uint8_t i=0; i<5; ++i) lcd.drawHLine(x+1+i,y+4+i,9-2*i);
    } else {
      const bool left = mask == layout.left;
      lcd.drawBox(x + (left ? 4 : 0), y+3, 8, 3);
      for (uint8_t i=0; i<5; ++i) lcd.drawVLine(left ? x+i : x+11-i,y+4-i,2*i+1);
    }
  }

  void buttonLabel(uint8_t x, uint8_t y, uint8_t mask, const PadLayout& layout) {
    buttonIcon(x,y-1,mask,layout);
    keyLabel(x+14,y,mask);
  }

  void layoutLabels(uint8_t y, const PadLayout& layout) {
    buttonLabel(3,  y,layout.left,layout);
    buttonLabel(35, y,layout.right,layout);
    buttonLabel(67, y,layout.down,layout);
    buttonLabel(99, y,layout.ok(),layout);
  }
};
