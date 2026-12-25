#include <unity.h>
#include <math.h>
#include <initializer_list>
#include "ReadCycle.h"

namespace {

struct Reply {
    bool ok;
    uint16_t raw;
};

constexpr int MAX_REGS = 8;
constexpr int MAX_REPLIES = 4;
constexpr int MAX_LOG = 64;

struct RegQueue {
    uint16_t reg;
    Reply replies[MAX_REPLIES];
    int count;
    int next;
};

RegQueue table[MAX_REGS];
int tableSize;
uint16_t regLog[MAX_LOG];
int regLogSize;

float dhtQueue[4];
int dhtQueueSize;
int dhtCalls;

uint32_t waits[MAX_LOG];
int waitsSize;

void addReply(uint16_t reg, bool ok, uint16_t raw, int times = 1) {
    RegQueue *q = nullptr;
    for (int i = 0; i < tableSize; i++) {
        if (table[i].reg == reg) {
            q = &table[i];
        }
    }

    if (!q) {
        q = &table[tableSize++];
        q->reg = reg;
        q->count = 0;
        q->next = 0;
    }

    for (int i = 0; i < times; i++) {
        q->replies[q->count++] = {ok, raw};
    }
}

void addDht(float v) {
    dhtQueue[dhtQueueSize++] = v;
}

bool fakeRead(uint16_t reg, uint16_t &raw) {
    regLog[regLogSize++] = reg;

    for (int i = 0; i < tableSize; i++) {
        if (table[i].reg == reg && table[i].next < table[i].count) {
            Reply r = table[i].replies[table[i].next++];
            if (r.ok) {
                raw = r.raw;
            }

            return r.ok;
        }
    }

    return false;
}

float fakeDht() {
    int i = dhtCalls++;
    return i < dhtQueueSize ? dhtQueue[i] : NAN;
}

void fakeWait(uint32_t ms) {
    waits[waitsSize++] = ms;
}

int readsOf(uint16_t reg) {
    int n = 0;

    for (int i = 0; i < regLogSize; i++) {
        if (regLog[i] == reg) {
            n++;
        }
    }

    return n;
}

void assertWaits(std::initializer_list<uint32_t> expected) {
    TEST_ASSERT_EQUAL_INT((int)expected.size(), waitsSize);

    int i = 0;
    for (uint32_t e : expected) {
        TEST_ASSERT_EQUAL_UINT32(e, waits[i++]);
    }
}

}  // namespace

void setUp() {
    tableSize = 0;
    regLogSize = 0;
    dhtQueueSize = 0;
    dhtCalls = 0;
    waitsSize = 0;
}

void tearDown() {
}

void test_packs_min() {
    addReply(10002, true, 3);
    addReply(10044, true, 1030);
    addReply(10082, true, 1010);
    addReply(10120, true, 1050);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Packs, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, r.tempC);
    TEST_ASSERT_EQUAL_INT(0, dhtCalls);
    TEST_ASSERT_EQUAL_INT(0, readsOf(586));
    assertWaits({100, 100, 100});
}

void test_pack_retry() {
    addReply(10002, true, 1);
    addReply(10044, false, 0, 2);
    addReply(10044, true, 1040);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Packs, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(4.0f, r.tempC);
    TEST_ASSERT_EQUAL_INT(3, readsOf(10044));
    assertWaits({100, 1000, 1000});
}

void test_pack_raw0_excluded() {
    addReply(10002, true, 3);
    addReply(10044, true, 0, 3);
    addReply(10082, true, 1200);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Packs, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(20.0f, r.tempC);
    TEST_ASSERT_EQUAL_INT(0, readsOf(586));
    TEST_ASSERT_EQUAL_INT(3, readsOf(10044));
    TEST_ASSERT_EQUAL_INT(0, dhtCalls);
}

void test_pack_implausible_then_ok() {
    addReply(10002, true, 1);
    addReply(10044, true, 0);
    addReply(10044, true, 1040);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Packs, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(4.0f, r.tempC);
    TEST_ASSERT_EQUAL_INT(2, readsOf(10044));
    assertWaits({100, 1000});
}

void test_packs_partial() {
    addReply(10002, true, 3);
    addReply(10044, true, 1100);
    addReply(10120, true, 1070);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Packs, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(7.0f, r.tempC);
}

void test_packs_negative_min() {
    addReply(10002, true, 2);
    addReply(10044, true, 950);
    addReply(10082, true, 1020);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Packs, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(-5.0f, r.tempC);
}

void test_count_retry_then_ok() {
    addReply(10002, false, 0);
    addReply(10002, true, 1);
    addReply(10044, true, 1040);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Packs, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(4.0f, r.tempC);
    TEST_ASSERT_EQUAL_INT(2, readsOf(10002));
    assertWaits({1000, 100});
}

