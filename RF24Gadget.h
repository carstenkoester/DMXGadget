// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// DMXGadget receiving wireless DMX from nRF24L01-based transmitters (WirelessDMXReceiver).

#ifndef RF24Gadget_h
#define RF24Gadget_h

#include "DMXGadget-base.h"
#include <WirelessDMXReceiver.h>

#define DEFAULT_RF24_WDMX_ID                     0   // WirelessDMXID::Auto
#define RF24_WDMX_ID_MIN                         0   // WirelessDMXID::Auto
#define RF24_WDMX_ID_MAX                         7   // WirelessDMXID::White

// While searching: restart after this many seconds without a transmitter (not while a Bluetooth
// client is connected), in case the radio has a fault that its own checks do not see.
#define RF24_SEARCH_RESTART_SECONDS            300

#define RF24_PIN_CE                             25   // GPIO connected to nRF24L01 CE pin (module pin 3)
#define RF24_PIN_CSN                             4   // GPIO connected to nRF24L01 CSN pin (module pin 4)

class RF24Gadget : public DMXGadget {
  public:
    RF24Gadget(const char* name, dmxgadget_board_t board, unsigned int led_count = 0,
               const char* sketchFile = __builtin_FILE(), const char* buildTime = __DATE__ " " __TIME__);

    void loop();

    uint8_t getValue(unsigned int address) const { return receiver.getValue(address); };
    void getValues(unsigned int startAddress, unsigned int length, void* buffer) const { receiver.getValues(startAddress, length, buffer); };
    unsigned long lastReceiveMillis() const { return receiver.lastRxMillis(); };


    WirelessDMXReceiver receiver;
    BLEUIntConfigItem wdmxID;

  protected:
    void _setup(std::vector<BLEConfigItem*> userConfigItems) override;

    unsigned long previousRxCount = 0;
    unsigned long previousInvalid = 0;
    unsigned long previousOverruns = 0;
    unsigned long previousSeqErrors = 0;
};

#endif
