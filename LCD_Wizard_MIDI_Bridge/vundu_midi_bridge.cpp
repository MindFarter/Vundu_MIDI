/*
 * ===========================================================================
 *  Vundu MIDI Bridge for LCD Wizard  -  v1.0.1
 *  Custom code file for ESP32-S3 boards (Arduino export)
 * ===========================================================================
 *
 *  Turns an LCD Wizard board into a MIDI bridge:
 *
 *    Instrument --> 5-pin DIN MIDI IN --> H11L1 --> ESP32-S3 --+--> 5-pin DIN MIDI OUT --> computer
 *                                                              |    (DIN-to-USB MIDI cable)
 *                                                              +--> Wi-Fi (UDP) -----------> computer
 *
 *  It is written for the Vundu_MIDI server (a studio-console effects server)
 *  but the DIN pass-through works with any MIDI gear.
 *
 *  - MIDI THRU: every message from MIDI IN is repeated on MIDI OUT within
 *    about a millisecond, by its own task, so screen drawing never delays notes.
 *    SysEx, clock and running status are handled.
 *  - Wi-Fi: uses the network your LCD Wizard design joins. It registers the board
 *    with the Vundu_MIDI server, shows the server's current preset, and can send
 *    the notes over Wi-Fi as well as (or instead of) the cable.
 *  - Screen: optional. Add widgets / variables with the names listed in the
 *    README and they update by themselves. Leave them out and the file still
 *    builds and works.
 *  - Buttons: optional "Call function" actions for Panic, next / previous
 *    preset and the route (cable / Wi-Fi / both).
 *
 *  HOW TO USE (full guide in README.md):
 *    1. LCD Wizard: File > Project settings > Your own code >
 *       tick "My own code: setup and loop hooks".
 *    2. Export for Arduino. Copy this file into the sketch folder, next to the .ino.
 *    3. Set MIDI_RX_PIN and MIDI_TX_PIN below (and MIDI_SERVER_HOST for Wi-Fi).
 *    4. Build and flash.
 *
 *  MIT License - Copyright (c) 2026 Vundu_MIDI contributors.
 *  Permission is hereby granted, free of charge, to any person obtaining a copy
 *  of this software to deal in it without restriction, including the rights to
 *  use, copy, modify, merge, publish, distribute, sublicense and/or sell copies,
 *  subject to including this notice. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT
 *  WARRANTY OF ANY KIND.
 * ===========================================================================
 */

// ===========================================================================
//  SETTINGS - change these for your board and network
// ===========================================================================

// --- MIDI pins (REQUIRED) ----------------------------------------------------
// GPIOs wired to your MIDI PCB. Pick two pins your board leaves free (see the
// board's page on lcdwizard.com). -1 = not set: the bridge will not start and
// tells you so on the serial monitor and on screen.
#define MIDI_RX_PIN        -1    // from the H11L1 output (MIDI IN)
#define MIDI_TX_PIN        -1    // to the MIDI OUT socket circuit
#define MIDI_UART_NUM       1    // hardware UART 1 or 2 (0 is usually the serial monitor)
#define MIDI_LED_PIN       -1    // optional activity LED, -1 = none
#define MIDI_LED_ACTIVE_LOW 0    // 1 if the LED lights when the pin is LOW

// --- Vundu_MIDI server (optional, for Wi-Fi) ----------------------------------
// The computer running Vundu_MIDI. Use the LAN address it prints at start-up,
// e.g. "192.168.1.50". Leave "" to use the bridge without Wi-Fi.
#define MIDI_SERVER_HOST       ""
#define MIDI_SERVER_HTTP_PORT  5080  // Vundu_MIDI web / API port
#define MIDI_SERVER_UDP_PORT   5005  // Vundu_MIDI UDP MIDI port

