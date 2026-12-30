# kipple-replicant

Run Arduino and Teensy firmware as an ordinary program: on Windows, Linux or macOS, or in a
browser through Emscripten. Part of the [Kipple](https://github.com/doctea/Kipple-examples) family.

It stands in for the hardware:

| Firmware uses | Here it is |
|---|---|
| `Arduino.h`: pins, `millis()`, `micros()`, `analogRead()` | the computer's clock; pins and analog values set by the host program |
| `Serial` | stdout, and TCP on localhost (for mymenu's remote viewer and a console) |
| `SD` / `SdFat` | a folder on disk |
| `ILI9341_t3n` | a framebuffer in memory, saved as a picture or shown by a page |
| `Encoder` | turned by the host program |
| `usbMIDI` | Windows MIDI ports; elsewhere, the host's `desktop_midi_send()` (the browser page plays it) |
| `Wire`, `SPI`, `TimeLib` | enough to compile; nothing attached |
| `USBHost_t36` | USB MIDI devices the host plugs in (`desktop_usb_plug()`): the browser page plugs in Web MIDI ports |

It's what runs [Kipple-examples](https://github.com/doctea/Kipple-examples) on the desktop and in
the browser, and Penfield's desktop sim.

Licence: MPL-2.0. The 5×7 font in `src/desktop_glcdfont.cpp` keeps Adafruit's BSD licence.

## Try it

```
tools/build_example.sh hello 3 "b b"
```

That builds `examples/hello` with g++, runs it for 3 seconds, and presses the button twice. It
prints what the firmware prints, writes `sd_card/hello.txt`, and saves the screen after each
press (`step_01.ppm`...) and at the end (`screen.ppm`).

## Use it in a project

With PlatformIO, a native environment:

```ini
[env:desktop]
platform = native
build_flags = -std=gnu++17 -DDESKTOP_SIM
lib_deps =
	kipple-replicant=https://github.com/doctea/kipple-replicant
lib_ignore = ILI9341_t3n, Encoder, USBHost_t36    ; the real ones, if your project lists them
```

On Windows, add `-lws2_32 -lwinmm` to `build_flags`, and use MinGW gcc (MSYS2's UCRT64).

Without PlatformIO: add `include/` to the include path and compile `src/*.cpp` with your code.

## The program

The library has a `main()` that runs `setup()` once and `loop()` over and over.

```
program [seconds] [actions] [--port N] [--sd DIR] [--midi-in NAME] [--midi-out NAME] [--list-midi]
```

- **seconds:** stop after this long. Without it, it runs until stopped.
- **actions:** inputs, one every 300 ms: `f`/`d` turn the encoder, `b` push, `a` Back (`A` held),
  `n` Select, `pot=N`, `kN=V` (knob N to V), `xN` (action N), `save`/`load`.
- **--port N:** `Serial` over TCP on localhost. Connect mymenu's remote viewer with
  `viewer.py socket://localhost:N`.
- **--sd DIR:** the folder for the SD card (default `sd_card`).
- **--midi-in / --midi-out NAME:** Windows MIDI ports for `usbMIDI`. `--list-midi` lists them.

To write your own `main()` instead, define `KIPPLE_REPLICANT_NO_MAIN` and call the pieces
yourself: `desktop_sd_set_root()`, `desktop_serial_begin()`, `desktop_serial_poll()` before each
`loop()`, `desktop_install_crash_handler()`. Penfield does this, to call `uClock.run()` each loop.

## Host controls

`desktop_host.h` is how a host program (the runner above, or a web page) talks to the firmware:

- set pins and analog values, and turn the encoder;
- **knobs:** the firmware declares them (`desktop_add_knob()`); the host shows and turns them;
- **actions:** buttons the host can show, like Pause or Panic (`desktop_add_action()`);
- **a patch file** the host can save, load, download or upload (`desktop_set_patch()`).

## The web page

`web/` is a page for firmware built with Emscripten: the screen, the encoder and buttons, knobs,
a built-in synth for what the firmware sends, Web MIDI out, and saving patches.

To use it, put next to each other:

- `index.html` and `kipple.js` from here;
- your `page-config.js`, which says what to show (see the top of `kipple.js`);
- your program as `<name>.js` and `<name>.wasm`, built with `-sMODULARIZE=1
  -sEXPORT_NAME=createKipple`, with a main that has the `kipple_*` functions the page calls.

Penfield's `web/` folder is an example of all three.

## Teensy integer types

The Teensy's compiler makes `int32_t` a `long` and `int_fast8_t` an `int`; desktop compilers
don't. Code with overloads for both `int` and `int32_t` then won't compile here. Define
`KIPPLE_REPLICANT_TEENSY_INTS` to use the Teensy's types. This only works where `long` is
32 bits (Windows and the browser); on 64-bit Linux and macOS it's ignored, as `int32_t` would
become 64 bits.

## On Windows

If the program crashes it prints what happened and an `addr2line` command that names the file
and line.
