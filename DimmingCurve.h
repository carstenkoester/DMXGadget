// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

/*
  DimmingCurve.h - Dimming curve (gamma) for LEDs, from an 8-bit DMX value to an output level.
  Kept free of Arduino dependencies so it can be unit tested natively (test/).

  The eye is much more sensitive to changes when an LED is dim than when it is bright. A linear fade
  therefore looks too fast at the low end. A gamma of about 2.2 makes it look even, like the fade of a
  light bulb.

    DimmingCurve curve(2.2, 13);

    void setup() {
      ...
      analogWriteResolution(LED_PIN, 13);   // the same number of bits
    }

    void loop() {
      ...
      analogWrite(LED_PIN, curve.convertValue(dmxValue));
    }

  Output bits: 8 (the default) is what analogWrite() uses unless told otherwise, and what NeoPixels
  take. With PWM, use more: with gamma 2.2 and 8 bits, the DMX values 1 to 14 all come out as 0.
  13 bits work on all ESP32 variants, up to about 9.7 kHz, and start at DMX value 4.
  Do not use 14 bits on the ESP32-S3 and -C3: at their highest resolution the PWM hardware cannot stay
  on all the time, and the LED goes dark at DMX value 255.
*/
#ifndef DimmingCurve_h
#define DimmingCurve_h

#include <math.h>
#include <stdint.h>

class DimmingCurve
{
  public:
    // gamma 1.0 is linear. outputBits: 1 to 16.
    explicit DimmingCurve(float gamma = 2.2f, unsigned int outputBits = 8)
      : _maxValue((uint16_t)((1UL << (outputBits < 1 ? 1 : outputBits > 16 ? 16 : outputBits)) - 1))
    {
      setGamma(gamma);
    }

    // Change the curve, e.g. to the value of a setting. A gamma that is not above 0 is taken as 1.0.
    void setGamma(float gamma)
    {
      _gamma = (gamma > 0.0f) ? gamma : 1.0f;
      for (int i = 0; i < 256; i++) {
        _table[i] = (uint16_t)lroundf(powf(i / 255.0f, _gamma) * _maxValue);
      }
    }

    // 0 to 255 in, 0 to maxValue() out
    uint16_t convertValue(uint8_t value) const { return _table[value]; }

    float gamma() const { return _gamma; }
    uint16_t maxValue() const { return _maxValue; }   // 2^outputBits - 1

  private:
    uint16_t _maxValue;
    float _gamma;
    uint16_t _table[256];
};

#endif
