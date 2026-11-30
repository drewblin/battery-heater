#include "Timing.h"
#include "Config.h"

bool intervalElapsed(uint32_t nowMs, uint32_t startMs, uint32_t intervalMs) {
    return (uint32_t)(nowMs - startMs) >= intervalMs;
}

LedMode ledModeFor(TempSource s) {
    switch (s) {
        case TempSource::Packs:
        case TempSource::Total:
            return LedMode::Off;
        case TempSource::Dht:
            return LedMode::On;
        default:
            return LedMode::Blink;
    }
}

bool ledShouldBeOn(LedMode m, uint32_t nowMs) {
    switch (m) {
        case LedMode::Off:
            return false;
        case LedMode::On:
            return true;
        default:
            // When millis() wraps (2^32 is not a multiple of 500), one blink
            // phase lasts ~0.8 s. This is acceptable.
            return (nowMs / cfg::BLINK_HALF_PERIOD_MS) % 2 == 0;
    }
}
