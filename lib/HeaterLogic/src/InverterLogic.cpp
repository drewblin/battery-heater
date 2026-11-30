#include "InverterLogic.h"

// Захист від помилки, яку інакше не видно до першого морозу.
// На AVR int 16-бітний: якщо прибрати (int32_t) в inverterTempRawToC, віднімання
// стане беззнаковим і raw = 950 дасть 6548.6 °C замість -5 °C.
// Тести на ПК (int 32-бітний) і літня перевірка на залізі (raw >= 1000) цього
// не помітять — на морозі всі значення інвертора стануть "неправдоподібними",
// і прошивка мовчки перейде на DHT11.
// Якщо збірка падає тут — поверніть приведення типу, а не видаляйте assert.
static_assert(inverterTempRawToC(950) == -5.0f, "raw->C must be signed (16-bit int on AVR)");

bool inverterTempRawPlausible(uint16_t raw) {
    return raw >= cfg::INV_TEMP_RAW_MIN && raw <= cfg::INV_TEMP_RAW_MAX;
}

bool packCountValid(uint16_t n) {
    return n >= 1 && n <= cfg::MAX_PACKS;
}

uint16_t packMinCellRegister(uint8_t n) {
    return (uint16_t)(cfg::REG_PACK_MIN_CELL_BASE + cfg::PACK_REG_STRIDE * (uint16_t)(n - 1));
}
