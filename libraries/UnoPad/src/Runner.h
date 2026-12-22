#pragma once
#include <UnoPad.h>
#include <RoundUI.h>

extern UnoPad pad;

namespace Runner {
const uint8_t icon[8] PROGMEM = {14, 27, 31, 28, 31, 12, 18, 27};
const uint8_t HERO_X = 15, GROUND = 55, JUMP_TICKS = 84;
const uint8_t STEP_MS = 10, FRAME_MS = 33;
enum Kind : uint8_t { FIR, ROCK, BIRD };
struct Obstacle { int16_t x; uint8_t kind; };
Obstacle obstacles[3];
uint32_t distance, best, stepAt, frameAt;
uint8_t fraction, jump, gap, nextSlot;
bool paused, buffered;

// Слева в каждой строке — старший бит. У героя общая голова и четыре позы ног.
const uint16_t body[] PROGMEM = {
  0x007c, 0x00fe, 0x01cf, 0x0bcd, 0x2fff, 0x3de0,
  0x1ffc, 0x5fe0, 0xbff8, 0xffd8, 0x7fc0, 0x3fc0,
  0x0f80
};
const uint16_t feet[] PROGMEM = {
  0x0d80, 0x1980, 0x1ce0, 0x1980, 0x38c0, 0x00e0,
  0x0ce0, 0x0c00, 0x0e00, 0x0cc0, 0x1ce0, 0x0000
};
const uint16_t cloud[] PROGMEM = {
  0x03c0, 0x0420, 0x1818, 0x2004, 0x4006, 0x8001,
  0x7ffe
};
const uint16_t shapes[][16] PROGMEM = {
  { // Ёлка
    0x0000, 0x0400, 0x0e00, 0x0e00, 0x1f00, 0x3f80,
    0x0e00, 0x1f00, 0x3f80, 0x7fc0, 0x1f00, 0x3f80,
    0x7fc0, 0xffe0, 0x0e00, 0x0e00
  },
  { // Камень
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x1f00, 0x3f80, 0x67c0,
    0x5fe0, 0xffe0, 0xfff0, 0xfff0
  },
  { // Птица, крылья вверх
    0x0300, 0x0380, 0x03c0, 0x73c0, 0xfbc6, 0x3ffc,
    0x1ff8, 0x0780, 0x0000
  },
  { // Птица, крылья вниз
    0x0000, 0x0000, 0x0000, 0x7000, 0xf806, 0x3ffc,
    0x1ff8, 0x07c0, 0x0780, 0x0300
  }
};

uint32_t score() { return distance / 5; }

uint8_t heroY() {
  // 0,84 с в воздухе, вершина параболы на высоте 28 пикселей.
  return GROUND - 16 - ((uint16_t(jump) * (JUMP_TICKS - jump) + 32) >> 6);
}

const uint16_t* legs() {
  const uint8_t phase = (distance >> 2) & 3;
  return feet + (jump ? 9 : phase == 1 ? 3 : phase == 3 ? 6 : 0);
}

uint8_t obstacleY(const Obstacle& o) { return o.kind == BIRD ? 24 : GROUND - 16; }

const uint16_t* shape(const Obstacle& o) {
  return shapes[o.kind + (o.kind == BIRD && (distance & 8))];
}

// Отсекаем невидимую часть рисунка, в том числе при уходе за левую границу.
void sprite(int16_t x, uint8_t y, const uint16_t* rows, uint8_t h) {
  if (x <= -16 || x >= 128) return;
  const auto* page = static_cast<const u8g_pb_t*>(pad.lcd.getU8g()->dev->dev_mem);
  for (uint8_t row = 0; row < h; ++row) {
    const uint8_t line = y + row - page->p.page_y0;
    if (line >= page->p.page_height) continue;
    uint8_t* dst = static_cast<uint8_t*>(page->buf) + 16 * line;
    uint16_t bits = pgm_read_word(rows + row);
    for (int16_t i = x; bits && i < 128; ++i, bits <<= 1)
      if (i >= 0 && (bits & 0x8000)) dst[i >> 3] |= 0x80 >> (i & 7);
  }
}

bool hit(const Obstacle& o) {
  const int16_t dx = o.x - HERO_X;
  if (dx <= -16 || dx >= 16) return false;
  const int8_t dy = heroY() - obstacleY(o);
  const uint16_t* image = shape(o);
  // Сравниваем непрозрачные пиксели, прощая касание концом хвоста или носа.
  for (uint8_t row = 1; row < 15; ++row) {
    const uint8_t otherRow = row + dy;
    if (otherRow >= 16) continue;
    uint16_t bits = pgm_read_word(image + otherRow);
    bits = dx < 0 ? bits << -dx : bits >> dx;
    const uint16_t* hero = row < 13 ? body + row : legs() + (row - 13);
    if (bits & pgm_read_word(hero) & 0x1ffe) return true;
  }
  return false;
}

void landscape() {
  const uint8_t sky = distance >> 3;
  for (uint8_t i = 0; i < 2; ++i) {
    int16_t x = ((44 + 61*i - sky) & 127);
    const uint8_t y = 13 + 6*i;
    sprite(x,y,cloud,7);
    if (x > 112) sprite(x-128,y,cloud,7);
  }
  for (uint8_t i = 0; i < 9; ++i) {
    const uint8_t x = (7 + 37*i - (distance >> 2)) & 127;
    const uint8_t y = 13 + ((11*i + sky) & 15);
    if (i % 4 == 0 && x > 0 && x < 127) {
      pad.lcd.drawHLine(x-1,y,3);
      pad.lcd.drawVLine(x,y-1,3);
    } else pad.lcd.drawPixel(x,y);
  }
  pad.lcd.drawHLine(0,GROUND,128);
  for (uint8_t i = 0; i < 16; ++i) {
    const uint8_t x = (i*23 - distance) & 127;
    const uint8_t y = GROUND + 2 + (i*7 % 6);
    pad.lcd.drawHLine(x,y,1+(i&3));
  }
}

void number(uint8_t right, uint8_t y, uint32_t value, uint8_t width=0) {
  char n[11];
  ultoa(value,n,10);
  uint8_t digits = strlen(n);
  pad.lcd.drawStr(right - 6*digits,y,n);
  while (digits < width) pad.lcd.drawStr(right - 6*(++digits),y,"0");
}

void draw() {
  if (paused) {
    pad.lcd.drawBox(2,2,2,7);
    pad.lcd.drawBox(6,2,2,7);
    pad.text(13,2,F("ПАУЗА"));
  } else {
    pad.lcd.drawBitmapP(1,1,1,8,RoundUI::crown);
    number(45,1,best,5);
  }
  pad.text(66,2,F("ОЧКИ"));
  number(128,1,score(),5);
  landscape();
  const uint8_t y = heroY();
  if (y < 31) {
    pad.lcd.setColorIndex(0);
    pad.lcd.drawBox(HERO_X-1,y-1,18,18);
    pad.lcd.setColorIndex(1);
  }
  for (const auto& o : obstacles) sprite(o.x,obstacleY(o),shape(o),16);
  sprite(HERO_X,y,body,13);
  sprite(HERO_X,y+13,legs(),3);
  if (jump) pad.lcd.drawHLine(HERO_X+4,GROUND-1,7);
}

void start() {
  randomSeed(micros() ^ analogRead(A0));
  paused = buffered = false;
  distance = fraction = jump = 0;
  // Первый камень виден сразу. Следующие препятствия входят с правой стороны.
  obstacles[0] = {116,ROCK};
  obstacles[1] = obstacles[2] = {-16,FIR};
  nextSlot = 1;
  gap = 62;
  pad.render(draw);
  stepAt = frameAt = millis();
}

// Один шаг физики на 10 мс независимо от фактического времени отправки кадра.
bool step() {
  if (jump && ++jump == JUMP_TICKS) {
    jump = buffered ? 1 : 0;
    buffered = false;
  }
  const uint8_t speed = 48 + (distance >= 3648 ? 38 : distance / 96);
  fraction += speed;
  if (fraction >= 100) {
    fraction -= 100;
    ++distance;
    for (auto& o : obstacles) if (o.x > -16) --o.x;
    if (--gap == 0) {
      const uint8_t kind = distance < 100 ? FIR : random(3);
      obstacles[nextSlot] = {127,kind};
      nextSlot = (nextSlot + 1) % 3;
      // Даже на предельной скорости есть время приземлиться перед следующим прыжком.
      gap = speed + 13 + random(24);
    }
  }
  for (const auto& o : obstacles) if (hit(o)) return true;
  return false;
}

bool tick(uint32_t now, uint8_t keys) {
  if (keys & pad.buttons.down) {
    paused = !paused;
    buffered = false;
    pad.render(draw);
    stepAt = frameAt = millis();
    return false;
  }
  if (paused) return false;
  // При удержании кнопок выхода Arcade временно не вызывает tick().
  if (now - stepAt > 100) stepAt = now;
  while (now - stepAt >= STEP_MS) {
    stepAt += STEP_MS;
    if (step()) {
      if (score() > best) best = score();
      return true;
    }
  }
  if (keys & pad.buttons.ok()) {
    if (!jump) jump = 1;
    else if (jump >= JUMP_TICKS - 9) buffered = true;
  }
  if (now - frameAt >= FRAME_MS) {
    frameAt = now;
    pad.render(draw);
  }
  return false;
}

void drawResult(bool menu) {
  pad.text(25,1,F("ИГРА ОКОНЧЕНА"));
  pad.text(10,14,F("ОЧКИ"),2);
  pad.lcd.setFont(u8g_font_10x20r);
  pad.lcd.setFontPosTop();
  char n[11];
  ultoa(score(),n,10);
  pad.lcd.drawStr(119 - 10*strlen(n),11,n);
  pad.lcd.setFont(u8g_font_6x10r);
  pad.lcd.setFontPosTop();
  pad.text(11,33,F("РЕКОРД"));
  number(119,32,best);
  RoundUI::drawButton(false,menu);
}
} // namespace Runner
