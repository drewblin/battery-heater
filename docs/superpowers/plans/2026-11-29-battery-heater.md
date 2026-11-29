# BatteryHeater: план реалізації

> **Для агентів-виконавців:** ОБОВ'ЯЗКОВИЙ ДОПОМІЖНИЙ СКІЛ: superpowers:subagent-driven-development (рекомендовано) або superpowers:executing-plans. Задачі виконуються по одній. Кроки позначено чекбоксами (`- [ ]`), за ними ведеться облік.

**Мета:** прошивка для Arduino Pro Mini. Вона раз на 10 хв бере температуру акумуляторів з інвертора Deye по Modbus RTU, а якщо не вдалося — з DHT11, і з гістерезисом +5/+8 °C вмикає або вимикає через реле обігрівач. Кожне джерело температури має свій режим світлодіода. Якщо даних немає ні від інвертора, ні від DHT11, обігрівач вимикається.

**Архітектура:** уся логіка рішень зібрана в бібліотеці `lib/HeaterLogic/` і не залежить від Arduino. Це гістерезис, перетворення та перевірка значень, ланцюжок джерел із повторами, таймер і світлодіод. Залізо (Modbus, DHT, паузи) бібліотека отримує через вказівники на функції, тому весь ланцюжок можна протестувати на ПК з фейками (`[env:native]`, Unity). `src/main.cpp` — тонкий шар над залізом і логом. Константи зібрані в `include/Config.h`.

**Технології:** PlatformIO, Arduino (atmelavr), `4-20ma/ModbusMaster`, `SoftwareSerial`, `adafruit/DHT sensor library`, Unity.

**Специфікація:** `docs/superpowers/specs/2026-11-29-battery-heater-design.md`. Читати разом із планом.

**CLI:** `pio` може бути не в `PATH`, тоді використовуй повний шлях `~/.platformio/penv/bin/pio`.

