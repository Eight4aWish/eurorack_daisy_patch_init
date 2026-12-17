# daisy_chaos: Secret

> **Released: v1.3.0, 2026-12-17.** Tag `secret-v1.3.0`, assets `secret-v1.3.0.bin`
> and `secret-v1.3.0-NOTICES.txt`; the page is at
> <https://eight4awish.com/modules/secret/>. Two changes from v1.2.0, both played on
> David's module first:
>
> - **TUNE is a fine tune.** Two semitones either side of its centre, even in cents and
>   unquantised; the centre is C3 (130.81 Hz) with 0 V on J3, and V/OCT sets the note and
>   the octave. It ran 27.5–880 Hz before. Each model sits its own distance off the note,
>   so the knob's job is to trim a model by ear. On 2026-12-12 it was three octaves with a
>   semitone settle, for a day; why that went is in `docs/SECRET.md`, "Tuning by the knob".
>   On his module since 2026-12-13: "the tuning work really well".
> - **TAME's ring stays dark on the eight models TAME has no hold on.** David's idea,
>   2026-12-17, and on his module that day: "the dark ring is clear".
>
> The file was replaced later that day, and the tag moved to match, so that anyone can build
> the same one (see [Build](#build)). The first one held the path of the folder it was built
> in. It plays the same, so there is no need to update from it.
>
> **v1.2.0, 2026-12-10.** Tag `secret-v1.2.0`, assets `secret-v1.2.0.bin`
> and `secret-v1.2.0-NOTICES.txt`. Twenty-four models on two buttons: B1,
> PITCHED, steps through twelve that hold a pitch, and B2, WILD, through twelve that
> wander. Twelve of the twenty-four are new, chosen by ear from fifteen measured
> candidates (`docs/SECRET.md`, section 3). A model may spend about 80% of an audio
> block at its step cap, up from 65%, which lifts every top note about three and a
> half semitones. It ran on David's module as 1.2.0-dev from 2026-12-08: played on
> 2026-12-09 ("the new models sound great"), and measured there that day at 63–80%
> of a block at the cap, across all twenty-four. The released binary is that source
> with the version string changed, built from the tagged commit. It went onto
> David's module after the release, the same day (`make program-live`; the build
> folder's file and the release asset have the same SHA-256): the module reports
> firmware 1.2.0 at `4101214`, boots on Rössler on B1 in Drone, and logs a peak load
> of 10% on Rössler at 338 Hz, one step a sample.
>
> **v1.1.0, 2026-10-12.** Tag `secret-v1.1.0`, assets `secret-v1.1.0.bin` and
> `secret-v1.1.0-NOTICES.txt`. Twelve models on B1. Played on David's module before
> release.
>
> **v1.0.0, 2026-10-02.** Tag `secret-v1.0.0` on `a29bb01`, asset `secret-v1.0.0.bin`.
>
> **What changed in 1.1.0 (developed from 2026-10-09).**
> TAME's SYNC is gone, at David's direction: no hard sync, and models left less
> tamed where that is their nature. TAME is now **delayed feedback control**, which
> settles each model on one of its own periodic orbits; Lorenz, Chua and
> Lorenz–Lü–Chen have none it can find, so TAME leaves them free (2026-10-10, after
> a day on the push alone, which was faithful but inaudible). B2 has no job, kept
> for a later one. Secret runs at 480 MHz, and every step cap was re-measured
> there. The Brusselator is tuned to the octave it actually
> sounds in. B1 stays one list of twelve: banks of six on two menu levels were
> tried the same day and dropped, and more models will come as another *volume* of
> twelve rather than as banks. Notes start at a zero crossing, and a gate re-seeds
> only from silence.
>
> **Bench after release, 2026-10-02, on the 1.0.0 build.** Scope (step 6): both the
> X/Y CV on J7/J8 and the audio on J9/J10 draw on Tiliqua's `xbeam`. V/Oct (step 4):
> pitch follows J3. The octave scale was not measured against a tuner. David's
> view is that strict 1 V/oct doesn't matter for this voice, so there is no
> calibration of our own. TAME (step 3): it works when it's needed, and every model
> can be brought under some form of control. That's David's verdict; the modes
> weren't compared one by one.
>
> **Running on the Alchemy Lab since 2026-09-30.** First bench session:
> sound and the gated envelope work. GATE moved from J6 to J4, and Drone now
> ignores GATE, because its re-seed clicked on every sequenced note. The TAME
> listening tests, V/Oct accuracy and the scope check (steps 3, 4 and 6 below)
> were left for later. The plan and the measurements behind it are in
> [`docs/SECRET.md`](../docs/SECRET.md).
>
> **2026-10-01, second session, with the USB log.** The occasional freeze, mostly
> on Chua, was the load governor living in the control loop: Chua's audio blocks
> reached 94% of their time, and one past 100% starved the loop that should have
> throttled it. The governor now runs in the audio callback, and no freeze has
> been seen since. Chua at its step cap (~1.3 kHz) is throttled to about half
> speed, so its Teensy-era `maxStepsPerSecond` is too high for this 400 MHz
> board. The remaining logged clicks are Chua's documented stutter corner (guard
> re-seeds at CHAOS a 9.25–10.9, CHAR b 12–13.7), a model change, and Duffing's
> near-vertical well switches above ~650 Hz, which is aliasing rather than a
> fault. The Drone/Gated switch no longer clicks.
>
> **Twelve models (2026-10-01).** Bank 2 was chosen by ear from nine measured
> candidates (`docs/SECRET.md`, section 3) and added after bank 1 as one list of
> twelve on B1. Every model's step cap
> is measured on the board with `make BENCH=1`: at its cap with TAME on, a block
> takes 64–71% of its time, so nothing can overrun. On this chip four models top out
> inside the playing range, and a note above the top plateaus: Hindmarsh–Rose
> ~200 Hz, Chua ~410 Hz, Colpitts ~570 Hz, Moore–Spiegel ~730 Hz, at mid settings
> and 400 MHz. At 480 MHz (1.1.0) the caps rose and the tops with them, in
> proportion: Hindmarsh–Rose ~190 Hz (its cap fell, to pay for TAME), Chua ~520,
> Colpitts ~660, Moore–Spiegel ~880. Scaled from the 400 MHz figures, not re-measured.
> A bigger integration step would lift them 3–4×, at some change in sound;
> undecided (`docs/SECRET.md`).

A chaotic oscillator for the **Hermetic Modular Alchemy Lab (V2)**. It runs
continuous strange attractors as audio, with V/Oct, and a **TAME** control that
settles each attractor onto one of its own periodic orbits, rough to clean as it
turns. The ones that won't be tamed stay free.

*Seven for a secret, never to be told.* **Secret** is the release name. It
succeeds the Teensy 4.1 **Chaos** module in
[`eurorack_modules`](https://github.com/Eight4aWish/eurorack_modules), whose
hardware has run Secret too since 2026-11-11, with the same twenty-four models on its own
panel (`docs/TEENSY_CHAOS.md` there).

## Panel

| Control | Job |
| --- | --- |
| P1 **TUNE** | a fine tune: two semitones either side of C3 (130.81 Hz) at its centre, unquantised; V/OCT on J3 sets the note and the octave. In v1.2.0 and before: 27.5–880 Hz across the knob |
| P2 **CHAOS** | the bifurcation parameter; plus CV on J5 |
| P3 **CHAR** | the secondary parameter |
| P4 **TAME** | delayed feedback, from none (0) to the model's full gain (1); plus CV on J6 |
| P5 **AD** | envelope attack + decay |
| P6 **SR** | envelope sustain + release |
| B1 **PITCHED** | the twelve models that hold a pitch (see below) |
| B2 **WILD** | the twelve that wander round the note (in v1.1.0: no job) |
| B3 | envelope: Drone (VCA open) or Gated by J4 |

The button that is playing shows its model's colour and the other is dark. Each
keeps its place: the first press of the dark button comes back to the model it was
left on, and each press after that steps to its next. B3 sits between AD and SR,
the knobs it belongs with. The faceplate boards made for v1.1.0 read MODEL on B1 and
leave B2 blank; the panel files now letter them PITCHED and WILD.

| Jack | Job |
| --- | --- |
| J3 | V/OCT in |
| J4 | GATE in, above +1.2 V. In Gated mode a rising edge opens the envelope and re-seeds the attractor, as on the Teensy, but only from silence: if the last note is still sounding, the envelope retriggers from where it is and the attractor carries on. Each channel's attack starts at a zero crossing (`docs/SECRET.md`, "Note starts"). Drone ignores it |
| J5 | CHAOS CV in |
| J6 | TAME CV in |
| J7 / J8 | X / Y CV out: the raw attractor, for a scope (Tiliqua `xbeam`) |
| J9 / J10 | audio L (X) / R (Y) |

**The twenty-four models**, in order on each button, by the colour of its LEDs.
The colours are the same twelve on both. *Italics* are new in 1.2.0; the others
keep the colour they had in v1.1.0, and Lorenz, Chua, Lorenz–Lü–Chen and
Hindmarsh–Rose have moved from B1 to B2.

| | B1: pitched | B2: wild |
| --- | --- | --- |
| orange | Rössler | *Genesio–Tesi* |
| yellow | Van der Pol | *Sprott P* |
| blue | *Sprott K* | Lorenz |
| magenta | *Ueda* | Chua |
| green | Duffing | *Sprott G* |
| white | Coupled Rössler | *Shimizu–Morioka* |
| red | Driven pendulum | *Rikitake* |
| cyan | *Aizawa* | Lorenz–Lü–Chen |
| violet | Moore–Spiegel | *Arneodo* |
| lime | Forced Brusselator | *Dadras* |
| pink | Chaotic Colpitts | *Sprott H* |
| teal | *Thomas* | Hindmarsh–Rose |

**v1.1.0 had the first twelve on B1** in this order: Rössler,
Van der Pol, Lorenz, Chua, Duffing, Coupled Rössler, Driven pendulum,
Lorenz–Lü–Chen, Moore–Spiegel, Forced Brusselator, Chaotic Colpitts,
Hindmarsh–Rose. Banks of six on B1's two levels were built on 2026-10-09 and
dropped the same day; a button to each list needs no menu.

**TAME, model by model.** TAME is delayed feedback control (Pyragas, 1992): it
adds to one equation the difference between a variable now and one note period
ago. When the system is on one of its own periodic orbits that difference is zero,
so a clean tone at the top of the knob is a genuine solution of the equations, not
a looped slice. It rises with the square of the knob, at a gain set per model from
host measurements (`chaos_core/tools/tametest.cpp`, 2026-10-10):

| Model | What TAME does |
| --- | --- |
| Rössler, Coupled Rössler | rough to clean, the spiral intact on the scope |
| Duffing | wild through the first half, then from its subharmonics onto the note |
| Driven pendulum | rough to mostly clean, through its angle |
| Moore–Spiegel | rougher around halfway, then clean at the top, through its jerk equation |
| Chaotic Colpitts | cleaner; the orbit it finds sits about 3 semitones from the free voice |
| Hindmarsh–Rose | subtle: its bursts grow more regular, through its slow current |
| Van der Pol, Forced Brusselator | periodic already: nothing to tame |
| Lorenz, Chua, Lorenz–Lü–Chen | none: the feedback only cleans them by forcing, so TAME leaves them free |
| *Sprott K, Ueda, Aizawa* | rough to clean, with almost no push (1% or less) |
| *Genesio–Tesi, Sprott G, Sprott P* | rough to clean; Sprott G changes most |
| *Dadras* | clean at its best-known setting, partly elsewhere |
| *Thomas, Arneodo, Sprott H, Rikitake, Shimizu–Morioka* | none found across their range, so TAME leaves them free |

The rows in italics are 1.2.0's, from host measurements on 2026-12-08. The new models
were played on the module the next day, but these rows were not checked one by one.

What each one is, and why it was chosen, is in `docs/SECRET.md`, section 3.

CV into CHAOS and TAME: ±5 V sweeps the knob from its centre to either end. The
rings show knob plus CV. TAME's ring stays dark on the eight models TAME has no hold
on (since v1.3.0). Each button's LED shows its current choice by colour.

Boot gestures belong to the board: **B3** held at power-on enters DFU for
flashing, and **B1 + B2** runs the factory CV calibration.

Not in this first build: presets, EXT DRIVE (J1), SYNC in (J2), FREEZE, and a
V/Oct calibration of its own (see below).

### Faceplate

`panel/` holds a Secret faceplate to have made. It is Hermetic's own front-panel template
from the Alchemy SDK (`deps/alchemy-sdk/panel/`), with the placeholder text replaced by
Secret's labels. The template is MIT, © Hermetic Modular LLC, so its notice travels with
it: `panel/LICENSE-hermetic.txt`. Every hole position, copper ring and LED window is still
Hermetic's. Two things differ:

- **The lettering is the other Eight4aWish faceplates':** white silkscreen in KiCad's
  stroke font, condensed, 2.6 mm for the labels and 3 mm for the name and the maker, with
  the name in title case ("Secret", like every other module's), midway between the top
  edge and the top rule, as the maker sits between the bottom rule and the bottom edge. Hermetic's is Avenir Next at 1.5–1.8 mm, in
  bare ENIG copper through a solder-mask opening. The first boards (November 2026) kept
  Hermetic's typeface and sizes and set the name on the top rule; beside the other
  faceplates both read wrong.
- **The holes are drilled, not cut.** Hermetic cut the holes and slots in the board outline
  and order edge plating, with a comment asking JLCPCB to plate them along with the edges.
  Edge plating more than tripled the price (£58 against £18 with ENIG alone, 2026-11-03).
  So `make_panel.py` turns each one into a plated hole in the drill file, as on the other
  faceplates, and drops the copper marks that tell JLCPCB which edges to plate. The rings
  and every mask opening are unchanged; only the board's outer edges stay bare.

J1/J2 are left unlabelled because Secret does not use them.

```sh
python3 panel/make_panel.py --gerbers   # secret_panel.kicad_pcb, the JLCPCB zip, a preview
```

The script needs KiCad 9's `kicad-cli`. To order, upload `secret_panel_gerbers.zip` to
JLCPCB with ENIG, black solder mask, white silkscreen, 1.6 mm and Remove Mark. Leave edge
plating off and the order comment empty; Hermetic's `panel/README.md` asks for both only
because its holes are cut in the outline. The website's panel image is a different thing: a
render in the series style, made with `build123d/panels/alchemy_secret.py`.

## Build

Like the other apps here, a standard Daisy Makefile, laid out after Hermetic's
[`alchemy-template`](https://github.com/hermetic-modular/alchemy-template). The
difference: it builds against the **SDK's own pinned libDaisy**
(`deps/alchemy-sdk/vendor/libDaisy`), not `deps/daisy/libDaisy`. They are
different commits, and this is the one the SDK is tested against.

```sh
git submodule update --init --recursive deps/alchemy-sdk
cd daisy_chaos
make libdaisy      # once
make               # build/secret.bin
```

**To get the released file, byte for byte**, build the release's tag in a fresh clone with
the compiler the release was built with, xPack GNU Arm Embedded GCC
[12.3.1-1.2](https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases/tag/v12.3.1-1.2),
the `darwin-arm64` download (Apple Silicon):

```sh
git clone --branch secret-v1.3.0 https://github.com/Eight4aWish/eurorack_daisy_patch_init.git
cd eurorack_daisy_patch_init
git submodule update --init --recursive deps/alchemy-sdk
cd daisy_chaos
export GCC_PATH=/path/to/xpack-arm-none-eabi-gcc-12.3.1-1.2/bin
make libdaisy && make
shasum -a 256 build/secret.bin     # compare with the release notes
```

The folder doesn't matter. The compiler does: another version gives a working build that isn't
the same file, and so does the same version for another system, because its C library
carries the paths it was itself built in.

Any other build needs `arm-none-eabi-gcc` 12 or later. The newlib "`_close` is not implemented"
link warnings are normal: the SDK's own template gives the same eight.

**Measuring step caps:** `make clean && make BENCH=1`, then flash. At power-on,
before audio starts, it runs every model flat out at its step cap, at TAME 0 and
TAME 1, and logs the block load and cycles per step over USB (`logs`, below). It
runs in the control loop, so a model that costs too much can't freeze anything.
It is for setting `maxStepsPerSecond` from this chip, not for playing:
`make clean && make` again afterwards.

**480 MHz.** Secret runs the STM32H750 at 480 MHz, where libDaisy's Seed init
defaults to 400: a default Electrosmith keep from when the chip was only rated to
400, while Hermetic advertise the Alchemy Lab at 480. The SDK's board init has no
option for it, so the link wraps its one `seed.Init()` call and passes boost on
(`--wrap` in the Makefile, the wrapper in `src/secret.cpp`); the SDK and libDaisy
are untouched. The boot log line reports the clock. `make clean && make CLOCK400=1`
builds a 400 MHz firmware, for comparison or if a board ever misbehaves at 480.
First run 2026-10-09: boots and plays, idle load 11–12% → 9%.

## Flash

**With Secret already running**, no buttons:

```sh
make program-live    # needs node, and dfu-util >= 0.11
```

It asks the module over USB (HostLink) to reboot into its bootloader, and has
`dfu-util` wait for it in the same step. The reboot only opens the bootloader's
~2 s window, so a separate check-then-flash misses it.

**From anything else** (another firmware, or a first install):

1. Connect the **front-panel** USB-C.
2. Power on while holding **B3**. The rings spin a warm-white comet, then breathe
   slowly: the module is in DFU mode.
3. `make flash`, or load `build/secret.bin` in the
   [Hermetic Modular Web Programmer](https://hermeticmodular.com/program).

`make flash` refuses any DFU device that doesn't offer QSPI at `0x90040000`. The
one that doesn't is the STM32 ROM DFU (`@Internal Flash /0x08000000`), reachable
only through the Seed2 DFM's onboard micro-USB and meant for installing the
bootloader itself. `make dfu-list` shows what's attached.

## Watching it over USB

Secret runs HostLink's diagnostics on the front USB-C:

```sh
HL=../deps/alchemy-sdk/tools/hostlink-cli/hostlink.mjs
node $HL -p /dev/cu.usbmodem* logs --follow   # boot line, panel changes, clicks
node $HL -p /dev/cu.usbmodem* watch           # live gauges
```

**Use the `cu.*` port on macOS.** With no `-p` the CLI opens the first
`/dev/tty.usbmodem*`, which blocks waiting for carrier detect, so the CLI hangs
before sending anything. A real timeout from the module takes 3 s, so a longer
hang is the port, not the firmware.

| Gauge | Meaning |
| --- | --- |
| `cpu.avg`, `cpu.max` | audio callback load, %. The peak resets on each model change |
| `gov.scale` | load governor: 1 = not throttling |
| `steps` | RK4 steps per sample the current pitch asks for, which sets the cost |
| `model`, `hz`, `chaos`, `char`, `tame`, `gate`, `env` | what the DSP is getting |
| `tune` | TUNE's trim, in semitones from C3: −2 to +2, 0 at the knob's centre. The rest of `hz` is V/OCT. The sixteenth gauge, which is the SDK's limit |
| `guard` | divergence-guard re-seeds on the current model |
| `jumps` | output discontinuities seen (see below) |
| `cal` | whether the board's CV calibration record was found |

**The click log.** The audio callback watches every sample-to-sample step. One
over 0.5 of full scale is a discontinuity, not a waveform: a full-scale sine at
880 Hz moves at most 0.12 per sample. For each one it logs the model, CHAOS, CHAR,
pitch, TAME, Drone or Gated, and what else happened in that block: a `guard`
re-seed, a `gate` re-seed, a `model` change, or the `governor` holding the pitch
back. At most four lines a
second; `+N more` counts the ones in between. Panel changes are logged too, so
the clicks can be read against what was being played.

## First time on the bench

In order, so a failure points at one thing:

1. **It boots.** The rings show the six knob positions, B1's LED is orange
   (Rössler) and B2 is dark.
2. **Sound.** J9/J10 into the mixer, TUNE at noon (C3, about 131 Hz, with nothing in J3; v1.2.0: ~155 Hz), TAME at 0: Rössler's
   rough, pitched drone.
3. **TAME.** Turn it up on Rössler: rough, then smoother by halfway, then a clean
   tone. Try each model on B1 against the table above. These are the listening
   tests from `SECRET.md` section 2.
4. **V/Oct.** On Van der Pol with TAME at 1 (periodic, so a tuner can read it), feed J3
   from a quantiser (Scales) and check octaves. TUNE trims the offset. If
   octaves come out consistently stretched or squeezed, that's the input gain,
   and the reason for the calibration below.
5. **Gate.** B3 to Gated, a clock or gate into J4, AD and SR to taste.
6. **Scope.** J7/J8 into Tiliqua's `xbeam` as X/Y.

The load governor runs inside the audio callback: if a block takes more than 75%
of its time, the next one runs fewer integration steps, and the pitch goes flat
rather than the module freezing. It lights the Seed's own LED, which may not be
visible behind the panel; the `gov.scale` gauge shows it too. The first build ran
the governor from the control loop, where an overrunning callback starves it, so
it could never act. If a high note sounds flat on one model, that's the governor,
and that model's `maxStepsPerSecond` needs retuning for this board.

## Known limits of this build

- **V/Oct accuracy.** The board's factory calibration measures each jack's zero
  point, but its gain is a design constant (`CvInput::SetCalibration`), so the
  scale is only as good as the resistors. On the bench, pitch follows J3, and
  strict 1 V/oct was judged not to matter for this voice (2026-10-02). A two-point
  calibration of our own, like Joy's `common/voct_cal.h`, is there if that changes.
- **CV is read at 1 kHz** through the board's smoothed `AnalogControl`, not at
  audio rate. That's fine for notes and modulation, but not for audio-rate FM.
- **X/Y CV updates once per audio block** (2 kHz), not per sample.
- **No presets.** The knobs are physical; the three button choices reset at power-on.
