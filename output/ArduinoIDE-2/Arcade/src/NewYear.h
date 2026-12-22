#pragma once
#include "UnoPad.h"
#include "RoundUI.h"
#include "NewYearRules.h"
#include "NewYearIcons.h"

extern UnoPad pad;

namespace NewYear {
Session round;
bool armed, resetting;
uint32_t resetAt;
uint16_t lastSecond;
uint8_t lastReveal;

void number(uint8_t x, uint8_t y, uint16_t n) {
  char buf[6];
  utoa(n,buf,10);
  pad.lcd.drawStr(x,y,buf);
}

void badge(uint8_t x, uint8_t y, uint8_t index) {
  pad.lcd.drawBitmapP(x, y, 2, 16, icons[index]);
}

void welcomeScreen() {
  const bool memory = round.game == MEMORY;
  badge(6,0,SNOW);
  badge(106,0,SNOW);
  pad.text(34,5,memory ? F("НОВОГОДНЯЯ") : F("НОВОГОДНИЙ"));
  pad.text(memory ? 28 : 4,19,memory ? F("ПАМЯТЬ") : F("ДЕШИФРАТОР"),2);
  pad.text(7,39,round.training ? F("ТРЕНИРОВКА") : F("ТУРНИР"));
  number(90,38,round.duration()/1000);
  pad.text(114,39,F("С"));
  pad.lcd.drawRBox(0,51,128,13,2);
  pad.lcd.setColorIndex(0);
  pad.text(5,54,F("СТАРТ - ЛЮБАЯ КНОПКА"));
}

void top() {
  const uint16_t t = lastSecond;
  char clock[] = {char('0'+ t/600), char('0'+ (t/60)%10), ':',
                  char('0'+ (t%60)/10), char('0'+t%10), 0};
  pad.lcd.drawFrame(1,2,9,9);
  pad.lcd.drawVLine(5,4,3);
  pad.lcd.drawHLine(5,6,3);
  pad.lcd.drawStr(14,1,clock);
  for (uint8_t i = 0; i < 5; ++i) {
    const uint8_t x = 50 + 16*i;
    if (i < round.passed) pad.lcd.drawBox(x,3,13,7);
    else pad.lcd.drawFrame(x,3,13,7);
  }
  pad.lcd.drawHLine(1,13,126);
}

void bigNumber(uint8_t x, uint8_t y, uint16_t n) {
  pad.lcd.setFont(u8g_font_10x20r);
  pad.lcd.setFontPosTop();
  number(x,y,n);
  pad.lcd.setFont(u8g_font_6x10r);
  pad.lcd.setFontPosTop();
}

void codeScreen() {
  const Cipher& code = round.cipher;
  const uint8_t shape = code.symbol ? code.symbol + 1 : STAR;
  switch (round.passed) {
    case 0:
      badge(56,19,shape);
      break;
    case 1:
      bigNumber(code.number < 10 ? 59 : 54,17,code.number);
      break;
    case 4:
      bigNumber(8,17,code.number);
      badge(55,19,shape);
      pad.text(79,24,code.word ? F("КУРАНТЫ") : F("ПОЛНОЧЬ"));
      break;
    default: {
      const bool special = round.passed == 3;
      const uint8_t x = special ? 10 : 20;
      switch (code.word) {
        case 0: pad.text(x+9,24,F("СНЕГ")); break;
        case 1: pad.text(x+9,24,F("ЁЛКА")); break;
        case 2: pad.text(x+6,24,F("МОРОЗ")); break;
        case 3: pad.text(x,24,F("ПОДАРОК")); break;
      }
      bigNumber(x+48,17,code.number);
      badge(x+66,19,shape);
      if (special) {
        pad.lcd.drawRBox(104,18,14,18,2);
        pad.lcd.setColorIndex(0);
        pad.lcd.drawBox(110,20,2,9);
        pad.lcd.drawBox(110,31,2,2);
        pad.lcd.setColorIndex(1);
      }
    }
  }
  pad.text(35,40,F("ВВЕДЕНО"));
  number(86,39,round.count);
  pad.lcd.drawHLine(1,50,126);
  pad.text(1,54,F("A " PAD_LABEL(PAD_LEFT)));
  pad.text(35,54,F("B " PAD_LABEL(PAD_RIGHT)));
  pad.text(69,54,F("C " PAD_LABEL(PAD_UP)));
  pad.text(102,54,F("D " PAD_LABEL(PAD_DOWN)));
}

// Стрелки с началом координат в левом верхнем углу.
void horizontalArrow(uint8_t x, uint8_t y, bool left) {
  pad.lcd.drawBox(x + (left ? 4 : 0), y+3, 8, 3);
  for (uint8_t i = 0; i < 5; ++i)
    pad.lcd.drawVLine(left ? x+i : x+11-i, y+4-i, 2*i+1);
}

void downArrow(uint8_t x, uint8_t y) {
  pad.lcd.drawBox(x+3,y,3,5);
  for (uint8_t i = 0; i < 5; ++i)
    pad.lcd.drawHLine(x+i,y+4+i,9-2*i);
}

void memoryScreen() {
  const bool showing = round.state == SHOW;
  const uint8_t y = showing ? 35 : 16;
  const uint8_t size = round.target.length;
  for (uint8_t i = 0; i < size; ++i) {
    const uint8_t x = 64 - 9*size + 18*i;
    if (showing || i < round.count)
      badge(x+1,y+1,showing ? round.target.data[i] : round.entry[i]);
    if (!showing) {
      pad.lcd.drawFrame(x,y,18,18);
      if (i == round.count) pad.lcd.drawBox(x+1,y+19,16,2);
    }
  }
  if (showing) {
    pad.text(18,20,F("ЗАПОМНИ"));
    number(85,19,lastReveal);
    pad.text(101,20,F("С"));
  } else {
    horizontalArrow(6,47,true);
    badge(24,43,round.selected);
    horizontalArrow(46,47,false);
    pad.lcd.drawVLine(64,40,22);
    pad.text(69,42,F("ОК"));
    pad.text(85,42,F("ВВОД"));
    downArrow(70,53);
    pad.text(85,54,F("СТЕРЕТЬ"));
  }
}

void resultScreen() {
  pad.lcd.drawBox(0,0,128,12);
  pad.lcd.setColorIndex(0);
  pad.text(4,3,round.passed == 5 ? F("ГОТОВО") : F("ВРЕМЯ ВЫШЛО"));
  pad.text(87,3,round.training ? F("ТРЕН.") : F("ТУРНИР"));
  pad.lcd.setColorIndex(1);
  pad.text(3,16,F("ЭТАПЫ"));
  number(43,15,round.passed);
  pad.lcd.drawStr(49,15,F("/5"));
  pad.text(69,16,F("ОШИБКИ"));
  number(110,15,round.errors);
  char timeText[13];
  RoundUI::formatTime(round.leftMs,timeText);
  pad.text(3,28,F("ОСТАЛОСЬ"));
  pad.lcd.drawStr(69,27,timeText);
  pad.text(3,39,F("БАЛЛЫ"),2);
  bigNumber(82,36,round.score());
  if (round.game == MEMORY) {
    horizontalArrow(11,55,true);
    pad.text(27,56,F("+"));
    downArrow(36,55);
    pad.text(51,56,F("3 С  В МЕНЮ"));
  } else pad.text(8,56,F("A + D  3 С  В МЕНЮ"));
}

void draw() {
  if (round.state == WELCOME) return welcomeScreen();
  if (round.state == FINISHED) return resultScreen();
  top();
  if (round.state == ERROR_NOTICE) {
    pad.text(29,22,F("ОШИБКА"),2);
    pad.text(30,46,F("ШТРАФ"));
    pad.lcd.drawStr(66,45,F("-"));
    number(73,45,round.penalty()/1000);
    pad.text(93,46,F("С"));
  } else if (round.game == MEMORY) memoryScreen();
  else codeScreen();
}

void welcome(Game game, bool training) {
  round = Session{};
  round.game = game;
  round.training = training;
  armed = resetting = false;
  pad.render(draw);
  pad.begin();
}

Button readButton(uint8_t key) {
  if (key == LEFT_KEY) return A;
  if (key == RIGHT_KEY) return B;
  if (key == UP_KEY) return C;
  return D;
}

// true означает возврат к выбору игры после фиксации результата.
bool tick(uint32_t now, uint8_t keys) {
  if (round.state == FINISHED) {
    if (!pad.held()) armed = true;
    if (!armed || pad.held() != (LEFT_KEY | DOWN_KEY)) resetting = false;
    else if (!resetting) { resetting = true; resetAt = now; }
    else if (now - resetAt >= RESET_MS) return true;
    return false;
  }
  const State before = round.state;
  bool dirty = false;
  if (before == WELCOME) {
    if (!keys) return false;
    if (round.training) randomSeed(micros() ^ analogRead(A0) ^ 0x2027UL);
    round.start(now);
  } else if (round.updateTime(now)) {
    const uint32_t age = now - round.stateAt;
    if (before == SHOW && age >= SHOW_MS[round.passed]) round.state = ENTERING;
    else if (before == ERROR_NOTICE && age >= ERROR_MS) round.next(now);
    else if (before == ENTERING && keys && !(keys & (keys-1))) {
      // Одновременные нажатия не образуют комбинацию с придуманным порядком.
      round.enter(readButton(keys),now);
      dirty = true;
    }
  }
  const uint16_t seconds = (round.leftMs + 999UL) / 1000UL;
  const bool changed = before != round.state;
  uint8_t reveal = 0;
  if (round.state == SHOW)
    reveal = (SHOW_MS[round.passed] - (now - round.stateAt) + 999UL) / 1000UL;
  if (dirty || changed || seconds != lastSecond || reveal != lastReveal) {
    lastSecond = seconds;
    lastReveal = reveal;
    // Убираем нажатия показа до начала рисования пустых ячеек. Новые фронты,
    // пойманные во время вывода страницы, сохраняются до следующего опроса.
    if (changed && round.state == ENTERING) pad.begin();
    pad.render(draw);
    // Время показа отсчитывается от готового кадра. Общий таймер непрерывен.
    if (changed && round.state == SHOW) round.stateAt = millis();
    if (changed && round.state == FINISHED) pad.begin();
  }
  return false;
}
} // namespace NewYear