**Коміти:** перед кожним комітом задачу перевіряє окремий агент `code-reviewer` з чистим контекстом (у subagent-driven-development це вбудовано). Реальні зауваження виправляються до коміту. Кожне повідомлення коміту закінчується рядком `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Глобальні обмеження

- Плата: env `pro16MHzatmega328`. Логіка в `lib/HeaterLogic/` і `include/Config.h` не включає `Arduino.h`, лише `<stdint.h>` і `<math.h>`.
- Піни: DHT11 — D2, реле — D4, світлодіод — D13, Modbus RX — D8, TX — D9 (SoftwareSerial).
- Реле вмикається рівнем HIGH, вимикається рівнем LOW. На старті рівень LOW записується в пін до `pinMode(OUTPUT)`.
- Гістерезис: t ≤ +5 °C → увімкнено, t ≥ +8 °C → вимкнено, між порогами стан не змінюється.
- Modbus: RTU 9600 8N1, slave 1, тільки функція 0x03, нічого не записується.
- Регістри: кількість акумуляторів N — `10002`; найхолодніша комірка акумулятора n — `10044 + 38·(n−1)`; загальна температура — `586`.
- t-формат: `((int32_t)raw - 1000) / 10.0f`. Приведення до `int32_t` обов'язкове: на AVR `int` 16-бітний.
- Правдоподібна температура від інвертора: `600 ≤ raw ≤ 1800`, межі включно. N валідне: `1 ≤ N ≤ 20`. Від DHT11 нереальне значення — `NaN` або > 50 °C.
- Спроби: для кожного регістра — до 3, пауза 1000 мс. Для регістра N спроба вдала, якщо прийшла будь-яка успішна відповідь; його валідність перевіряється вже після читання, без повторів. DHT11 — до 3 спроб, пауза 2000 мс, `readTemperature(false, true)`. Між різними регістрами — пауза 100 мс.
- Ланцюжок джерел (спека, «Поведінка» п. 1):
  - N валідне → мінімум із тих акумуляторів, що відповіли; не відповів жоден → регістр 586;
  - N не прочитано або невалідне → регістр 586;
  - 586 не дав правдоподібного значення → DHT11;
  - DHT11 не дав значення → аварія.
- Світлодіод:
  - температура від інвертора (акумулятори або 586) → не світиться;
  - DHT11 → світиться постійно;
  - аварія → блимає 1 Гц (0,5 с / 0,5 с).
  На початку кожного циклу D13 гаситься і лишається темним до кінця циклу. До кінця першого циклу теж темний.
- Період 10 хв відраховується від початку попереднього циклу, перший цикл — одразу після старту. Порівняння часу — тільки через різницю `millis()`.
- Serial 9600 бод. Лог: кожна спроба (регістр, код результату, raw, °C) і рішення (джерело, температура, стан обігрівача).
- WDT і сон не використовуються. Бібліотеки Arduino підключаються тільки в `pro16MHzatmega328`.

## Фокус рев'ю

1. **Мінусова температура на AVR.** raw = 950 має дати −5 °C, а не 6548,6. Тести на ПК цього не ловлять. Ловить `static_assert` із задачі 2 під час збірки під AVR (задача 5), а ще самоперевірка в лозі при старті.
2. **Сміття замість N** (65535 або 21). Ланцюжок не повинен опитувати тисячі регістрів, має одразу йти на 586. Тест у задачі 3.
3. **Один акумулятор віддає raw = 0** (−100 °C). Його треба виключити і взяти мінімум з решти, без переходу на 586 чи DHT11. Тест у задачі 3.
4. **Переповнення `millis()`** через ~49,7 доби. Цикли мають іти й далі кожні 10 хв. Тест у задачі 4.
5. **Імпульс реле при подачі живлення або reset.** Реле не повинно клацати. Перевіряється вручну в задачі 5.

---

### Задача 1: Тестове середовище, константи, гістерезис

**Файли:**
- Змінити: `platformio.ini`
- Створити: `include/Config.h`, `lib/HeaterLogic/src/HeaterLogic.h`, `lib/HeaterLogic/src/HeaterLogic.cpp`
- Тест: `test/test_decide/test_main.cpp`

**Інтерфейси:**
- Створює: у `include/Config.h` — `namespace cfg`, `constexpr`:
  - піни (`uint8_t`): `DHT_PIN = 2`, `RELAY_PIN = 4`, `LED_PIN = 13` (коментар: `LED_BUILTIN`), `MODBUS_RX_PIN = 8`, `MODBUS_TX_PIN = 9`;
  - рівні реле (`uint8_t`): `RELAY_ON_LEVEL = 1`, `RELAY_OFF_LEVEL = 0`;
  - пороги (`float`): `HEAT_ON_AT_OR_BELOW_C = 5.0f`, `HEAT_OFF_AT_OR_ABOVE_C = 8.0f`, `DHT_MAX_PLAUSIBLE_C = 50.0f`;
  - межі raw (`uint16_t`): `INV_RAW_MIN = 600`, `INV_RAW_MAX = 1800`;
  - Modbus: `uint32_t MODBUS_BAUD = 9600UL`, `uint8_t MODBUS_SLAVE_ID = 1`;
  - регістри (`uint16_t`): `REG_PACK_COUNT = 10002`, `REG_PACK_MIN_CELL_BASE = 10044`, `PACK_REG_STRIDE = 38`, `REG_BATTERY_TEMP = 586`;
  - `uint8_t MAX_PACKS = 20`, `uint8_t READ_ATTEMPTS = 3`;
  - паузи й інтервали (`uint32_t`): `MODBUS_RETRY_PAUSE_MS = 1000UL`, `MODBUS_INTER_REQUEST_PAUSE_MS = 100UL`, `DHT_RETRY_PAUSE_MS = 2000UL`, `READ_INTERVAL_MS = 600000UL`, `BLINK_HALF_PERIOD_MS = 500UL`, `SERIAL_BAUD = 9600UL`.
- Створює: `bool decideHeater(bool currentlyOn, bool readingValid, float tempC)`.
  - `!readingValid` → `false`;
  - `≤ 5` → `true`;
  - `≥ 8` → `false`;
  - інакше → `currentlyOn`.
- Створює: `bool dhtPlausible(float tempC)` — `false` для NaN і для > 50.

- [ ] **Крок 1: Замінити `platformio.ini`** (шапку-коментар можна лишити)

```ini
[platformio]
default_envs = pro16MHzatmega328

