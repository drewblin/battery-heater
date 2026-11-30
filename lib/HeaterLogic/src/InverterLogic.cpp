#include "InverterLogic.h"

static_assert(inverterRawToC(950) == -5.0f, "raw->C must be signed (16-bit int on AVR)");

bool inverterRawPlausible(uint16_t raw) {
    return raw >= cfg::INV_RAW_MIN && raw <= cfg::INV_RAW_MAX;
}

bool packCountValid(uint16_t n) {
    return n >= 1 && n <= cfg::MAX_PACKS;
}

uint16_t packMinCellRegister(uint8_t n) {
    return (uint16_t)(cfg::REG_PACK_MIN_CELL_BASE + cfg::PACK_REG_STRIDE * (uint16_t)(n - 1));
}
