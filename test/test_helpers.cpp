#include <Arduino.h>
#include <unity.h>

// =========================
// Helper functions to test
// =========================

static inline long mapLong(long v, long in0, long in1, long out0, long out1) {
  if (in0 == in1) return out0;
  return (v - in0) * (out1 - out0) / (in1 - in0) + out0;
}

static void fmtMMSS(uint32_t ms, char out[16]) {
  uint32_t sec = ms / 1000UL;
  uint32_t mm = sec / 60UL;
  uint32_t ss = sec % 60UL;
  sprintf(out, "%lu:%02lu", (unsigned long)mm, (unsigned long)ss);
}

// Track number clamping logic
static uint16_t clampTrack(uint16_t track, uint16_t totalTracks) {
  if (totalTracks == 0) return 1;
  if (track < 1) return 1;
  if (track > totalTracks) return totalTracks;
  return track;
}

static uint16_t nextTrack(uint16_t currentTrack, uint16_t totalTracks) {
  if (totalTracks == 0) return currentTrack;
  uint16_t n = currentTrack + 1;
  if (n > totalTracks) n = 1;
  return n;
}

static uint16_t prevTrack(uint16_t currentTrack, uint16_t totalTracks) {
  if (totalTracks == 0) return currentTrack;
  return (currentTrack <= 1) ? totalTracks : (currentTrack - 1);
}

static int digitFromCode(uint32_t code) {
  const uint32_t IR_0 = 0xFF6897;
  const uint32_t IR_1 = 0xFF30CF;
  const uint32_t IR_2 = 0xFF18E7;
  const uint32_t IR_3 = 0xFF7A85;
  const uint32_t IR_4 = 0xFF10EF;
  const uint32_t IR_5 = 0xFF38C7;
  const uint32_t IR_6 = 0xFF5AA5;
  const uint32_t IR_7 = 0xFF42BD;
  const uint32_t IR_8 = 0xFF4AB5;
  const uint32_t IR_9 = 0xFF52AD;

  switch (code) {
    case IR_0: return 0; case IR_1: return 1; case IR_2: return 2; 
    case IR_3: return 3; case IR_4: return 4; case IR_5: return 5; 
    case IR_6: return 6; case IR_7: return 7; case IR_8: return 8; 
    case IR_9: return 9;
    default: return -1;
  }
}

// =========================
// Tests
// =========================

void test_mapLong_basic() {
  // Map 0-100 to 0-200
  TEST_ASSERT_EQUAL(0, mapLong(0, 0, 100, 0, 200));
  TEST_ASSERT_EQUAL(100, mapLong(50, 0, 100, 0, 200));
  TEST_ASSERT_EQUAL(200, mapLong(100, 0, 100, 0, 200));
}

void test_mapLong_reverse() {
  // Map 0-100 to 200-0 (reversed)
  TEST_ASSERT_EQUAL(200, mapLong(0, 0, 100, 200, 0));
  TEST_ASSERT_EQUAL(100, mapLong(50, 0, 100, 200, 0));
  TEST_ASSERT_EQUAL(0, mapLong(100, 0, 100, 200, 0));
}

void test_mapLong_touchscreen() {
  // Real touchscreen mapping: 200-3900 to 0-319
  TEST_ASSERT_EQUAL(0, mapLong(200, 200, 3900, 0, 319));
  TEST_ASSERT_EQUAL(159, mapLong(2050, 200, 3900, 0, 319));
  TEST_ASSERT_EQUAL(319, mapLong(3900, 200, 3900, 0, 319));
}

void test_mapLong_edge_case() {
  // When in0 == in1, should return out0
  TEST_ASSERT_EQUAL(50, mapLong(100, 100, 100, 50, 200));
}

void test_fmtMMSS_zero() {
  char buf[16];
  fmtMMSS(0, buf);
  TEST_ASSERT_EQUAL_STRING("0:00", buf);
}

void test_fmtMMSS_seconds() {
  char buf[16];
  fmtMMSS(5000, buf);  // 5 seconds
  TEST_ASSERT_EQUAL_STRING("0:05", buf);
  
  fmtMMSS(59000, buf);  // 59 seconds
  TEST_ASSERT_EQUAL_STRING("0:59", buf);
}

void test_fmtMMSS_minutes() {
  char buf[16];
  fmtMMSS(60000, buf);  // 1 minute
  TEST_ASSERT_EQUAL_STRING("1:00", buf);
  
  fmtMMSS(125000, buf);  // 2:05
  TEST_ASSERT_EQUAL_STRING("2:05", buf);
  
  fmtMMSS(3599000, buf);  // 59:59
  TEST_ASSERT_EQUAL_STRING("59:59", buf);
}

