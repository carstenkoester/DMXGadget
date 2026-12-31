# DMXGadget

Small DMX-controlled ESP32 props, costume and set pieces for theater (LED candles, flame bulbs, wall
sconces, chandeliers, NeoPixel strips, ...), with everything except the output handled by the library.

A DMXGadget sketch only drives its outputs. Receiving DMX wirelessly, configuration, status
indication, the watchdog and battery monitoring are done for it:

```cpp
#include <DMXNowGadget.h>

DMXNowGadget gadget("Candle");   // uses the pins of the board selected in the IDE

void setup() { gadget.setup(); }

void loop() {
  gadget.loop();
  gadget.waitForNewValues();
  analogWrite(LED_PIN, gadget.getValue(gadget.dmxAddress.value()));
}
```

DMXGadget is part of [dmx-gadgets](https://github.com/carstenkoester/dmx-gadgets): look there for
complete, buildable props and transmitters, parts lists, setup guides and measurements.

## Protocols

The protocol is chosen at compile time by the gadget class (it usually depends on the hardware):

```mermaid
flowchart TD
    sketch["Your sketch<br/>(drives the outputs)"] --> gadget
    gadget["DMXNowGadget / SACNGadget / RF24Gadget<br/>(board table, status LED, watchdog, battery)"]
    gadget --> dmxnow["DMXNow<br/>(ESP-NOW)"]
    gadget --> sacn["sACN<br/>(WiFi or Ethernet)"]
    gadget --> wdmx["WirelessDMXReceiver<br/>(nRF24L01)"]
    gadget --> ble["BLEConfig<br/>(settings over Bluetooth LE)"]
```

| Class | Receives | From | Configurable over BLE |
|---|---|---|---|
| `DMXNowGadget` | [DMXNow](https://github.com/carstenkoester/DMXNow) (ESP-NOW, a whole universe per packet) | a DMXNow transmitter (e.g. sACN over Ethernet in, DMXNow out) | DMX Address, DMX Universe, Wifi Channel |
| `SACNGadget` | sACN (E1.31) over WiFi, or over wired Ethernet on boards that have it | any lighting console or software that sends sACN, through a WiFi access point or the network | DMX Address, DMX Universe, Wifi SSID, Wifi Passphrase (write-only; WiFi only) |
| `RF24Gadget` | [nRF24L01 wireless DMX](https://github.com/carstenkoester/WirelessDMXReceiver) | inexpensive commercial 2.4 GHz wireless DMX transmitters; needs an nRF24L01 module | DMX Address, Radio ID |

`DMXNowGadget` listens to universe 1, the DMXNow transmitter's default (defined in DMXNow). Its
"Wifi Channel" setting is 0 by default: at every boot it scans channels 1-13 until it hears a
transmitter sending its universe (a few seconds), so a gadget with default settings finds a
transmitter on any channel. Set 1-13 to fix the channel instead.

All three also have "Status LED Brightness" and "Start Count" ("LED Count" too with a NeoPixel strip, see below), plus any settings the sketch adds.

`SACNGadget` uses wired Ethernet when the board definition has it (`DMXGADGET_BOARD_WAVESHARE_ESP32_S3_ETH`,
`DMXGADGET_BOARD_OLIMEX_ESP32_POE_ISO`; build the Olimex with the core's `esp32-poe-iso` board), and WiFi
otherwise, including on the same hardware with `.withoutEthernet()` (see [Boards](#boards)).

Each class has its own header, which needs only that protocol's library: `DMXNowGadget.h`
(DMXNow), `SACNGadget.h` (sACN), `RF24Gadget.h` (WirelessDMXReceiver + RF24). `DMXGadget.h`
includes all three and needs all of those libraries.

All three offer the same interface to the sketch: `getValue(address)` and
`getValues(startAddress, length, buffer)` with DMX addresses 1 to 512 (reads outside the
universe return 0), so a sketch can switch protocols by changing the class name.

To build one sketch for several protocols or boards without editing it, define the gadget with
`DMXGADGET(gadget, DMXNowGadget, "Candle", DMXGADGET_BOARD_SPARKLE_MOTION_MINI)`. It is the same as the
definition above, but `-DGADGET_CLASS=...` and `-DGADGET_BOARD=...` can replace the class and the board.

To follow changes without delay, call `waitForNewValues()` in `loop()` instead of `delay()`:

```cpp
void loop() {
  gadget.loop();
  gadget.waitForNewValues();   // returns when a slot changes, or after 25 ms
  analogWrite(LED_PIN, gadget.getValue(gadget.dmxAddress.value()));
}
```

`waitForNewValues(timeoutMs)` returns true if at least one slot of the universe has changed since the
last call; `hasNewValues()` is the same without waiting. A sketch with a rhythm of its own (a flicker,
a moving dot) keeps its `delay()` or `millis()` timing and simply reads the values.

## What the library does

- **Configuration over Bluetooth LE** for the first 60 s after power-up (longer while a client is
  connected; `gadget.bleConfigDisableSeconds`), with [BLEConfig](https://github.com/carstenkoester/BLEConfig). The gadget's DMX
  address and protocol settings are built in; a sketch adds its own settings by passing
  them to `setup()`, as many as it has:

  ```cpp
  BLEUIntConfigItem numGroups("LED Groups", 4, 1, 170);
  void setup() { gadget.setup(numGroups); }
  ```

  Settings are stored in flash. BLE is switched off when the window closes, so it does not
  compete with WiFi/ESP-NOW for the radio during the show.
- **Status LED**: shows scanning, receiving and configuration states on the board's status LED
  or status NeoPixel. Fatal errors blink a code (n blinks, pause), then the board restarts:
  2 blinks = the nRF24L01 does not respond (RF24Gadget), 3 blinks = Ethernet did not start
  (SACNGadget). The BLE setting "Status LED
  Brightness" (0-100 %, default 100) dims it; 0 keeps it off in every state, for a dark stage.
  Power and charge LEDs that software cannot switch stay on (tape).
- **Searching**: `setup()` returns once the gadget receives data. Until then it keeps searching for a
  network, source or transmitter, with all protocols, and stays configurable over Bluetooth. When the
  Bluetooth client disconnects, it restarts to use the new settings.
- **Signal loss**, also for hours, is normal: a costume may have no reception outside the stage. The values
  stay as they were last received, `loop()` keeps running, and the gadget goes on within a second when it is
  back in range. After 15 s it also searches for another transmitter, in the background (DMXNow, RF24).
  It does not restart. For something other than holding the last values:

  - `gadget.setup(gadget.signalLossBlackoutSeconds)` offers the BLE setting "Signal Loss Blackout
    Seconds": after that many seconds without data, all channels read as 0 until the signal is back.
    0 = no blackout (default); with sACN it takes at least 2.5 s. Use it in sketches whose channels are
    intensities or colours. Very short times need good reception: with 1 and many lost packets, the
    prop may flicker.
  - or look at `gadget.hasSignal()` in `loop()` and do what suits the prop.
- **Watchdog and faults**: the gadget restarts when `loop()` has not run for 20 s, and when the
  receiver has a fault that it cannot repair, e.g. the nRF24L01 module stops responding. DMXGadget
  sets up the ESP32 task watchdog for this. `gadget.watchdogSeconds` changes the time; set it to 0
  before `setup()` if your sketch uses the watchdog itself.
- **Start counter**: the BLE item "Start Count" counts every start of the gadget, whatever the reason. Write 0
  before a show, and compare afterwards: more starts than times somebody switched the gadget on point to a
  hardware problem, such as a loose battery contact. (Switching it on to read the counter counts too, and so
  does the restart that uploads or changed settings may cause.) The serial port also shows why the gadget
  started: power-on, brownout, watchdog, crash, ...
- **Updates over WiFi**, for gadgets that are hard to reach or have no USB port, and a way back when new
  firmware does not run: see [Update mode](#update-mode).
- **Battery monitoring** on boards with a battery voltage pin (Huzzah32, Feather ESP32 V2).
- **NeoPixel strip**: with a LED count in the constructor, `gadget.strip` is an
  `Adafruit_NeoPixel` on the board's NeoPixel data pin, ready to use. The count is also a BLE
  setting, "LED Count" (default: the constructor's count; applies after a restart), so one
  firmware fits strips of different lengths; sketches use `strip.numPixels()`. Its upper limit
  is `gadget.maxLedCount`, 750 by default: sending a pixel takes ~30 us, so 750 pixels take
  ~22.5 ms (~44 updates per second, about the rate of a full DMX universe), and longer strips
  cannot follow every DMX frame. Set `maxLedCount` before `setup()` to allow more, or to 0 for
  no "LED Count" setting (sketches laid out per pixel). If the board definition has no NeoPixel data
  pin, the gadget says so on the serial port at the start, and the strip has 0 pixels.
- **Dimming curve** for LEDs (`DimmingCurve`), so that fades look even and start smoothly:
  `DimmingCurve curve(2.2, 13)` (gamma, output bits), then `curve.convertValue(value)`. The default is
  8 output bits, which suits `analogWrite()` as it is and NeoPixels; for PWM, 13 bits with
  `analogWriteResolution()` keep the low end (see the `Dimmer` example).
- **Status line** on the serial port every 5 s: reception counters, errors, CPU load per core, battery, BLE state, starts.

## Update mode

New firmware can be installed without a cable. There is no need for a WiFi network at the venue: the gadget
opens its own one.

1. Write 1 to the Bluetooth setting "Update Mode". The gadget restarts, and its status LED is on with
   a short gap every 1.7 s. It receives no DMX now, and the LEDs of the prop stay dark.
2. Join its WiFi network with a phone or computer. It has the gadget's Bluetooth name, e.g.
   `Candle-0a1b2c`, and the password is `ota-` and that name: `ota-Candle-0a1b2c`. Phones may warn that this network has no
   internet access: stay connected.
3. Open <http://192.168.4.1>, choose the new firmware and press "Update". It takes about half a minute. All
   settings are kept.

The firmware file is the one ending in `.ino.bin` that the Arduino IDE writes with Sketch > Export Compiled Binary (not
the one ending in `.merged.bin`), or `.pio/build/<env>/firmware.bin` with PlatformIO. From a script:
`curl -T firmware.bin -X POST http://192.168.4.1/update`. Files that are damaged, too large or for another type
of ESP32 are refused. After 10 minutes without a visitor, the gadget starts normally again.

**When firmware does not run:** after three crashes or hangs in a row, new firmware that has never run for 30 s is
given up, and the gadget goes back to the firmware from before the update. Firmware that did run before starts
update mode instead. (A run of 5 minutes ends a row of crashes, so that a rare crash does not
darken a show. Firmware installed over USB has nothing to go back to, and starts update mode.)

**WLED:** a gadget can be installed on a board that runs WLED with WLED's own update page (if WLED refuses the
file, tick "Ignore firmware validation"). The way back is a button on the
gadget's page as long as WLED is the previous firmware, or WLED's `.bin` file at any time. Flash with
WLED's partition layout has 1.5 MB for each firmware, and gadgets fit.

**In the sketch:**

- `gadget.updatePassword = "something else";` before `gadget.setup()` sets another password (8 to 63
  characters). The default one keeps passers-by out, not somebody who has read this page; the network only exists in
  update mode.
- `#define DMXGADGET_NO_UPDATE_MODE` before the `#include` leaves update mode out. That saves about 140 KB of flash, and
  530 KB with RF24Gadget, which has no other use for WiFi.
- Call `gadget.setup()` early in `setup()`: the watchdog starts there. If new firmware hangs before it, switch the
  gadget off and on, and the previous firmware is back.

## Boards

Pin assignments come from a small board table (`src/DMXGadget-boards.h`). If the sketch names no board,
the gadget uses the one selected in the Arduino IDE (Tools > Board) or in PlatformIO:

| Board | Constant | Found by itself |
|---|---|---|
| Adafruit Sparkle Motion Mini | `DMXGADGET_BOARD_SPARKLE_MOTION_MINI` | yes (Arduino IDE; PlatformIO has no entry for it) |
| Adafruit Sparkle Motion | `DMXGADGET_BOARD_SPARKLE_MOTION` | yes (Arduino IDE; PlatformIO has no entry for it) |
| Adafruit HUZZAH32 Feather | `DMXGADGET_BOARD_HUZZAH32` | yes |
| HUZZAH32 with nRF24L01 adapter | `DMXGADGET_BOARD_HUZZAH32_RF24` | no |
| HUZZAH32 with PropMaker FeatherWing and nRF24L01 adapter | `DMXGADGET_BOARD_HUZZAH32_PROPMAKER_RF24` | no |
| Adafruit Feather ESP32 V2 | `DMXGADGET_BOARD_FEATHER_ESP32_V2` | yes |
| Seeed XIAO ESP32-S3 | `DMXGADGET_BOARD_XIAO_ESP32S3` | yes |
| Waveshare ESP32-S3-ETH (W5500 Ethernet) | `DMXGADGET_BOARD_WAVESHARE_ESP32_S3_ETH` | no |
| Olimex ESP32-POE-ISO (LAN8720 Ethernet) | `DMXGADGET_BOARD_OLIMEX_ESP32_POE_ISO` | yes |

For the other ones, name the board after the gadget's name:

```cpp
DMXNowGadget gadget("Candle", DMXGADGET_BOARD_WAVESHARE_ESP32_S3_ETH);
```

A LED count comes after the board; `DMXGADGET_BOARD_DEFAULT` is the selected board:

```cpp
DMXNowGadget gadget("Color", DMXGADGET_BOARD_DEFAULT, 30);
```

To use a board a little differently, change its definition on the spot. These can be combined:

| | |
|---|---|
| `.withoutStatusLed()`, `.withStatusLed(pin)` | no status LED, or one on another pin |
| `.withNeoPixel(dataPin)`, `.withNeoPixel(dataPin, powerPin)` | the NeoPixel strip on another pin, or on a board without a pin for it |
| `.withoutEthernet()` | sACN over WiFi on a board that has Ethernet |

```cpp
DMXNowGadget gadget("Color", DMXGADGET_BOARD_XIAO_ESP32S3.withoutStatusLed().withNeoPixel(5), 30);
```

The nRF24L01 is expected on CE = GPIO 25, CSN = GPIO 4 and the default SPI pins (see the adapter
PCB in WirelessDMXReceiver).

## Examples

- [`Dimmer`](examples/Dimmer/Dimmer.ino): one PWM LED follows one DMX channel.
- [`NeoPixelColor`](examples/NeoPixelColor/NeoPixelColor.ino): a NeoPixel strip shows the colour of
  three DMX channels.

## Installation

Needs the Arduino ESP32 core **3.3 or later** (DMXNow uses ESP-NOW v2 packets).

- **Arduino IDE**: install DMXGadget from the Library Manager, and let it install the libraries it
  needs when it asks (among them [BLEConfig](https://github.com/carstenkoester/BLEConfig),
  [DMXNow](https://github.com/carstenkoester/DMXNow) and
  [WirelessDMXReceiver](https://github.com/carstenkoester/WirelessDMXReceiver)). Choose
  Tools > Partition Scheme > Minimal SPIFFS (1.9MB APP with OTA), or on boards with 8 MB flash the default one with
  "3MB APP": a gadget is about 1.35 MB, and the default scheme of 4 MB boards has only 1.25 MB for it ("Sketch too big").
  Schemes without OTA work too, but without [update mode](#update-mode).
- **PlatformIO**: `lib_deps = carstenkoester/DMXGadget@^2.1.0` (pulls in the
  rest) and a platform with the Arduino ESP32 core 3.3+
  such as [pioarduino](https://github.com/pioarduino/platform-espressif32).

## License

The library is licensed under the [Mozilla Public License 2.0](LICENSE) (MPL-2.0): use it in
any project, open source or not. If you distribute changed versions of the library's own files,
those files stay under the MPL.

The examples in [`examples/`](examples/) are licensed under [0BSD](examples/LICENSE): copy them
into your own sketches and change them freely, without any conditions.
