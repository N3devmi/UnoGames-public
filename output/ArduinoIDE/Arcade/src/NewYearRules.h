#pragma once
#include "../NewYearConfig.h"

namespace NewYear {
enum Game : uint8_t { DECODER, MEMORY };
enum Button : uint8_t { BTN_LEFT, BTN_RIGHT, BTN_OK, BTN_DOWN };
enum Icon : uint8_t { STAR, CHERRY, CIRCLE, TRIANGLE, DIAMOND, SNOW, TREE, GIFT };
enum State : uint8_t { WELCOME, SHOW, ENTERING, ERROR_NOTICE, FINISHED };

struct Cipher {
  uint16_t number;
  uint8_t symbol;  // 0..3 — звезда, круг, треугольник, ромб
  uint8_t word;    // 0..3 — обычное слово, 0..1 — служебное для протокола полуночи
};

const Cipher tournament[5] PROGMEM = {
  {0,0,0}, {7,0,0}, {7,0,0}, {4,3,1}, {2027,0,0}
};

struct Answer {
  uint8_t data[9]; // максимум 4 нажатия по коэффициенту + 5 по числу
  uint8_t length;
  void add(uint8_t button, uint8_t count) {
    while (count--) data[length++] = button;
  }
};

// Приложение А. Номер задания и правила не передаются в интерфейс игрока.
void decode(uint8_t stage, const Cipher& code, Answer& out) {
  out.length = 0;
  const uint16_t n = code.number;
  if (stage == 0) { // 02
    out.add(code.symbol, 1);
  } else if (stage == 4) { // 01, 05, 03
    uint8_t sum = 0;
    for (uint16_t v = n; v; v /= 10) sum += v % 10;
    out.add((sum & 1) ? BTN_DOWN : BTN_OK, code.symbol == 0 ? 4 : 3);
    out.add(code.word == 0 ? BTN_LEFT : BTN_OK, 2);
    const bool high = n % 10 > 5;
    out.add(high ? BTN_RIGHT : BTN_DOWN, high ? 2 : 1);
  } else if (stage == 3) { // 07, 06
    const bool even = (n & 1) == 0;
    out.add((code.word + even) % 4, code.symbol == 3 ? 3 : 2);
    out.add(even ? BTN_DOWN : BTN_RIGHT, 2);
    out.add(BTN_LEFT, 1);
  } else {
    if (stage == 2) out.add(code.word, (code.symbol + 1) % 4 + 1); // 07, 02
    if (n <= 3) out.add(BTN_LEFT, n); // 04
    else if (n <= 6) out.add(BTN_OK, n - 3);
    else if (n <= 9) out.add(BTN_RIGHT, n - 4);
    else out.add(BTN_DOWN, n - 8);
  }
}

// Каждая строка начинается примером из ТЗ. Остальные 15 наборов предназначены
// для повторов этого же задания. Счётчик повторов у каждого задания свой.
const uint8_t sequences[5][16][7] PROGMEM = {
  { // 3 символов
    {0,1,2}, {4,7,0}, {6,5,1}, {0,3,2},
    {4,1,0}, {2,3,4}, {5,0,3}, {6,5,3},
    {5,4,6}, {4,5,7}, {5,2,0}, {7,4,1},
    {4,1,5}, {1,4,0}, {4,7,6}, {7,3,2},
  },
  { // 4 символов
    {4,0,5,2}, {0,5,6,1}, {6,7,1,4}, {3,2,7,6},
    {7,4,6,0}, {6,0,2,7}, {4,2,0,6}, {6,7,2,1},
    {7,0,4,6}, {2,4,0,3}, {3,4,1,5}, {4,6,0,7},
    {1,3,0,6}, {2,6,5,3}, {4,6,5,2}, {6,2,7,0},
  },
  { // 5 символов
    {6,1,3,7,0}, {1,2,0,3,6}, {6,1,5,0,3}, {4,0,2,7,5},
    {7,4,6,1,3}, {4,2,6,3,7}, {1,7,4,3,2}, {3,6,5,4,1},
    {7,2,6,5,1}, {1,4,5,7,3}, {7,2,6,4,5}, {1,5,6,3,2},
    {4,7,5,3,0}, {1,0,5,2,6}, {3,5,2,6,1}, {0,3,1,5,6},
  },
  { // 6 символов
    {2,5,1,4,0,7}, {1,7,4,3,1,5}, {4,5,1,7,3,2}, {1,0,7,2,1,5},
    {3,6,7,2,4,5}, {2,5,4,6,2,1}, {4,5,6,1,0,2}, {1,0,4,7,1,5},
    {0,4,7,1,2,6}, {7,3,0,6,7,4}, {1,3,5,7,0,2}, {3,5,0,7,3,4},
    {0,5,2,6,1,7}, {5,7,4,2,5,1}, {1,6,3,5,4,0}, {2,6,7,5,2,1},
  },
  { // 7 символов
    {7,3,0,6,2,1,5}, {5,3,2,1,0,5,7}, {3,1,6,4,5,2,0}, {5,7,0,6,1,5,3},
    {0,7,2,4,1,5,6}, {7,5,1,0,2,7,3}, {0,7,3,2,5,4,6}, {6,3,2,4,5,6,0},
    {7,2,5,0,6,4,1}, {6,7,1,4,2,6,5}, {7,3,6,2,1,0,4}, {2,1,5,4,7,2,3},
    {0,1,3,6,5,4,2}, {1,2,6,0,4,1,3}, {3,7,6,0,2,1,5}, {4,3,5,2,0,4,6},
  },
};

struct Session {
  Game game;
  State state;
  bool training;
  uint8_t passed, errors, retry, count, selected;
  Cipher cipher;
  Answer target;
  uint8_t entry[9];
  uint32_t startedAt, budget, stateAt, leftMs;

