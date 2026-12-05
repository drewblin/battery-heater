#pragma once
#include <stdint.h>

typedef bool (*ReadRegFn)(uint16_t reg, uint16_t &raw);  // true = ku8MBSuccess
typedef float (*ReadDhtFn)();
typedef void (*WaitFn)(uint32_t ms);

enum class TempSource : uint8_t {
    Packs,
    Total,
    Dht,
    None
};

struct CycleResult {
    TempSource source;
    float tempC;  // NAN при None
};

// До READ_ATTEMPTS спроб, між невдалими — wait(MODBUS_RETRY_PAUSE_MS).
// Успіх: read() == true і (!requireTempPlausible || inverterTempRawPlausible(raw)).
bool readRegisterWithRetries(ReadRegFn read, WaitFn wait, uint16_t reg,
                             bool requireTempPlausible, uint16_t &raw);

// До READ_ATTEMPTS спроб, між невдалими — wait(DHT_RETRY_PAUSE_MS); успіх — dhtPlausible.
bool readDhtWithRetries(ReadDhtFn read, WaitFn wait, float &outC);

// Повний ланцюжок: акумулятори -> регістр 586 -> DHT11 -> аварія.
// readPacks == false — акумулятори пропускаються, ланцюжок починається з 586.
CycleResult runReadCycle(ReadRegFn readReg, ReadDhtFn readDht, WaitFn wait,
                         bool readPacks);
