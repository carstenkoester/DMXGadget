// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// Native unit tests (Unity, no Arduino dependency): any host C++17 compiler plus Unity, or
// PlatformIO `pio test` in a project with a native env whose test dir points here.
#include <string.h>
#include <unity.h>

#include "DMXGadget-firmware.h"

void setUp() {}
void tearDown() {}

#define ASSERT_START(expected, actual) TEST_ASSERT_EQUAL_INT(static_cast<int>(dmxgadget_start_t::expected), static_cast<int>(actual))

void test_choose_start() {
  for (unsigned crashes = 0; crashes < DMXGADGET_MAX_CRASHES; crashes++) {
    ASSERT_START(NORMAL, dmxgadget_choose_start(crashes, false, true));
    ASSERT_START(NORMAL, dmxgadget_choose_start(crashes, true, false));
  }
  ASSERT_START(PREVIOUS_FIRMWARE, dmxgadget_choose_start(DMXGADGET_MAX_CRASHES, false, true));
  ASSERT_START(UPDATE_MODE, dmxgadget_choose_start(DMXGADGET_MAX_CRASHES, false, false));   // nothing to go back to
  ASSERT_START(UPDATE_MODE, dmxgadget_choose_start(DMXGADGET_MAX_CRASHES, true, true));     // has run before
  ASSERT_START(UPDATE_MODE, dmxgadget_choose_start(100, true, true));
}

void test_crash_count() {
  dmxgadget_crash_count_t c;
  memset(&c, 0xa5, sizeof(c));          // power-on: anything
  TEST_ASSERT_EQUAL_UINT(0, c.start(false));
  TEST_ASSERT_EQUAL_UINT(1, c.start(true));
  TEST_ASSERT_EQUAL_UINT(2, c.start(true));
  TEST_ASSERT_EQUAL_UINT(3, c.start(true));
  TEST_ASSERT_EQUAL_UINT(0, c.start(false));   // e.g. switched off and on
  TEST_ASSERT_EQUAL_UINT(1, c.start(true));
  c.set(0);                             // ran for long enough
  TEST_ASSERT_EQUAL_UINT(1, c.start(true));
}

void test_crash_count_invalid_memory() {
  dmxgadget_crash_count_t c;
  const uint8_t patterns[] = {0x00, 0xff, 0x55};
  for (uint8_t pattern : patterns) {
    memset(&c, pattern, sizeof(c));
    TEST_ASSERT_EQUAL_UINT(1, c.start(true));
  }
}

void test_updated_over_the_air() {
  const uint32_t EMPTY = 0xffffffff;
  TEST_ASSERT_FALSE(dmxgadget_updated_over_the_air(EMPTY, EMPTY));
  TEST_ASSERT_FALSE(dmxgadget_updated_over_the_air(1, EMPTY));   // as installed over USB
  TEST_ASSERT_TRUE(dmxgadget_updated_over_the_air(1, 2));
  TEST_ASSERT_TRUE(dmxgadget_updated_over_the_air(3, 2));
  TEST_ASSERT_TRUE(dmxgadget_updated_over_the_air(EMPTY, 2));
}

void test_confirms_itself() {
  TEST_ASSERT_FALSE(dmxgadget_confirms_itself("v3.3.6-16-gcc5440f6a2"));   // WLED 0.15.0
  TEST_ASSERT_TRUE(dmxgadget_confirms_itself("4.4.8.240628"));             // WLED 16.1.0
  TEST_ASSERT_TRUE(dmxgadget_confirms_itself("v5.5.1"));
  TEST_ASSERT_TRUE(dmxgadget_confirms_itself("v10.0"));
  TEST_ASSERT_FALSE(dmxgadget_confirms_itself(""));
  TEST_ASSERT_FALSE(dmxgadget_confirms_itself("v"));
}

static uint8_t header[DMXGADGET_IMAGE_HEADER_SIZE];
static void goodHeader(uint16_t chip) {
  memset(header, 0, sizeof(header));
  header[0] = 0xe9;
  header[12] = chip & 0xff;
  header[13] = chip >> 8;
  const uint8_t magic[] = {0x32, 0x54, 0xcd, 0xab};
  memcpy(header + 32, magic, 4);
}

void test_check_image() {
  goodHeader(9);
  TEST_ASSERT_NULL(dmxgadget_check_image(header, sizeof(header), 1000, 1000, 9));
  TEST_ASSERT_NOT_NULL(strstr(dmxgadget_check_image(header, sizeof(header), 1001, 1000, 9), "too large"));
  TEST_ASSERT_NOT_NULL(strstr(dmxgadget_check_image(header, sizeof(header), 1000, 1000, 0), "another type"));
  TEST_ASSERT_NOT_NULL(strstr(dmxgadget_check_image(header, sizeof(header) - 1, 35, 1000, 9), "not firmware"));
  header[0] = 0xff;   // merged image of an ESP32: starts with an empty area
  TEST_ASSERT_NOT_NULL(strstr(dmxgadget_check_image(header, sizeof(header), 1000, 1000, 9), "not firmware"));
  goodHeader(9);
  header[32] = 0x50;  // bootloader, or merged image of an ESP32-S3
  TEST_ASSERT_NOT_NULL(strstr(dmxgadget_check_image(header, sizeof(header), 1000, 1000, 9), "not an application"));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_choose_start);
  RUN_TEST(test_crash_count);
  RUN_TEST(test_crash_count_invalid_memory);
  RUN_TEST(test_updated_over_the_air);
  RUN_TEST(test_confirms_itself);
  RUN_TEST(test_check_image);
  return UNITY_END();
}