[env]
; бібліотеки з lib/ самі не бачать include/ — потрібно в обох середовищах
build_flags = -I include

[env:pro16MHzatmega328]
platform = atmelavr
board = pro16MHzatmega328
framework = arduino
monitor_speed = 9600
test_ignore = *

[env:native]
platform = native
test_framework = unity
```

- [ ] **Крок 2: Написати тест `test/test_decide/test_main.cpp`, який поки має падати**

Порожні `setUp`/`tearDown`; `main()` з `UNITY_BEGIN`, `RUN_TEST` і `UNITY_END`.

```cpp
test_on_at_5:            TEST_ASSERT_TRUE (decideHeater(false, true, 5.0f));
test_on_below_5:         TEST_ASSERT_TRUE (decideHeater(false, true, 4.9f));
test_off_at_8:           TEST_ASSERT_FALSE(decideHeater(true,  true, 8.0f));
test_off_above_8:        TEST_ASSERT_FALSE(decideHeater(true,  true, 30.0f));
test_band_keeps_state:   TEST_ASSERT_TRUE (decideHeater(true,  true, 5.1f));
                         TEST_ASSERT_TRUE (decideHeater(true,  true, 7.9f));
                         TEST_ASSERT_FALSE(decideHeater(false, true, 5.1f));
                         TEST_ASSERT_FALSE(decideHeater(false, true, 7.9f));
test_negative_turns_on:  TEST_ASSERT_TRUE (decideHeater(false, true, -15.0f));
                         TEST_ASSERT_TRUE (decideHeater(false, true, 0.0f));
test_invalid_turns_off:  TEST_ASSERT_FALSE(decideHeater(true,  false, 0.0f));
                         TEST_ASSERT_FALSE(decideHeater(false, false, -10.0f));
test_recovery_in_band_stays_off: TEST_ASSERT_FALSE(decideHeater(false, true, 6.5f));
test_dht_plausible:      TEST_ASSERT_FALSE(dhtPlausible(NAN));
                         TEST_ASSERT_FALSE(dhtPlausible(50.1f));
                         TEST_ASSERT_TRUE (dhtPlausible(50.0f));
                         TEST_ASSERT_TRUE (dhtPlausible(-20.0f));
```

- [ ] **Крок 3: Запустити тест і переконатися, що він падає.** Команда `pio test -e native -f test_decide`. Очікувано: помилка компіляції, бо `HeaterLogic.h` ще немає.
- [ ] **Крок 4: Створити `Config.h` і реалізувати обидві функції.** Пороги беруться з `cfg`.
- [ ] **Крок 5: Запустити тест і переконатися, що він проходить.** Команда та сама, очікувано PASSED.
- [ ] **Крок 6: Комміт:** `git add platformio.ini include lib/HeaterLogic test/test_decide`, повідомлення «Add heater hysteresis logic with native tests».

---

### Задача 2: Значення інвертора

**Файли:**
- Створити: `lib/HeaterLogic/src/InverterLogic.h`, `lib/HeaterLogic/src/InverterLogic.cpp`
- Тест: `test/test_inverter/test_main.cpp`

**Інтерфейси:**
- Створює:
  ```cpp
  // constexpr у заголовку — щоб static_assert перевірив саме AVR-арифметику
  constexpr float inverterRawToC(uint16_t raw) { return ((int32_t)raw - 1000) / 10.0f; }
  bool     inverterRawPlausible(uint16_t raw);  // INV_RAW_MIN ≤ raw ≤ INV_RAW_MAX
  bool     packCountValid(uint16_t n);          // 1 ≤ n ≤ MAX_PACKS
  uint16_t packMinCellRegister(uint8_t n);      // n від 1: BASE + STRIDE·(n−1)
  ```

- [ ] **Крок 1: Написати тест, який поки має падати**

```cpp
test_raw_to_c:     TEST_ASSERT_EQUAL_FLOAT(0.0f,  inverterRawToC(1000));
                   TEST_ASSERT_EQUAL_FLOAT(5.0f,  inverterRawToC(1050));
                   TEST_ASSERT_EQUAL_FLOAT(-5.0f, inverterRawToC(950));
                   TEST_ASSERT_EQUAL_FLOAT(5.3f,  inverterRawToC(1053));  // без цілочисельного ділення
                   TEST_ASSERT_EQUAL_FLOAT(-40.0f, inverterRawToC(600));