// --- Route: where the notes go --------------------------------------------------
// 0 = Cable only  (MIDI OUT socket -> DIN-to-USB cable -> computer)   <- default
// 1 = Wi-Fi only  (sent over the network; MIDI OUT stays quiet)
// 2 = Both        (only if the cable goes to something else, otherwise
//                  the server hears every note twice)
// The route can also be changed on screen; the choice is remembered.
#define MIDI_DEFAULT_ROUTE  0

// --- Wi-Fi (only if your design has no Wi-Fi of its own) -------------------------
// Normally leave these empty and add LCD Wizard's "WiFi Setup" or "WiFi by phone"
// widget to the design instead. If set, the bridge joins this network itself
// when the design has not connected after 10 seconds.
#define MIDI_WIFI_SSID  ""
#define MIDI_WIFI_PASS  ""

// --- Other -----------------------------------------------------------------------
#define MIDI_BRIDGE_NAME     "LCD Wizard MIDI Bridge"  // name shown on the server
#define MIDI_PRESET_CHANNEL  1   // MIDI channel used for the preset buttons (1-16)
#define MIDI_BRIDGE_LOG      1   // 1 = messages on the serial monitor
// 1 = this file defines user_setup() / user_loop(). Set 0 if you already have
// your own hooks, and call midi_bridge_begin() / midi_bridge_loop() from them
// (declare them first with: void midi_bridge_begin(); void midi_bridge_loop();).
#define MIDI_BRIDGE_DEFINE_HOOKS 1

// ===========================================================================
//  END OF SETTINGS
// ===========================================================================

#define MIDI_BRIDGE_VERSION "1.0.1"

#include <stdint.h>
#include <string.h>
#include <stdio.h>

// ---------------------------------------------------------------------------
//  MIDI stream parser (plain C++, no Arduino needed)
//  Splits a byte stream into complete messages. Real-time bytes may arrive
//  inside other messages and are reported on their own. SysEx bytes are
//  passed through one by one so they can be forwarded as they arrive.
// ---------------------------------------------------------------------------
enum MidiEventKind : uint8_t { MIDI_EV_MESSAGE, MIDI_EV_REALTIME, MIDI_EV_SYSEX_BYTE };

struct MidiEvent {
  MidiEventKind kind;
  uint8_t len;        // bytes in data[] (1-3)
  uint8_t data[3];
};

class MidiStreamParser {
 public:
  // Returns true when `ev` was filled in.
  bool feed(uint8_t b, MidiEvent &ev) {
    if (b >= 0xF8) {                       // real-time: clock, start, stop...
      if (b == 0xF9 || b == 0xFD) return false;  // undefined
      ev.kind = MIDI_EV_REALTIME; ev.len = 1; ev.data[0] = b;
      return true;
    }
    if (b == 0xF0) {                       // SysEx start
      inSysex_ = true; status_ = 0; common_ = 0; count_ = 0;
      ev.kind = MIDI_EV_SYSEX_BYTE; ev.len = 1; ev.data[0] = b;
      return true;
    }
    if (inSysex_) {
      if (b == 0xF7 || b < 0x80) {         // SysEx data or end
        if (b == 0xF7) inSysex_ = false;
        ev.kind = MIDI_EV_SYSEX_BYTE; ev.len = 1; ev.data[0] = b;
        return true;
      }
      inSysex_ = false;                    // any other status ends SysEx
    }
    if (b & 0x80) {                        // status byte
      count_ = 0;
      if (b < 0xF0) {                      // channel message: running status allowed
        status_ = b; common_ = 0;          // (an unfinished system message is dropped)
        need_ = ((b & 0xF0) == 0xC0 || (b & 0xF0) == 0xD0) ? 1 : 2;
        return false;
      }
      // system common (cancels running status)
      status_ = 0;
      switch (b) {
        case 0xF1: case 0xF3: common_ = b; need_ = 1; return false;
        case 0xF2:            common_ = b; need_ = 2; return false;
        case 0xF6:            ev.kind = MIDI_EV_MESSAGE; ev.len = 1; ev.data[0] = b; common_ = 0; return true;
        default:              common_ = 0; return false;   // F4, F5, stray F7
      }
    }
    // data byte
    uint8_t st = status_ ? status_ : common_;
    if (!st) return false;                 // no status yet: ignore
    data_[count_++] = b;
    if (count_ < need_) return false;
    ev.kind = MIDI_EV_MESSAGE;
    ev.len = need_ + 1;
    ev.data[0] = st; ev.data[1] = data_[0]; ev.data[2] = need_ == 2 ? data_[1] : 0;
    count_ = 0;
    if (!status_) common_ = 0;             // system common is not repeated
    return true;
  }
  // True between messages: a safe moment to insert our own messages.
  bool idle() const { return !inSysex_ && count_ == 0; }

