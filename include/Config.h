#pragma once
#include <stdint.h>

namespace cfg {

// Піни
constexpr uint8_t DHT_PIN = 2;
constexpr uint8_t RELAY_PIN = 4;  // D4 = also ModbusMaster debug pin A (__MODBUSMASTER_DEBUG_PIN_A__): keep library debug disabled
constexpr uint8_t LED_PIN = 13;  // LED_BUILTIN
constexpr uint8_t MODBUS_RX_PIN = 8;
constexpr uint8_t MODBUS_TX_PIN = 9;

// Рівні реле
constexpr uint8_t RELAY_ON_LEVEL = 1;
constexpr uint8_t RELAY_OFF_LEVEL = 0;

// Пороги, °C
constexpr float HEAT_ON_AT_OR_BELOW_C = 5.0f;
constexpr float HEAT_OFF_AT_OR_ABOVE_C = 8.0f;
constexpr float DHT_MAX_PLAUSIBLE_C = 50.0f;

// Межі правдоподібного raw від інвертора
constexpr uint16_t INV_RAW_MIN = 600;
constexpr uint16_t INV_RAW_MAX = 1800;

// Modbus
constexpr uint32_t MODBUS_BAUD = 9600UL;
constexpr uint8_t MODBUS_SLAVE_ID = 1;

// Регістри
constexpr uint16_t REG_PACK_COUNT = 10002;
constexpr uint16_t REG_PACK_MIN_CELL_BASE = 10044;
constexpr uint16_t PACK_REG_STRIDE = 38;
constexpr uint16_t REG_BATTERY_TEMP = 586;

constexpr uint8_t MAX_PACKS = 20;
constexpr uint8_t READ_ATTEMPTS = 3;

// Паузи та інтервали, мс
constexpr uint32_t MODBUS_RETRY_PAUSE_MS = 1000UL;
constexpr uint32_t MODBUS_INTER_REQUEST_PAUSE_MS = 100UL;
constexpr uint32_t DHT_RETRY_PAUSE_MS = 2000UL;
constexpr uint32_t READ_INTERVAL_MS = 600000UL;
constexpr uint32_t BLINK_HALF_PERIOD_MS = 500UL;
constexpr uint32_t SERIAL_BAUD = 9600UL;

}  // namespace cfg
