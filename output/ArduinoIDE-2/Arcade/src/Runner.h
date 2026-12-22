#pragma once
#include "UnoPad.h"
#include "RoundUI.h"

extern UnoPad pad;

namespace Runner {
// Те же рисунки 5×8, две дорожки и 4 кадра прыжка, что в Dinosaur.ino.
// Один шаг за вызов позволяет всегда опрашивать кнопки выхода в меню.
const uint8_t sprites[][8] PROGMEM = {
  {14, 27, 31, 28, 31, 12, 18, 27},
  { 0,  0,  0, 27, 27, 27, 12, 12},
  { 0,  0,  0,  0,  0,  0, 14, 31},
  { 4,  5, 15, 31, 20,  4,  0,  0}
};
const uint8_t HERO_COLUMN = 4;
const uint16_t FIRST_FRAME_MS = 420;
const uint16_t MIN_FRAME_MS = 100;
const uint8_t FRAME_SPEEDUP_MS = 20;
const uint16_t MAX_SPEED_LEVEL = 1 + (FIRST_FRAME_MS - MIN_FRAME_MS) / FRAME_SPEEDUP_MS;
uint16_t level;
uint8_t column, obstacle, jumpFrames;
uint32_t frameAt, pausedAt;
bool paused, jumpRequested, ready;

void sprite(uint8_t kind, uint8_t col, bool upper) {
  const uint8_t x = 2 + col * 7;
  const uint8_t y = upper ? 16 : 42;
  for (uint8_t row = 0; row < 8; ++row) {
    const uint8_t bits = pgm_read_byte(&sprites[kind][row]);
    for (uint8_t bitNo = 0; bitNo < 5; ++bitNo)
      if (bits & (16 >> bitNo)) pad.lcd.drawBox(x + bitNo * 2, y + row * 2, 2, 2);
  }
}

void draw() {
  if (ready && !paused) {
    pad.text(17, 15, F("ДИНОЗАВР"), 2);
    pad.text(31, 38, F(PAD_LABEL(PAD_UP) " ПРЫЖОК"));
    pad.text(31, 51, F(PAD_LABEL(PAD_DOWN) " ПАУЗА"));
    return;
  }
  pad.text(1, 2, F("УРОВЕНЬ"));
  char n[6];
  utoa(level, n, 10);
  pad.lcd.drawStr(48, 1, n);
  pad.text(paused ? 96 : 80, 2, paused ? F("ПАУЗА") : F(PAD_LABEL(PAD_UP) " ВВЕРХ"));
  pad.lcd.drawHLine(0, 12, 128);
  pad.lcd.drawHLine(0, 36, 128);
  pad.lcd.drawHLine(0, 61, 128);
  sprite(0, HERO_COLUMN, jumpFrames != 0);
  sprite(obstacle, column, obstacle == 3);
}

void nextObstacle() {
  column = 15;
  obstacle = random(1, 4);
  jumpFrames = 0;
}

void start() {
  randomSeed(micros() ^ analogRead(A0));
  level = 1;
  ready = true;
  jumpRequested = paused = false;
  nextObstacle();
  pad.render(draw);
  frameAt = millis();
}

// true означает столкновение. Заново запустить игру можно из главного меню.
bool tick(uint32_t now, uint8_t keys) {
  if (keys & DOWN_KEY) {
    jumpRequested = false;
    paused = !paused;
    if (paused) pausedAt = now;
    pad.render(draw);
    if (!paused) frameAt += millis() - pausedAt;
    return false;
  }
  if (paused) return false;
  if (keys & UP_KEY) jumpRequested = true;
  const uint16_t interval = ready ? 1200 :
    (level >= MAX_SPEED_LEVEL ? MIN_FRAME_MS : FIRST_FRAME_MS - (level - 1) * FRAME_SPEEDUP_MS);
  if (now - frameAt < interval) return false;

  if (ready) ready = false;
  else if (column == 1) {
    ++level;
    nextObstacle();
  } else {
    --column;
    if (jumpFrames) --jumpFrames;
  }
  if (jumpRequested && !jumpFrames) jumpFrames = 4;
  jumpRequested = false;
  pad.render(draw);
  frameAt = millis();
  return column == HERO_COLUMN && (obstacle == 3) == (jumpFrames != 0);
}

void drawResult() {
  pad.text(25, 3, F("ИГРА ОКОНЧЕНА"));
  pad.text(5, 20, F("УРОВЕНЬ"), 2);
  char n[6];
  utoa(level, n, 10);
  pad.lcd.drawStr(94, 24, n);
  RoundUI::drawButton(false, true);
}
} // namespace Runner