 private:
  uint8_t status_ = 0, common_ = 0, need_ = 2, count_ = 0, data_[2] = {0, 0};
  bool inSysex_ = false;
};

// ---------------------------------------------------------------------------
//  MIDI OUT encoder: running status
//  Leaves out a repeated status byte, as instruments do, so a dense stream
//  (aftertouch, pitch-bend sweeps) never needs more wire time going out than
//  coming in. The status byte is sent again every 300 ms so a receiver that
//  was plugged in late, or missed a byte, catches up - but only while MIDI OUT
//  is idle (`idle`), so a busy stream never goes out longer than it came in.
// ---------------------------------------------------------------------------
class MidiOutEncoder {
 public:
  static const uint32_t REFRESH_MS = 300;
  // Writes the bytes to send into out[3]; returns how many.
  uint8_t encode(const uint8_t *d, uint8_t n, uint32_t nowMs, uint8_t *out, bool idle = true) {
    uint8_t st = d[0];
    if (st >= 0xF8) { out[0] = st; return 1; }          // real-time: running status kept
    if (st < 0xF0) {                                     // channel message
      bool skip = st == status_ && (!idle || (uint32_t)(nowMs - sentMs_) < REFRESH_MS);
      if (!skip) { status_ = st; sentMs_ = nowMs; }
      uint8_t k = 0;
      for (uint8_t i = skip ? 1 : 0; i < n; i++) out[k++] = d[i];
      return k;
    }
    status_ = 0;                                         // system common cancels it
    for (uint8_t i = 0; i < n; i++) out[i] = d[i];
    return n;
  }
  void cancel() { status_ = 0; }                         // after SysEx bytes
 private:
  uint8_t status_ = 0;
  uint32_t sentMs_ = 0;
};

static void midi_note_name(uint8_t note, char *out, size_t n) {
  static const char *names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  snprintf(out, n, "%s%d", names[note % 12], (int)(note / 12) - 1);
}

static void midi_describe(const uint8_t *m, char *out, size_t n) {
  uint8_t kind = m[0] & 0xF0, ch = (m[0] & 0x0F) + 1;
  char note[8];
  midi_note_name(m[1], note, sizeof note);
  if (kind == 0x90 && m[2] == 0) kind = 0x80;   // velocity 0 = note off
  switch (kind) {
    case 0x90: snprintf(out, n, "Note On %s vel %u ch%u", note, m[2], ch); break;
    case 0x80: snprintf(out, n, "Note Off %s ch%u", note, ch); break;
    case 0xA0: snprintf(out, n, "Aftertouch %s %u ch%u", note, m[2], ch); break;
    case 0xB0: snprintf(out, n, "CC %u = %u ch%u", m[1], m[2], ch); break;
    case 0xC0: snprintf(out, n, "Program %u ch%u", m[1] + 1, ch); break;
    case 0xD0: snprintf(out, n, "Pressure %u ch%u", m[1], ch); break;
    case 0xE0: snprintf(out, n, "Pitch bend %d ch%u", (int)((m[2] << 7) | m[1]) - 8192, ch); break;
    default:   snprintf(out, n, "System %02X", m[0]); break;
  }
}

// ===========================================================================
//  Everything below needs the ESP32 Arduino core
// ===========================================================================
#ifdef ARDUINO

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <lvgl.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#if MIDI_BRIDGE_LOG
  #define BLOG(...) Serial.printf("[midi] " __VA_ARGS__)
