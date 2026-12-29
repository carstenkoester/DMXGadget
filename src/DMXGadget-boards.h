// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#ifndef DMXGadget_boards_h
#define DMXGadget_boards_h

#include <stdint.h>

// Pins that a board does not have are -1.
struct dmxgadget_board_pin_t {
  int16_t battery_voltage {-1};
  int16_t status_led {-1};
  int16_t neopixel_status_led {-1};
  int16_t neopixel_power {-1};
  int16_t neopixel_data {-1};
  int16_t button {-1};
};

// Wired Ethernet on the board. Used by SACNGadget: a board with Ethernet (begin set) receives
// sACN over the cable, a board without (or withoutEthernet()) over WiFi. Other protocols ignore it.
// begin brings the interface up and returns it (DHCP keeps running in the background), or
// nullptr on failure. It is a pointer so that only builds whose board has Ethernet link the
// Ethernet driver (~100 KB).
class NetworkInterface;
struct dmxgadget_board_eth_t;
typedef NetworkInterface* (*dmxgadget_eth_begin_t)(const dmxgadget_board_eth_t& eth);

struct dmxgadget_board_eth_t {
  dmxgadget_eth_begin_t begin {nullptr};
  int16_t sclk {-1};   // SPI chips (W5500)
  int16_t miso {-1};
  int16_t mosi {-1};
  int16_t cs {-1};
  int16_t irq {-1};
  int16_t rst {-1};
};

// WIZnet W5500 on SPI, pins from dmxgadget_board_eth_t.
NetworkInterface* dmxgadget_eth_begin_w5500(const dmxgadget_board_eth_t& eth);
// ESP32 internal MAC + RMII PHY; PHY type and pins from the core's board variant
// (ETH_PHY_TYPE etc. in pins_arduino.h): build with the matching core board.
NetworkInterface* dmxgadget_eth_begin_internal(const dmxgadget_board_eth_t& eth);

struct dmxgadget_board_t {
  char display_name[128];
  dmxgadget_board_pin_t pins {};
  dmxgadget_board_eth_t eth {};

  // Variations of a board. Each returns a changed copy, so they can be combined:
  //   DMXNowGadget gadget("Candle", DMXGADGET_BOARD_XIAO_ESP32S3.withoutStatusLed().withNeoPixel(5), 30);
  constexpr dmxgadget_board_t withStatusLed(int16_t pin) const {
    dmxgadget_board_t board = *this;
    board.pins.status_led = pin;
    return board;
  }
  constexpr dmxgadget_board_t withoutStatusLed() const { return withStatusLed(-1); }

  // A NeoPixel strip on dataPin; powerPin, if any, is switched on for it.
  constexpr dmxgadget_board_t withNeoPixel(int16_t dataPin, int16_t powerPin = -1) const {
    dmxgadget_board_t board = *this;
    board.pins.neopixel_data = dataPin;
    board.pins.neopixel_power = powerPin;
    return board;
  }

  // sACN over WiFi on a board that has Ethernet.
  constexpr dmxgadget_board_t withoutEthernet() const {
    dmxgadget_board_t board = *this;
    board.eth = {};
    return board;
  }
};

inline constexpr dmxgadget_board_t DMXGADGET_BOARD_HUZZAH32 = {
  .display_name = "Adafruit Huzzah32",
  .pins = {
    .battery_voltage = 35,   // A13
    .status_led      = 13,
  }
};

// GPIO 13 (the LED) is free for other uses
inline constexpr dmxgadget_board_t DMXGADGET_BOARD_HUZZAH32_NO_STATUS = DMXGADGET_BOARD_HUZZAH32.withoutStatusLed();

inline constexpr dmxgadget_board_t DMXGADGET_BOARD_HUZZAH32_RF24 = {
  .display_name = "Adafruit Huzzah32 with RF24",
  .pins = {
    .battery_voltage = 35,   // A13
  }
};

inline constexpr dmxgadget_board_t DMXGADGET_BOARD_HUZZAH32_PROPMAKER_RF24 = {
  .display_name = "Adafruit Huzzah32 with PropMaker",
  .pins = {
    .battery_voltage = 35,   // A13
    .status_led      = 13,
    .neopixel_power  = 33,
    .neopixel_data   = 14,
  }
};

// The onboard NeoPixel (GPIO 0) is not used as a status LED: it needs NEOPIXEL_I2C_POWER
// (GPIO 2) switched on, and neopixel_power is the power pin of the attached strip.
inline constexpr dmxgadget_board_t DMXGADGET_BOARD_FEATHER_ESP32_V2 = {
  .display_name = "Adafruit Feather ESP32 V2",
  .pins = {
    .battery_voltage = 35,   // A13
    .status_led      = 13,
    .button          = 38,
  }
};

