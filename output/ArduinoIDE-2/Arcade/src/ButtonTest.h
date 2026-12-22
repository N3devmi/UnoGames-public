#pragma once
#include "UnoPad.h"
#include "RoundUI.h"

extern UnoPad pad;

namespace ButtonTest {
// Как в отдельном тесте Buttons, считаем только новые устойчивые нажатия.
uint16_t presses[4];
uint8_t held, tested;
bool armed;

void draw() {
  pad.text(31, 1, F("ТЕСТ КНОПОК"));
  for (uint8_t i = 0; i < 4; ++i) {
    const uint8_t x = i * 32;
    const uint8_t bitMask = 1 << i;
    if (held & bitMask) {
      pad.lcd.drawBox(x + 2, 13, 28, 17);
      pad.lcd.setColorIndex(0);
    } else pad.lcd.drawFrame(x + 2, 13, 28, 17);
    const char key[] = {'D', char('4' + i), 0};
    pad.lcd.drawStr(x + 10, 16, key);
    pad.lcd.setColorIndex(1);
    if (tested & bitMask) pad.lcd.drawBox(x + 3, 32, 26, 2);
    char number[6];
    utoa(presses[i], number, 10);
    pad.lcd.drawStr(x + 16 - 3 * strlen(number), 36, number);
  }
  pad.text(7, 53, F("НАЖМИ КАЖДУЮ КНОПКУ"));
}

void drawResult() {
  pad.text(31, 3, F("ТЕСТ КНОПОК"));
  pad.lcd.setFont(u8g_font_10x20r);
  pad.lcd.setFontPosTop();
  pad.lcd.drawStr(39, 17, F("4 / 4"));
  pad.lcd.setFont(u8g_font_6x10r);
  pad.lcd.setFontPosTop();
  RoundUI::drawButton(false, true);
}

void start() {
  memset(presses, 0, sizeof(presses));
  held = tested = 0;
  armed = false;
  pad.render(draw);
}

bool tick(uint8_t keys) {
  // Нажатие ОК при входе в тест не засчитываем.
  if (!armed) {
    armed = pad.held() == 0;
    return false;
  }
  if (held == pad.held() && !keys) return false;
  held = pad.held();
  tested |= keys;
  for (uint8_t i = 0; i < 4; ++i)
    if (keys & (1 << i)) ++presses[i];
  if (tested == 15 && !held) return true;
  pad.render(draw);
  return false;
}
} // namespace ButtonTest
