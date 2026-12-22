// КОНСОЛЬ ARCADE    Arduino Uno R3    ST7920 128x64
//
// 1. Во вкладке ControllerPins.h укажите четыре номера кнопок.
// 2. Сохраните изменения. Выберите Arduino Uno и порт подключённой консоли.
// 3. Нажмите стрелку «Загрузить» и проверьте управление в «Тесте кнопок».
//
// Таймеры квиза находятся во вкладке NewYearConfig.h.
// Переносите папку Arcade целиком, вместе с src.

#include "src/UnoPad.h"
#include "src/PairsGame.h"
#include "src/NewYear.h"
#include "src/Runner.h"
#include "src/ButtonTest.h"

UnoPad pad;
enum Game : uint8_t { PAIRS, DINO, BUTTON_TEST, DECODER, MEMORY, GAME_COUNT };
enum Mode : uint8_t { SELECT_GAME, SELECT_RULES, RUNNING, RESULT };
Game selected = PAIRS;
uint8_t rules;
Mode mode = SELECT_GAME;
const uint16_t RESULT_MS = 6000;
const uint16_t EXIT_HOLD_MS = 1000;
uint32_t resultAt, holdAt;
bool holding = false;

void drawMenu() {
  pad.text(2, 2, F(PAD_LABEL(PAD_LEFT)));
  pad.lcd.drawTriangle(15, 5, 19, 2, 19, 8);
  pad.text(26, 2, F(PAD_LABEL(PAD_RIGHT)));
  pad.lcd.drawTriangle(43, 5, 39, 2, 39, 8);
  pad.text(50, 2, F(PAD_LABEL(PAD_DOWN)));
  pad.lcd.drawTriangle(63, 3, 69, 3, 66, 8);
  pad.text(78, 2, F(PAD_LABEL(PAD_OK) " СТАРТ"));
  pad.lcd.drawHLine(0, 11, 128);
  for (uint8_t i = 0; i < GAME_COUNT; ++i) {
    const uint8_t y = 13 + 10 * i;
    if (i == selected) {
      pad.lcd.drawRBox(0, y, 128, 10, 2);
      pad.lcd.setColorIndex(0);
    }
    if (i == PAIRS) {
      pad.lcd.drawBitmapP(7, y + 1, 1, 8, PairsGame::icons[0]);
      pad.text(22, y + 2, F("НАЙДИ ПАРЫ"));
    } else if (i == DINO) {
      pad.lcd.drawBitmapP(7, y + 1, 1, 8, Runner::sprites[0]);
      pad.text(22, y + 2, F("ДИНОЗАВР"));
    } else if (i == BUTTON_TEST) {
      for (uint8_t k = 0; k < 4; ++k)
        pad.lcd.drawBox(7 + (k % 2) * 5, y + 1 + (k / 2) * 5, 3, 3);
      pad.text(22, y + 2, F("ТЕСТ КНОПОК"));
    } else {
      static const uint8_t lock[8] PROGMEM = {60,66,66,255,231,231,255,126};
      static const uint8_t flake[8] PROGMEM = {24,90,60,255,255,60,90,24};
      pad.lcd.drawBitmapP(7, y + 1, 1, 8, i == DECODER ? lock : flake);
      pad.text(22, y + 2, i == DECODER ? F("ДЕШИФРАТОР") : F("ПАМЯТЬ"));
    }
    if (i == selected) pad.lcd.drawTriangle(116,y+2,116,y+8,120,y+5);
    pad.lcd.setColorIndex(1);
  }
}

void drawRules() {
  pad.text(3, 3, selected == DECODER ? F("ДЕШИФРАТОР") : F("ПАМЯТЬ"));
  pad.text(84, 3, F(PAD_LABEL(PAD_OK) " ВХОД"));
  pad.lcd.drawHLine(0, 12, 128);
  for (uint8_t i = 0; i < 3; ++i) {
    const uint8_t y = 16 + i * 16;
    if (i == rules) {
      pad.lcd.drawRBox(0,y,128,15,2);
      pad.lcd.setColorIndex(0);
    }
    pad.text(12,y+4,i == 0 ? F("ТУРНИР") : (i == 1 ? F("ТРЕНИРОВКА") : F("НАЗАД")));
    if (i == rules) pad.lcd.drawTriangle(116,y+4,116,y+10,120,y+7);
    pad.lcd.setColorIndex(1);
  }
}

void showMenu() {
  mode = SELECT_GAME;
  holding = false;
  pad.render(drawMenu);
  pad.begin(); // Не переносим нажатие с итогового экрана в выбор игры.
}

void startGame() {
  mode = RUNNING;
  holding = false;
  if (selected == PAIRS) PairsGame::start(true);
  else if (selected == DINO) Runner::start();
  else if (selected == BUTTON_TEST) ButtonTest::start();
  else {
    mode = SELECT_RULES;
    rules = 0;
    pad.render(drawRules);
  }
  pad.begin();
}

void setup() {
  pad.begin();
#if PAD_TEST_ON_BOOT
  selected = BUTTON_TEST;
  startGame();
#else
  showMenu();
#endif
}

void loop() {
  const uint32_t now = millis();
  const uint8_t keys = pad.poll(now);

  if (mode == SELECT_RULES) {
    if (keys & OK_KEY) {
      if (rules == 2) showMenu();
      else {
        mode = RUNNING;
        NewYear::welcome(selected == DECODER ? NewYear::DECODER : NewYear::MEMORY, rules == 1);
      }
      return;
    }
    if (keys & LEFT_KEY) rules = (rules + 2) % 3;
    else if (keys & (RIGHT_KEY | DOWN_KEY)) rules = (rules + 1) % 3;
    else return;
    pad.render(drawRules);
    return;
  }
  if (mode == SELECT_GAME) {
    if (keys & OK_KEY) {
      startGame();
      return;
    }
    if (keys & LEFT_KEY) selected = Game((selected + GAME_COUNT - 1) % GAME_COUNT);
    else if (keys & (RIGHT_KEY | DOWN_KEY)) selected = Game((selected + 1) % GAME_COUNT);
    else return;
    pad.render(drawMenu);
    return;
  }
  if (mode == RESULT) {
    const bool resultExpired = selected != PAIRS && now - resultAt >= RESULT_MS;
    if ((keys & OK_KEY) || resultExpired) showMenu();
    return;
  }

  // В квизе нельзя прервать команду. Выход только по A + D на экране итога.
  if (selected == DECODER || selected == MEMORY) {
    if (NewYear::tick(now, keys)) showMenu();
    return;
  }

  // В трёх прежних режимах удержание двух противоположных кнопок прерывает раунд.
  const uint8_t exitKeys = LEFT_KEY | RIGHT_KEY;
  if ((pad.held() & exitKeys) == exitKeys) {
    if (!holding) {
      holding = true;
      holdAt = now;
    }
    if (now - holdAt >= EXIT_HOLD_MS) showMenu();
    return;
  }
  holding = false;

  if (selected == PAIRS) {
    PairsGame::tick(now, keys);
    if (PairsGame::phase != PairsGame::WON) return;
  } else if (selected == DINO) {
    if (!Runner::tick(now, keys)) return;
    pad.render(Runner::drawResult);
  } else {
    if (!ButtonTest::tick(keys)) return;
    pad.render(ButtonTest::drawResult);
  }
  mode = RESULT;
  resultAt = millis();
  pad.begin(); // Для выхода по ОК нужно новое нажатие после результата.
}