test_plausible:    TEST_ASSERT_TRUE (inverterRawPlausible(600));
                   TEST_ASSERT_TRUE (inverterRawPlausible(1800));
                   TEST_ASSERT_FALSE(inverterRawPlausible(599));
                   TEST_ASSERT_FALSE(inverterRawPlausible(1801));
                   TEST_ASSERT_FALSE(inverterRawPlausible(0));
                   TEST_ASSERT_FALSE(inverterRawPlausible(65535));
test_pack_count:   TEST_ASSERT_TRUE (packCountValid(1)); TEST_ASSERT_TRUE(packCountValid(3)); TEST_ASSERT_TRUE(packCountValid(20));
                   TEST_ASSERT_FALSE(packCountValid(0)); TEST_ASSERT_FALSE(packCountValid(21)); TEST_ASSERT_FALSE(packCountValid(65535));
test_pack_reg:     TEST_ASSERT_EQUAL_UINT16(10044, packMinCellRegister(1));
                   TEST_ASSERT_EQUAL_UINT16(10082, packMinCellRegister(2));
                   TEST_ASSERT_EQUAL_UINT16(10120, packMinCellRegister(3));
                   TEST_ASSERT_EQUAL_UINT16(10766, packMinCellRegister(20));
```

- [ ] **Крок 2: Запустити тест і переконатися, що він падає.** Команда `pio test -e native -f test_inverter`, очікувано помилка компіляції.
- [ ] **Крок 3: Реалізувати функції.** У `inverterRawToC` приведення `(int32_t)` обов'язкове, поруч з ним коментар про 16-бітний `int` на AVR. У `InverterLogic.cpp` додати `static_assert(inverterRawToC(950) == -5.0f, "raw->C must be signed (16-bit int on AVR)");`. Тест на ПК цієї помилки не впіймає, а збірка під AVR у задачі 5 впіймає (фокус рев'ю №1).
- [ ] **Крок 4: Запустити всі тести.** Команда `pio test -e native`, очікувано PASSED.
- [ ] **Крок 5: Комміт:** `git add lib/HeaterLogic test/test_inverter`, повідомлення «Add inverter value conversion and pack register helpers».

---

### Задача 3: Ланцюжок джерел із повторами

**Файли:**
- Створити: `lib/HeaterLogic/src/ReadCycle.h`, `lib/HeaterLogic/src/ReadCycle.cpp`
- Тест: `test/test_cycle/test_main.cpp`

**Інтерфейси:**
- Використовує: `inverterRawPlausible`, `inverterRawToC`, `packCountValid`, `packMinCellRegister`, `dhtPlausible`, константи `cfg`.
- Створює:
  ```cpp
  typedef bool  (*ReadRegFn)(uint16_t reg, uint16_t &raw); // true = ku8MBSuccess
  typedef float (*ReadDhtFn)();
  typedef void  (*WaitFn)(uint32_t ms);

  enum class TempSource : uint8_t { Packs, Total, Dht, None };
  struct CycleResult { TempSource source; float tempC; };  // tempC = NAN при None

  // До READ_ATTEMPTS спроб, між невдалими — wait(MODBUS_RETRY_PAUSE_MS).
  // Успіх: read() == true і (!requireTempPlausible || inverterRawPlausible(raw)).
  bool readRegisterWithRetries(ReadRegFn read, WaitFn wait, uint16_t reg,
                               bool requireTempPlausible, uint16_t &raw);
  // До READ_ATTEMPTS спроб, між невдалими — wait(DHT_RETRY_PAUSE_MS); успіх — dhtPlausible.
  bool readDhtWithRetries(ReadDhtFn read, WaitFn wait, float &outC);
  // Повний ланцюжок зі спеки, «Поведінка» п. 1.
  CycleResult runReadCycle(ReadRegFn readReg, ReadDhtFn readDht, WaitFn wait);
  ```
- Порядок у `runReadCycle`:
  1. Регістр N з `requireTempPlausible = false`.
  2. N валідне → для n = 1…N викликається `wait(MODBUS_INTER_REQUEST_PAUSE_MS)`, потім читається регістр акумулятора; результат — мінімум °C.
  3. N невалідне чи не прочитане, або жоден акумулятор не відповів → `wait(MODBUS_INTER_REQUEST_PAUSE_MS)`, потім регістр 586.
  4. 586 не дав правдоподібного значення → DHT11 (перед ним паузи немає).
  5. DHT11 не дав значення → `{None, NAN}`.
- Пауза 100 мс стоїть перед кожним регістром, крім першого (N).

- [ ] **Крок 1: Написати тест, який поки має падати**

Фейки, стан яких скидається в `setUp()`. Кожен сценарій — окремий тест:
- **Регістри:** `fakeRead(reg, raw)` бере відповіді з таблиці «регістр → черга відповідей `{ok, raw}`». Якщо регістра в таблиці немає або черга порожня, повертає `false` (тайм-аут). Кожен виклик пишеться в лог регістрів.
- **DHT:** `fakeDht()` повертає значення з черги, а коли черга порожня — `NAN`. Рахує виклики.
- **Паузи:** `fakeWait(ms)` пише `ms` у список.

```cpp
test_packs_min:          N={ok,3}; 10044={ok,1030}; 10082={ok,1010}; 10120={ok,1050}
                         → {Packs, 1.0}; DHT не викликався; 586 не читався; waits == {100,100,100}
