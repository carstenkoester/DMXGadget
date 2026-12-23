// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// DMXGADGET(): defines a gadget whose protocol and board can be set when building.
//
//   DMXGADGET(gadget, DmxNowDmxGadget, "Lantern", DMXGADGET_BOARD_SPARKLE_MOTION_MINI, 30);
//
// is the same as
//
//   DmxNowDmxGadget gadget("Lantern", DMXGADGET_BOARD_SPARKLE_MOTION_MINI, 30);
//
// unless the sketch is built with -DGADGET_CLASS=... (another protocol's class) or
// -DGADGET_BOARD=... (another board). One sketch can then be built for several protocols and boards
// without changing it. The arguments after the board (the LED count) are optional.

#ifndef dmxGadget_sketch_h
#define dmxGadget_sketch_h

#ifdef GADGET_CLASS
#define DMXGADGET_CLASS_OR(cls) GADGET_CLASS
#else
#define DMXGADGET_CLASS_OR(cls) cls
#endif

#ifdef GADGET_BOARD
#define DMXGADGET_BOARD_OR(board) GADGET_BOARD
#else
#define DMXGADGET_BOARD_OR(board) board
#endif

#define DMXGADGET(variable, cls, name, board, ...) \
  DMXGADGET_CLASS_OR(cls) variable(name, DMXGADGET_BOARD_OR(board), ##__VA_ARGS__)

#endif
