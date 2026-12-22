#pragma once
#include "UnoPad.h"
#include "RoundUI.h"

extern UnoPad pad;

// Общие правила, рисунки и секундомер для одиночной игры и сборника.
namespace PairsGame {
enum Phase : uint8_t { MENU, PREVIEW, PLAY, MISMATCH, WON };
Phase phase = MENU;
bool returnToMenu = false;
const uint8_t NONE = 16;
uint8_t cards[16], cursor, first, pairs;
uint16_t matched, moves;
uint32_t previewAt, startedAt, shownAt, elapsedMs;
uint8_t secondsLeft;
bool blinkHidden;
const uint16_t PREVIEW_MS = 2000;
const uint16_t BLINK_MS = 1000;
const uint16_t BLINK_HALF_MS = 250;
const uint16_t CLOCK_REFRESH_MS = 200;
const uint16_t SHOW_MS = 900;

// Значки записаны построчно, по восемь пикселей в байте.
const uint8_t icons[8][8] PROGMEM = {
  {0x66,0xff,0xff,0xff,0x7e,0x3c,0x18,0x00}, // сердце
  {0x18,0x3c,0x66,0xc3,0xc3,0x66,0x3c,0x18}, // ромб
  {0x18,0x18,0x18,0xff,0xff,0x18,0x18,0x18}, // плюс
  {0x81,0xc3,0x66,0x3c,0x3c,0x66,0xc3,0x81}, // крест
  {0x18,0x3c,0x7e,0xff,0x42,0x5a,0x5a,0x7e}, // дом
  {0x3c,0x7e,0xdb,0xff,0xbd,0xc3,0x7e,0x3c}, // улыбка
  {0x0c,0x18,0x30,0x7e,0x1c,0x18,0x30,0x20}, // молния
  {0x00,0x99,0xff,0xff,0x7e,0x7e,0x00,0x7e}  // корона
};

void newRound() {
  // Время ожидания нажатия добавляет случайность даже при постоянном сигнале A0.
  randomSeed(micros() ^ analogRead(A0));
  for (uint8_t i = 0; i < 16; ++i) cards[i] = i / 2;
  for (uint8_t i = 15; i > 0; --i) {
    const uint8_t j = random(i + 1);
    const uint8_t tmp = cards[j];
    cards[j] = cards[i];
    cards[i] = tmp;
  }
  cursor = pairs = 0;
  moves = matched = 0;
  first = NONE;
  elapsedMs = 0;
  blinkHidden = false;
  secondsLeft = (PREVIEW_MS + BLINK_MS) / 1000;
  phase = PREVIEW;
}

// Меняются только значки. Рамки карточек и отсчёт остаются видны.
bool updatePreview(uint32_t age) {
  if (age >= PREVIEW_MS + BLINK_MS) {
    phase = PLAY;
    return true;
  }
  const bool hide = age >= PREVIEW_MS && ((age - PREVIEW_MS) / BLINK_HALF_MS) % 2 == 0;
  const uint8_t left = (PREVIEW_MS + BLINK_MS - age + 999) / 1000;
  if (blinkHidden == hide && secondsLeft == left) return false;
  blinkHidden = hide;
  secondsLeft = left;
  return true;
}

bool updateGame(uint32_t now, uint8_t keys) {
  if (phase == MISMATCH) {
    if (now - shownAt < SHOW_MS) return false;
    first = NONE;
    phase = PLAY;
    return true;
  }
  if (keys & pad.buttons.left) cursor = (cursor + 15) % 16;
  else if (keys & pad.buttons.right) cursor = (cursor + 1) % 16;
  else if (keys & pad.buttons.down) cursor = (cursor + 4) % 16;
  else if (keys & pad.buttons.ok()) {
    const uint16_t bitAtCursor = 1U << cursor;
    if ((matched & bitAtCursor) || first == cursor) return false;
    if (first == NONE) {
      first = cursor;
    } else {
      ++moves;
      if (cards[first] == cards[cursor]) {
        matched |= bitAtCursor | (1U << first);
        first = NONE;
        if (++pairs == 8) phase = WON;
      } else {
        shownAt = now;
        phase = MISMATCH;
      }
    }
  } else return false;
  return true;
}

void drawMenu() {
  pad.text(5, 2, F("НАЙДИ ПАРЫ"), 2);
  for (uint8_t i = 0; i < 4; ++i) {
    const uint8_t x = 26 + 20 * i;
    pad.lcd.drawRFrame(x, 21, 16, 16, 2);
    if (i == 0 || i == 3) pad.lcd.drawBitmapP(x + 4, 25, 1, 8, icons[0]);
    else pad.lcd.drawBox(x + 7, 28, 2, 2);
  }
  RoundUI::drawButton(true, false);
}

void drawGame() {
  U8GLIB& screen = pad.lcd;
  if (phase == MENU) return drawMenu();
  if (phase == WON) return RoundUI::drawVictory(elapsedMs, moves, returnToMenu);
  for (uint8_t i = 0; i < 16; ++i) {
    const uint8_t x = (i % 4) * 16;
    const uint8_t y = (i / 4) * 16;
    const bool focused = i == cursor && (phase == PLAY || phase == MISMATCH);
    const bool found = matched & (1U << i);
    const bool open = found || i == first || (focused && phase == MISMATCH);
    if (focused) {
      screen.drawBox(x, y, 16, 16);
      screen.setColorIndex(0);
    }
    if (!found) screen.drawFrame(x + 1, y + 1, 14, 14);
    if (open || (phase == PREVIEW && !blinkHidden))
      screen.drawBitmapP(x + 4, y + 4, 1, 8, icons[cards[i]]);
    else if (phase != PREVIEW) screen.drawBox(x + 7, y + 7, 2, 2);
    screen.setColorIndex(1);
  }
  screen.drawVLine(66, 0, 64);
  if (phase == PREVIEW) {
    pad.text(77, 5, F("ЗАПОМНИ"));
    pad.text(74, 19, F("ПАРЫ"), 2);
    char countdown[] = {char('0' + secondsLeft), 0};
    screen.setFont(u8g_font_10x20r);
    screen.setFontPosTop();
    screen.drawStr(92, 40, countdown);
    return;
  }
  char score[] = "0/8";
  score[0] += pairs;
  pad.text(70, 5, F("ПАРЫ"));
  screen.drawStr(107, 4, score);
  pad.text(70, 20, F("ХОДОВ"));
  char number[6];
  utoa(moves, number, 10);
  screen.drawStr(127 - 6 * strlen(number), 19, number);
  screen.drawHLine(70, 33, 54);
  pad.text(82, 39, F("ВРЕМЯ"));
  char timeText[13];
  RoundUI::formatTime(elapsedMs, timeText);
  // У длинного раунда оставляем на узкой панели минуты и секунды.
  if (strlen(timeText) > 10) *strchr(timeText, '.') = 0;
  screen.drawStr(97 - 3 * strlen(timeText), 51, timeText);
}

void start(bool inCollection) {
  returnToMenu = inCollection;
  newRound();
  pad.render(drawGame);
  previewAt = millis();
}

void tick(uint32_t now, uint8_t keys) {
  if (phase == PREVIEW) {
    if (updatePreview(now - previewAt)) {
      pad.render(drawGame);
      if (phase == PLAY) {
        // Поле полностью закрыто. Зажатые при показе кнопки не делают первый ход.
        pad.begin();
        startedAt = millis();
      }
    }
    return;
  }

  const bool changed = updateGame(now, keys);
  const uint32_t duration = (phase == WON ? pad.lastPressTime() : now) - startedAt;
  // Перерисовка ограничена по частоте. Последний ход фиксирует полное время сразу.
  if (changed || duration - elapsedMs >= CLOCK_REFRESH_MS) {
    elapsedMs = duration;
    pad.render(drawGame);
  }
}
} // namespace PairsGame
