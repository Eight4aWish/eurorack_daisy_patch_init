# legio_chaos: Secret on Legio

**Secret** is the chaotic-attractor oscillator from [`daisy_chaos/`](../daisy_chaos/README.md) (the
Hermetic Modular Alchemy Lab). This folder puts it on Noise Engineering's **Legio**, a 6HP Daisy
Seed2 DFM platform. It uses the same twenty-four models and the same `common/chaos_core` DSP, unchanged.

**Released v1.0.0, 2026-12-27** (tag `secret_legio-v1.0.0`): `secret_legio-v1.0.0.bin` with its NOTICES.
This folder on `main` has the LEDs that v1.1.0 will carry: the left LED shows the bank and the right one the
model. v1.0.0 shows the model on the left and the edit menu on the right.
It compiles to 110,692 bytes of the 131,072 allowed, and its panel logic passes `make test-host`. Guide:
https://eight4awish.com/modules/secret-legio/

## The panel

| Control | Job |
| --- | --- |
| Knob 1 + CV 1 | **CHAOS**. The Legio sums each knob with its CV jack in hardware. |
| Knob 2 + CV 2 | **TAME** |
| Enc CV jack | **V/OCT**. The board calibrates it at power-on. C3 at 0 V. |
| FSU jack | **GATE** |
| Left switch | **Up:** the twelve pitched models. **Down:** the twelve wild ones. A flip to either end returns to the model that bank was left on, and the encoder steps through it, one model a click, wrapping. **Middle:** the encoder sets **CHAR**, and the bank chosen last keeps playing. |
| Right switch | **Middle:** the encoder does what the left switch says. **Up:** the encoder is **TUNE**, a whole tone either side of C3 in 1.5-cent clicks; a press goes back to C3. **Down:** the envelope, **AD** then **SR**; a press moves from one to the other. When both switches are off the middle, the right switch wins. |
| Encoder press | With the right switch in the middle: **mute**. |
| Left LED | The bank: **white** for the twelve pitched models, **red** for the twelve wild ones. Dark in an edit mode: TUNE, the envelope, or CHAR. |
| Right LED | The model in the bank, in the Alchemy Lab's twelve slot colours, the same on both banks. In an edit mode, the setting: TUNE in amber, turning green exactly at C3; AD in yellow and SR in blue, each brighter as it goes up; CHAR in blue, brighter as it goes up. |
| Muted | Both LEDs dark. An edit mode still shows its setting. |

AD and SR are the Alchemy Lab's two envelope macros. AD sets the attack (0.5 ms to 1 s) and the decay
(2 ms to 2 s) together. SR sets the sustain and the release (2 ms to 4 s) together.

**The gate** works as Joy Lite's does. The voice drones until the first gate, which hands the VCA to the
envelope. Unmuting brings the drone back until the next gate. A gate re-seeds the attractor only from
silence, as on the Alchemy Lab.

**Not yet here,** as on the Alchemy Lab's first flash:
- Nothing is kept over a power cycle. The board saves only its own calibration and encoder state.
- The two audio inputs do nothing yet.
- There is no FREEZE.

## Build

```sh
git submodule update --init deps/open-legio
make -C legio_chaos setup       # once: open-legio's pinned GCC 13.3.1 (needs node 24 or newer)
make -C legio_chaos             # build/ship/secret_legio.bin
make -C legio_chaos CONFIG=test # asserts on, and open-legio's USB log
make -C legio_chaos test-host   # the panel and the voice on this computer, no hardware
```

It builds on Noise Engineering's [open-legio](https://github.com/noiseeng/open-legio), pinned as a
submodule. It uses their board layer, linker script and compiler, not libDaisy. The image goes into the
H750's 128 KB of internal flash and is copied into RAM at power-on, so 128 KB is the limit, and the link
fails past it.

There are two translation units, each with its own flags:
- **`src/legio_secret.cpp`, the board half,** uses open-legio's own flags from its `build.json`.
- **`src/engine.cpp` and chaos_core** use the Alchemy Lab's flags: `-O2` with IEEE floats.

open-legio's flags include `-ffast-math`. That would let the compiler assume chaos_core's `isfinite()`
divergence guard is always true. `engine.o` links ahead of the board, so chaos_core's models are
constructed before the board's constructor starts the audio.

The step caps and the load governor are the Alchemy Lab's, from the same H750 at 480 MHz, at 48 kHz in
blocks of 24.

## Flash

Without a compiler, the release's `.bin` goes on from Chrome with the
[Daisy Web Programmer](https://flash.daisy.audio): put the Seed in DFU mode (steps 2 and 3), connect,
choose the file under "Or select a file from your computer", and Program. On the STM32's ROM
bootloader it writes from 0x08000000, the internal flash, which is where this firmware runs from.

From the source:

1. **Write down which Noise Engineering firmware is on the module.** It can be put back at any time, free,
   from [their firmware page](https://noiseengineering.us/portal/firmware/).
2. Connect the Daisy Seed's USB on the back of the module to the computer, with the module powered in the
   rack.
3. Put the Seed into DFU mode: hold BOOT, tap RESET, then let go of BOOT. open-legio calls these button 1
   and button 2.
4. Run `make -C legio_chaos flash`. It uses `dfu-util`, writing to the STM32's own ROM bootloader at
   0x08000000. It ends with `Error during download get_status` after `File downloaded successfully`,
   and make reports Error 74. That is the module resetting into the new firmware, and it is harmless.

The USB IDs tell you what is on the module. Noise Engineering's own firmware shows up as "Legio Hot Swap"
0483:4e4d, and an open-legio build like this one as 0483:4e4c. `dfu-util` can't flash through the Hot
Swap interface: it stops at the first address, before erasing anything. Use the ROM bootloader.
open-legio's `npm run flash` has its own DFU code, and can switch an open-legio build into the bootloader
itself. Holding the encoder at power-on is open-legio's hardware test mode, not this firmware.

## Building the release file

`secret_legio-v1.0.0.bin` is a clean build from its tag. On an Apple Silicon Mac, with the GCC open-legio
pins (Arm GNU Toolchain 13.3.Rel1, darwin-arm64), these steps give the same file byte for byte:

```sh
git clone --branch secret_legio-v1.0.0 https://github.com/Eight4aWish/eurorack_daisy_patch_init.git
cd eurorack_daisy_patch_init
git submodule update --init deps/open-legio
make -C legio_chaos setup
make -C legio_chaos
shasum -a 256 legio_chaos/build/ship/secret_legio.bin
```

Any folder will do. Another compiler, or the same one for another system, gives a working build that
isn't byte for byte this one.

## Licence

MIT, like the rest of this repository. open-legio is MIT, © Noise Engineering. A release `.bin` also
carries a few routines from newlib, the C library in that GCC: [NOTICES.txt](NOTICES.txt) lists
everything compiled into it, with the notices each licence asks a binary to carry
(`python3 common/tools/notices.py secret_legio` writes it). This is an independent community
firmware, not affiliated with or endorsed by Noise Engineering.
