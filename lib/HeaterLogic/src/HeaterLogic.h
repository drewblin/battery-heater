#pragma once

// Гістерезис: false, якщо показання недійсне; true при t <= нижнього порога;
// false при t >= верхнього; між порогами лишається currentlyOn.
bool decideHeaterOn(bool currentlyOn, bool readingValid, float tempC);

// false для NaN і для значень вище DHT_MAX_PLAUSIBLE_C.
bool dhtPlausible(float tempC);
