// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// Firmware updates over WiFi: "update mode", a different way to start. The gadget opens a WiFi network of
// its own, with a web page to upload new firmware. No DMX is received, and the sketch does not run.
//
// Update mode starts after 1 has been written to the Bluetooth item "Update Mode", or when the
// firmware has crashed several times in a row.

#ifndef DMXGadget_update_h
#define DMXGadget_update_h

#include <functional>
#include <string>

#define DMXGADGET_UPDATE_TIMEOUT_SECONDS 600   // update mode without anybody using it: start normally

struct dmxgadget_update_info_t {
  std::string name;        // name of the WiFi network
  std::string password;    // its password: 8 to 63 characters
  std::string firmware;    // the firmware that is running now, for the page
  bool afterCrashes;       // not asked for: the firmware has crashed repeatedly
  std::function<void()> whileWaiting;   // called all the time
};

// Runs update mode. Does not return: the gadget restarts, with or without new firmware.
[[noreturn]] void dmxgadget_update_mode(const dmxgadget_update_info_t& info);
typedef void (*dmxgadget_update_mode_t)(const dmxgadget_update_info_t& info);

// Is there room for a second firmware? Not with every partition scheme.
bool dmxgadget_can_update();

// To be called once at every start. Returns true if update mode should start, because the firmware has
// crashed several times in a row. (If the firmware is new, the gadget has already gone back to the
// previous one instead, before setup().)
bool dmxgadget_check_start();

// To be called again and again while the gadget runs.
void dmxgadget_still_running();

#endif
