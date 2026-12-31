// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// The DMXGadget base class: board, status LED, BLE configuration, watchdog, battery. Each
// protocol's gadget class has its own header (DMXNowGadget.h, SACNGadget.h,
// RF24Gadget.h), which needs only that protocol's library.

#ifndef DMXGadget_base_h
#define DMXGadget_base_h

#include <string>
#include <vector>
#include <esp_task_wdt.h>

#include <Adafruit_NeoPixel.h>
#include <BLEConfig.h>
#include <Battery18650Stats.h>

#include "StatusLED.h"

#include "DMXGadget-boards.h"
#include "DMXGadget-slots.h"
#include "DMXGadget-sketch.h"
#include "DMXGadget-update.h"
#include "DimmingCurve.h"


#define DEFAULT_WATCHDOG_SECONDS                20   // restart when loop() has not run for this long
#define SIGNAL_LOSS_BLACKOUT_MAX              3600   // "Signal Loss Blackout Seconds": at most an hour

#define DEFAULT_BLE_CONFIG_DISABLE_SECONDS      60   // Disable BLE configuration after one minute uptime
#define DEFAULT_STATUS_SECONDS                   5   // Print status update every n seconds. Set to zero to disable.
#define DEFAULT_DMX_SLOT                         1
#define DEFAULT_NEW_VALUES_TIMEOUT_MS           25   // waitForNewValues()
// Upper limit of the "LED Count" setting (gadget.maxLedCount, may be raised before setup()).
// Sending one pixel takes ~30 us: 750 pixels take ~22.5 ms, ~44 updates per second, about the
// rate of a full DMX universe. Longer strips cannot follow every DMX frame.
#define DEFAULT_MAX_LED_COUNT                  750

// fatalError() codes: the status LED blinks the code (n blinks, pause), then the gadget restarts.
#define DMXGADGET_ERROR_RADIO_MISSING            2   // nRF24L01 not responding (RF24Gadget); WiFi did not start (DMXNowGadget)
#define DMXGADGET_ERROR_ETHERNET                 3   // Ethernet did not start (SACNGadget)
#define DEFAULT_STATUS_LED_BRIGHTNESS          100   // percent; 0 keeps the status LED off

// Update mode (firmware updates over WiFi) is part of every gadget, unless the sketch has
//   #define DMXGADGET_NO_UPDATE_MODE
// before it includes DMXGadget.h (or DMXNowGadget.h etc.). That saves flash, most of it (about 550 KB)
// with RF24Gadget, which has no other use for WiFi.
#ifdef DMXGADGET_NO_UPDATE_MODE
#define DMXGADGET_UPDATE_MODE                  nullptr
#else
#define DMXGADGET_UPDATE_MODE                  dmxgadget_update_mode
#endif

// Valid ranges for the BLE configuration items. Writes outside these are rejected, and a stored
// value outside them falls back to the default (BLEUIntConfigItem min/max).
#define DMX_ADDRESS_MIN                          1
#define DMX_ADDRESS_MAX                        512
#define UNIVERSE_MIN                             1   // sACN (E1.31) universes 1..63999; DMXNow
#define UNIVERSE_MAX                         63999   //   reserves 64000..65535 the same way
#define WIFI_CHANNEL_MAX                        13   // 2.4 GHz channels 1..13 (14 would need the
                                                     //   WiFi country set to JP)

#define NEOPIXEL_LED_CONFIG   NEO_RGB + NEO_KHZ800   // NEO_GRB / NEO_RGB / NEO_RGBW


class DMXGadget
{
  public:
    // sketchFile and buildTime are for the startup banner. Sketches don't pass them: the gadget
    // classes have default arguments, which are evaluated in the sketch, so they give the sketch's
    // file and compile time.
    DMXGadget(const char* name, dmxgadget_board_t board, unsigned int led_count, const char* sketchFile, const char* buildTime);

    // The arguments are the sketch's own settings, if it has any: setup(), setup(speed),
    // setup(speed, colour), ... They have to be global (or static): Bluetooth clients write to them.
    template <typename... ConfigItems>
    void setup(ConfigItems&... configItems) {
      _updateMode = DMXGADGET_UPDATE_MODE;   // here, because this is compiled as part of the sketch
      _setup({&configItems...});
    }
    void loop();

    // DMX addresses are 1..512. Addresses outside that range read as 0, and so does every address
    // during a blackout (signalLossBlackoutSeconds). getValues() copies slots that belong together:
    // use it rather than several getValue() calls, e.g. for the pixels of a strip.
    uint8_t getValue(unsigned int address) const { return _blackout ? 0 : _receivedValue(address); };
    void getValues(unsigned int startAddress, unsigned int length, void* buffer) const;

    // Signal loss. Without a signal, the values stay as they were last received, and the gadget
    // looks for a transmitter in the background. A sketch that wants something else to happen can
    // look at hasSignal() in loop(), or offer the ready-made setting: setup(gadget.signalLossBlackoutSeconds).
    bool hasSignal() const { return _silentMillis() <= _signalLossMillis(); };
    virtual unsigned long lastReceiveMillis() const = 0;   // millis() when data last arrived

    // False if the receiver has a fault that it could not repair (the radio does not respond, a
    // task hangs). loop() then restarts the gadget. Having no signal is not a fault.
    virtual bool isHealthy() const = 0;

    // True if at least one slot of the universe has changed since the last call of hasNewValues() or
    // waitForNewValues(). Repeated data without a change does not count.
    bool hasNewValues() { return waitForNewValues(0); };