inline constexpr dmxgadget_board_t DMXGADGET_BOARD_XIAO_ESP32S3 = {
  .display_name = "XIAO ESP32-S3",
  .pins = {
    .status_led      = 21,
  }
};
inline constexpr dmxgadget_board_t DMXGADGET_BOARD_XIAO_ESP32S3_NO_STATUS_LED = DMXGADGET_BOARD_XIAO_ESP32S3.withoutStatusLed();

inline constexpr dmxgadget_board_t DMXGADGET_BOARD_SPARKLE_MOTION_MINI = {
  .display_name = "Adafruit Sparkle Motion Mini",
  .pins = {
    .status_led          = 12,
    .neopixel_status_led = 18,
    .neopixel_data       = 32,
    .button              = 0,
  }
};

inline constexpr dmxgadget_board_t DMXGADGET_BOARD_SPARKLE_MOTION = {
  .display_name = "Adafruit Sparkle Motion",
  .pins = {
    .status_led          = 4,
    .neopixel_status_led = 2,
    .neopixel_data       = 19,
    .button              = 0,
  }
};

// W5500 on SPI. No user LED or button on the board.
inline constexpr dmxgadget_board_t DMXGADGET_BOARD_WAVESHARE_ESP32_S3_ETH = {
  .display_name = "Waveshare ESP32-S3-ETH",
  .pins = {
  },
  .eth = {
    .begin = dmxgadget_eth_begin_w5500,
    .sclk = 13,
    .miso = 12,
    .mosi = 11,
    .cs   = 14,
    .irq  = 10,
    .rst  = 9,
  }
};
inline constexpr dmxgadget_board_t DMXGADGET_BOARD_WAVESHARE_ESP32_S3_ETH_NO_ETHERNET = DMXGADGET_BOARD_WAVESHARE_ESP32_S3_ETH.withoutEthernet();

// LAN8720 on the internal MAC; build with the core's esp32-poe-iso board (its variant defines the
// PHY pins). User button on GPIO 34, no user LED.
inline constexpr dmxgadget_board_t DMXGADGET_BOARD_OLIMEX_ESP32_POE_ISO = {
  .display_name = "Olimex ESP32-POE-ISO",
  .pins = {
    .button = 34,
  },
  .eth = {
    .begin = dmxgadget_eth_begin_internal,
  }
};
inline constexpr dmxgadget_board_t DMXGADGET_BOARD_OLIMEX_ESP32_POE_ISO_NO_ETHERNET = DMXGADGET_BOARD_OLIMEX_ESP32_POE_ISO.withoutEthernet();

// DMXGADGET_BOARD_DEFAULT: the board selected in the Arduino IDE (Tools > Board) or in PlatformIO, as
// far as the ESP32 core has an entry for it. The gadget classes use it if the sketch names no board.
// Not covered: add-ons on top of the board, and the Waveshare ESP32-S3-ETH, which has no entry.
#if defined(ARDUINO_SPARKLEMOTIONMINI_ESP32)
#define DMXGADGET_BOARD_DEFAULT DMXGADGET_BOARD_SPARKLE_MOTION_MINI
#elif defined(ARDUINO_SPARKLEMOTION_ESP32)
#define DMXGADGET_BOARD_DEFAULT DMXGADGET_BOARD_SPARKLE_MOTION
#elif defined(ARDUINO_FEATHER_ESP32)
#define DMXGADGET_BOARD_DEFAULT DMXGADGET_BOARD_HUZZAH32
#elif defined(ARDUINO_ADAFRUIT_FEATHER_ESP32_V2)
#define DMXGADGET_BOARD_DEFAULT DMXGADGET_BOARD_FEATHER_ESP32_V2
#elif defined(ARDUINO_XIAO_ESP32S3)
#define DMXGADGET_BOARD_DEFAULT DMXGADGET_BOARD_XIAO_ESP32S3
#elif defined(ARDUINO_ESP32_POE_ISO)
#define DMXGADGET_BOARD_DEFAULT DMXGADGET_BOARD_OLIMEX_ESP32_POE_ISO
#else
// No definition for this board: an error, but only in a sketch that relies on the default
dmxgadget_board_t dmxgadget_no_default_board()
  __attribute__((error("DMXGadget does not know the selected board. Name a board in the sketch: DMXGADGET_BOARD_..., see DMXGadget-boards.h")));
#define DMXGADGET_BOARD_DEFAULT dmxgadget_no_default_board()
#endif

#endif