#else
  #define BLOG(...) do {} while (0)
#endif

// ---------------------------------------------------------------------------
//  Optional links to the LCD Wizard design.
//  Declared "weak": if the design has a widget or variable with this name it is
//  used, if not the pointer is NULL and the bridge simply skips it.
// ---------------------------------------------------------------------------
extern "C" {
  // Integer variables (Data tab, type Integer, Source "(set by events only)")
  void var_midi_count_set(int32_t v)    __attribute__((weak));
  void var_midi_note_set(int32_t v)     __attribute__((weak));
  void var_midi_velocity_set(int32_t v) __attribute__((weak));
  void var_midi_channel_set(int32_t v)  __attribute__((weak));
  void var_midi_route_set(int32_t v)    __attribute__((weak));
  void var_midi_program_set(int32_t v)  __attribute__((weak));
  // Boolean variables
  void var_midi_activity_set(bool v)    __attribute__((weak));
  void var_midi_wifi_set(bool v)        __attribute__((weak));
  void var_midi_server_set(bool v)      __attribute__((weak));
  // Labels (Inspector names MidiMessage, MidiNote, MidiStatus, MidiPreset)
  extern lv_obj_t *ui_MidiMessage __attribute__((weak));
  extern lv_obj_t *ui_MidiNote    __attribute__((weak));
  extern lv_obj_t *ui_MidiStatus  __attribute__((weak));
  extern lv_obj_t *ui_MidiPreset  __attribute__((weak));
}

// ---------------------------------------------------------------------------
//  State shared between the MIDI task, the network task and the UI (loop)
// ---------------------------------------------------------------------------
struct BridgeState {
  volatile uint32_t count = 0;          // channel messages received
  volatile uint32_t lastMsgMs = 0;
  volatile uint8_t  note = 0, velocity = 0, channel = 0;
  volatile uint8_t  route = MIDI_DEFAULT_ROUTE;
  volatile uint8_t  program = 0;
  volatile bool     wifi = false, server = false, running = false;
  char lastText[48] = "Waiting for MIDI";
  char noteText[8] = "-";
  char preset[48] = "";
  uint32_t textVersion = 0;             // bumps when the strings change
};

static BridgeState     g;
static portMUX_TYPE    gMux = portMUX_INITIALIZER_UNLOCKED;
static HardwareSerial  MidiSerial(MIDI_UART_NUM);
static QueueHandle_t   gInject = nullptr;   // our own messages for MIDI OUT / Wi-Fi
static WiFiUDP         gUdp;
static IPAddress       gServerIp;
static volatile bool   gServerIpOk = false;
static Preferences     gPrefs;

struct InjectMsg { uint8_t len; uint8_t data[3]; };

static const char *route_name(uint8_t r) {
  return r == 1 ? "Wi-Fi" : r == 2 ? "Cable + Wi-Fi" : "Cable";
}
static inline bool route_cable() { return g.route == 0 || g.route == 2; }
static inline bool route_wifi()  { return g.route == 1 || g.route == 2; }

// ---------------------------------------------------------------------------
//  MIDI task: IN -> OUT (and Wi-Fi), about 1 ms latency
// ---------------------------------------------------------------------------
static uint8_t  udpBuf[256];
static size_t   udpLen = 0;

static void udp_add(const uint8_t *d, uint8_t n) {
  if (udpLen + n > sizeof udpBuf) return;      // full this round: drop (rare)
  memcpy(udpBuf + udpLen, d, n);
  udpLen += n;
}

static void udp_flush() {
  if (!udpLen) return;
  if (gServerIpOk && WiFi.status() == WL_CONNECTED) {
    gUdp.beginPacket(gServerIp, MIDI_SERVER_UDP_PORT);
    gUdp.write(udpBuf, udpLen);
    gUdp.endPacket();
  }
  udpLen = 0;
}

