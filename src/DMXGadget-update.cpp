// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_flash_partitions.h>
#include <esp_http_server.h>
#include <esp_ota_ops.h>
#include <esp_rom_sys.h>
#include <hal/wdt_hal.h>
#include <nvs_flash.h>

#include "DMXGadget-firmware.h"
#include "DMXGadget-update.h"

/*
 * New firmware on probation
 */
#define PREFERENCES_NAME      "DMXGadget"
#define KEY_CONFIRMED         "confirmed"   // the firmware that has last proved to run
#define KEY_REJECTED          "rejected"    // the firmware that was last given up

static RTC_NOINIT_ATTR dmxgadget_crash_count_t crashCount;
static bool confirmed = false;
static bool startChecked = false;
static bool tooManyCrashes = false;

// A number that tells one build from another: the beginning of its checksum
static uint64_t firmwareId(const esp_app_desc_t& description) {
  uint64_t id;
  memcpy(&id, description.app_elf_sha256, sizeof(id));
  return id;
}

static uint64_t runningFirmwareId() {
  esp_app_desc_t description;
  if (esp_ota_get_partition_description(esp_ota_get_running_partition(), &description) != ESP_OK) {
    return 0;
  }
  return firmwareId(description);
}

static uint64_t storedId(const char* key) {
  Preferences preferences;
  if (!preferences.begin(PREFERENCES_NAME, false)) {   // (read-only would log an error on a new board)
    return 0;
  }
  uint64_t id = preferences.isKey(key) ? preferences.getULong64(key) : 0;
  preferences.end();
  return id;
}

static void storeId(const char* key, uint64_t id) {
  Preferences preferences;
  if (preferences.begin(PREFERENCES_NAME, false)) {
    preferences.putULong64(key, id);
    preferences.end();
  }
}

static const esp_partition_t* otadataPartition() {
  return esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_OTA, nullptr);
}

static bool updatedOverTheAir() {
  const esp_partition_t* otadata = otadataPartition();
  uint32_t sequence[2];
  if (otadata == nullptr ||
      esp_partition_read(otadata, 0, &sequence[0], sizeof(uint32_t)) != ESP_OK ||
      esp_partition_read(otadata, otadata->size / 2, &sequence[1], sizeof(uint32_t)) != ESP_OK) {
    return false;
  }
  return dmxgadget_updated_over_the_air(sequence[0], sequence[1]);
}

// The other slot, if it holds the firmware from before the last update. nullptr: nothing to go back to.
static const esp_partition_t* previousFirmware() {
  const esp_partition_t* other = esp_ota_get_next_update_partition(nullptr);
  esp_app_desc_t description;
  if (other == nullptr || !updatedOverTheAir() || esp_ota_get_partition_description(other, &description) != ESP_OK) {
    return nullptr;
  }
  esp_ota_img_states_t state;
  if (esp_ota_get_state_partition(other, &state) == ESP_OK && (state == ESP_OTA_IMG_ABORTED || state == ESP_OTA_IMG_INVALID)) {
    return nullptr;   // the bootloader has given it up
  }
  uint64_t rejected = storedId(KEY_REJECTED);
  return (rejected != 0 && firmwareId(description) == rejected) ? nullptr : other;
}

// Tells the bootloader that the selected firmware is good. If the power fails halfway, the entry is gone, and
// the other one counts: the firmware that is running now.
static void markSelectedFirmwareValid() {
  const esp_partition_t* otadata = otadataPartition();
  esp_ota_select_entry_t entry[2];
  if (otadata == nullptr ||
      esp_partition_read(otadata, 0, &entry[0], sizeof(entry[0])) != ESP_OK ||
      esp_partition_read(otadata, otadata->size / 2, &entry[1], sizeof(entry[1])) != ESP_OK) {
    return;
  }
  // The higher sequence number counts; an empty entry has 0xffffffff, which becomes 0 here
  int selected = (entry[1].ota_seq + 1 > entry[0].ota_seq + 1) ? 1 : 0;
  size_t offset = selected * (otadata->size / 2);
  entry[selected].ota_state = ESP_OTA_IMG_VALID;
  if (esp_partition_erase_range(otadata, offset, otadata->size / 2) == ESP_OK) {
    esp_partition_write(otadata, offset, &entry[selected], sizeof(entry[selected]));
  }
}

// Makes the next start use the firmware in this slot. False: it is damaged, and nothing has changed.
static bool switchedToOldFirmware = false;
static bool switchTo(const esp_partition_t* slot) {
  esp_app_desc_t description;
  if (esp_ota_set_boot_partition(slot) != ESP_OK) {
    return false;
  }
  if (esp_ota_get_partition_description(slot, &description) == ESP_OK && !dmxgadget_confirms_itself(description.idf_ver)) {
    markSelectedFirmwareValid();
    switchedToOldFirmware = true;
  }
  return true;
}

