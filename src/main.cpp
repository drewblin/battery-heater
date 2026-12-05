#include <Arduino.h>
#include <SoftwareSerial.h>
#include <ModbusMaster.h>
#include <DHT.h>

#include "Config.h"
#include "HeaterLogic.h"
#include "InverterLogic.h"
#include "ReadCycle.h"
#include "Timing.h"

SoftwareSerial rs485(cfg::MODBUS_RX_PIN, cfg::MODBUS_TX_PIN);
ModbusMaster node;
DHT dht(cfg::DHT_PIN, DHT11);

bool heaterOn = false;
LedMode ledMode = LedMode::Off;
uint32_t cycleStartMs = 0;

bool readRegLogged(uint16_t reg, uint16_t &raw) {
    uint8_t result = node.readHoldingRegisters(reg, 1);
    bool ok = (result == node.ku8MBSuccess);

    if (ok) {
        raw = node.getResponseBuffer(0);
    }

    Serial.print(F("reg "));
    Serial.print(reg);
    Serial.print(F(" result=0x"));
    Serial.print(result, HEX);

    if (ok) {
        if (reg == cfg::REG_PACK_COUNT) {
            Serial.print(F(" N="));
            Serial.print(raw);
            if (!packCountValid(raw)) {
                Serial.print(F(" INVALID"));
            }
        } else {
            Serial.print(F(" raw="));
            Serial.print(raw);
            Serial.print(F(" t="));
            Serial.print(inverterTempRawToC(raw), 1);
            if (!inverterTempRawPlausible(raw)) {
                Serial.print(F(" IMPLAUSIBLE"));
            }
        }
    }

    Serial.println();

    return ok;
}

float readDhtLogged() {
    float t = dht.readTemperature(false, true);
    Serial.print(F("dht t="));
    Serial.print(t, 1);

    if (!dhtPlausible(t)) {
        Serial.print(F(" IMPLAUSIBLE"));
    }

    Serial.println();

    return t;
}

void waitMs(uint32_t ms) {
    delay(ms);
}

void runCycle() {
    cycleStartMs = millis();
    digitalWrite(cfg::LED_PIN, LOW);

    CycleResult r = runReadCycle(readRegLogged, readDhtLogged, waitMs,
                                 cfg::READ_PACKS);

    heaterOn = decideHeaterOn(heaterOn, r.source != TempSource::None, r.tempC);
    digitalWrite(cfg::RELAY_PIN,
                 heaterOn ? cfg::RELAY_ON_LEVEL : cfg::RELAY_OFF_LEVEL);
    ledMode = ledModeFor(r.source);

    Serial.print(F("decision source="));

    switch (r.source) {
        case TempSource::Packs:
            Serial.print(F("packs"));
            break;
        case TempSource::Total:
            Serial.print(F("total"));
            break;
        case TempSource::Dht:
            Serial.print(F("dht"));
            break;
        case TempSource::None:
            Serial.print(F("none"));
            break;
    }

    Serial.print(F(" t="));

    if (r.source == TempSource::None) {
        Serial.print(F("FAULT"));
    } else {
        Serial.print(r.tempC, 1);
    }

    Serial.print(F(" heater="));
    Serial.println(heaterOn ? F("ON") : F("OFF"));
}

void setup() {
    // Relay level must be latched before the pin becomes an output.
    digitalWrite(cfg::RELAY_PIN, cfg::RELAY_OFF_LEVEL);
    pinMode(cfg::RELAY_PIN, OUTPUT);

    pinMode(cfg::LED_PIN, OUTPUT);
    digitalWrite(cfg::LED_PIN, LOW);

    Serial.begin(cfg::SERIAL_BAUD);

    rs485.begin(cfg::MODBUS_BAUD);
    node.begin(cfg::MODBUS_SLAVE_ID, rs485);
    dht.begin();

    runCycle();
}

void loop() {
    if (intervalElapsed(millis(), cycleStartMs, cfg::READ_INTERVAL_MS)) {
        runCycle();
    }

    digitalWrite(cfg::LED_PIN,
                 ledShouldBeOn(ledMode, millis()) ? HIGH : LOW);
}
