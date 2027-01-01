# Descent for Tanmatsu

Descent (1995) for the Tanmatsu badge (ESP32-P4) from Nicolai Electronics and
Badge.Team. The game runs on [DXX-Rebirth](https://github.com/dxx-rebirth/dxx-rebirth),
the maintained version of the source code that Parallax Software released in
1997, with its software renderer.

> **Status: version 0.1.5.** The game plays on the Tanmatsu, with sound and
> music, and with a USB mouse, gamepad or keyboard, at about 15 frames a
> second in the levels. Network play is not supported.
>
> New in 0.1.5: reading or writing the SD card could fail when the badge's fast
> memory was full; that is repaired. Checked on the badge by script, not by hand.
>
> New in 0.1.4: the game starts at the volume set in the launcher, and a short
> press of a gamepad's d-pad or stick is not lost in the menus. Tested by script
> on the badge and on a PC, not by hand. [CHANGELOG.md](CHANGELOG.md) has the
> versions.

The app also builds for the Konsool, which is the same hardware.

## Game data

This repository and the app do not include game data. Copy these files to
`/descent` on the SD card:

- `descent.hog`
- `descent.pig`

These versions work:

- The full game from GOG or Steam. Steam keeps the files in
  `steamapps/common/Descent/descent`. They do not have to be installed in
  DOSBox first.
- The free shareware version 1.4, from
  [icculus.org](https://icculus.org/d2x/data/desc14sw.tar.gz).

The music plays on an emulated OPL3 FM chip, as on a Sound Blaster, with the
instrument banks of the DOS game. To turn it off, choose "No music" in
Options, Sound & music.

The game keeps its settings (`descent.cfg`), pilots and saved games in
`/descent`.

## Controls

The keys are Descent's own. The defaults are:

| Key | Action |
|---|---|
| Arrow keys | Pitch and turn |
| W, S | Forward, backward |
| A, D | Slide left, right |
| C, X | Slide up, down |
| Q, E | Bank left, right |
| Left space bar | Fire primary weapon (left Ctrl) |
| Middle space bar | Fire secondary weapon (space) |
| Right space bar | Slide on: the arrow keys slide the ship (left Alt) |
| F | Drop a flare |
| B | Drop a bomb |
| Comma, period | Next primary, secondary weapon |
| R | Rear view |
| Tab | Automap |
| Esc | Menu |
| Volume keys | Volume, until the game ends. It starts at the volume set in the launcher |
| Purple diamond (F6) | Show or hide the frame rate |

You can change all of them in Options, Controls.

A USB mouse, gamepad or keyboard in the USB-A host port also works. The USB port
starts a few seconds after the game. New pilots have the mouse and the
joystick turned on; for a pilot made with an older version, turn them on in
Options, Controls. The mouse steers the ship and has a pointer in the menus.
The gamepad is twin-stick: the right stick pitches and turns, the left
stick slides left and right and is the throttle. Button 1 fires the primary
weapon and button 2 the secondary. Assign the other buttons and the d-pad
in Options, Controls, Customize joystick. Start opens the menu in flight, as
Esc does. In the menus the d-pad and the left stick move, button 1 chooses
and button 2 goes back.

To stop playing, choose Quit in the main menu: the badge then returns to the
launcher. The power button also returns to the launcher.

## Building

Install ESP-IDF v6.0.2 (`make prepare`), or put the path of an existing copy
in a file called `.IDF_PATH`. Then:

```sh
git clone --recursive https://github.com/annejan/tanmatsu-descent.git
cd tanmatsu-descent
make build DEVICE=tanmatsu
make badgelink                      # once, gets the upload tool
make install DEVICE=tanmatsu        # upload the app over USB
make run DEVICE=tanmatsu            # start it
```

Use `DEVICE=konsool` for the Konsool.

`make install-sd` puts the app on the SD card instead, in
`/sd/apps/com.annejan.descent`. The launcher copies it into the app memory
(AppFS) when it starts and can remove that copy again when space runs out,
so the app takes no AppFS space when it is not in use. `make uninstall-appfs`
removes a copy that `make install` put in AppFS. `BIN=` uploads another
binary, such as `descent-tanmatsu.bin` from a release.

This is the debug build. It writes a log to `/sd/descent/log.txt` and the
engine's messages to `/sd/descent/stderr.txt`. After a crash, it writes a
report to the log of the next run. Add `RELEASE=1` to `make build` and
`make install` for the release build, which leaves all that out.

The tests on a PC need gcc and the components that a first `make build` gets:

```sh
test/run.sh
```

They check a gamepad's short presses and the launcher's volume.

## How it works

- `components/dxx/rebirth` is DXX-Rebirth as a git submodule, without
  changes. Upstream builds with SCons and a configure step. Instead,
  `components/dxx/CMakeLists.txt` lists the sources of a Descent 1 build
  without OpenGL, and `port/dxxsconf.h` replaces the configure result.
- Rebirth's software renderer only exists on SDL 1.2. `shim/` has the SDL 1.2
  headers from [sdl12-compat](https://github.com/libsdl-org/sdl12-compat),
  and `port/sdl12_*.c` implements the part of SDL 1.2 that the engine uses:
  - `sdl12_video.c` converts the game's 8-bit picture to RGB565 with the
    P4's Pixel Processing Accelerator (PPA): its blending engine reads the
    picture through the palette. `display.c` (from tanmatsu-redalert) then
    uses the PPA on the second core to scale and rotate the picture onto
    the 800×480 panel.
  - `sdl12_events.c` converts the BSP's PC scancodes into SDL 1.2 key
    events, and the USB mouse and gamepad into SDL 1.2 mouse and joystick
    events. `usb_hid.c` runs the USB host with `components/badge_hid`
    (konsool-HID's, as in tanmatsu-duke3d, changed so that it does not
    fill the BSP's input queue and keeps the gamepad's last 16 changes, so
    that a press shorter than a frame is not lost).
  - `sdl12_audio.c` converts the game's 11025 Hz 8-bit sound to the
    codec's 44100 Hz 16-bit stereo. `audio.c` sends it to the codec.
    `tpk_audio_launcher.c` (from tanmatsu-port-kit) reads the launcher's
    volume.
  - `sdl12_image.c` reads the PCX pictures of the title screens and
    briefings.
- Rebirth plays its built-in HMP music through SDL_mixer, or on Windows
  through the system's MIDI player. The build uses a copy of `songs.cpp`
  that takes the Windows path. `port/music_tanmatsu.cpp` converts each song
  to MIDI with Rebirth's `hmp2mid()` and plays it on
  [libADLMIDI](https://github.com/Wohlstand/libADLMIDI). The audio task on
  the second core adds the music to the game's sound. The OPL3 runs at
  22050 Hz and is upsampled, which takes about 30% of the second core.
- `components/adlmidi` builds libADLMIDI (a git submodule) as an ESP-IDF
  component that other badge apps can use. It has only the DOSBox OPL3
  emulator, which runs from IRAM, and only the instrument banks that the app
  asks for. It also fixes `adl_setRunAtPcmRate()`, which libADLMIDI ignores
  when the chips already exist. Its `CMakeLists.txt` lists the options.
- `components/esp_driver_ppa` is ESP-IDF's PPA driver with one addition:
  `ppa_blend_set_l8_clut()` lets the blending engine read 8-bit pixels
  through a colour table (L8), which the driver does not offer yet. The
  project's copy replaces ESP-IDF's.
- `components/physfs` builds [PhysicsFS](https://icculus.org/physfs/) (a
  git submodule), which Rebirth uses for all file access.
- `port/dxx_prefix.h` is included before every engine source. The
  toolchain makes `int32_t` a `long`, and Rebirth expects an `int`.
- `port/dxx_tanmatsu.cpp` starts the game on a task with a 256 KB stack in
  PSRAM. When the game exits, the badge returns to the launcher.
- `linker.lf` puts the engine's static data in PSRAM.
- There is no stall detector: nothing ends a game that hangs while the
  interrupts still work. Then switch the badge off. ESP-IDF's interrupt
  watchdog restarts the badge when the interrupts stand still for 300 ms.
  After a crash the release starts again.

## Licence

Descent for Tanmatsu is licensed like DXX-Rebirth: under the GNU General
Public License, version 3, with the additional permission for the code under
the original Parallax licence. [LICENSE](LICENSE) is Rebirth's
`COPYING.txt`, with the Parallax licence. The Parallax licence permits
non-commercial use only.

Some parts keep their own licence:

| Part | Licence |
|---|---|
| DXX-Rebirth (`components/dxx/rebirth`) | GPL-3.0 with the Parallax licence |
| Tanmatsu port (`main/`, `components/dxx/port/`) | GPL-3.0-or-later |
| `port/display.c`, `port/display.h` (from tanmatsu-lara) | MIT |
| `port/sdlog.c`, `port/sdlog.h`, `port/audio.c`, `port/audio.h` (from tanmatsu-lara) | BSD-2-Clause |
| `port/tpk_audio_launcher.c`, `port/tpk_audio_launcher.h` (from tanmatsu-port-kit) | BSD-2-Clause |
| `port/cardtest.c`, `port/cardtest.h` (from tanmatsu-jazz2) | MIT |
| SDL 1.2 headers (`components/dxx/shim/`) | Zlib |
| PhysicsFS (`components/physfs/physfs`) | Zlib |
| libADLMIDI (`components/adlmidi/libADLMIDI`) | GPL-3.0-or-later, with parts under GPL-2.0-or-later, LGPL-2.1-or-later, MIT and BSL-1.0 |
| libADLMIDI component glue (`components/adlmidi`) | MIT |
| PPA driver (`components/esp_driver_ppa`, from ESP-IDF) | Apache-2.0 |
| USB HID host (`components/badge_hid`, from konsool-HID) | MIT, and Unlicense OR CC0-1.0 |
| Letters of the message screens (`main/unscii_16.h`, from [unscii-16 by Viznut](http://viznut.fi/unscii/)) | CC0-1.0 |
| Motion sensor driver (nicolaielectronics/bmi270, which the BSP brings with it; the game does not use it) | BSD-3-Clause |
| Build scaffolding from tanmatsu-template | CC0-1.0 |

The project follows the [REUSE](https://reuse.software/) specification. Run
`reuse --include-submodules lint` to check.

Descent is a trademark of Interplay Productions. This project is not
affiliated with or endorsed by Interplay or Parallax Software.
