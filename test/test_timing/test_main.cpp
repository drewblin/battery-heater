#include <unity.h>
#include "Timing.h"

void setUp() {}
void tearDown() {}

void test_interval() {
    TEST_ASSERT_FALSE(intervalElapsed(599999, 0, 600000));
    TEST_ASSERT_TRUE(intervalElapsed(600000, 0, 600000));
}

void test_interval_overflow() {
    TEST_ASSERT_TRUE(intervalElapsed(99999, 0xFFFFFFFFUL - 500000, 600000));
    TEST_ASSERT_FALSE(intervalElapsed(99998, 0xFFFFFFFFUL - 500000, 600000));
}

void test_led_mode() {
    TEST_ASSERT_EQUAL((int)LedMode::Off, (int)ledModeFor(TempSource::Packs));
    TEST_ASSERT_EQUAL((int)LedMode::Off, (int)ledModeFor(TempSource::Total));
    TEST_ASSERT_EQUAL((int)LedMode::Steady, (int)ledModeFor(TempSource::Dht));
    TEST_ASSERT_EQUAL((int)LedMode::Blink, (int)ledModeFor(TempSource::None));
}

void test_led_level() {
    TEST_ASSERT_FALSE(ledShouldBeOn(LedMode::Off, 0));
    TEST_ASSERT_FALSE(ledShouldBeOn(LedMode::Off, 1200));
    TEST_ASSERT_TRUE(ledShouldBeOn(LedMode::Steady, 0));
    TEST_ASSERT_TRUE(ledShouldBeOn(LedMode::Steady, 700));
    TEST_ASSERT_TRUE(ledShouldBeOn(LedMode::Blink, 0));
    TEST_ASSERT_TRUE(ledShouldBeOn(LedMode::Blink, 499));
    TEST_ASSERT_FALSE(ledShouldBeOn(LedMode::Blink, 500));
    TEST_ASSERT_FALSE(ledShouldBeOn(LedMode::Blink, 999));
    TEST_ASSERT_TRUE(ledShouldBeOn(LedMode::Blink, 1000));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_interval);
    RUN_TEST(test_interval_overflow);
    RUN_TEST(test_led_mode);
    RUN_TEST(test_led_level);
    return UNITY_END();
}
