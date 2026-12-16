# Vundu MIDI Bridge for LCD Wizard

**v1.0.1** · One custom code file that turns an **ESP32-S3 LCD Wizard board**
into a **MIDI bridge**.

```
 Instrument                     Your LCD Wizard board                         Computer
 MIDI OUT ──► 5-pin MIDI IN ──► H11L1 ──► ESP32-S3 ──┬──► 5-pin MIDI OUT ──► DIN-to-USB cable ──► Vundu_MIDI
                                                     │                                             (effects, amp)
                                                     └──► Wi-Fi ──────────────────────────────────► Vundu_MIDI
```
- **MIDI pass-through.** Everything your instrument sends to MIDI IN comes out of
  MIDI OUT within about a millisecond: notes, controllers, pitch bend, program
  changes, clock and SysEx. A task of its own handles it, so drawing the screen
  never delays your playing.
- **Wi-Fi and the Vundu_MIDI API.** Using the network your design already joins,
  the board registers itself with the [Vundu_MIDI](#using-it-with-vundu_midi)
  server, shows the server's current preset, and can send the notes over Wi-Fi
  instead of (or as well as) the cable.
- **Your screen, your way.** Add labels, variables and buttons with the names
  below and they work by themselves. Leave them out and the bridge still builds
  and runs.
- **Works on any ESP32-S3 board in LCD Wizard** (
  [the list](https://lcdwizard.com/boards?chip=ESP32-S3)), with the Arduino
  export.

The bridge passes MIDI through to any MIDI gear. Vundu_MIDI is only needed for
the Wi-Fi features.

- - -
## Contents

- [What you need](#what-you-need)
- [Wiring](#wiring)
- [Choosing the two MIDI pins](#choosing-the-two-midi-pins)
- [Step by step in LCD Wizard](#step-by-step-in-lcd-wizard)
- [Settings](#settings)
- [Screen: labels, variables and buttons](#screen-labels-variables-and-buttons)
- [Using it with Vundu_MIDI](#using-it-with-vundu_midi)
- [After a new export](#after-a-new-export)
- [Troubleshooting](#troubleshooting)
- [How it works](#how-it-works)
- [Changes](#changes)
- [Licence](#licence)

- - -
## What you need

- An **ESP32-S3 board** supported by LCD Wizard
- A **MIDI interface PCB**: MIDI IN through an **H11L1** optocoupler, and a MIDI
  OUT socket
- A **5-pin DIN to USB MIDI cable** to connect MIDI OUT to the computer (not
  needed when you use Wi-Fi only)
- **LCD Wizard** with the **Arduino** export, and the Arduino IDE or PlatformIO
  to build
- Optional: the **Vundu_MIDI** server on the computer, for the Wi-Fi features

No extra libraries are needed: everything the bridge uses comes with the ESP32
Arduino core.

## Wiring

Power the MIDI PCB from the board's **3.3 V**, never 5 V: the ESP32-S3's pins are
not 5 V tolerant.


|From                      |To                               |Notes                                                         |
|--------------------------|---------------------------------|--------------------------------------------------------------|
|H11L1 output (pin 4)      |ESP32 **RX** pin (`MIDI_RX_PIN`) |needs a pull-up to **3.3 V** (often 270 Ω to 1 kΩ on the PCB) |
|ESP32 **TX** pin (`MIDI_TX_PIN`)|MIDI OUT socket pin 5            |through a 10 Ω resistor (3.3 V MIDI)                          |
|3.3 V                     |MIDI OUT socket pin 4            |through a 33 Ω resistor (3.3 V MIDI)                          |
|GND                       |PCB ground, MIDI OUT socket pin 2|MIDI IN pin 2 stays unconnected (that is what the opto is for)|

The 33 Ω / 10 Ω values are the MIDI Association's figures for a 3.3 V MIDI OUT.
A PCB designed for 5 V uses 220 Ω resistors and may be too quiet for some
receivers when run at 3.3 V. If your DIN-to-USB cable sees nothing, check these
resistors first.

## Choosing the two MIDI pins

Each board uses different pins for its display, touch and SD card, so you
choose the two MIDI pins:

1.  Open your board's page from the 
    [ESP32-S3 board list](https://lcdwizard.com/boards?chip=ESP32-S3).
2.  Note the pins used by the display, touch, SD card and audio, and look at
    the expansion headers.
3.  Pick two pins on a header that nothing else uses.

Avoid **GPIO 0, 3, 45 and 46** (start-up strapping pins), **19 and 20** (USB),
and **26 to 37** (flash and PSRAM on most S3 modules).

**Example: Guition JC3248W535 (3.5").** Its page lists GPIO 17 and 18 on the P3
and P4 connectors as unused, so `MIDI_RX_PIN 18` and `MIDI_TX_PIN 17` work. The
P1 UART connector (GPIO 43 and 44) is also free on that board, because its
serial monitor runs over USB.

## Step by step in LCD Wizard

1.  **Open your design** (or start a new one) for your ESP32-S3 board.
2.  **Wi-Fi (optional).** For the Wi-Fi features, add LCD Wizard's **WiFi Setup**
    or **WiFi by phone** widget so the board joins your network. See 
    [Joining a network](https://lcdwizard.com/docs/network).
3.  **Turn on your own code.** **File › Project settings… › Your own code**, tick **
    My own code: setup and loop hooks**.
4.  **Screen (optional).** Add any of the labels, variables and buttons in the 
    [next section](#screen-labels-variables-and-buttons).
5.  **Export** with the **Arduino** export.
6.  **Add the file.** Copy `vundu_midi_bridge.cpp` into the exported sketch
    folder, **next to the `.ino`**.
7.  **Edit the settings** at the top of `vundu_midi_bridge.cpp`: at least `
    MIDI_RX_PIN` and `MIDI_TX_PIN`, and `MIDI_SERVER_HOST` for Wi-Fi. See 
    [Settings](#settings).
8.  **Build and flash** as usual (Arduino IDE or PlatformIO).
9.  **Check the serial monitor.** You should see:

    ```
    [midi] Vundu MIDI Bridge 1.0.1: RX GPIO18, TX GPIO17, UART1, route Cable, server 192.168.1.50
    [midi] Vundu_MIDI server found
    ```
    This line is the quick sign that the bridge is running.

10. **Play.** Plug the instrument into MIDI IN and MIDI OUT into the DIN-to-USB
    cable.

## Settings

All at the top of `vundu_midi_bridge.cpp`.


|Setting                        |Default                 |What it does                                                                                                                                                                                                                                                                                    |
|-------------------------------|------------------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
|`MIDI_RX_PIN`                  |`\-1`                   |GPIO from the H11L1 (MIDI IN). **Required.**                                                                                                                                                                                                                                                    |
|`MIDI_TX_PIN`                  |`\-1`                   |GPIO to the MIDI OUT circuit. **Required.**                                                                                                                                                                                                                                                     |
|`MIDI_UART_NUM`                |`1`                     |Hardware UART 1 or 2. Use 2 if your design's RS485 / Modbus uses UART 1.                                                                                                                                                                                                                        |
|`MIDI_LED_PIN`                 |`\-1`                   |Optional activity LED pin.                                                                                                                                                                                                                                                                      |
|`MIDI_LED_ACTIVE_LOW`          |`0`                     |`1` if the LED lights when the pin is LOW.                                                                                                                                                                                                                                                      |
|`MIDI_SERVER_HOST`             |`""`                    |The Vundu_MIDI computer, e.g. `"192.168.1.50"` (the LAN address it prints at start-up). `""` = no Wi-Fi features.                                                                                                                                                                               |
|`MIDI_SERVER_HTTP_PORT`        |`5080`                  |Vundu_MIDI's web / API port.                                                                                                                                                                                                                                                                    |
|`MIDI_SERVER_UDP_PORT`         |`5005`                  |Vundu_MIDI's UDP MIDI port.                                                                                                                                                                                                                                                                     |
|`MIDI_DEFAULT_ROUTE`           |`0`                     |Where notes go at first start: `0` cable, `1` Wi-Fi, `2` both. Changed on screen later and remembered.                                                                                                                                                                                          |
|`MIDI_WIFI_SSID` / `MIDI_WIFI_PASS`|`""`                    |Only for a design with no Wi-Fi of its own: if Wi-Fi has not been started at all after 10 seconds, the bridge joins this network itself. When the design has a WiFi Setup or WiFi by phone widget, leave these empty (they are then ignored, so the phone set-up hotspot is never switched off).|
|`MIDI_BRIDGE_NAME`             |`"LCD Wizard MIDI Bridge"`|Name the server shows for this board.                                                                                                                                                                                                                                                           |
|`MIDI_PRESET_CHANNEL`          |`1`                     |MIDI channel of the Program Change sent by the preset buttons.                                                                                                                                                                                                                                  |
|`MIDI_BRIDGE_LOG`              |`1`                     |`1` = status lines on the serial monitor.                                                                                                                                                                                                                                                       |
|`MIDI_BRIDGE_DEFINE_HOOKS`     |`1`                     |`0` if you already have your own `user_setup()` / `user_loop()`: see [below](#if-you-already-have-your-own-hooks).                                                                                                                                                                              |

### If you already have your own hooks

Set `MIDI_BRIDGE_DEFINE_HOOKS 0`, then in your own `.cpp` call the bridge from
your hooks. Declare the two functions as plain C++ (no `extern "C"`), the same
way the export declares the hooks:

```cpp
void midi_bridge_begin();
void midi_bridge_loop();

void user_setup(void) { /* your own start-up code */ midi_bridge_begin(); }
void user_loop(void)  { /* your own loop code */    midi_bridge_loop(); }
```
## Screen: labels, variables and buttons

All of these are optional. Use the exact names (they are case-sensitive).

### Labels

Add a **Label** widget and give it this name in the Inspector. The bridge writes
its text.


|Label name |Shows                                                                            |
|-----------|---------------------------------------------------------------------------------|
|`MidiMessage`|The last message, e.g. `Note On C4 vel 100 ch1`                                  |
|`MidiNote` |The last note played, e.g. `C4`                                                  |
|`MidiStatus`|Route and connection, e.g. `Cable - server OK`, `Wi-Fi - no Wi-Fi`, `Set the MIDI pins`|
|`MidiPreset`|The Vundu_MIDI preset in use, or `Program 3` without a server                    |

### Variables

On the **Data** tab, add a variable with this name and type, and set its Source
to **(set by events only)**. Bind it to any widget: a bar, an arc, an LED, a
label.


|Variable     |Type   |Value                                                       |
|-------------|-------|------------------------------------------------------------|
|`midi_activity`|Boolean|true for a moment on every message (great for an LED widget)|
|`midi_count` |Integer|messages received since start-up                            |
|`midi_note`  |Integer|last note number (0-127)                                    |
|`midi_velocity`|Integer|last note velocity (1-127), e.g. for a bar                  |
|`midi_channel`|Integer|channel of the last message (1-16)                          |
|`midi_program`|Integer|program number sent by the preset buttons (0-127)           |
|`midi_route` |Integer|`0` cable, `1` Wi-Fi, `2` both                              |
|`midi_wifi`  |Boolean|the board is on Wi-Fi                                       |
|`midi_server`|Boolean|the Vundu_MIDI server answers                               |

Use exactly these types: an Integer variable created as Float shows wrong
numbers.

### Buttons

Add a button, an event **Clicked → Call function**, type the function name, and
tick **Do not export to code** (the function is in the bridge file; without the
tick the build stops with "multiple definition").


|Function        |Does                                                         |
|----------------|-------------------------------------------------------------|
|`midi_panic`    |Sustain off and All Notes Off on every channel (stuck notes) |
|`midi_preset_next`|Next preset (sends Program Change; Vundu_MIDI changes preset)|
|`midi_preset_prev`|Previous preset                                              |
|`midi_route_next`|Cable → Wi-Fi → Both → Cable                                 |
|`midi_route_cable`|Route: cable                                                 |
|`midi_route_wifi`|Route: Wi-Fi                                                 |

A simple stage screen: `MidiPreset` large at the top, `◀` / `▶` buttons for the
presets, an LED bound to `midi_activity`, `MidiMessage` underneath, and a **Panic**
button.

## Using it with Vundu_MIDI

Start Vundu_MIDI (`python3 vundu_midi.py`) and note the LAN address it prints.
Put that address in `MIDI_SERVER_HOST`.

**Route: Cable (default).** MIDI OUT → DIN-to-USB cable → computer. Vundu_MIDI
connects to the cable automatically. The Wi-Fi link is used for the preset
name, the preset buttons and registering the board.

**Route: Wi-Fi.** No cable needed: notes go over the network to Vundu_MIDI's UDP
port, and MIDI OUT stays quiet. On a busy Wi-Fi network timing can be a little
less steady than the cable.

**Route: Both.** Sends to the cable and Wi-Fi at the same time. Only use it when
the cable goes to something else (a hardware synth, say), otherwise Vundu_MIDI
hears every note twice.

When you change the route, the sustain pedal is lifted and held notes are
released first (CC 64 = 0 and All Notes Off on every channel, like Panic), so
nothing hangs.

The preset buttons send MIDI Program Change, which Vundu_MIDI turns into "load
preset number N", in the order of its Presets list. The registered board
appears in Vundu_MIDI's `GET /api/v1/status` under `remotes`.

## After a new export

Every file LCD Wizard generates is rewritten on each export. 
`vundu_midi_bridge.cpp` survives because it is not part of the export: LCD
Wizard never writes it, so your settings in it stay as they are. If you export
to a new, empty folder, copy the file in again.

## Troubleshooting


|Problem                                                                     |Fix                                                                                                                                                                             |
|----------------------------------------------------------------------------|--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
|Serial monitor: `NOT STARTED: set MIDI_RX_PIN and MIDI_TX_PIN`              |Set both pins at the top of the file                                                                                                                                            |
|No `\[midi] Vundu MIDI Bridge ...` line on the serial monitor               |Tick **My own code: setup and loop hooks** in Project settings and export again. If you have v1.0.0 of this file, update: v1.0.0 never started with the Arduino export (see [Changes](#changes))|
|Build error "multiple definition of `user_setup`"                           |You have your own hooks: set `MIDI_BRIDGE_DEFINE_HOOKS 0` and call `midi_bridge_begin()` / `midi_bridge_loop()` from yours                                                      |
|Build error "multiple definition of `midi_panic`" (or another button function)|Tick **Do not export to code** on that Call function action                                                                                                                     |
|`midi_count` stays at 0                                                     |Check MIDI IN wiring, the RX pin, and that the PCB runs on 3.3 V. Try another MIDI cable (the instrument's MIDI OUT goes to the board's MIDI IN)                                |
|Count goes up but the computer hears nothing                                |Check the TX pin, the MIDI OUT resistors, and that the route is **Cable**                                                                                                       |
|Every note sounds twice                                                     |Route is **Both** with the cable and Wi-Fi going to the same computer: choose Cable or Wi-Fi                                                                                    |
|`server not found`                                                          |Check `MIDI_SERVER_HOST`, that Vundu_MIDI is running, and that the computer's firewall allows ports 5080 (TCP) and 5005 (UDP)                                                   |
|The screen freezes or reboots after adding pins                             |One of the pins belongs to the display, touch or flash: choose two others                                                                                                       |

## How it works

- **UART** at 31250 baud (MIDI's speed) on the pins you choose, with a 1 KB
  receive buffer.
- **MIDI task** (core 0, every millisecond): reads MIDI IN, splits the stream
  into whole messages (running status, real-time bytes inside messages, SysEx),
  and writes each one to MIDI OUT and/or a UDP packet. Messages from the
  buttons are slotted in between your instrument's messages, never in the
  middle of one.
- **MIDI OUT uses running status**, like instruments do: a repeated status byte
  is left out, so a dense stream (aftertouch or pitch-bend sweeps) never needs
  more wire time going out than coming in. The status byte is sent again every
  300 ms while MIDI OUT is idle, so a receiver plugged in late catches up.
  SysEx and system messages cancel running status, as the MIDI specification
  requires.
- **Network task** (core 0, low priority): watches Wi-Fi, registers with
  Vundu_MIDI (`POST /api/v1/remote/hello`, every 15 seconds) and reads the
  current preset (`GET /api/v1/status`, every 3 seconds).
- **Screen** (`user_loop()`, LVGL's task): updates the labels and variables 20
  times a second, only when something changed. Labels and variables are linked
  "weakly", so a design without them builds and runs.
- The route is saved in the board's flash (Preferences, namespace `midibridge`).

LCD Wizard builds with **LVGL 9.4.0** or **8.3.11** on the **ESP32 Arduino core
3.3**. The bridge compiles cleanly, without warnings, against both, for ESP32-S3.

## Changes

### v1.0.1

Thanks to the developer of LCD Wizard for reviewing v1.0.0 against the Arduino
export.

- **Fixed: the bridge never started with the Arduino export.** `user_setup()`
  and `user_loop()` were declared `extern "C"`, but the export declares them as
  plain C++ functions, so they were different functions: the sketch called the
  empty ones and the bridge was left out of the firmware. They are now plain
  C++. The button functions (`midi_panic` and the others) stay `extern "C"`,
  because the export calls them from C files. `midi_bridge_begin()` / `
  midi_bridge_loop()` are now plain C++ too.
- **Fixed:** changing the route now also lifts the sustain pedal (CC 64 = 0), so
  notes held by the pedal stop as well.
- **Fixed:** `MIDI_WIFI_SSID` is only used when the design has not started Wi-Fi
  at all. Before, it could take over while the design's WiFi Setup or WiFi by
  phone was still connecting, and switch off the phone set-up hotspot.
- **Changed:** MIDI OUT uses running status, so dense streams no longer fall
  behind ([How it works](#how-it-works)).
- **Fixed:** the MIDI IN parser could turn an unfinished system message plus a
  stray data byte after SysEx into a malformed message and pass it on. Found by
  testing with random byte streams.
- **Fixed:** a compiler warning on newer C++ (`\++` on a `volatile` counter).

### v1.0.0

First release.

## Licence

MIT. Use it, change it, share it: see the header of `vundu_midi_bridge.cpp`.