[[noreturn]] static void restart() {
  if (switchedToOldFirmware) {
    // After a crash of this firmware, WLED 0.15 crashes again and again until the board is switched off and on.
    // A normal restart leaves a part of the chip as it is; the RTC watchdog can reset all of it.
    esp_rom_delay_us(20000);   // for the last characters on the serial port
    wdt_hal_context_t watchdog = RWDT_HAL_CONTEXT_DEFAULT();
    wdt_hal_init(&watchdog, WDT_RWDT, 0, false);
    wdt_hal_write_protect_disable(&watchdog);
    wdt_hal_config_stage(&watchdog, WDT_STAGE0, 1500, WDT_STAGE_ACTION_RESET_RTC);   // about 10 ms
    wdt_hal_enable(&watchdog);
    wdt_hal_write_protect_enable(&watchdog);
    esp_rom_delay_us(1000000);
  }
  esp_restart();
}

bool dmxgadget_can_update() {
  return esp_ota_get_next_update_partition(nullptr) != nullptr;
}

// Did the last run end in a crash or hang?
static bool afterCrash() {
  switch (esp_reset_reason()) {
    case ESP_RST_PANIC:
    case ESP_RST_CPU_LOCKUP:
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:
      return true;
    default:   // power-on and brownout are no crashes: a loose battery contact is not the firmware's fault
      return false;
  }
}

// Counts crashes, and goes back to the previous firmware (and restarts) if this one is new and does not run.
static void checkStart() {
  startChecked = true;
  uint32_t crashes = crashCount.start(afterCrash());
  nvs_flash_init();   // this early, the Arduino core has not done it yet. Does nothing the second time.
  uint64_t id = runningFirmwareId();
  confirmed = (id != 0) && (id == storedId(KEY_CONFIRMED));
  if (crashes < DMXGADGET_MAX_CRASHES) {
    return;
  }

  const esp_partition_t* previous = previousFirmware();
  if (dmxgadget_choose_start(crashes, confirmed, previous != nullptr) == dmxgadget_start_t::PREVIOUS_FIRMWARE) {
    storeId(KEY_REJECTED, id);
    if (switchTo(previous)) {
      esp_rom_printf("The new firmware has crashed %u times: going back to the previous one\n", (unsigned int)crashes);
      crashCount.set(0);
      restart();
    }
  }
  tooManyCrashes = true;
}

// The Arduino core calls this before setup(), and its own version returns false: new firmware is good as
// soon as it starts. Here it is good once it gets to gadget.setup(). If it does not, the bootloader goes
// back to the previous firmware at the next start. (Bootloaders without that feature, such as the one
// that comes with WLED, just start it again: so crashes are counted here, not in gadget.setup().)
extern "C" bool verifyRollbackLater() {
  checkStart();
  return true;
}

bool dmxgadget_check_start() {
  if (!startChecked) {
    checkStart();
  }
  esp_ota_img_states_t state;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK && state == ESP_OTA_IMG_PENDING_VERIFY) {
    esp_ota_mark_app_valid_cancel_rollback();
  }
  if (crashCount.count > 0) {
    Serial.printf("%u crash(es) in a row%s\n", (unsigned int)crashCount.count, confirmed ? "" : ", with new firmware");
  }
  return tooManyCrashes;
}

void dmxgadget_still_running() {
  if (!confirmed && millis() >= DMXGADGET_CONFIRM_SECONDS * 1000UL) {
    confirmed = true;
    uint64_t id = runningFirmwareId();
    if (id != storedId(KEY_CONFIRMED)) {
      storeId(KEY_CONFIRMED, id);
      Serial.printf("New firmware: runs, will be kept\n");
    }
    if (id == storedId(KEY_REJECTED) && id != 0) {
      storeId(KEY_REJECTED, 0);
    }
  }
  if (crashCount.count > 0 && millis() >= DMXGADGET_STABLE_SECONDS * 1000UL) {
    crashCount.set(0);
  }
}

/*
 * Update mode
 */
#define UPDATE_BUFFER_SIZE      4096   // one flash sector
#define UPDATE_TASK_STACK       8192
#define UPDATE_RECEIVE_RETRIES    10   // of 5 seconds each (the web server's default timeout)

static const dmxgadget_update_info_t* updateInfo;
static volatile unsigned long lastRequestMillis;
static volatile bool busy = false;
static volatile bool restartSoon = false;

