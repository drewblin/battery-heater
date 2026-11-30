#include "HeaterLogic.h"

#include <math.h>
#include <stdint.h>

#include "Config.h"

bool decideHeaterOn(bool currentlyOn, bool readingValid, float tempC) {
    if (!readingValid || isnan(tempC)) {
        return false;
    }

    if (tempC <= cfg::HEAT_ON_AT_OR_BELOW_C) {
        return true;
    }

    if (tempC >= cfg::HEAT_OFF_AT_OR_ABOVE_C) {
        return false;
    }

    return currentlyOn;
}

bool dhtPlausible(float tempC) {
    if (isnan(tempC)) {
        return false;
    }

    return tempC <= cfg::DHT_MAX_PLAUSIBLE_C;
}
