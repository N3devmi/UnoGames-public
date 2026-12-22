// КОНСОЛЬ ARCADE    Arduino Uno R3    ST7920 128x64
//
// 1. Подключите консоль. Выберите Arduino Uno и её порт. Нажмите «Загрузить».
// 2. Откройте «Настройки» → «Настройка кнопок». Если номера неизвестны,
//    включите консоль с любыми двумя зажатыми кнопками. Отпустите по подсказке.
// 3. Нажмите по очереди ←, →, ОК, ↓. Для сохранения нажмите ОК ещё раз.
//
// Номера кнопок по умолчанию можно менять во вкладке ControllerPins.h.
// Таймеры квиза находятся во вкладке NewYearConfig.h.
// Переносите папку Arcade целиком, вместе с src.

#include "src/UnoPad.h"
#include "src/PairsGame.h"
#include "src/NewYear.h"
#include "src/Runner.h"
#include "src/ButtonTest.h"
#include "src/Calibration.h"

UnoPad pad;
enum MenuItem : uint8_t { MEMORY, DECODER, PAIRS, DINO, SETTINGS, ITEM_COUNT };
enum Mode : uint8_t { SELECT_GAME, SUBMENU, RUNNING, RESULT, CONFIGURE };
enum Setting : uint8_t { TEST_BUTTONS, MAP_BUTTONS, DARK_THEME, SETTINGS_BACK };
// Байт перед записью кнопок. Чистая EEPROM и неизвестные значения дают светлую тему.
uint8_t* const themeAddress = reinterpret_cast<uint8_t*>(E2END - sizeof(Calibration::Record));
const uint8_t DARK_MARKER = 0xD4;
MenuItem selected = MEMORY;
uint8_t option;
Mode mode = SELECT_GAME;
const uint16_t RESULT_MS = 6000;
const uint16_t EXIT_HOLD_MS = 1000;
uint32_t resultAt, holdAt;
bool holding = false;
const uint8_t SNOW_FRAME_MS = 100;
uint32_t snowAt;
uint8_t snowFrame;

const uint8_t flake[8] PROGMEM = {24,90,60,255,255,60,90,24};

void drawWinterBorder() {
  static const uint8_t tree[9] PROGMEM = {0x10,0x38,0x10,0x38,0x7c,0x38,0x7c,0xfe,0x10};
  static const uint8_t sapling[6] PROGMEM = {0x20,0x70,0x20,0x70,0xf8,0x20};
  static const uint8_t gift[9] PROGMEM = {0x66,0x99,0x5a,0xff,0xe7,0x00,0x66,0x66,0x66};
  static const uint8_t star[20] PROGMEM = {
    0x01,0x80,0x01,0x80,0x03,0xc0,0x3f,0xfc,0x1f,0xf8,
    0x0f,0xf0,0x07,0xe0,0x0f,0xf0,0x0c,0x30,0x18,0x18
  };
  for (uint8_t side=0; side<2; ++side) {
    const uint8_t x = side ? 104 : 1;
    pad.lcd.drawBitmapP(x,1,1,9,tree);
    pad.lcd.drawBitmapP(x+9,4,1,6,sapling);
    pad.lcd.drawBitmapP(x+16,1,1,9,tree);
    pad.lcd.drawBitmapP(side ? 91 : 29,1,1,8,flake);
    pad.lcd.drawBitmapP(side ? 78 : 42,1,1,9,gift);
    const uint8_t spark = side ? 73 : 54;
    pad.lcd.drawHLine(spark-1,5,3);
    pad.lcd.drawVLine(spark,4,3);
  }
  pad.lcd.drawBitmapP(56,0,2,10,star);
}

void drawSnow() {
  // Координаты в полях по бокам от надписей. Первые шесть снежинок крупнее.
  static const uint8_t flakes[][2] PROGMEM = {
    {3,31}, {87,3}, {96,33}, {105,14}, {114,43}, {123,23},
    {2,6}, {3,40}, {91,19}, {100,1}, {109,27}, {118,9}, {125,36},
    {90,41}, {99,24}, {110,6}, {119,32}, {124,1}
  };
  const uint8_t highlightY = 13 + 10 * selected;
  for (uint8_t i = 0; i < sizeof(flakes)/sizeof(flakes[0]); ++i) {
    const uint8_t phase = pgm_read_byte(&flakes[i][1]);
    const bool large = i < 6;
    const uint8_t fall = large ? snowFrame : (snowFrame + i%2) / 2;
    const uint8_t y = 13 + (phase + fall) % 50;
    // Оставляем просвет у выделенной строки и разделителя.
    const uint8_t margin = large ? 2 : 1;
    if (y < 12 + margin || (y >= highlightY - margin && y < highlightY + 10 + margin)) continue;
    const uint8_t wave = (snowFrame + phase + 3*i) % 20;
    const int8_t drift = wave < 5 ? -1 : (wave >= 10 && wave < 15 ? 1 : 0);
    const uint8_t x = pgm_read_byte(&flakes[i][0]) + drift;
    if (large) {
      pad.lcd.drawHLine(x-1,y,3);
      pad.lcd.drawVLine(x,y-1,3);
    } else pad.lcd.drawPixel(x,y);
  }
}