static const char PAGE_START[] =
  "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"utf-8\">"
  "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>Gadget update</title><style>"
  "body{font:1.1em/1.4 sans-serif;max-width:32em;margin:1em auto;padding:0 1em}"
  "button,input{font:inherit;margin:.4em 0;max-width:100%}button{padding:.4em 1em}progress{width:100%}"
  "#m{font-weight:bold}hr{margin:1.5em 0}</style></head><body>";

static const char PAGE_FORM[] =
  "<p>New firmware (a <code>.bin</code> file):<br><input type=\"file\" id=\"f\" accept=\".bin\"><br>"
  "<button id=\"u\">Update</button><p><progress id=\"p\" value=\"0\" hidden></progress><p id=\"m\"></p>"
  "<p>All settings are kept. Leave the gadget switched on until this page says that it is done. "
  "If the new firmware does not run, the gadget goes back to the present one after three attempts.<hr>";

static const char PAGE_PREVIOUS[] =
  "<p><button id=\"b\">Go back to the previous firmware</button><br>The one from before the last update.";

static const char PAGE_END[] =
  "<p><button id=\"r\">Leave update mode</button><br>Nothing is changed.<script>"
  "const $=i=>document.getElementById(i),all=d=>document.querySelectorAll('button,input').forEach(e=>e.disabled=d);"
  "function send(url,body){const x=new XMLHttpRequest();all(true);$('m').textContent='';"
  "x.upload.onprogress=e=>{if(body){$('p').hidden=false;$('p').max=e.total;$('p').value=e.loaded;"
  "$('m').textContent=e.loaded<e.total?'Sending: '+Math.floor(100*e.loaded/e.total)+' %':'Checking ...'}};"
  "x.onload=()=>{$('p').hidden=true;$('m').textContent=x.responseText;if(x.status!=200)all(false)};"
  "x.onerror=()=>{$('p').hidden=true;$('m').textContent='The connection was lost. Are you still in the gadget\\'s WiFi network? Nothing has changed unless the gadget has restarted.';all(false)};"
  "x.open('POST',url);x.send(body)}"
  "$('u').onclick=()=>{const f=$('f').files[0];if(f)send('/update',f);else $('m').textContent='Please choose a file first.'};"
  "if($('b'))$('b').onclick=()=>send('/previous');$('r').onclick=()=>send('/restart');"
  "</script></body></html>";

static std::string htmlText(const std::string& text) {
  std::string html;
  for (char c : text) {
    if (c == '<') {
      html += "&lt;";
    } else if (c == '&') {
      html += "&amp;";
    } else {
      html += c;
    }
  }
  return html;
}

static esp_err_t answer(httpd_req_t* request, bool ok, const char* text) {
  Serial.printf("Update mode: %s\n", text);
  httpd_resp_set_type(request, "text/plain");
  if (!ok) {
    httpd_resp_set_status(request, "400 Bad Request");
  }
  return httpd_resp_sendstr(request, text);
}

static esp_err_t onPage(httpd_req_t* request) {
  lastRequestMillis = millis();
  std::string head = "<h1>" + htmlText(updateInfo->name) + "</h1><p>";
  head += updateInfo->afterCrashes
    ? "The gadget is in <b>update mode</b> because its firmware has crashed several times in a row."
    : "The gadget is in <b>update mode</b>.";
  head += " It does not receive DMX until it restarts.<p>Firmware now: " + htmlText(updateInfo->firmware);
  httpd_resp_set_type(request, "text/html");
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
  httpd_resp_sendstr_chunk(request, PAGE_START);
  httpd_resp_sendstr_chunk(request, head.c_str());
  httpd_resp_sendstr_chunk(request, PAGE_FORM);
  if (previousFirmware() != nullptr) {
    httpd_resp_sendstr_chunk(request, PAGE_PREVIOUS);
  }
  httpd_resp_sendstr_chunk(request, PAGE_END);
  return httpd_resp_sendstr_chunk(request, nullptr);
}

// Fills the buffer, or as much of it as there is left of the request. Returns 0 if the connection is gone.
static size_t receive(httpd_req_t* request, uint8_t* buffer, size_t left) {
  size_t wanted = min(left, (size_t)UPDATE_BUFFER_SIZE);
  size_t have = 0;
  int retries = UPDATE_RECEIVE_RETRIES;
  while (have < wanted) {
    int n = httpd_req_recv(request, (char*)buffer + have, wanted - have);
    if (n > 0) {
      have += n;
      retries = UPDATE_RECEIVE_RETRIES;
    } else if (n != HTTPD_SOCK_ERR_TIMEOUT || --retries == 0) {
      return 0;
    }
  }
  return have;
}