void test_fmtMMSS_hours() {
  char buf[16];
  fmtMMSS(3600000, buf);  // 60 minutes
  TEST_ASSERT_EQUAL_STRING("60:00", buf);
  
  fmtMMSS(3661000, buf);  // 61:01
  TEST_ASSERT_EQUAL_STRING("61:01", buf);
}

void test_clampTrack_normal() {
  TEST_ASSERT_EQUAL(5, clampTrack(5, 10));
  TEST_ASSERT_EQUAL(1, clampTrack(1, 10));
  TEST_ASSERT_EQUAL(10, clampTrack(10, 10));
}

void test_clampTrack_below_min() {
  TEST_ASSERT_EQUAL(1, clampTrack(0, 10));
  // Note: uint16_t can't be negative, -5 wraps to 65531
  // In real code this shouldn't happen as we control input
}

void test_clampTrack_above_max() {
  TEST_ASSERT_EQUAL(10, clampTrack(11, 10));
  TEST_ASSERT_EQUAL(10, clampTrack(100, 10));
}

void test_clampTrack_zero_total() {
  TEST_ASSERT_EQUAL(1, clampTrack(5, 0));
}

void test_nextTrack_normal() {
  TEST_ASSERT_EQUAL(2, nextTrack(1, 10));
  TEST_ASSERT_EQUAL(5, nextTrack(4, 10));
  TEST_ASSERT_EQUAL(10, nextTrack(9, 10));
}

void test_nextTrack_wrap_around() {
  TEST_ASSERT_EQUAL(1, nextTrack(10, 10));
}

void test_nextTrack_zero_total() {
  TEST_ASSERT_EQUAL(5, nextTrack(5, 0));
}

void test_prevTrack_normal() {
  TEST_ASSERT_EQUAL(1, prevTrack(2, 10));
  TEST_ASSERT_EQUAL(4, prevTrack(5, 10));
  TEST_ASSERT_EQUAL(9, prevTrack(10, 10));
}

void test_prevTrack_wrap_around() {
  TEST_ASSERT_EQUAL(10, prevTrack(1, 10));
}

void test_prevTrack_zero_total() {
  TEST_ASSERT_EQUAL(5, prevTrack(5, 0));
}

void test_digitFromCode_valid() {
  TEST_ASSERT_EQUAL(0, digitFromCode(0xFF6897));
  TEST_ASSERT_EQUAL(1, digitFromCode(0xFF30CF));
  TEST_ASSERT_EQUAL(5, digitFromCode(0xFF38C7));
  TEST_ASSERT_EQUAL(9, digitFromCode(0xFF52AD));
}

void test_digitFromCode_invalid() {
  TEST_ASSERT_EQUAL(-1, digitFromCode(0x000000));
  TEST_ASSERT_EQUAL(-1, digitFromCode(0xFFFFFF));
  TEST_ASSERT_EQUAL(-1, digitFromCode(0xFFA25D));  // CH- button
}

void setup() {
  delay(2000);  // Wait for serial monitor
  
  UNITY_BEGIN();
  
  // mapLong tests
  RUN_TEST(test_mapLong_basic);
  RUN_TEST(test_mapLong_reverse);
  RUN_TEST(test_mapLong_touchscreen);
  RUN_TEST(test_mapLong_edge_case);
  
  // fmtMMSS tests
  RUN_TEST(test_fmtMMSS_zero);
  RUN_TEST(test_fmtMMSS_seconds);
  RUN_TEST(test_fmtMMSS_minutes);
  RUN_TEST(test_fmtMMSS_hours);
  
  // Track navigation tests
  RUN_TEST(test_clampTrack_normal);
  RUN_TEST(test_clampTrack_below_min);
  RUN_TEST(test_clampTrack_above_max);
  RUN_TEST(test_clampTrack_zero_total);
  
  RUN_TEST(test_nextTrack_normal);
  RUN_TEST(test_nextTrack_wrap_around);
  RUN_TEST(test_nextTrack_zero_total);
  
  RUN_TEST(test_prevTrack_normal);
  RUN_TEST(test_prevTrack_wrap_around);
  RUN_TEST(test_prevTrack_zero_total);
  
  // IR code parsing tests
  RUN_TEST(test_digitFromCode_valid);
  RUN_TEST(test_digitFromCode_invalid);
  
  UNITY_END();
}

void loop() {
  // Nothing here
}
