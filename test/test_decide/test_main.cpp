#include <unity.h>
#include <math.h>
#include "HeaterLogic.h"

void setUp() {
}

void tearDown() {
}

void test_on_at_5() {
    TEST_ASSERT_TRUE(decideHeaterOn(false, true, 5.0f));
}

void test_on_below_5() {
    TEST_ASSERT_TRUE(decideHeaterOn(false, true, 4.9f));
}

void test_off_at_8() {
    TEST_ASSERT_FALSE(decideHeaterOn(true, true, 8.0f));
}

void test_off_above_8() {
    TEST_ASSERT_FALSE(decideHeaterOn(true, true, 30.0f));
}

void test_band_keeps_state() {
    TEST_ASSERT_TRUE(decideHeaterOn(true, true, 5.1f));
    TEST_ASSERT_TRUE(decideHeaterOn(true, true, 7.9f));
    TEST_ASSERT_FALSE(decideHeaterOn(false, true, 5.1f));
    TEST_ASSERT_FALSE(decideHeaterOn(false, true, 7.9f));
}

void test_negative_turns_on() {
    TEST_ASSERT_TRUE(decideHeaterOn(false, true, -15.0f));
    TEST_ASSERT_TRUE(decideHeaterOn(false, true, 0.0f));
}

void test_invalid_turns_off() {
    TEST_ASSERT_FALSE(decideHeaterOn(true, false, 0.0f));
    TEST_ASSERT_FALSE(decideHeaterOn(false, false, -10.0f));
}

void test_nan_turns_off() {
    TEST_ASSERT_FALSE(decideHeaterOn(true, true, NAN));
    TEST_ASSERT_FALSE(decideHeaterOn(false, true, NAN));
}

void test_recovery_in_band_stays_off() {
    TEST_ASSERT_FALSE(decideHeaterOn(false, true, 6.5f));
}

void test_dht_plausible() {
    TEST_ASSERT_FALSE(dhtPlausible(NAN));
    TEST_ASSERT_FALSE(dhtPlausible(50.1f));
    TEST_ASSERT_TRUE(dhtPlausible(50.0f));
    TEST_ASSERT_TRUE(dhtPlausible(-20.0f));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_on_at_5);
    RUN_TEST(test_on_below_5);
    RUN_TEST(test_off_at_8);
    RUN_TEST(test_off_above_8);
    RUN_TEST(test_band_keeps_state);
    RUN_TEST(test_negative_turns_on);
    RUN_TEST(test_invalid_turns_off);
    RUN_TEST(test_nan_turns_off);
    RUN_TEST(test_recovery_in_band_stays_off);
    RUN_TEST(test_dht_plausible);
    return UNITY_END();
}
