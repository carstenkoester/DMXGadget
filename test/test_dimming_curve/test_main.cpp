// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// Native unit tests (Unity, no Arduino dependency): any host C++17 compiler plus Unity, or
// PlatformIO `pio test` in a project with a native env whose test dir points here.
#include <math.h>
#include <unity.h>

#include "DimmingCurve.h"

void setUp() {}
void tearDown() {}

void test_defaults() {
  DimmingCurve c;
  TEST_ASSERT_EQUAL(255, c.maxValue());
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.2f, c.gamma());
}

void test_ends_for_all_resolutions() {
  for (unsigned int bits = 1; bits <= 16; bits++) {
    DimmingCurve c(2.2f, bits);
    TEST_ASSERT_EQUAL((1UL << bits) - 1, c.maxValue());
    TEST_ASSERT_EQUAL(0, c.convertValue(0));
    TEST_ASSERT_EQUAL(c.maxValue(), c.convertValue(255));
  }
}

void test_output_bits_out_of_range() {
  TEST_ASSERT_EQUAL(1, DimmingCurve(2.2f, 0).maxValue());
  TEST_ASSERT_EQUAL(65535, DimmingCurve(2.2f, 17).maxValue());
}

void test_linear_8_bit_changes_nothing() {
  DimmingCurve c(1.0f);
  for (int i = 0; i < 256; i++) {
    TEST_ASSERT_EQUAL(i, c.convertValue(i));
  }
}

void test_never_decreases() {
  DimmingCurve c(2.2f, 14);
  for (int i = 1; i < 256; i++) {
    TEST_ASSERT_TRUE(c.convertValue(i) >= c.convertValue(i - 1));
  }
}

void test_known_values() {
  // round((i / 255)^2.2 * max), computed independently
  DimmingCurve c8(2.2f, 8), c14(2.2f, 14), c16(2.2f, 16);
  TEST_ASSERT_EQUAL(0, c8.convertValue(14));
  TEST_ASSERT_EQUAL(1, c8.convertValue(15));
  TEST_ASSERT_EQUAL(56, c8.convertValue(128));
  TEST_ASSERT_EQUAL(0, c14.convertValue(2));
  TEST_ASSERT_EQUAL(1, c14.convertValue(3));
  TEST_ASSERT_EQUAL(3596, c14.convertValue(128));
  TEST_ASSERT_EQUAL(14386, c16.convertValue(128));
}

void test_set_gamma() {
  DimmingCurve c(2.2f, 14);
  c.setGamma(1.0f);
  TEST_ASSERT_EQUAL(8224, c.convertValue(128));
  TEST_ASSERT_EQUAL(16383, c.convertValue(255));
}

void test_invalid_gamma_is_linear() {
  const float invalid[] = {0.0f, -1.0f, NAN};
  for (float g : invalid) {
    DimmingCurve c(g);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, c.gamma());
    TEST_ASSERT_EQUAL(128, c.convertValue(128));
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_defaults);
  RUN_TEST(test_ends_for_all_resolutions);
  RUN_TEST(test_output_bits_out_of_range);
  RUN_TEST(test_linear_8_bit_changes_nothing);
  RUN_TEST(test_never_decreases);
  RUN_TEST(test_known_values);
  RUN_TEST(test_set_gamma);
  RUN_TEST(test_invalid_gamma_is_linear);
  return UNITY_END();
}