// В анимированном меню выводим столбцы того же шрифта 5×7 прямо в буфер.
// Инверсия битов работает и на пустом фоне, и на закрашенной строке.
void drawMenuLabel(const u8g_pb_t& page, uint8_t y, const __FlashStringHelper* text) {
  const auto* p = reinterpret_cast<const uint8_t*>(text);
  for (uint8_t x = 22; x <= 123; x += 6) {
    const uint8_t code = pgm_read_byte(p++);
    if (!code) break;
    if (code != 0xd0) continue; // пробел
    const uint8_t next = pgm_read_byte(p++);
    const uint8_t index = next == 0x81 ? 32 : next - 0x90;
    if (index >= 33) continue;
    for (uint8_t col = 0; col < 5; ++col) {
      uint8_t bits = pgm_read_byte(&letters[index][col]);
      const uint8_t mask = 0x80 >> ((x+col) & 7);
      for (uint8_t row = 0; bits; ++row, bits >>= 1) {
        const uint8_t line = y + row - page.p.page_y0;
        if ((bits & 1) && line < page.p.page_height)
          static_cast<uint8_t*>(page.buf)[16*line + (x+col)/8] ^= mask;
      }
    }
  }
}

void drawMenu() {
  // ST7920 выводит кадр двумя страницами. Не рисуем невидимые на странице строки.
  const auto& page = *static_cast<const u8g_pb_t*>(pad.lcd.getU8g()->dev->dev_mem);
  if (page.p.page_y0 == 0) {
    drawWinterBorder();
    pad.lcd.drawHLine(0, 11, 128);
  }
  drawSnow();
  for (uint8_t i = 0; i < ITEM_COUNT; ++i) {
    const uint8_t y = 13 + 10 * i;
    if (y > page.p.page_y1 || y + 9 < page.p.page_y0) continue;
    if (i == selected) {
      pad.lcd.drawRBox(0, y, 128, 10, 2);
      pad.lcd.setColorIndex(0);
    }
    if (i == PAIRS) {
      pad.lcd.drawBitmapP(7, y + 1, 1, 8, PairsGame::icons[0]);
      drawMenuLabel(page, y + 2, F("НАЙДИ ПАРЫ"));
    } else if (i == DINO) {
      pad.lcd.drawBitmapP(7, y + 1, 1, 8, Runner::icon);
      drawMenuLabel(page, y + 2, F("ДИНОЗАВР"));
    } else if (i == SETTINGS) {
      static const uint8_t gear[8] PROGMEM = {0x18,0x5a,0x7e,0xe7,0xe7,0x7e,0x5a,0x18};
      pad.lcd.drawBitmapP(7, y + 1, 1, 8, gear);
      drawMenuLabel(page, y + 2, F("НАСТРОЙКИ"));
    } else {
      static const uint8_t lock[8] PROGMEM = {60,66,66,255,231,231,255,126};
      pad.lcd.drawBitmapP(7, y + 1, 1, 8, i == DECODER ? lock : flake);
      drawMenuLabel(page, y + 2, i == DECODER ? F("ДЕШИФРАТОР") : F("ПАМЯТЬ"));
    }
    if (i == selected) pad.lcd.drawTriangle(116,y+2,116,y+8,120,y+5);
    pad.lcd.setColorIndex(1);
  }
}

uint8_t backOption() {
  return selected == SETTINGS ? SETTINGS_BACK : 2;
}

void drawThemeSwitch(uint8_t y) {
  if (pad.darkTheme) {
    pad.lcd.drawRBox(100,y,21,9,3);
    pad.lcd.setColorIndex(option == DARK_THEME ? 1 : 0);
    pad.lcd.drawDisc(116,y+4,2);
  } else {
    pad.lcd.drawRFrame(100,y,21,9,3);
    pad.lcd.drawDisc(104,y+4,2);
  }
}

void drawSubmenu() {
  const bool settings = selected == SETTINGS;
  pad.text(3, 3, settings ? F("НАСТРОЙКИ") : (selected == DECODER ? F("ДЕШИФРАТОР") : F("ПАМЯТЬ")));
  pad.text(78, 3, F("ОК ВЫБОР"));
  pad.lcd.drawHLine(0, 12, 128);
  const uint8_t height = settings ? 12 : 16;
  for (uint8_t i = 0; i <= backOption(); ++i) {
    const uint8_t y = (settings ? 14 : 16) + i * height;
    const uint8_t textY = y + (settings ? 3 : 4);
    if (i == option) {
      pad.lcd.drawRBox(0,y,128,settings ? 12 : 15,2);
      pad.lcd.setColorIndex(0);
    }
    if (i == backOption()) pad.text(12,textY,F("НАЗАД"));
    else if (!settings) pad.text(12,textY,i == 0 ? F("ТУРНИР") : F("ТРЕНИРОВКА"));
    else if (i == DARK_THEME) pad.text(12,textY,F("ТЁМНАЯ ТЕМА"));
    else pad.text(12,textY,i == TEST_BUTTONS ? F("ТЕСТ КНОПОК") : F("НАСТРОЙКА КНОПОК"));
    if (settings && i == DARK_THEME) drawThemeSwitch(y+2);
    else if (i == option) pad.lcd.drawTriangle(116,textY,116,textY+6,120,textY+3);
    pad.lcd.setColorIndex(1);
  }
}