test_pack_retry:         N={ok,1}; 10044: {fail},{fail},{ok,1040}
                         → {Packs, 4.0}; читань 10044 == 3; waits == {100,1000,1000}
test_pack_raw0_excluded: N={ok,3}; 10044={ok,0}×3; 10082={ok,1200}; 10120: без відповіді
                         → {Packs, 20.0}; 586 не читався                  // фокус рев'ю №3
test_count_retry_then_ok: N: {fail},{ok,1}; 10044={ok,1040}
                         → {Packs, 4.0}; N читався 2 рази; waits == {1000,100}
test_packs_none_to_total: N={ok,2}; акумулятори без відповіді; 586={ok,1060}
                         → {Total, 6.0}; DHT не викликався; waits == {100,1000,1000,100,1000,1000,100}
test_packs_none_total_bad_to_dht: N={ok,1}; акумулятор і 586 без відповіді; dht {6.0}
                         → {Dht, 6.0}; waits == {100,1000,1000,100,1000,1000}
test_count_fail_to_total: N без відповіді; 586={ok,1040}
                         → {Total, 4.0}; N читався 3 рази; регістри акумуляторів не читались; waits == {1000,1000,100}
test_count_zero_no_retry: N={ok,0}; 586={ok,1100}
                         → {Total, 10.0}; N читався 1 раз
test_count_garbage_65535: N={ok,65535}; 586={ok,1000} → {Total, 0.0}; N читався 1 раз; регістри акумуляторів не читались   // фокус рев'ю №2
test_count_garbage_21:    N={ok,21}; 586={ok,1000} → так само
test_total_bad_to_dht:   N без відповіді; 586={ok,0}×3; dht {NAN, 3.0}
                         → {Dht, 3.0}; waits == {1000,1000,100,1000,1000,2000}
test_all_fail:           нічого не відповідає; dht {NAN,NAN,NAN}
                         → {None, NaN}; викликів DHT == 3; waits == {1000,1000,100,1000,1000,2000,2000}
