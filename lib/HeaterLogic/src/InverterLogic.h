#pragma once
#include <stdint.h>
#include "Config.h"

// raw -> °C. Приведення до int32_t обов'язкове: на AVR int 16-бітний,
// і без нього raw < 1000 дало б беззнакове переповнення замість мінуса.
// constexpr — щоб static_assert перевірив саме арифметику цільової платформи.
constexpr float inverterTempRawToC(uint16_t raw) {
    return ((int32_t)raw - 1000) / 10.0f;
}

// INV_TEMP_RAW_MIN <= raw <= INV_TEMP_RAW_MAX (межі включно).
bool inverterTempRawPlausible(uint16_t raw);

// 1 <= n <= MAX_PACKS.
bool packCountValid(uint16_t n);

// Регістр найхолоднішої комірки акумулятора n (n від 1).
uint16_t packMinCellRegister(uint8_t n);