static void note_activity(const uint8_t *m) {
  uint8_t kind = m[0] & 0xF0;
  char text[48];
  midi_describe(m, text, sizeof text);
  portENTER_CRITICAL(&gMux);
  g.count = g.count + 1;      // (not ++: deprecated on volatile in C++20)
  g.lastMsgMs = millis();
  g.channel = (m[0] & 0x0F) + 1;
  if (kind == 0x90 && m[2]) {
    g.note = m[1]; g.velocity = m[2];
    midi_note_name(m[1], g.noteText, sizeof g.noteText);
  }
  strncpy(g.lastText, text, sizeof g.lastText - 1);
  g.textVersion++;
  portEXIT_CRITICAL(&gMux);
}

static MidiOutEncoder gOut;   // used only by the MIDI task

static void din_write(const uint8_t *d, uint8_t n) {
  uint8_t buf[3];
  // idle = nothing waiting in the UART's transmit FIFO (128 bytes on the S3)
  bool idle = MidiSerial.availableForWrite() >= 120;
  uint8_t k = gOut.encode(d, n, millis(), buf, idle);
  MidiSerial.write(buf, k);
}

static void send_message(const uint8_t *d, uint8_t n, bool fromInstrument) {
  if (route_cable()) din_write(d, n);
  // over Wi-Fi: everything except SysEx (Vundu_MIDI ignores it) and clock spam
  if (route_wifi() && !(n == 1 && d[0] == 0xF8)) udp_add(d, n);
  if (fromInstrument && n >= 2 && d[0] < 0xF0) note_activity(d);
}

static void midi_task(void *) {
  MidiStreamParser parser;
  MidiEvent ev;
  bool led = false;
  uint32_t ledOffAt = 0;
  for (;;) {
    int avail = MidiSerial.available();
    while (avail-- > 0) {
      int c = MidiSerial.read();
      if (c < 0) break;
      if (!parser.feed((uint8_t)c, ev)) continue;
      if (ev.kind == MIDI_EV_SYSEX_BYTE) {
        if (route_cable()) { MidiSerial.write(ev.data[0]); gOut.cancel(); }  // SysEx stays on the cable
        continue;
      }
      send_message(ev.data, ev.len, ev.kind == MIDI_EV_MESSAGE);
      if (MIDI_LED_PIN >= 0 && ev.kind == MIDI_EV_MESSAGE) {
        digitalWrite(MIDI_LED_PIN, MIDI_LED_ACTIVE_LOW ? LOW : HIGH);
        led = true; ledOffAt = millis() + 40;
      }
    }
    // our own messages (buttons) go out only between instrument messages
    InjectMsg im;
    while (parser.idle() && gInject && xQueueReceive(gInject, &im, 0) == pdTRUE) {
      send_message(im.data, im.len, false);
    }
    udp_flush();
    if (led && (int32_t)(millis() - ledOffAt) >= 0) {
      digitalWrite(MIDI_LED_PIN, MIDI_LED_ACTIVE_LOW ? HIGH : LOW);
      led = false;
    }
    vTaskDelay(1);   // 1 ms tick: low latency without hogging the CPU
  }
}

static void inject(uint8_t a, uint8_t b, uint8_t c, uint8_t len) {
  if (!gInject) return;
  InjectMsg m{len, {a, b, c}};
  xQueueSend(gInject, &m, 0);
}

// ---------------------------------------------------------------------------
//  Network task: Wi-Fi watch, server registration, preset name
// ---------------------------------------------------------------------------
static bool http_get(const String &path, String &body) {
  HTTPClient http;
  http.setConnectTimeout(1000);
  http.setTimeout(1500);
  if (!http.begin(gServerIp.toString(), MIDI_SERVER_HTTP_PORT, path)) return false;
  int code = http.GET();
  if (code == 200) body = http.getString();
  http.end();
  return code == 200;
}

static bool http_post(const String &path, const String &json) {
  HTTPClient http;
  http.setConnectTimeout(1000);
  http.setTimeout(1500);
  if (!http.begin(gServerIp.toString(), MIDI_SERVER_HTTP_PORT, path)) return false;
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(json);
  http.end();
  return code == 200;
}

