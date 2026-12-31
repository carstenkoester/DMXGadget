// SPDX-License-Identifier: 0BSD
// Example code: use, copy and change it freely, no conditions (see examples/LICENSE).

/*
 * DMXGadget NeoPixel colour: a NeoPixel strip shows one colour from three DMX channels
 * (red, green, blue starting at the configured DMX address).
 *
 * The strip is on the NeoPixel data pin of the board selected in the Arduino IDE (DMXGadget-boards.h). For
 * a board without one, or another pin: DMXGADGET_BOARD_DEFAULT.withNeoPixel(pin). DMXGadget sets the
 * strip up (gadget.strip is an Adafruit_NeoPixel). Pixel order: NEOPIXEL_LED_CONFIG in DMXGadget-base.h.
 * Configurable over Bluetooth LE for 60 s after power-up as "Color-xxxxxx".
 * Arduino IDE: on boards with 4 MB flash, choose Tools > Partition Scheme > Minimal SPIFFS (1.9MB APP with
 * OTA). The default scheme is too small ("Sketch too big").
 */
#include <DMXNowGadget.h>   // or SACNGadget.h / RF24Gadget.h (see the Dimmer example)

#define LED_COUNT  30   // default of the "LED Count" setting (BLE)

DMXNowGadget gadget("Color", DMXGADGET_BOARD_DEFAULT, LED_COUNT);

void setup() {
  gadget.setup(gadget.signalLossBlackoutSeconds);
}

void loop() {
  uint8_t rgb[3];

  gadget.loop();
  gadget.waitForNewValues();   // returns when a DMX value changes, or after 25 ms
  gadget.getValues(gadget.dmxAddress.value(), sizeof(rgb), rgb);
  gadget.strip.fill(gadget.strip.Color(rgb[0], rgb[1], rgb[2]));
  gadget.strip.show();
}
