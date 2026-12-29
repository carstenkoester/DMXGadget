// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// Native unit tests (Unity, no Arduino dependency): any host C++17 compiler plus Unity, or
// PlatformIO `pio test` in a project with a native env whose test dir points here.

// The macro that the core's board entry "Seeed XIAO ESP32-S3" defines
#define ARDUINO_XIAO_ESP32S3
#include <unity.h>

#include "DMXGadget-boards.h"

// The board table refers to them; they are in DMXGadget-eth.cpp
NetworkInterface* dmxgadget_eth_begin_w5500(const dmxgadget_board_eth_t&) { return nullptr; }
NetworkInterface* dmxgadget_eth_begin_internal(const dmxgadget_board_eth_t&) { return nullptr; }

void setUp() {}
void tearDown() {}

void test_default_is_the_selected_board() {
  TEST_ASSERT_EQUAL_STRING("XIAO ESP32-S3", DMXGADGET_BOARD_DEFAULT.display_name);
  TEST_ASSERT_EQUAL_INT16(21, DMXGADGET_BOARD_DEFAULT.pins.status_led);
}

void test_status_led() {
  TEST_ASSERT_EQUAL_INT16(-1, DMXGADGET_BOARD_HUZZAH32.withoutStatusLed().pins.status_led);
  TEST_ASSERT_EQUAL_INT16(5, DMXGADGET_BOARD_HUZZAH32.withStatusLed(5).pins.status_led);
  // the rest stays, and so does the original
  TEST_ASSERT_EQUAL_INT16(35, DMXGADGET_BOARD_HUZZAH32.withoutStatusLed().pins.battery_voltage);
  TEST_ASSERT_EQUAL_STRING("Adafruit Huzzah32", DMXGADGET_BOARD_HUZZAH32.withoutStatusLed().display_name);
  TEST_ASSERT_EQUAL_INT16(13, DMXGADGET_BOARD_HUZZAH32.pins.status_led);
}

void test_neopixel() {
  constexpr dmxgadget_board_t board = DMXGADGET_BOARD_HUZZAH32_PROPMAKER_RF24.withNeoPixel(5);
  TEST_ASSERT_EQUAL_INT16(5, board.pins.neopixel_data);
  TEST_ASSERT_EQUAL_INT16(-1, board.pins.neopixel_power);   // the PropMaker's power pin is not for this strip
  TEST_ASSERT_EQUAL_INT16(6, DMXGADGET_BOARD_HUZZAH32.withNeoPixel(5, 6).pins.neopixel_power);
}

void test_without_ethernet() {
  constexpr dmxgadget_board_t board = DMXGADGET_BOARD_WAVESHARE_ESP32_S3_ETH.withoutEthernet();
  TEST_ASSERT_TRUE(DMXGADGET_BOARD_WAVESHARE_ESP32_S3_ETH.eth.begin == dmxgadget_eth_begin_w5500);
  TEST_ASSERT_TRUE(board.eth.begin == nullptr);
  TEST_ASSERT_EQUAL_INT16(-1, board.eth.cs);
}

void test_combined() {
  constexpr dmxgadget_board_t board = DMXGADGET_BOARD_XIAO_ESP32S3.withoutStatusLed().withNeoPixel(5);
  TEST_ASSERT_EQUAL_INT16(-1, board.pins.status_led);
  TEST_ASSERT_EQUAL_INT16(5, board.pins.neopixel_data);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_default_is_the_selected_board);
  RUN_TEST(test_status_led);
  RUN_TEST(test_neopixel);
  RUN_TEST(test_without_ethernet);
  RUN_TEST(test_combined);
  return UNITY_END();
}