```

- [ ] **Крок 2: Запустити тест і переконатися, що він падає.** Команда `pio test -e native -f test_cycle`, очікувано помилка компіляції.
- [ ] **Крок 3: Реалізувати три функції.**
- [ ] **Крок 4: Запустити всі тести.** Команда `pio test -e native`, очікувано PASSED.
- [ ] **Крок 5: Комміт:** `git add lib/HeaterLogic test/test_cycle`, повідомлення «Add temperature source chain with retries».

---

### Задача 4: Таймер і світлодіод

**Файли:**
- Створити: `lib/HeaterLogic/src/Timing.h`, `lib/HeaterLogic/src/Timing.cpp`
- Тест: `test/test_timing/test_main.cpp`

**Інтерфейси:**
- Використовує: `TempSource` із задачі 3.
- Створює:
  ```cpp
  enum class LedMode : uint8_t { Off, Steady, Blink };
  bool    intervalElapsed(uint32_t nowMs, uint32_t startMs, uint32_t intervalMs); // (uint32_t)(now-start) >= interval
  LedMode ledModeFor(TempSource s);       // Packs/Total → Off, Dht → Steady, None → Blink
  bool    ledShouldBeOn(LedMode m, uint32_t nowMs); // Off→false, Steady→true, Blink→(now/BLINK_HALF_PERIOD_MS)%2==0
  ```
  Коментар у коді: коли переповнюється `millis()`, одна фаза блимання стає ~0,8 с. Це допустимо.

- [ ] **Крок 1: Написати тест, який поки має падати**

```cpp
test_interval:           TEST_ASSERT_FALSE(intervalElapsed(599999, 0, 600000));
                         TEST_ASSERT_TRUE (intervalElapsed(600000, 0, 600000));
test_interval_overflow:  TEST_ASSERT_TRUE (intervalElapsed(99999, 0xFFFFFFFFUL - 500000, 600000));  // різниця 600000
                         TEST_ASSERT_FALSE(intervalElapsed(99998, 0xFFFFFFFFUL - 500000, 600000));  // 599999   — фокус рев'ю №4
test_led_mode:           Packs→Off, Total→Off, Dht→Steady, None→Blink
test_led_level:          Off: false при 0 і 1200; Steady: true при 0 і 700;
                         Blink: 0→true, 499→true, 500→false, 999→false, 1000→true
```

- [ ] **Крок 2: Запустити тест і переконатися, що він падає.** Команда `pio test -e native -f test_timing`, очікувано помилка компіляції.
- [ ] **Крок 3: Реалізувати функції.**
- [ ] **Крок 4: Запустити всі тести.** Команда `pio test -e native`, очікувано PASSED.
- [ ] **Крок 5: Комміт:** `git add lib/HeaterLogic test/test_timing`, повідомлення «Add interval timer and LED mode helpers».

---

### Задача 5: Прошивка `src/main.cpp`

**Файли:**
- Змінити: `platformio.ini` (`[env:pro16MHzatmega328]`)
- Переписати: `src/main.cpp` (шаблонний код замінюється повністю)

**Інтерфейси:**
- Використовує: усе з задач 1–4.

- [ ] **Крок 1: Додати залежності в `[env:pro16MHzatmega328]`**

```ini
lib_deps =
    4-20ma/ModbusMaster@^2.0.1
    adafruit/DHT sensor library@^1.4.6
    adafruit/Adafruit Unified Sensor@^1.1.14
