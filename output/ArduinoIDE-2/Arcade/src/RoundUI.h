#pragma once
#include "UnoPad.h"

extern UnoPad pad;

namespace RoundUI {
const uint8_t crown[8] PROGMEM = {0x00,0x99,0xff,0xff,0x7e,0x7e,0x00,0x7e};

// До 71582 минут в одном интервале millis(). Доли секунды всегда трёхзначные.
void formatTime(uint32_t elapsedMs, char (&out)[13]) {
  snprintf_P(out, sizeof(out), PSTR("%02lu:%02u.%03u"),
             elapsedMs / 60000UL, (unsigned int)(elapsedMs / 1000UL % 60),
             (unsigned int)(elapsedMs % 1000UL));
}

void drawButton(bool isStart, bool returnToMenu) {
  U8GLIB& screen = pad.lcd;
  screen.drawRBox(20, 43, 88, 20, 3);
  screen.setColorIndex(0);
  screen.drawStr(25, 48, F(PAD_LABEL(PAD_OK)));
  screen.drawVLine(41, 47, 12);
  if (isStart) pad.text(46, 46, F("СТАРТ"), 2);
  else if (returnToMenu) pad.text(64, 49, F("МЕНЮ"));
  else pad.text(55, 49, F("ЕЩЁ РАЗ"));
  screen.setColorIndex(1);
}

void drawVictory(uint32_t elapsedMs, uint16_t moves, bool returnToMenu) {
  U8GLIB& screen = pad.lcd;
  pad.text(29, 1, F("ПОБЕДА"), 2);
  screen.drawBitmapP(12, 4, 1, 8, crown);
  screen.drawBitmapP(108, 4, 1, 8, crown);
  char timeText[13];
  formatTime(elapsedMs, timeText);
  screen.setFont(u8g_font_10x20r);
  screen.setFontPosTop();
  screen.drawStr((128 - screen.getStrWidth(timeText)) / 2, 15, timeText);
  screen.setFont(u8g_font_6x10r);
  screen.setFontPosTop();
  char number[6];
  utoa(moves, number, 10);
  const uint8_t x = 64 - 3 * (6 + strlen(number));
  pad.text(x, 34, F("ХОДОВ"));
  screen.drawStr(x + 36, 33, number);
  drawButton(false, returnToMenu);
}

} // namespace RoundUI
