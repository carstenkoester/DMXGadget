// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// The decisions behind firmware updates: when to go back to the previous firmware, and which files
// to accept. No Arduino dependency, for the native tests (test/test_firmware).

#ifndef DMXGadget_firmware_h
#define DMXGadget_firmware_h

#include <stddef.h>
#include <stdint.h>

#define DMXGADGET_MAX_CRASHES              3   // so many crashes in a row, and something else has to start
#define DMXGADGET_CONFIRM_SECONDS         30   // new firmware that has run for this long is there to stay
#define DMXGADGET_STABLE_SECONDS         300   // a run of this length ends a row of crashes

enum class dmxgadget_start_t {
  NORMAL,
  PREVIOUS_FIRMWARE,
  UPDATE_MODE
};

// crashes: how many starts in a row have ended in a crash or hang, up to now.
// confirmed: this firmware has once run for DMXGADGET_CONFIRM_SECONDS.
// previousUsable: there is firmware to go back to.
inline dmxgadget_start_t dmxgadget_choose_start(unsigned int crashes, bool confirmed, bool previousUsable) {
  if (crashes < DMXGADGET_MAX_CRASHES) {
    return dmxgadget_start_t::NORMAL;
  }
  return (!confirmed && previousUsable) ? dmxgadget_start_t::PREVIOUS_FIRMWARE : dmxgadget_start_t::UPDATE_MODE;
}

// Counts crashes in a row. Lives in RTC memory, which keeps its contents through a crash, but holds
// anything after power-on (and after a change of firmware): the count is only valid with its check value.
struct dmxgadget_crash_count_t {
  uint32_t count;
  uint32_t check;

  static constexpr uint32_t MAGIC = 0x444d5847;

  void set(uint32_t newCount) {
    count = newCount;
    check = ~newCount ^ MAGIC;
  }
  // Call once per start. Returns the number of crashes in a row.
  uint32_t start(bool afterCrash) {
    bool valid = (check == (~count ^ MAGIC));
    set(afterCrash ? (valid ? count : 0) + 1 : 0);
    return count;
  }
};

// The partition "otadata" says which of the two firmware slots starts: two entries with a sequence
// number each, the higher one counts. Installing over USB writes 1 (or leaves both empty), and every
// change over the air adds 1. So this tells firmware that came over the air from a new installation,
// where the other slot may hold anything.
inline bool dmxgadget_updated_over_the_air(uint32_t sequence1, uint32_t sequence2) {
  const uint32_t EMPTY = 0xffffffff;
  return (sequence1 != EMPTY && sequence1 > 1) || (sequence2 != EMPTY && sequence2 > 1);
}

// New firmware has to tell the bootloader that it runs, or the bootloader goes back at the next start (if it
// has that feature). Firmware made with ESP-IDF 3 does not know about this, e.g. WLED 0.15.
// idfVersion: from the firmware's description, "v3.3.6-16-gcc5440f6a2" or "4.4.8.240628".
inline bool dmxgadget_confirms_itself(const char* idfVersion) {
  if (*idfVersion == 'v') {
    idfVersion++;
  }
  return idfVersion[0] >= '1' && idfVersion[0] <= '9' && (idfVersion[0] >= '4' || (idfVersion[1] >= '0' && idfVersion[1] <= '9'));
}

#define DMXGADGET_IMAGE_HEADER_SIZE       36   // so much of a file is needed for dmxgadget_check_image()

// Is this the beginning of firmware that can run here? Returns nullptr if it is, or what is wrong.
// (Whether the rest has arrived complete and unchanged is checked at the end, with the image's checksum.)
inline const char* dmxgadget_check_image(const uint8_t* data, size_t length, size_t fileSize, size_t slotSize, uint16_t chip) {
  if (length < DMXGADGET_IMAGE_HEADER_SIZE || data[0] != 0xe9) {
    return "This file is not firmware for an ESP32. (Arduino IDE: use the file that ends in .ino.bin, not the one ending in .merged.bin.)";
  }
  if ((data[12] | (data[13] << 8)) != chip) {
    return "This firmware is for another type of ESP32.";
  }
  // A bootloader starts with the same byte. Only an application has its description here.
  if (data[32] != 0x32 || data[33] != 0x54 || data[34] != 0xcd || data[35] != 0xab) {
    return "This file is not an application. (Arduino IDE: use the file that ends in .ino.bin, not the bootloader or the one ending in .merged.bin.)";
  }
  if (fileSize > slotSize) {
    return "This firmware is too large for this gadget.";
  }
  return nullptr;
}

#endif
