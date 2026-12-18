// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#ifndef dmxGadget_boards_h
#define dmxGadget_boards_h

#include "Arduino.h"

typedef struct {
  int16_t battery_voltage {-1};
  int16_t status_led {-1};
  int16_t neopixel_status_led {-1};
  int16_t neopixel_power {-1};
  int16_t neopixel_data {-1};
  int16_t button {-1};
} dmxgadget_board_pin_t;

// Wired Ethernet on the board. Used by sACNDmxGadget: a board with Ethernet (begin set) receives
// sACN over the cable, a board without over WiFi. Boards that can be built either way get two
// entries (e.g. ..._NO_ETHERNET), like the status LED variants. Other protocols ignore it.
// begin brings the interface up and returns it (DHCP keeps running in the background), or
// nullptr on failure. It is a pointer so that only builds whose board has Ethernet link the
// Ethernet driver (~100 KB).
class NetworkInterface;
struct dmxgadget_board_eth_s;
typedef NetworkInterface* (*dmxgadget_eth_begin_t)(const struct dmxgadget_board_eth_s& eth);

typedef struct dmxgadget_board_eth_s {
  dmxgadget_eth_begin_t begin {nullptr};
  int16_t sclk {-1};   // SPI chips (W5500)
  int16_t miso {-1};
  int16_t mosi {-1};
  int16_t cs {-1};
  int16_t irq {-1};
  int16_t rst {-1};
} dmxgadget_board_eth_t;

// WIZnet W5500 on SPI, pins from dmxgadget_board_eth_t.
NetworkInterface* dmxgadget_eth_begin_w5500(const dmxgadget_board_eth_t& eth);
// ESP32 internal MAC + RMII PHY; PHY type and pins from the core's board variant
// (ETH_PHY_TYPE etc. in pins_arduino.h): build with the matching core board.
NetworkInterface* dmxgadget_eth_begin_internal(const dmxgadget_board_eth_t& eth);

typedef struct {
  char display_name[128];
  dmxgadget_board_pin_t pins;
  dmxgadget_board_eth_t eth;
} dmxgadget_board_t;

extern dmxgadget_board_t DMXGADGET_BOARD_HUZZAH32_PROPMAKER_RF24;
extern dmxgadget_board_t DMXGADGET_BOARD_HUZZAH32_RF24;
extern dmxgadget_board_t DMXGADGET_BOARD_HUZZAH32;
extern dmxgadget_board_t DMXGADGET_BOARD_HUZZAH32_NO_STATUS;
extern dmxgadget_board_t DMXGADGET_BOARD_FEATHER_ESP32_V2;
extern dmxgadget_board_t DMXGADGET_BOARD_XIAO_ESP32S3;
extern dmxgadget_board_t DMXGADGET_BOARD_XIAO_ESP32S3_NO_STATUS_LED;
extern dmxgadget_board_t DMXGADGET_BOARD_SPARKLE_MOTION_MINI;
extern dmxgadget_board_t DMXGADGET_BOARD_SPARKLE_MOTION;
extern dmxgadget_board_t DMXGADGET_BOARD_WAVESHARE_ESP32_S3_ETH;
extern dmxgadget_board_t DMXGADGET_BOARD_WAVESHARE_ESP32_S3_ETH_NO_ETHERNET;
extern dmxgadget_board_t DMXGADGET_BOARD_OLIMEX_ESP32_POE_ISO;
extern dmxgadget_board_t DMXGADGET_BOARD_OLIMEX_ESP32_POE_ISO_NO_ETHERNET;

#endif