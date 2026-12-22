#include <UnoPad.h>

UnoPad pad;
uint8_t held = 0;
uint16_t presses[4] = {};

// Шаблон для новой игры. Замените счётчики своим состоянием и правилами.
bool updateGame(uint32_t now, uint8_t keys) {
  const bool changed = held != pad.held();
  held = pad.held();
  for (uint8_t i = 0; i < 4; ++i)
    if (keys & (1 << i)) ++presses[i];
  return changed;
}

void drawGame() {
  pad.text(29, 2, F("КНОПКИ"), 2);
  for (uint8_t i = 0; i < 4; ++i) {
    const uint8_t x = i * 32;
    if (held & (1 << i)) {
      pad.lcd.drawBox(x + 1, 24, 30, 20);
      pad.lcd.setColorIndex(0);
    } else pad.lcd.drawFrame(x + 1, 24, 30, 20);
    pad.buttonLabel(x + 3, 30, 1 << i, pad.buttons);
    pad.lcd.setColorIndex(1);
    char number[6];
    utoa(presses[i], number, 10);
    pad.lcd.drawStr(x + 16 - 3 * strlen(number), 51, number);
  }
}

void setup() {
  pad.begin();
  held = pad.held();
  pad.render(drawGame);
}

void loop() {
  const uint32_t now = millis();
  if (updateGame(now, pad.poll(now))) pad.render(drawGame);
}