void test_packs_none_to_total() {
    addReply(10002, true, 2);
    addReply(586, true, 1060);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Total, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(6.0f, r.tempC);
    TEST_ASSERT_EQUAL_INT(0, dhtCalls);
    assertWaits({100, 1000, 1000, 100, 1000, 1000, 100});
}

void test_packs_none_total_bad_to_dht() {
    addReply(10002, true, 1);
    addDht(6.0f);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Dht, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(6.0f, r.tempC);
    assertWaits({100, 1000, 1000, 100, 1000, 1000});
}

void test_count_fail_to_total() {
    addReply(586, true, 1040);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Total, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(4.0f, r.tempC);
    TEST_ASSERT_EQUAL_INT(3, readsOf(10002));
    TEST_ASSERT_EQUAL_INT(0, readsOf(10044));
    assertWaits({1000, 1000, 100});
}

void test_count_zero_no_retry() {
    addReply(10002, true, 0);
    addReply(586, true, 1100);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Total, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(10.0f, r.tempC);
    TEST_ASSERT_EQUAL_INT(1, readsOf(10002));
}

static void checkGarbageCount(uint16_t n) {
    addReply(10002, true, n);
    addReply(586, true, 1000);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Total, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, r.tempC);
    TEST_ASSERT_EQUAL_INT(1, readsOf(10002));
    TEST_ASSERT_EQUAL_INT(0, readsOf(10044));
    TEST_ASSERT_EQUAL_INT(2, regLogSize);  // лише N і 586
}

void test_count_garbage_65535() {
    checkGarbageCount(65535);
}

void test_count_garbage_21() {
    checkGarbageCount(21);
}

void test_total_bad_to_dht() {
    addReply(586, true, 0, 3);
    addDht(NAN);
    addDht(3.0f);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::Dht, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(3.0f, r.tempC);
    assertWaits({1000, 1000, 100, 1000, 1000, 2000});
}

void test_all_fail() {
    addDht(NAN);
    addDht(NAN);
    addDht(NAN);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, true);

    TEST_ASSERT_EQUAL((int)TempSource::None, (int)r.source);
    TEST_ASSERT_TRUE(isnan(r.tempC));
    TEST_ASSERT_EQUAL_INT(3, dhtCalls);
    assertWaits({1000, 1000, 100, 1000, 1000, 2000, 2000});
}

void test_packs_disabled_total() {
    addReply(10002, true, 3);
    addReply(10044, true, 1030);
    addReply(586, true, 1120);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, false);

    TEST_ASSERT_EQUAL((int)TempSource::Total, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(12.0f, r.tempC);
    TEST_ASSERT_EQUAL_INT(0, readsOf(10002));
    TEST_ASSERT_EQUAL_INT(0, readsOf(10044));
    TEST_ASSERT_EQUAL_INT(1, regLogSize);  // лише 586
    TEST_ASSERT_EQUAL_INT(0, dhtCalls);
    assertWaits({100});
}

void test_packs_disabled_total_bad_to_dht() {
    addDht(6.0f);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, false);

    TEST_ASSERT_EQUAL((int)TempSource::Dht, (int)r.source);
    TEST_ASSERT_EQUAL_FLOAT(6.0f, r.tempC);
    TEST_ASSERT_EQUAL_INT(0, readsOf(10002));
    TEST_ASSERT_EQUAL_INT(3, readsOf(586));
    assertWaits({100, 1000, 1000});
}

void test_packs_disabled_all_fail() {
    addDht(NAN);
    addDht(NAN);
    addDht(NAN);

    CycleResult r = runReadCycle(fakeRead, fakeDht, fakeWait, false);

    TEST_ASSERT_EQUAL((int)TempSource::None, (int)r.source);
    TEST_ASSERT_TRUE(isnan(r.tempC));
    TEST_ASSERT_EQUAL_INT(0, readsOf(10002));
    TEST_ASSERT_EQUAL_INT(3, readsOf(586));
    TEST_ASSERT_EQUAL_INT(3, dhtCalls);
    assertWaits({100, 1000, 1000, 2000, 2000});
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_packs_min);
    RUN_TEST(test_pack_retry);
    RUN_TEST(test_pack_raw0_excluded);
    RUN_TEST(test_pack_implausible_then_ok);
    RUN_TEST(test_packs_partial);
    RUN_TEST(test_packs_negative_min);
    RUN_TEST(test_count_retry_then_ok);
    RUN_TEST(test_packs_none_to_total);
    RUN_TEST(test_packs_none_total_bad_to_dht);
    RUN_TEST(test_count_fail_to_total);
    RUN_TEST(test_count_zero_no_retry);
    RUN_TEST(test_count_garbage_65535);
    RUN_TEST(test_count_garbage_21);
    RUN_TEST(test_total_bad_to_dht);
    RUN_TEST(test_all_fail);
    RUN_TEST(test_packs_disabled_total);
    RUN_TEST(test_packs_disabled_total_bad_to_dht);
    RUN_TEST(test_packs_disabled_all_fail);
    return UNITY_END();
}
