// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

/*
  dmxGadget-slots.h - Bounds-checked reads from a 512-slot DMX buffer (used for sACN, whose
  buffer is owned by the sACN library).
  Kept free of Arduino dependencies so it can be unit tested natively (test/).
*/
#ifndef dmxGadget_slots_h
#define dmxGadget_slots_h

#include <stdint.h>
#include <string.h>

#define DMXGADGET_SLOTS 512

// Value of DMX slot `address` (1..512, buf[0] = slot 1). Addresses outside 1..512, or no
// buffer yet (nullptr), read 0.
inline uint8_t dmxgadget_get_slot(const uint8_t* buf, unsigned int address)
{
  return (buf != nullptr && address >= 1 && address <= DMXGADGET_SLOTS) ? buf[address - 1] : 0;
}

// Copy slots startAddress .. startAddress + length - 1 into out (length bytes). Bytes for
// addresses outside 1..512 (or all of them, without a buffer) are 0, so out is always fully
// written and buf never over-read.
inline void dmxgadget_get_slots(const uint8_t* buf, unsigned int startAddress, unsigned int length, void* out)
{
  uint8_t* o = (uint8_t*)out;
  memset(o, 0, length);
  uint64_t first = startAddress < 1 ? 1 : startAddress;
  uint64_t last = (uint64_t)startAddress + length - 1;  // 64 bit: no wrap
  if (last > DMXGADGET_SLOTS) {
    last = DMXGADGET_SLOTS;
  }
  if (buf == nullptr || length == 0 || first > last) {
    return;
  }
  memcpy(o + (first - startAddress), buf + (first - 1), (size_t)(last - first + 1));
}

#endif