  uint32_t duration() const { return game == MEMORY ? MEMORY_MS : DECODER_MS; }
  uint32_t penalty() const { return game == MEMORY ? MEMORY_PENALTY_MS : DECODER_PENALTY_MS; }

  uint16_t score() const {
    return 100U * passed + (passed == 5 ? (100UL * leftMs / duration()) : 0);
  }

  void prepareCode() {
    memcpy_P(&cipher, &tournament[passed], sizeof(cipher));
    if (training) {
      cipher.symbol = random(4);
      if (passed == 1) cipher.number = random(1,13);
      if (passed == 2 || passed == 3) {
        cipher.number = random(1,10);
        cipher.word = random(4);
      }
      if (passed == 4) {
        cipher.number = random(1000,10000);
        cipher.word = random(2);
      }
    }
    decode(passed, cipher, target);
  }

  void prepareSequence() {
    target.length = passed + 3;
    if (!training) {
      memcpy_P(target.data, sequences[passed][retry % 16], target.length);
      return;
    }
    uint8_t pool[8] = {0,1,2,3,4,5,6,7};
    if (passed < 3) {
      for (uint8_t i = 0; i < target.length; ++i) {
        const uint8_t j = random(i,8);
        const uint8_t tmp = pool[i];
        pool[i] = pool[j];
        pool[j] = tmp;
      }
    } else {
      for (uint8_t i = 0; i < target.length; ++i) pool[i] = random(8);
    }
    if (retry && !memcmp(pool, target.data, target.length)) {
      // Сдвиг всех значков сохраняет условие уникальности и исключает повтор.
      for (uint8_t i = 0; i < target.length; ++i) pool[i] = (pool[i] + 1) % 8;
    }
    memcpy(target.data, pool, target.length);
  }

  void next(uint32_t now) {
    count = selected = 0;
    stateAt = now;
    if (game == MEMORY) {
      prepareSequence();
      state = SHOW;
    } else {
      if (!retry) prepareCode(); // при ошибке шифр остаётся прежним
      state = ENTERING;
    }
  }

  void start(uint32_t now) {
    passed = errors = retry = 0;
    startedAt = now;
    leftMs = budget = duration();
    next(now);
  }

  bool updateTime(uint32_t now) {
    const uint32_t elapsed = now - startedAt;
    leftMs = elapsed < budget ? budget - elapsed : 0;
    if (leftMs) return true;
    state = FINISHED;
    return false;
  }

  // Одно событие на фронт нажатия. Сравнение только после полного ввода.
  void enter(Button key, uint32_t now) {
    if (game == DECODER) entry[count++] = key;
    else if (key == BTN_LEFT) selected = (selected + 7) % 8;
    else if (key == BTN_RIGHT) selected = (selected + 1) % 8;
    else if (key == BTN_DOWN) { if (count) --count; }
    else entry[count++] = selected;
    if (count != target.length) return;
    const bool correct = !memcmp(entry, target.data, count);
    count = 0;
    if (correct) {
      retry = 0;
      if (++passed == 5) state = FINISHED;
      else next(now);
    } else {
      ++errors;
      ++retry;
      budget = budget > penalty() ? budget - penalty() : 0;
      if (!updateTime(now)) return;
      state = ERROR_NOTICE;
      stateAt = now;
    }
  }
};
} // namespace NewYear
