// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// dmxGadget receiving sACN (E1.31) over WiFi, or over wired Ethernet on boards that have it.

#ifndef sACNDmxGadget_h
#define sACNDmxGadget_h

#include "dmxGadget-base.h"
#include <sACN.h>
#include <WiFi.h>
#include <WiFiUdp.h>

#define DEFAULT_SACN_UNIVERSE                    1
#define DEFAULT_SACN_SSID              "Change Me"
#define DEFAULT_SACN_PASSPHRASE        "Change Me"

#define SACN_SSID_LENGTH                        32
#define SACN_PASSPHRASE_LENGTH                  63   // WPA2/WPA3 passphrases: 8..63 characters

class sACNDmxGadget : public dmxGadget {
  public:
    sACNDmxGadget(const char* name, dmxgadget_board_t board, unsigned int led_count = 0,
                  const char* sketchFile = __builtin_FILE(), const char* buildTime = __DATE__ " " __TIME__);

    void loop();

    // DMX addresses are 1..512. Addresses outside that range (or before setup()) read as 0.
    uint8_t getValue(unsigned int address) const { return dmxgadget_get_slot(_dmxBuffer, address); };
    // Copies slots that all come from the same sACN packet: the receive task (core 0) cannot
    // update the buffer while this copies.
    void getValues(unsigned int startAddress, unsigned int length, void* buffer) const;
    unsigned long last_receive_millis() const { return _last_receive_millis; };

    const bool isLocked() const { return((recv.name()[0] != '\0') && (rxCount > 3)); }; // Wait for at least three valid packets before declaring victory

    BLEUIntConfigItem universe;
    BLEStringConfigItem ssid;        // WiFi only: not offered over BLE on boards with Ethernet
    BLEStringConfigItem passphrase;  // WiFi only

    // True if the board receives sACN over wired Ethernet (board definition), else WiFi.
    bool wired() const { return _board.eth.begin != nullptr; };
    // The gadget's IP address (Ethernet or WiFi).
    IPAddress localIP() const { return wired() ? (_eth ? _eth->localIP() : IPAddress()) : WiFi.localIP(); };

    static WiFiUDP sacn;             // NetworkUDP: works over WiFi and Ethernet alike
    static Receiver recv;

  protected:
    void _setup(std::vector<BLEConfigItem*> userConfigItems) override;

    static unsigned long rxCount;
    static unsigned long previousRxCount;

    static unsigned long _last_receive_millis;
    static uint8_t _dmxBuffer[DMXGADGET_SLOTS];   // copy of the last packet's slots
    static portMUX_TYPE _bufferLock;              // receive task (writes) vs. getValues() (reads)

    TaskHandle_t _sACNReceiveTask;
    esp_task_wdt_user_handle_t wdt_handle = nullptr;
    void _wifiBegin();
    void _ethernetBegin();
    NetworkInterface* _eth = nullptr;
    String _networkStatus() const;
    static void _startSACNReceiveThread(void*);
    void _sACNReceiveLoop();    
};

#endif
