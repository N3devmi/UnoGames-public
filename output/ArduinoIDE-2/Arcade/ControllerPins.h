#pragma once

// КНОПКИ. Держите консоль экраном к себе.
// Укажите номера без буквы D. Каждую цифру 4, 5, 6, 7 используйте один раз.
#define PAD_LEFT  7  // A   Влево       Крайняя слева
#define PAD_RIGHT 6  // B   Вправо      Слева у экрана
#define PAD_UP    4  // C   Вверх / ОК  Справа сверху
#define PAD_DOWN  5  // D   Вниз        Справа снизу

// 0 — запуск меню. 1 — сразу открыть «Тест кнопок» для неизвестной разводки.
// После проверки поставьте 0, впишите номера выше и загрузите скетч ещё раз.
#define PAD_TEST_ON_BOOT 0

// Верхняя кнопка подтверждает выбор в меню и открывает карточки в «Найди пары».
#define PAD_OK PAD_UP

#if PAD_LEFT < 4 || PAD_LEFT > 7 || PAD_RIGHT < 4 || PAD_RIGHT > 7 || \
    PAD_UP < 4 || PAD_UP > 7 || PAD_DOWN < 4 || PAD_DOWN > 7
#error "ControllerPins.h: укажите номера от 4 до 7 без буквы D"
#elif ((1U << PAD_LEFT) | (1U << PAD_RIGHT) | (1U << PAD_UP) | (1U << PAD_DOWN)) != 0xF0
#error "ControllerPins.h: номера кнопок повторяются. Используйте 4, 5, 6, 7 по одному разу"
#endif

static_assert(PAD_TEST_ON_BOOT == 0 || PAD_TEST_ON_BOOT == 1, "PAD_TEST_ON_BOOT = 0 or 1");

// Подписи на экране берутся из той же раскладки.
#define PAD_LABEL_IMPL(pin) "D" #pin
#define PAD_LABEL(pin) PAD_LABEL_IMPL(pin)
