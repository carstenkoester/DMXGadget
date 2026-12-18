// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#include "dmxGadget-boards.h"

dmxgadget_board_t DMXGADGET_BOARD_HUZZAH32_PROPMAKER_RF24 = {
  .display_name = "Adafruit Huzzah32 with PropMaker",
  .pins = {
    .battery_voltage = 35,   // A13
    .status_led      = 13,
    .neopixel_power  = 33,
    .neopixel_data   = 14,
  }
};

dmxgadget_board_t DMXGADGET_BOARD_HUZZAH32_RF24 = {
  .display_name = "Adafruit Huzzah32 with RF24",
  .pins = {
    .battery_voltage = 35,   // A13
  }
};

dmxgadget_board_t DMXGADGET_BOARD_HUZZAH32 = {
  .display_name = "Adafruit Huzzah32",
  .pins = {
    .battery_voltage = 35,   // A13
    .status_led      = 13,
  }
};

dmxgadget_board_t DMXGADGET_BOARD_HUZZAH32_NO_STATUS = {
  .display_name = "Adafruit Huzzah32 with status LED disabled",
  .pins = {
    .battery_voltage = 35,   // A13
  }
};

// The onboard NeoPixel (GPIO 0) is not used as a status LED: it needs NEOPIXEL_I2C_POWER
// (GPIO 2) switched on, and neopixel_power is the power pin of the attached strip.
dmxgadget_board_t DMXGADGET_BOARD_FEATHER_ESP32_V2 = {
  .display_name = "Adafruit Feather ESP32 V2",
  .pins = {
    .battery_voltage = 35,   // A13
    .status_led      = 13,
    .button          = 38,
  }
};

dmxgadget_board_t DMXGADGET_BOARD_XIAO_ESP32S3 = {
  .display_name = "XIAO ESP32-S3",
  .pins = {
    .status_led      = 21,
  }
};

dmxgadget_board_t DMXGADGET_BOARD_XIAO_ESP32S3_NO_STATUS_LED = {
  .display_name = "XIAO ESP32-S3 without Status LED",
  .pins = {
  }
};

dmxgadget_board_t DMXGADGET_BOARD_SPARKLE_MOTION_MINI = {
  .display_name = "Adafruit Sparkle Motion Mini",
  .pins = {
    .status_led          = 12,
    .neopixel_status_led = 18,
    .neopixel_data       = 32,
    .button              = 0,
  }
};

dmxgadget_board_t DMXGADGET_BOARD_SPARKLE_MOTION = {
  .display_name = "Adafruit Sparkle Motion",
  .pins = {
    .status_led          = 4,
    .neopixel_status_led = 2,
    .neopixel_data       = 19,
    .button              = 0,
  }
};
// Waveshare ESP32-S3-ETH: W5500 on SPI. No user LED or button on the board.
dmxgadget_board_t DMXGADGET_BOARD_WAVESHARE_ESP32_S3_ETH = {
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

dmxgadget_board_t DMXGADGET_BOARD_WAVESHARE_ESP32_S3_ETH_NO_ETHERNET = {
  .display_name = "Waveshare ESP32-S3-ETH, Ethernet not used",
  .pins = {
  }
};

// Olimex ESP32-POE-ISO: LAN8720 on the internal MAC; build with the core's esp32-poe-iso board
// (its variant defines the PHY pins). User button on GPIO 34, no user LED.
dmxgadget_board_t DMXGADGET_BOARD_OLIMEX_ESP32_POE_ISO = {
  .display_name = "Olimex ESP32-POE-ISO",
  .pins = {
    .button = 34,
  },
  .eth = {
    .begin = dmxgadget_eth_begin_internal,
  }
};

dmxgadget_board_t DMXGADGET_BOARD_OLIMEX_ESP32_POE_ISO_NO_ETHERNET = {
  .display_name = "Olimex ESP32-POE-ISO, Ethernet not used",
  .pins = {
    .button = 34,
  }
};
