# legio_braids: Joy on Legio

**Joy on Legio** is [Joy](../daisy_braids_oled/README.md#oscillator-banks), the macro oscillator from
Mutable Instruments' Braids, with all 48 models in Joy's eight banks. This folder puts it on Noise
Engineering's **Legio**, a 6HP Daisy Seed2 DFM platform. The DSP is Braids' own, unchanged, at its own
96 kHz in its own blocks of 24, as on Joy and [Joy Lite](../daisy_joy_lite/README.md). The panel uses the same
gestures as [Secret on Legio](../legio_chaos/README.md).

**Released v1.0.0, 2026-12-28** (tag `joy_legio-v1.0.0`): `joy_legio-v1.0.0.bin` with its NOTICES. It
compiles to 122,020 bytes of the 131,072 allowed, at `-O2` as Joy is built, and its panel logic passes
`make test-host`. Guide: https://eight4awish.com/modules/joy-legio/

## The panel

| Control | Job |
| --- | --- |
| Knob 1 + CV 1 | **TIMBRE**. The Legio sums each knob with its CV jack in hardware. |
| Knob 2 + CV 2 | **COLOR** |
| Enc CV jack | **V/OCT**. The board calibrates it at power-on. C3 at 0 V. |
| FSU jack | **GATE**. A rising edge strikes the model and opens the envelope. |
| In L | **FM**, Braids' FM input. Read once a block, as on Braids, from the block before. In R does nothing. |
| Left switch | **Up:** banks 1 to 4, 27 models. **Down:** banks 5 to 8, 21 models. A flip to either end returns to the model that half was left on, and the encoder steps through the half, one model a click, through its banks in order, wrapping. **Middle:** the encoder sets **FM depth**, and the model chosen last keeps playing. |
| Right switch | **Middle:** the encoder does what the left switch says. **Up:** the encoder is **TUNE**, fine only: a whole tone either side in 1.5-cent clicks; a press goes back to true pitch. **Down:** the envelope, **ATTACK** then **DECAY**; a press moves from one to the other. When both switches are off the middle, the right switch wins. |
| Encoder press | With the right switch in the middle: **mute**. |
| Left LED | The bank, in its own colour (below). Dark in an edit mode: TUNE, the envelope, or FM depth. |
| Right LED | The model in the bank: 1 orange, 2 yellow, 3 blue, 4 magenta, 5 green, 6 white, 7 red, 8 cyan (Secret's first eight slot colours). In an edit mode, the setting: TUNE in amber, turning green at true pitch; ATTACK in amber and DECAY in blue, each brighter as it goes up; FM depth in blue, brighter as it goes up. |
| Muted | Both LEDs dark. An edit mode still shows its setting. |

| Left LED | Bank | Models, 1 to 8 |
| --- | --- | --- |
| white | ANALOG | CSAW, MORPH, SAW/SQUARE, FOLD, SUB SQUARE, SUB SAW |
| yellow | SYNC+3X | SQUARE SYNC, SAW SYNC, TRIPLE SAW, TRIPLE SQUARE, TRIPLE TRIANGLE, TRIPLE SINE |
| orange | STACK+FM | BUZZ, RING, SAW SWARM, SAW COMB, HARMONICS, FM, FEEDBACK FM, CHAOTIC FM |
| red | FLT+VOX | LP, PEAK, BP and HP filtered, VOSIM, VOWEL, VOWEL FOF |
| green | PHYSIC | PLUCKED, BOWED, BLOWN, FLUTED |
| cyan | PERCUS | BELL, DRUM, KICK, CYMBAL, SNARE, QUESTION MARK |
| blue | WAVES | WAVETABLES, WAVE MAP, WAVE LINE, WAVE PARAPHONIC |
| violet | NOISE | FILTERED NOISE, TWIN PEAKS, CLOCKED NOISE, GRANULAR CLOUD, PARTICLE NOISE, DIGITAL MODULATION, TOY |

The top half's banks are warm colours and the bottom half's cool. What TIMBRE and COLOR do on each
model is in [Joy's bank tables](../daisy_braids_oled/README.md#oscillator-banks).

**The envelope** is Joy Lite's: ATTACK and DECAY each run from 1 ms to 6 s on a square law, and it
holds open while the gate is high. It starts at a 1 ms attack and a half-second decay.

**The gate** works as Joy Lite's does. The voice drones until the first gate, which hands the VCA to the
envelope. Unmuting brings the drone back until the next gate. The percussive models (PLUCKED, the
PERCUS bank) sound only when struck, by a gate or by changing model.

**FM depth** starts at none, so the audio on In L can be blended in from nothing. All the way up it is
Braids' full depth, 30 semitones at full scale, which is where Joy has it fixed
(`joy::kFmDepthSemitones`). In L is AC-coupled, so it takes audio and LFOs, not a
steady offset. Like Braids, it changes the pitch once a block, 4,000 times a second.

**Not here,** as on Secret: nothing is kept over a power cycle. The board saves only its own calibration
and encoder state. There is no sync input.

## Build

```sh
git submodule update --init deps/open-legio && git submodule update --init --recursive deps/mutable/eurorack
make -C legio_braids setup       # once: open-legio's pinned GCC 13.3.1 (needs node 24 or newer)
make -C legio_braids             # build/ship/joy_legio.bin
make -C legio_braids CONFIG=test # asserts on, and open-legio's USB log
make -C legio_braids test-host   # the panel and the voice on this computer, no hardware
```

It builds on Noise Engineering's [open-legio](https://github.com/noiseeng/open-legio), pinned as a
submodule, as Secret on Legio does: their board layer, linker script and compiler, not libDaisy. The
image goes into the H750's 128 KB of internal flash and is copied into RAM at power-on, so 128 KB is the
limit, and the link fails past it. All 48 models leave 8.8 KB free. `BRAIDS_OPT=-Os` makes more room if
it is ever needed.

There are two sets of flags:
- **`src/legio_joy.cpp`, the board half,** uses open-legio's own flags from its `build.json`.
- **`src/engine.cpp` and Braids** use Joy's, from libDaisy's core Makefile: `-O2`, IEEE floats and
  `-fshort-enums`. So Braids is compiled as it is on the patch.Init.

The host test builds Braids with `TEST` defined, which swaps stmlib's two Arm instructions for plain C.

## Flash

As [Secret on Legio](../legio_chaos/README.md#flash). Without a compiler, the release's `.bin` goes on
from Chrome with the [Daisy Web Programmer](https://flash.daisy.audio): put the Seed in DFU mode (hold
BOOT, tap RESET, let go of BOOT), connect, choose the file under "Or select a file from your computer",
and Program. From the source, `make -C legio_braids flash` does the same with `dfu-util`. Write down
which Noise Engineering firmware is on the module first. It can be put back at any time, free, from
[their firmware page](https://noiseengineering.us/portal/firmware/).

## Building the release file

`joy_legio-v1.0.0.bin` is a clean build from its tag. On an Apple Silicon Mac, with the GCC open-legio
pins (Arm GNU Toolchain 13.3.Rel1, darwin-arm64), these steps give the same file byte for byte:

```sh
git clone --branch joy_legio-v1.0.0 https://github.com/Eight4aWish/eurorack_daisy_patch_init.git
cd eurorack_daisy_patch_init
git submodule update --init deps/open-legio && git submodule update --init --recursive deps/mutable/eurorack
make -C legio_braids setup
make -C legio_braids
shasum -a 256 legio_braids/build/ship/joy_legio.bin
```

Any folder will do. Another compiler, or the same one for another system, gives a working build that
isn't byte for byte this one.

## Licence

MIT, like the rest of this repository. Braids is MIT, © Emilie Gillet (Mutable Instruments). open-legio
is MIT, © Noise Engineering. A release `.bin` also carries a few routines from newlib, the C library in
that GCC: [NOTICES.txt](NOTICES.txt) lists everything compiled into it, with the notices each licence
asks a binary to carry (`python3 common/tools/notices.py joy_legio` writes it). This is an independent
community firmware, not affiliated with or endorsed by Noise Engineering or Mutable Instruments.
