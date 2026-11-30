#pragma once
#include <stdint.h>
#include "ReadCycle.h"

enum class LedMode : uint8_t {
    Off,
    On,
    Blink
};

// Overflow-safe: unsigned subtraction handles millis() wrap-around.
bool intervalElapsed(uint32_t nowMs, uint32_t startMs, uint32_t intervalMs);
LedMode ledModeFor(TempSource s);
bool ledShouldBeOn(LedMode m, uint32_t nowMs);