    // The same, but if there is nothing new yet, wait for it, at most timeoutMs. Use it instead of a
    // delay() in loop(), and the outputs follow a change at once. loop() still has to run often, for
    // the status LED and the Bluetooth window: keep timeoutMs at 50 or below.
    bool waitForNewValues(unsigned int timeoutMs = DEFAULT_NEW_VALUES_TIMEOUT_MS);

    void fatalError(unsigned int error_code);

    static BLEConfig config;
    Adafruit_NeoPixel strip;
    Battery18650Stats* battery = nullptr;

    BLEUIntConfigItem dmxAddress;
    BLEUIntConfigItem statusLedBrightness;   // "Status LED Brightness", 0..100 %, 0 = off

    // "Signal Loss Blackout Seconds": 0 = no blackout, hold the last values (default); otherwise the
    // blackout starts after this many seconds without data, but not before hasSignal() is false (sACN:
    // 2.5 s). A blackout means that all channels read as 0 until the signal is back, which suits
    // sketches whose channels are intensities or colours. Only offered over Bluetooth if the sketch
    // passes it to setup(), like its own settings.
    BLEUIntConfigItem signalLossBlackoutSeconds;

    // "Start Count": how often the gadget has started, whatever the reason. After a show, it should match
    // the number of times somebody switched the gadget on; if it is higher, look for a loose battery
    // contact, for example. Writing 0 over Bluetooth resets it; it counts from the next start.
    BLEUIntConfigItem startCount;
    static const char* startReason();   // why the gadget started this time, e.g. "power-on", "brownout"

    // "Update Mode": writing 1 restarts the gadget in update mode (see README). The WiFi network has the
    // gadget's Bluetooth name. Its password is "ota-" and that name, unless the sketch sets another one
    // before setup(): 8 to 63 characters.
    BLEUIntConfigItem updateMode;
    std::string updatePassword;

    // The task watchdog restarts the gadget when loop() has not run for this long (a hang). Set
    // before setup(). 0: DMXGadget leaves the watchdog alone, and the sketch can use it.
    unsigned int watchdogSeconds = DEFAULT_WATCHDOG_SECONDS;

    unsigned int bleConfigDisableSeconds = DEFAULT_BLE_CONFIG_DISABLE_SECONDS;
    unsigned int statusSeconds = DEFAULT_STATUS_SECONDS;
    // Upper limit of the "LED Count" setting; set before setup(). 0: no "LED Count" setting, the
    // strip keeps the count given to the constructor (for sketches laid out per pixel).
    unsigned int maxLedCount = DEFAULT_MAX_LED_COUNT;

    dmxgadget_board_t _board;

  protected:
    // What setup() does. The gadget classes add their own settings, call this one, then start receiving.
    virtual void _setup(std::vector<BLEConfigItem*> configItems);

    // To be called over and over while setup() searches for a network or a transmitter, which can
    // take any time. Blinks the status LED, and restarts the gadget when a Bluetooth client
    // disconnects: new settings (e.g. the universe) are read at the start only.
    void _whileSearching(unsigned int blinkMillis);
    void _checkSignal();
    void _applyBleTimeout();
    unsigned int _bleTimeoutApplied = 0;

    dmxgadget_update_mode_t _updateMode = nullptr;   // nullptr: the sketch does without
    void _runUpdateMode(bool afterCrashes);
    void _checkUpdateRequest();

    static bool _afterCrash();   // did the last run end in a crash or hang?
    void _startWatchdog();
    void _feedWatchdog();
    unsigned long _updateRequestMillis = 0;

    // Slots as they were received, without the blackout.
    virtual uint8_t _receivedValue(unsigned int address) const = 0;
    virtual void _receivedValues(unsigned int startAddress, unsigned int length, void* buffer) const = 0;
    // Without data for this long, the signal counts as lost.
    virtual unsigned long _signalLossMillis() const = 0;
    unsigned long _silentMillis() const;
    volatile bool _blackout = false;

    unsigned int _ledCount;          // 0 if there is no strip, or no pin for it
    bool _stripWithoutPin = false;   // the sketch wants a strip, but the board has no pin for it
    // "LED Count" setting: only for gadgets constructed with a LED count (that count is its
    // default) and maxLedCount > 0, created in setup() once maxLedCount is known. Read at setup(): a change over BLE
    // applies after the next restart. Sketches use strip.numPixels().
    BLEUIntConfigItem* _ledCountItem = nullptr;

    static StatusLED _statusLED;

    // From the receive path, after new slot values are in the buffer: wakes waitForNewValues().
    static void _signalNewValues();
    static SemaphoreHandle_t _newValues;

    unsigned long outputLoopCount = 0;
    unsigned long previousMillis = 0;
    unsigned long previousOutputLoopCount = 0;

    // CPU load per core since the previous call, e.g. "3%/41%" (core 0 / core 1), for the
    // status line. From FreeRTOS run-time statistics (idle task time), which the Arduino core
    // build enables; "n/a" in a build without them.
    const char* _cpuLoad();

    float _getBatteryVolts() { return (battery ? battery->getBatteryVolts() : 0.0); };
    unsigned int _getBatteryChargeLevel() { return(battery ? battery->getBatteryChargeLevel() : 0); };

    std::string _appName;
    const char* _sketchFile;
    const char* _buildTime;

  private:
    esp_task_wdt_user_handle_t _watchdogUser = nullptr;
    uint32_t _cpuIdlePrev[portNUM_PROCESSORS] = {};
    uint32_t _cpuTimePrev = 0;
    char _cpuLoadText[8 * portNUM_PROCESSORS] = "";
};

#endif
