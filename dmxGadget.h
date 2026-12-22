// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#ifndef dmxGadget_h
#define dmxGadget_h

// All gadget classes. Needs every protocol library (WirelessDMXReceiver + RF24, DMXNow, sACN).
// A sketch that uses one protocol can include just that class's header instead
// (DmxNowDmxGadget.h, sACNDmxGadget.h or rf24DmxGadget.h) and needs only that library.

#include "dmxGadget-base.h"
#include "rf24DmxGadget.h"
#include "DmxNowDmxGadget.h"
#include "sACNDmxGadget.h"

#endif