```

- [ ] **Крок 2: Написати `src/main.cpp`**

Включення: `<Arduino.h>`, `<SoftwareSerial.h>`, `<ModbusMaster.h>`, `<DHT.h>`, `"Config.h"`, `"HeaterLogic.h"`, `"InverterLogic.h"`, `"ReadCycle.h"`, `"Timing.h"`. Константи пишуться з префіксом `cfg::`.

Глобальні об'єкти: `SoftwareSerial rs485(cfg::MODBUS_RX_PIN, cfg::MODBUS_TX_PIN)`, `ModbusMaster node`, `DHT dht(cfg::DHT_PIN, DHT11)`, `bool heaterOn = false`, `LedMode ledMode = LedMode::Off`, `uint32_t cycleStartMs`.

- **`setup()`** у такому порядку:
  1. `digitalWrite(RELAY_PIN, RELAY_OFF_LEVEL)` — першою дією, і лише потім `pinMode(OUTPUT)`.
  2. LED: `pinMode(OUTPUT)` і LOW.
  3. `Serial.begin(SERIAL_BAUD)`.
  4. Рядок самоперевірки: `Serial.print(F("selftest raw950="))`, потім `Serial.println(inverterRawToC(950), 1)`. Має бути `-5.0` (фокус рев'ю №1).
  5. `rs485.begin(MODBUS_BAUD)`, `node.begin(MODBUS_SLAVE_ID, rs485)`, `dht.begin()`.
  6. `runCycle()`.
- **`bool readRegLogged(uint16_t reg, uint16_t &raw)`.** Викликає `node.readHoldingRegisters(reg, 1)`. Якщо результат `ku8MBSuccess`, бере `raw = node.getResponseBuffer(0)`. Пише в лог регістр, код результату, а при успіху ще raw і `inverterRawToC(raw)`. Виняток — регістр `cfg::REG_PACK_COUNT`: для нього пише `N=raw`, без °C. Повертає успіх. Рядки логу — через `F("...")`.
- **`float readDhtLogged()`.** Викликає `dht.readTemperature(false, true)` і пише значення в лог.
- **`void waitMs(uint32_t ms)`.** Викликає `delay(ms)`.
- **`runCycle()`** у такому порядку:
  1. `cycleStartMs = millis()`.
  2. `digitalWrite(LED_PIN, LOW)`.
  3. `r = runReadCycle(readRegLogged, readDhtLogged, waitMs)`.
  4. `heaterOn = decideHeater(heaterOn, r.source != TempSource::None, r.tempC)`.
  5. Записати рівень реле.
  6. `ledMode = ledModeFor(r.source)`.
  7. Лог: джерело, температура (або «FAULT»), стан обігрівача.
- **`loop()`.** Якщо `intervalElapsed(millis(), cycleStartMs, READ_INTERVAL_MS)`, викликає `runCycle()`. Потім `digitalWrite(LED_PIN, ledShouldBeOn(ledMode, millis()) ? HIGH : LOW)`.

Формат рядків логу вибирає виконавець.

- [ ] **Крок 3: Зібрати.** Команда `pio run -e pro16MHzatmega328`. Очікувано SUCCESS, без попереджень з коду `src/` і `lib/HeaterLogic/`. Попередження з бібліотек у `.pio/libdeps` допустимі, їх не лагодимо. Наприклад, `'crc16_update' defined but not used` з ModbusMaster компілятор показує як «included from src/main.cpp».
- [ ] **Крок 4: Запустити тести.** Команда `pio test -e native`, очікувано всі набори PASSED.
- [ ] **Крок 5: Комміт:** `git add platformio.ini src/main.cpp`, повідомлення «Implement thermostat firmware».
- [ ] **Крок 6: Ручна перевірка на залізі (виконує автор)**

На час перевірки пп. 3–7 тимчасово поставити `READ_INTERVAL_MS = 30000UL` і не комітити це. Так переходи видно без reset.

Прошити (`pio run -e pro16MHzatmega328 -t upload`) і відкрити лог (`pio device monitor -b 9600`).
1. **Старт.** У лозі є `selftest raw950=-5.0`. Кілька разів натиснути reset при кімнатній температурі: реле не має клацати (фокус рев'ю №5). Умова — на IN реле стоїть 10 кОм на GND, якщо на модулі його немає. Короткі спалахи D13 на старті — це завантажувач.
2. **Інвертор.** У лозі N = 3, а температура кожного з трьох акумуляторів збігається з даними BMS на екрані інвертора в межах ±1 °C. Джерело — акумулятори, D13 темний. Якщо регістри не підтримуються, повертаємося до дизайну. Якщо відповіді немає, діяти за спекою: спершу адреса, потім D8/D9 (резистор 1 кОм на D9), потім A/B.
3. **Резерв.** Від'єднати A/B без reset. На наступному циклі в лозі тайм-аути N і 586, потім DHT11. D13 світиться постійно.
4. **Гістерезис, увімкнення.** У режимі резерву охолодити DHT11 (лід у пакеті) до ≤ +5 °C: обігрівач вмикається. Лід не прибирати, одразу переходити до п. 5, поки реле увімкнене.
5. **Аварія з увімкненого стану.** Від'єднати DATA DHT11. На наступному циклі реле вимикається, D13 блимає 1 Гц.
6. **Відновлення без reset.** Під'єднати DATA DHT11: D13 світиться постійно. Прибрати лід і дочекатися ≥ +8 °C: обігрівач вимикається. Потім під'єднати A/B: джерело знову акумулятори, D13 темний, а не застиглий увімкненим.
7. Повернути `READ_INTERVAL_MS = 600000UL`, перепрошити й переконатися, що `git diff` чистий.
