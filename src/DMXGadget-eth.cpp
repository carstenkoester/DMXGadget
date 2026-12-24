// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// Ethernet bring-up for boards with wired Ethernet (see dmxgadget_board_eth_t). Only linked
// when a board definition that uses one of these functions is referenced.

#include "DMXGadget-boards.h"
#include <ETH.h>
#include <SPI.h>

NetworkInterface* dmxgadget_eth_begin_w5500(const dmxgadget_board_eth_t& eth)
{
  SPI.begin(eth.sclk, eth.miso, eth.mosi, eth.cs);
  if (!ETH.begin(ETH_PHY_W5500, 1, eth.cs, eth.irq, eth.rst, SPI)) {
    return nullptr;
  }
  return &ETH;
}

NetworkInterface* dmxgadget_eth_begin_internal(const dmxgadget_board_eth_t& eth)
{
  (void)eth;
  if (!ETH.begin()) {   // false unless the board variant defines the PHY
    return nullptr;
  }
  return &ETH;
}
