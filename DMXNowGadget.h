// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// DMXGadget receiving DMXNow (ESP-NOW) from a DMXNow transmitter.

#ifndef DMXNowGadget_h
#define DMXNowGadget_h

#include "DMXGadget-base.h"
#include <DMXNowReceiver.h>

// "Wifi Channel" 0 (the default) scans channels 1..13 for the transmitter at every boot; 1..13
// fixes the channel. Default universe: DMXNOW_DEFAULT_UNIVERSE from DMXNow.h, the same as the
// DMXNow transmitter's.
#define DMXNOW_WIFI_CHANNEL_AUTO                 0

class DMXNowGadget : public DMXGadget {
  public:
    DMXNowGadget(const char* name, dmxgadget_board_t board, unsigned int led_count = 0,
                 const char* sketchFile = __builtin_FILE(), const char* buildTime = __DATE__ " " __TIME__);

    void loop();

    uint8_t getValue(unsigned int address) const { return receiver.getValue(address); };
    void getValues(unsigned int startAddress, unsigned int length, void* buffer) const { receiver.getValues(startAddress, length, buffer); };
    unsigned long lastReceiveMillis() const { return _lastReceiveMillis; };

    static void onReceive(bool changed);

    DMXNowReceiver receiver;
    BLEUIntConfigItem universe;
    BLEUIntConfigItem channel;

  protected:
    void _setup(std::vector<BLEConfigItem*> userConfigItems) override;

    unsigned long previousRxCount = 0;
    unsigned long previousInvalid = 0;
    unsigned long previousSeqErrors = 0;
    unsigned long previousWrongUniverse = 0;

    static unsigned long _lastReceiveMillis;
};

#endif
