// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#ifndef dmxGadget_h
#define dmxGadget_h

// All gadget classes. Needs every protocol library (WirelessDMXReceiver + RF24, DMXNow, sACN).
// A sketch that uses one protocol can include just that class's header instead
// (DmxNowDmxGadget.h, sACNDmxGadget.h or rf24DmxGadget.h) and needs only that library.

/*
Using board 'featheresp32' from platform in folder: C:\Users\carst\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.2.0
Using core 'esp32' from platform in folder: C:\Users\carst\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.2.0

Using library dmxGadget in folder: C:\Users\carst\OneDrive\Documents\Arduino\libraries\dmxGadget (legacy)
Using library Adafruit NeoPixel at version 1.12.5 in folder: C:\Users\carst\OneDrive\Documents\Arduino\libraries\Adafruit_NeoPixel 
Using library BLEConfig in folder: C:\Users\carst\OneDrive\Documents\Arduino\libraries\BLEConfig (legacy)
Using library Preferences at version 3.2.0 in folder: C:\Users\carst\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.2.0\libraries\Preferences 
Using library BLE at version 3.2.0 in folder: C:\Users\carst\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.2.0\libraries\BLE 
Using library Battery_18650_Stats at version 1.0.0 in folder: C:\Users\carst\OneDrive\Documents\Arduino\libraries\Battery_18650_Stats 
Using library WirelessDMXReceiver in folder: C:\Users\carst\OneDrive\Documents\Arduino\libraries\WirelessDMXReceiver (legacy)
Using library RF24 at version 1.4.11 in folder: C:\Users\carst\OneDrive\Documents\Arduino\libraries\RF24 
Using library SPI at version 3.2.0 in folder: C:\Users\carst\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.2.0\libraries\SPI 
Using library RingBuffer at version 1.0.5 in folder: C:\Users\carst\OneDrive\Documents\Arduino\libraries\RingBuffer 
Using library DMXNow in folder: C:\Users\carst\OneDrive\Documents\Arduino\libraries\DMXNow (legacy)
Using library ESP_NOW at version 3.2.0 in folder: C:\Users\carst\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.2.0\libraries\ESP_NOW 
Using library sACN at version 1.1.0 in folder: C:\Users\carst\OneDrive\Documents\Arduino\libraries\sACN 
Using library WiFi at version 3.2.0 in folder: C:\Users\carst\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.2.0\libraries\WiFi 
Using library Networking at version 3.2.0 in folder: C:\Users\carst\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.2.0\libraries\Network 
*/

#include "dmxGadget-base.h"
#include "rf24DmxGadget.h"
#include "DmxNowDmxGadget.h"
#include "sACNDmxGadget.h"

#endif
