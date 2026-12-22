#pragma once
#include <Arduino.h>

namespace NewYear {
// Длительности в миллисекундах. Суммарный таймер идёт и при показе, и при ошибке.
constexpr uint32_t DECODER_MS = 180000UL;
constexpr uint32_t MEMORY_MS  = 120000UL;
constexpr uint32_t DECODER_PENALTY_MS = 10000UL;
constexpr uint32_t MEMORY_PENALTY_MS  = 5000UL;
constexpr uint16_t SHOW_MS[5] = {6000, 5000, 4000, 4000, 3000};
constexpr uint16_t ERROR_MS = 900;
constexpr uint16_t RESET_MS = 3000;
static_assert(DECODER_MS && MEMORY_MS && DECODER_MS <= 5999999UL && MEMORY_MS <= 5999999UL,
              "Use a positive game duration up to 99 min 59.999 s");
} // namespace NewYear
