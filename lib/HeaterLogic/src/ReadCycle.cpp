#include "ReadCycle.h"
#include <math.h>
#include "Config.h"
#include "HeaterLogic.h"
#include "InverterLogic.h"

bool readRegisterWithRetries(ReadRegFn read, WaitFn wait, uint16_t reg,
                             bool requireTempPlausible, uint16_t &raw) {
    for (uint8_t attempt = 0; attempt < cfg::READ_ATTEMPTS; attempt++) {
        if (attempt > 0) {
            wait(cfg::MODBUS_RETRY_PAUSE_MS);
        }

        uint16_t value = 0;
        if (read(reg, value) && (!requireTempPlausible || inverterTempRawPlausible(value))) {
            raw = value;
            return true;
        }
    }

    return false;
}

bool readDhtWithRetries(ReadDhtFn read, WaitFn wait, float &outC) {
    for (uint8_t attempt = 0; attempt < cfg::READ_ATTEMPTS; attempt++) {
        if (attempt > 0) {
            wait(cfg::DHT_RETRY_PAUSE_MS);
        }

        float t = read();
        if (dhtPlausible(t)) {
            outC = t;
            return true;
        }
    }

    return false;
}

CycleResult runReadCycle(ReadRegFn readReg, ReadDhtFn readDht, WaitFn wait,
                         bool readPacks) {
    uint16_t count = 0;

    if (readPacks &&
        readRegisterWithRetries(readReg, wait, cfg::REG_PACK_COUNT, false, count) &&
        packCountValid(count)) {
        bool any = false;
        float minC = 0.0f;

        for (uint8_t n = 1; n <= count; n++) {
            wait(cfg::MODBUS_INTER_REQUEST_PAUSE_MS);

            uint16_t raw;
            if (readRegisterWithRetries(readReg, wait, packMinCellRegister(n), true, raw)) {
                float c = inverterTempRawToC(raw);
                if (!any || c < minC) {
                    minC = c;
                }
                any = true;
            }
        }

        if (any) {
            return {TempSource::Packs, minC};
        }
    }

    wait(cfg::MODBUS_INTER_REQUEST_PAUSE_MS);

    uint16_t raw;
    if (readRegisterWithRetries(readReg, wait, cfg::REG_BATTERY_TEMP, true, raw)) {
        return {TempSource::Total, inverterTempRawToC(raw)};
    }

    float c;
    if (readDhtWithRetries(readDht, wait, c)) {
        return {TempSource::Dht, c};
    }

    return {TempSource::None, NAN};
}