// pull "name":"..." out of the "preset":{...} object in /api/v1/status
static void parse_preset(const String &body) {
  int p = body.indexOf("\"preset\"");
  if (p < 0) return;
  int n = body.indexOf("\"name\":\"", p);
  if (n < 0) return;
  n += 8;
  int e = body.indexOf('"', n);
  if (e < 0) return;
  String name = body.substring(n, e);
  portENTER_CRITICAL(&gMux);
  if (strncmp(g.preset, name.c_str(), sizeof g.preset - 1) != 0) {
    strncpy(g.preset, name.c_str(), sizeof g.preset - 1);
    g.preset[sizeof g.preset - 1] = 0;
    g.textVersion++;
  }
  portEXIT_CRITICAL(&gMux);
}

static void net_task(void *) {
  const bool haveServer = strlen(MIDI_SERVER_HOST) > 0;
  const bool haveOwnWifi = strlen(MIDI_WIFI_SSID) > 0;
  bool weStartedWifi = false;
  uint32_t start = millis(), lastJoin = 0, lastHello = 0, lastStatus = 0;
  char idbuf[24];   // unique per chip, available before Wi-Fi starts
  snprintf(idbuf, sizeof idbuf, "lcdwizard-%012llx", (unsigned long long)ESP.getEfuseMac());
  String id = idbuf;
  for (;;) {
    bool up = WiFi.status() == WL_CONNECTED;
    g.wifi = up;
    uint32_t now = millis();

    // Join the network ourselves only if asked to, and only when the design has
    // no Wi-Fi of its own: if its WiFi Setup or WiFi by phone has started Wi-Fi
    // at all (station or set-up hotspot), the mode is no longer NULL and we
    // never touch it, even while it is still connecting.
    if (!up && haveOwnWifi && now - start > 10000 && (lastJoin == 0 || now - lastJoin > 30000)) {
      if (weStartedWifi || WiFi.getMode() == WIFI_MODE_NULL) {
        BLOG("joining Wi-Fi \"%s\"\n", MIDI_WIFI_SSID);
        WiFi.mode(WIFI_STA);
        WiFi.begin(MIDI_WIFI_SSID, MIDI_WIFI_PASS);
        weStartedWifi = true;
      } else if (lastJoin == 0) {
        BLOG("the design manages Wi-Fi: MIDI_WIFI_SSID is not used\n");
      }
      lastJoin = now;
    }

    if (up && haveServer) {
      if (!gServerIpOk) {
        IPAddress ip;
        if (ip.fromString(MIDI_SERVER_HOST) || WiFi.hostByName(MIDI_SERVER_HOST, ip) == 1) {
          gServerIp = ip;
          gServerIpOk = true;
          BLOG("server %s -> %s\n", MIDI_SERVER_HOST, ip.toString().c_str());
        }
      }
      if (gServerIpOk && (lastHello == 0 || now - lastHello > 15000)) {
        String json = String("{\"id\":\"") + id + "\",\"name\":\"" + MIDI_BRIDGE_NAME +
                      "\",\"board\":\"ESP32-S3 LCD Wizard\",\"firmware\":\"midi-bridge " +
                      MIDI_BRIDGE_VERSION + "\"}";
        bool ok = http_post("/api/v1/remote/hello", json);
        if (ok != g.server) BLOG("Vundu_MIDI server %s\n", ok ? "found" : "not answering");
        g.server = ok;
        lastHello = now;
      }
      if (gServerIpOk && g.server && now - lastStatus > 3000) {
        String body;
        g.server = http_get("/api/v1/status", body);
        if (g.server) parse_preset(body);
        lastStatus = now;
      }
    } else {
      g.server = false;
    }
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}

// ---------------------------------------------------------------------------
//  Screen updates (run from user_loop, which shares LVGL's task)
// ---------------------------------------------------------------------------
// a weak widget that the design does not have has address 0: never read it then
#define WIDGET(w) (&(w) != nullptr ? (w) : nullptr)

static void set_label(lv_obj_t *obj, const char *txt) {
  if (!obj) return;                                      // screen not created yet
  if (!lv_obj_check_type(obj, &lv_label_class)) return;  // only Labels
  const char *cur = lv_label_get_text(obj);
  if (!cur || strcmp(cur, txt) != 0) lv_label_set_text(obj, txt);
}

static void ui_update() {
  static uint32_t last = 0, seenText = UINT32_MAX;
  static int32_t prev[9] = {-1, -1, -1, -1, -1, -1, -1, -1, -1};
  uint32_t now = millis();
  if (now - last < 50) return;          // 20 updates a second is plenty
  last = now;

  bool active = g.count && (now - g.lastMsgMs) < 150;
  int32_t v[9] = {(int32_t)g.count, g.note, g.velocity, g.channel, g.route, g.program,
                  active, g.wifi, g.server};
#define PUSH(i, fn) if (fn && v[i] != prev[i]) { fn(v[i]); prev[i] = v[i]; }
  PUSH(0, var_midi_count_set);
  PUSH(1, var_midi_note_set);
  PUSH(2, var_midi_velocity_set);
  PUSH(3, var_midi_channel_set);
  PUSH(4, var_midi_route_set);
  PUSH(5, var_midi_program_set);
  if (var_midi_activity_set && v[6] != prev[6]) { var_midi_activity_set(v[6]); prev[6] = v[6]; }
  if (var_midi_wifi_set && v[7] != prev[7])     { var_midi_wifi_set(v[7]);     prev[7] = v[7]; }
  if (var_midi_server_set && v[8] != prev[8])   { var_midi_server_set(v[8]);   prev[8] = v[8]; }
#undef PUSH

  // labels: only when something changed
  static int32_t prevStatusKey = -1;
  int32_t statusKey = g.route | (g.wifi << 4) | (g.server << 5) | (g.running << 6);
  if (g.textVersion == seenText && statusKey == prevStatusKey) return;
  char last_[48], note[8], preset[48], status[64];
  portENTER_CRITICAL(&gMux);
  memcpy(last_, g.lastText, sizeof last_);
  memcpy(note, g.noteText, sizeof note);
  memcpy(preset, g.preset, sizeof preset);
  seenText = g.textVersion;
  portEXIT_CRITICAL(&gMux);
  prevStatusKey = statusKey;

  if (!g.running) {
    snprintf(status, sizeof status, "Set the MIDI pins");
  } else if (route_wifi() && !g.wifi) {
    snprintf(status, sizeof status, "%s - no Wi-Fi", route_name(g.route));
  } else if (route_wifi() && !g.server) {
    snprintf(status, sizeof status, "%s - server not found", route_name(g.route));
  } else {
    snprintf(status, sizeof status, "%s%s", route_name(g.route), g.server ? " - server OK" : "");
  }
  if (!preset[0]) snprintf(preset, sizeof preset, g.server ? "-" : "Program %u", g.program + 1);

  set_label(WIDGET(ui_MidiMessage), last_);
  set_label(WIDGET(ui_MidiNote), note);
  set_label(WIDGET(ui_MidiStatus), status);
  set_label(WIDGET(ui_MidiPreset), preset);
}

// ---------------------------------------------------------------------------
//  Public functions
// ---------------------------------------------------------------------------
// Sustain pedal up, then All Notes Off, on all 16 channels. Pedal first:
// notes held by the pedal otherwise keep sounding after All Notes Off.
static void release_all_notes() {
  for (uint8_t ch = 0; ch < 16; ch++) {
    inject(0xB0 | ch, 64, 0, 3);    // sustain pedal up
    inject(0xB0 | ch, 123, 0, 3);   // all notes off
  }
}

void midi_bridge_set_route(uint8_t route) {
  if (route > 2) route = 0;
  if (route == g.route) return;
  release_all_notes();              // on the old route, before switching
  vTaskDelay(pdMS_TO_TICKS(10));    // let the MIDI task send them (32 messages)
  g.route = route;
  gPrefs.putUChar("route", route);
  BLOG("route: %s\n", route_name(route));
}

void midi_bridge_panic(void) {
  release_all_notes();
  BLOG("panic: all notes off\n");
}

void midi_bridge_program(int delta) {
  g.program = (uint8_t)((g.program + delta + 128) % 128);
  inject(0xC0 | ((MIDI_PRESET_CHANNEL - 1) & 0x0F), g.program, 0, 2);
  portENTER_CRITICAL(&gMux);
  g.preset[0] = 0;                  // until the server reports the new name
  g.textVersion++;
  portEXIT_CRITICAL(&gMux);
}

void midi_bridge_begin(void) {
  static bool started = false;
  if (started) return;
  started = true;
  gPrefs.begin("midibridge", false);
  g.route = gPrefs.getUChar("route", MIDI_DEFAULT_ROUTE);
  if (g.route > 2) g.route = MIDI_DEFAULT_ROUTE;

  if (MIDI_RX_PIN < 0 || MIDI_TX_PIN < 0) {
    BLOG("NOT STARTED: set MIDI_RX_PIN and MIDI_TX_PIN at the top of vundu_midi_bridge.cpp\n");
    return;
  }
  if (MIDI_LED_PIN >= 0) {
    pinMode(MIDI_LED_PIN, OUTPUT);
    digitalWrite(MIDI_LED_PIN, MIDI_LED_ACTIVE_LOW ? HIGH : LOW);
  }
  MidiSerial.setRxBufferSize(1024);
  MidiSerial.begin(31250, SERIAL_8N1, MIDI_RX_PIN, MIDI_TX_PIN);
  gInject = xQueueCreate(64, sizeof(InjectMsg));
  // MIDI on the core the UI does not use, above normal priority
  xTaskCreatePinnedToCore(midi_task, "midi_bridge", 4096, nullptr, 5, nullptr, 0);
  xTaskCreatePinnedToCore(net_task, "midi_net", 6144, nullptr, 1, nullptr, 0);
  g.running = true;
  BLOG("Vundu MIDI Bridge %s: RX GPIO%d, TX GPIO%d, UART%d, route %s, server %s\n",
       MIDI_BRIDGE_VERSION, MIDI_RX_PIN, MIDI_TX_PIN, MIDI_UART_NUM, route_name(g.route),
       strlen(MIDI_SERVER_HOST) ? MIDI_SERVER_HOST : "(none)");
}

void midi_bridge_loop(void) {
  ui_update();
}

// ---------------------------------------------------------------------------
//  LCD Wizard hooks (File > Project settings > Your own code)
// ---------------------------------------------------------------------------
// The Arduino export declares these as plain C++ functions, so no extern "C"
// here: with it they would be different functions and never be called.
#if MIDI_BRIDGE_DEFINE_HOOKS
void user_setup(void) { midi_bridge_begin(); }
void user_loop(void)  { midi_bridge_loop(); }
#endif

// ---------------------------------------------------------------------------
//  "Call function" actions for buttons (tick "Do not export to code")
//  These stay extern "C": the export calls them from C files (ui_events.c).
// ---------------------------------------------------------------------------
extern "C" void midi_panic(lv_event_t *e)       { (void)e; midi_bridge_panic(); }
extern "C" void midi_preset_next(lv_event_t *e) { (void)e; midi_bridge_program(+1); }
extern "C" void midi_preset_prev(lv_event_t *e) { (void)e; midi_bridge_program(-1); }
extern "C" void midi_route_next(lv_event_t *e)  { (void)e; midi_bridge_set_route((g.route + 1) % 3); }
extern "C" void midi_route_cable(lv_event_t *e) { (void)e; midi_bridge_set_route(0); }
extern "C" void midi_route_wifi(lv_event_t *e)  { (void)e; midi_bridge_set_route(1); }

#endif  // ARDUINO
