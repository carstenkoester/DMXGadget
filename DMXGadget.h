// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#ifndef DMXGadget_h
#define DMXGadget_h

// All gadget classes. Needs every protocol library (WirelessDMXReceiver + RF24, DMXNow, sACN).
// A sketch that uses one protocol can include just that class's header instead
// (DMXNowGadget.h, SACNGadget.h or RF24Gadget.h) and needs only that library.

#include "DMXGadget-base.h"
#include "RF24Gadget.h"
#include "DMXNowGadget.h"
#include "SACNGadget.h"

#endif