// The request's body is the file as it is (no form encoding): curl -T firmware.bin -X POST http://192.168.4.1/update
static esp_err_t onUpdate(httpd_req_t* request) {
  const esp_partition_t* slot = esp_ota_get_next_update_partition(nullptr);
  size_t left = request->content_len;
  const char* problem = (left == 0) ? "The file is empty." : nullptr;
  esp_ota_handle_t handle = 0;
  bool started = false;

  uint8_t* buffer = (uint8_t*)malloc(UPDATE_BUFFER_SIZE);
  if (buffer == nullptr) {
    return ESP_FAIL;
  }
  busy = true;
  Serial.printf("Update mode: receiving %u bytes\n", (unsigned int)left);

  while (left > 0) {
    size_t n = receive(request, buffer, left);
    if (n == 0) {
      Serial.printf("Update mode: the connection was lost, nothing has changed\n");
      if (started) {
        esp_ota_abort(handle);
      }
      free(buffer);
      lastRequestMillis = millis();
      busy = false;
      return ESP_FAIL;
    }
    left -= n;
    if (!started && problem == nullptr) {
      problem = dmxgadget_check_image(buffer, n, request->content_len, slot->size, CONFIG_IDF_FIRMWARE_CHIP_ID);
      if (problem == nullptr) {
        started = (esp_ota_begin(slot, OTA_WITH_SEQUENTIAL_WRITES, &handle) == ESP_OK);
        problem = started ? nullptr : "The gadget could not prepare its memory for the update.";
      }
    }
    // After a problem, the rest is read all the same: browsers show the answer only then.
    if (problem == nullptr && esp_ota_write(handle, buffer, n) != ESP_OK) {
      problem = "The gadget could not write the new firmware to its memory.";
    }
  }
  free(buffer);

  if (problem != nullptr) {
    if (started) {
      esp_ota_abort(handle);
    }
  } else if (esp_ota_end(handle) != ESP_OK) {
    problem = "The file is damaged or incomplete.";
  } else if (!switchTo(slot)) {
    problem = "The gadget could not switch to the new firmware.";
  }

  lastRequestMillis = millis();
  busy = false;
  if (problem != nullptr) {
    return answer(request, false, (std::string(problem) + " Nothing has changed.").c_str());
  }
  restartSoon = true;
  return answer(request, true, "Done. The gadget restarts with the new firmware.");
}

static esp_err_t onPrevious(httpd_req_t* request) {
  lastRequestMillis = millis();
  const esp_partition_t* previous = previousFirmware();
  if (previous == nullptr || !switchTo(previous)) {
    return answer(request, false, "There is no usable previous firmware. Nothing has changed.");
  }
  restartSoon = true;
  return answer(request, true, "Done. The gadget restarts with the previous firmware.");
}

static esp_err_t onRestart(httpd_req_t* request) {
  restartSoon = true;
  return answer(request, true, "The gadget restarts.");
}

static bool startWebServer() {
  httpd_handle_t server = nullptr;
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.stack_size = UPDATE_TASK_STACK;
  config.lru_purge_enable = true;   // browsers keep connections open
  if (httpd_start(&server, &config) != ESP_OK) {
    return false;
  }
  const httpd_uri_t handlers[] = {
    { .uri = "/",         .method = HTTP_GET,  .handler = onPage },
    { .uri = "/update",   .method = HTTP_POST, .handler = onUpdate },
    { .uri = "/previous", .method = HTTP_POST, .handler = onPrevious },
    { .uri = "/restart",  .method = HTTP_POST, .handler = onRestart },
  };
  for (const httpd_uri_t& handler : handlers) {
    httpd_register_uri_handler(server, &handler);
  }
  return true;
}

void dmxgadget_update_mode(const dmxgadget_update_info_t& info) {
  updateInfo = &info;
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  if (WiFi.softAP(info.name.c_str(), info.password.c_str()) && startWebServer()) {
    Serial.printf("Update mode: join the WiFi network \"%s\", password \"%s\", and open http://%s\n",
      info.name.c_str(), info.password.c_str(), WiFi.softAPIP().toString().c_str());
    lastRequestMillis = millis();
    bool unused = false;
    while (!restartSoon && !unused) {
      info.whileWaiting();
      delay(20);
      // Read the time of the last request first: one in between would be newer than "now"
      unsigned long last = lastRequestMillis;
      unused = !busy && millis() - last > DMXGADGET_UPDATE_TIMEOUT_SECONDS * 1000UL;
    }
  } else {
    Serial.printf("Update mode: the WiFi network could not be started\n");
  }
  Serial.printf("Leaving update mode\n");
  for (int i = 0; i < 50; i++) {   // one second, for the answer to arrive
    info.whileWaiting();
    delay(20);
  }
  Serial.flush();
  restart();
}
