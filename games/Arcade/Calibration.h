#pragma once
#include <UnoPad.h>
#include <avr/eeprom.h>

extern UnoPad pad;

namespace Calibration {
// Последние 4 байта EEPROM. На каждую из четырёх позиций хватает двух битов.
// Номера из IDE входят в запись, чтобы смена разводки в скетче вступала в силу.
struct Record {
  uint8_t version, defaults, layout, check;
};
Record* const storage = reinterpret_cast<Record*>(E2END + 1 - sizeof(Record));
const uint8_t VERSION = 0xA1;

uint8_t pack(const PadLayout& layout) {
  return pinIndex(layout.left) | (pinIndex(layout.right) << 2) |
         (pinIndex(layout.up) << 4) | (pinIndex(layout.down) << 6);
}

uint8_t unpackKey(uint8_t value) {
  return 1U << (value & 3);
}

void load() {
  Record saved;
  eeprom_read_block(&saved, storage, sizeof(saved));
  if (saved.version != VERSION || saved.defaults != pack(defaultLayout) ||
      saved.check != uint8_t(~saved.layout)) return;
  const uint8_t value = saved.layout;
  const PadLayout layout = {unpackKey(value), unpackKey(value >> 2),
                            unpackKey(value >> 4), unpackKey(value >> 6)};
  if ((layout.left | layout.right | layout.up | layout.down) == 15)
    pad.buttons = layout;
}

bool save(const PadLayout& layout) {
  const uint8_t value = pack(layout);
  const Record data = {VERSION, pack(defaultLayout), value, uint8_t(~value)};
  eeprom_update_block(&data, storage, sizeof(data));
  Record check;
  eeprom_read_block(&check, storage, sizeof(check));
  if (memcmp(&data, &check, sizeof(data)) != 0) return false;
  pad.buttons = layout;
  return true;
}

enum Notice : uint8_t { RELEASE, READY, DUPLICATE, MULTIPLE, WRITE_FAILED, SAVED };
Notice notice;
uint8_t step, pressed, assigned[4];
uint32_t savedAt;
PadLayout proposal;

void draw() {
  if (notice == SAVED) {
    pad.text(10, 14, F("СОХРАНЕНО"), 2);
    pad.layoutLabels(39, proposal);
    return;
  }
  if (step == 4) {
    pad.text(4, 2, notice == WRITE_FAILED ? F("ОШИБКА ЗАПИСИ") : F("ПРОВЕРЬТЕ КНОПКИ"));
    pad.lcd.drawHLine(0, 12, 128);
    pad.layoutLabels(16, proposal);
    pad.lcd.drawRBox(0, 27, 128, 13, 2);
    pad.lcd.setColorIndex(0);
    pad.buttonIcon(5, 29, proposal.ok(), proposal);
    pad.keyLabel(22, 30, proposal.ok(), F("СОХРАНИТЬ"));
    pad.lcd.setColorIndex(1);
    pad.buttonIcon(5, 41, proposal.down, proposal);
    pad.keyLabel(22, 42, proposal.down, F("ЗАНОВО"));
    pad.buttonIcon(5, 53, proposal.left, proposal);
    pad.keyLabel(22, 54, proposal.left, F("ОТМЕНА"));
    return;
  }
  pad.text(3, 2, F("НАСТРОЙКА КНОПОК"));
  const char count[] = {char('1' + step), '/', '4', 0};
  pad.lcd.drawStr(107, 1, count);
  pad.lcd.drawHLine(0, 12, 128);
  if (notice == RELEASE) {
    pad.text(13, 27, F("ОТПУСТИТЕ КНОПКИ"));
    return;
  }

  // Схема корпуса со стороны игрока. Закрашена следующая кнопка.
  pad.lcd.drawRFrame(7, 15, 114, 25, 4);
  pad.lcd.drawFrame(43, 18, 57, 20);
  for (uint8_t i = 0; i < 4; ++i) {
    const uint8_t x = i == 0 ? 17 : (i == 1 ? 32 : 110);
    const uint8_t y = i < 2 ? 27 : (i == 2 ? 22 : 33);
    if (i == step) pad.lcd.drawDisc(x, y, 4);
    else pad.lcd.drawCircle(x, y, 4);
  }
  switch (step) {
    case 0:
      pad.buttonIcon(49, 23, pad.buttons.left, pad.buttons);
      pad.text(65, 24, F("ВЛЕВО"));
      pad.text(25, 43, F("КРАЙНЯЯ СЛЕВА"));
      break;
    case 1:
      pad.buttonIcon(46, 23, pad.buttons.right, pad.buttons);
      pad.text(62, 24, F("ВПРАВО"));
      pad.text(22, 43, F("СЛЕВА У ЭКРАНА"));
      break;
    case 2:
      pad.text(60, 21, F("ОК"), 2);
      pad.text(25, 43, F("СПРАВА СВЕРХУ"));
      break;
    case 3:
      pad.buttonIcon(52, 23, pad.buttons.down, pad.buttons);
      pad.text(68, 24, F("ВНИЗ"));
      pad.text(28, 43, F("СПРАВА СНИЗУ"));
      break;
  }
  if (notice == DUPLICATE) pad.text(7, 55, F("УЖЕ БЫЛА. ПОВТОРИТЕ"));
  else if (notice == MULTIPLE) pad.text(19, 55, F("ПО ОДНОЙ КНОПКЕ"));
  else pad.text(4, 55, F("2 КНОПКИ 1 С - ВЫХОД"));
}

void start() {
  step = pressed = 0;
  notice = RELEASE;
  pad.render(draw);
}

bool tick(uint8_t keys) {
  if (notice == SAVED) return millis() - savedAt >= 900;
  if (notice == RELEASE) {
    if (!pad.held()) {
      notice = READY;
      pad.render(draw);
    }
    return false;
  }
  // Разбираем нажатие после отпускания. Удержание не переходит на следующий шаг.
  pressed |= keys;
  // Отмена доступна и до проверки, даже если исходная раскладка неизвестна.
  if (__builtin_popcount(pad.held()) >= 2 && millis() - pad.lastPressTime() >= 1000)
    return true;
  if (!pressed || pad.held()) return false;
  const uint8_t key = pressed;
  pressed = 0;
  if (step == 4) {
    if (key == proposal.left) return true;
    if (key == proposal.down) {
      step = 0;
      notice = READY;
    } else if (key == proposal.up) {
      notice = save(proposal) ? SAVED : WRITE_FAILED;
      savedAt = millis();
    } else return false;
  } else {
    notice = (key & (key - 1)) ? MULTIPLE : READY;
    for (uint8_t i = 0; i < step; ++i)
      if (assigned[i] == key) notice = DUPLICATE;
    if (notice == READY) {
      assigned[step++] = key;
      if (step == 4)
        proposal = {assigned[0], assigned[1], assigned[2], assigned[3]};
    }
  }
  pad.render(draw);
  return false;
}
} // namespace Calibration