void showMenu() {
  mode = SELECT_GAME;
  holding = false;
  pad.begin(); // Сбрасываем старое нажатие, сохраняя новые во время отрисовки.
  pad.render(drawMenu);
  snowAt = millis();
}

void showSubmenu() {
  mode = SUBMENU;
  holding = false;
  pad.begin();
  pad.render(drawSubmenu);
}

void returnToMenu() {
  if (selected == SETTINGS) showSubmenu();
  else showMenu();
}

void startTest() {
  mode = RUNNING;
  holding = false;
  ButtonTest::start();
  pad.begin();
}

void openItem() {
  if (selected == PAIRS || selected == DINO) {
    mode = RUNNING;
    holding = false;
    if (selected == PAIRS) PairsGame::start(true);
    else Runner::start();
    pad.begin();
  } else {
    option = 0;
    showSubmenu();
  }
}

void setup() {
  pad.begin();
  Calibration::load();
  pad.darkTheme = eeprom_read_byte(themeAddress) == DARK_MARKER;
  if (__builtin_popcount(pad.held()) == 2) {
    mode = CONFIGURE;
    Calibration::start();
    return;
  }
#if PAD_TEST_ON_BOOT
  selected = SETTINGS;
  option = 0;
  startTest();
#else
  showMenu();
#endif
}

void drawRunnerResult() {
  Runner::drawResult(true);
}

void loop() {
  const uint32_t now = millis();
  const uint8_t keys = pad.poll(now);

  if (mode == CONFIGURE) {
    if (Calibration::tick(keys)) returnToMenu();
    return;
  }

  if (mode == SUBMENU) {
    const uint8_t last = backOption();
    if (keys & pad.buttons.ok()) {
      if (option == last) showMenu();
      else if (selected == SETTINGS) {
        if (option == TEST_BUTTONS) startTest();
        else if (option == MAP_BUTTONS) {
          mode = CONFIGURE;
          Calibration::start();
        } else if (option == DARK_THEME) {
          pad.darkTheme = !pad.darkTheme;
          eeprom_update_byte(themeAddress, pad.darkTheme ? DARK_MARKER : 0xff);
          pad.render(drawSubmenu);
        }
      } else {
        mode = RUNNING;
        NewYear::welcome(selected == DECODER ? NewYear::DECODER : NewYear::MEMORY, option == 1);
      }
      return;
    }
    if (keys & pad.buttons.left) option = option ? option - 1 : last;
    else if (keys & (pad.buttons.right | pad.buttons.down)) option = option == last ? 0 : option + 1;
    else return;
    pad.render(drawSubmenu);
    return;
  }
  if (mode == SELECT_GAME) {
    if (keys & pad.buttons.ok()) {
      openItem();
      return;
    }
    // Обе страницы дисплея получают одну фазу. Клавиши опрашиваются и между кадрами.
    if (keys & pad.buttons.left) selected = MenuItem((selected + ITEM_COUNT - 1) % ITEM_COUNT);
    else if (keys & (pad.buttons.right | pad.buttons.down)) selected = MenuItem((selected + 1) % ITEM_COUNT);
    else if (now - snowAt < SNOW_FRAME_MS || pad.debouncing()) return;
    if (now - snowAt >= SNOW_FRAME_MS) snowFrame = (snowFrame + 1) % 100;
    snowAt = now;
    pad.render(drawMenu);
    return;
  }
  if (mode == RESULT) {
    const bool resultExpired = selected != PAIRS && now - resultAt >= RESULT_MS;
    if ((keys & pad.buttons.ok()) || resultExpired) returnToMenu();
    return;
  }

  // В квизе выход только по ← + ↓ на экране итога.
  if (selected == DECODER || selected == MEMORY) {
    if (NewYear::tick(now, keys)) showMenu();
    return;
  }

  // В «Парах», «Динозавре» и тесте кнопок можно выйти досрочно.
  const uint8_t exitKeys = pad.buttons.left | pad.buttons.right;
  if ((pad.held() & exitKeys) == exitKeys) {
    if (!holding) {
      holding = true;
      holdAt = now;
    }
    if (now - holdAt >= EXIT_HOLD_MS) returnToMenu();
    return;
  }
  holding = false;

  if (selected == PAIRS) {
    PairsGame::tick(now, keys);
    if (PairsGame::phase != PairsGame::WON) return;
  } else if (selected == DINO) {
    if (!Runner::tick(now, keys)) return;
    pad.render(drawRunnerResult);
  } else {
    if (!ButtonTest::tick(keys)) return;
    pad.render(ButtonTest::drawResult);
  }
  mode = RESULT;
  resultAt = millis();
  pad.begin(); // Для выхода по ОК нужно новое нажатие после результата.
}
