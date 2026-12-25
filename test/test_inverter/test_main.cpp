#include <unity.h>
#include "InverterLogic.h"

void setUp() {
}

void tearDown() {
}

void test_raw_to_c() {
    TEST_ASSERT_EQUAL_FLOAT(0.0f, inverterTempRawToC(1000));
    TEST_ASSERT_EQUAL_FLOAT(5.0f, inverterTempRawToC(1050));
    TEST_ASSERT_EQUAL_FLOAT(-5.0f, inverterTempRawToC(950));
    TEST_ASSERT_EQUAL_FLOAT(5.3f, inverterTempRawToC(1053));  // без цілочисельного ділення
    TEST_ASSERT_EQUAL_FLOAT(-40.0f, inverterTempRawToC(600));
}

void test_plausible() {
    TEST_ASSERT_TRUE(inverterTempRawPlausible(600));
    TEST_ASSERT_TRUE(inverterTempRawPlausible(1800));
    TEST_ASSERT_FALSE(inverterTempRawPlausible(599));
    TEST_ASSERT_FALSE(inverterTempRawPlausible(1801));
    TEST_ASSERT_FALSE(inverterTempRawPlausible(0));
    TEST_ASSERT_FALSE(inverterTempRawPlausible(65535));
}

void test_pack_count() {
    TEST_ASSERT_TRUE(packCountValid(1));
    TEST_ASSERT_TRUE(packCountValid(3));
    TEST_ASSERT_TRUE(packCountValid(20));
    TEST_ASSERT_FALSE(packCountValid(0));
    TEST_ASSERT_FALSE(packCountValid(21));
    TEST_ASSERT_FALSE(packCountValid(65535));
}

void test_pack_reg() {
    TEST_ASSERT_EQUAL_UINT16(10044, packMinCellRegister(1));
    TEST_ASSERT_EQUAL_UINT16(10082, packMinCellRegister(2));
    TEST_ASSERT_EQUAL_UINT16(10120, packMinCellRegister(3));
    TEST_ASSERT_EQUAL_UINT16(10766, packMinCellRegister(20));
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_raw_to_c);
    RUN_TEST(test_plausible);
    RUN_TEST(test_pack_count);
    RUN_TEST(test_pack_reg);
    return UNITY_END();
}
