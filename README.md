# eurorack_daisy_patch_init

Makefile-based firmware projects built on top of Electrosmith **libDaisy** and **DaisySP**, with some ports that also use Mutable Instruments' **eurorack** sources.

This repo is intended to be self-contained via git submodules (no shared external `../deps` tree).

## Released modules

Firmwares offered as finished modules are named after the nursery rhyme
(*"one for sorrow, two for joy…"* — hence **Eight4aWish**):

| Name | Firmware | Version | Based on | Licence |
| --- | --- | --- | --- | --- |
| **Sorrow** | [`daisy_grids/`](daisy_grids/) | v2.4.1 | Mutable Instruments Grids | **GPL-3.0-or-later** |
| **Joy** | [`daisy_braids_oled/`](daisy_braids_oled/) | v1.5.0 | Mutable Instruments Braids | MIT |
| **Joy Lite** | [`daisy_joy_lite/`](daisy_joy_lite/) | v1.4.0 | Mutable Instruments Braids | MIT |
| **Mirth** | [`daisy_neural/`](daisy_neural/) | v1.1.0 | NAM A2-Lite neural amp captures, nineteen not-amps and seven neural filters | MIT |
| **Mirth Lite** | [`daisy_neural/`](daisy_neural/) (`make LITE=1`) | v1.1.0 | as Mirth, for a stock patch.init() | MIT |
| **Secret** | [`daisy_chaos/`](daisy_chaos/) | v1.3.0 | original (the Teensy Chaos), on the Hermetic Modular Alchemy SDK | MIT |
| **Wish** | [`daisy_beads/`](daisy_beads/) | v1.0.0 | Mutable Instruments Beads, on the Hermetic Modular Alchemy SDK | MIT |
| **Wish on Daisy patch.Init()** | [`daisy_beads_patch_init/`](daisy_beads_patch_init/) | v1.1.0 | Mutable Instruments Beads, for a stock patch.init() | MIT |
| **Secret on Legio** | [`legio_chaos/`](legio_chaos/) | v1.1.0 | Secret, on Noise Engineering's open-legio | MIT |
| **Joy on Legio** | [`legio_braids/`](legio_braids/) | v1.0.0 | Mutable Instruments Braids, on Noise Engineering's open-legio | MIT |

**Joy** and **Joy Lite** are the same macro-oscillator generation, on shared calibration
and DSP. Joy v1.5.0 (2026-12-18) has the per-module calibration and libDaisy v9.0.0; Joy Lite's
release is still v1.4.0, with the same changes in the source. Joy is the full 48-model version with an
OLED navigator; Joy Lite is screenless — a curated 16 models (the ones Plaits
doesn't cover) navigated by LED + button + toggle.

These are independent community works for the Electrosmith Daisy Patch Init, Secret
and Wish for the Hermetic Modular Alchemy Lab, and Secret and Joy for the Noise Engineering Legio. Product
names of other makers are used only to describe each firmware's origin — **not affiliated with, or
endorsed by, Mutable Instruments, Electrosmith, Hermetic Modular or Noise Engineering.**

## Build guides and downloads

Prebuilt `.bin` files, flashing instructions, panel STLs and a wiring guide for each
module: **https://eight4awish.com/modules/**

## Getting in touch

Email **info@eight4awish.com**.

I usually have a few spare front panels over from each print run — if you would like one,
say which module and roughly where you are and I will come back to you on postage.

Questions about building or flashing are best raised as an
[issue](https://github.com/Eight4aWish/eurorack_daisy_patch_init/issues), so the answer
stays available to whoever hits the same thing next.

## Clone

```sh
git clone --recurse-submodules <repo-url>
# or, if already cloned:
git submodule update --init --recursive
```

Submodules are expected at:

- `deps/daisy/libDaisy`
- `deps/daisy/DaisySP`
- `deps/mutable/eurorack`
- `deps/alchemy-sdk` (Secret and Wish on the Alchemy Lab)
- `deps/open-legio` (Secret and Joy on the Legio)

## Build

These projects link against the static libraries built by `libDaisy` and `DaisySP` (and for some effects, `DaisySP-LGPL`).

**Library versions (since 2026-11-11):** libDaisy **v9.0.0**, DaisySP at `2c72eaf` (master, with the pitch-shifter fix). Every patch.init app builds on them. Releases before that date were built on libDaisy v8.0.0. v9 fixes the knobs and CV inputs reading about 3% low (libDaisy #695) and gives the Patch SM's CV outs their full range (#630), so **an app rebuilt from here needs its V/OCT and CV outs checked by ear** before its next release. Mac builds of the libraries need PlatformIO's arm64 compiler first on the PATH; the project Makefiles do that themselves.

You can either build the libraries once up-front:

```sh
make -C deps/daisy/libDaisy
make -C deps/daisy/DaisySP
```

…or just run `make` in a project directory; most project Makefiles will build any missing libraries automatically.

Most projects default to using repo-local deps. Typical usage:

```sh
cd daisy_multiosc
make
```

If you keep Daisy deps elsewhere, you can override on the command line:

```sh
make DAISY_ROOT=/path/to/daisy
```

(That directory must contain `libDaisy/` and `DaisySP/`.)

## Projects

- `daisy_multiosc/` – **multi-engine synth** for the Daisy Patch Init with an OLED: four voices on one panel, pot 1 picking and pots 2–4 shaping in each, B7 held 2 s for the next engine, held and turned for Volume, Attack and Decay (`BOOT_SRAM`). Engines: **FM4OP** (4-op FM, eight algorithms), **INTVL** (dual interval oscillator), **SCAN** (scanned synthesis), **WAVES** (plain VCO: sine, triangle, saw, square). See its [README](daisy_multiosc/README.md), the control contract in [docs/PANEL.md](docs/PANEL.md), and [docs/ROADMAP.md](docs/ROADMAP.md).
- `daisy_grids/` – **Sorrow** — drum machine: a pool of ten DaisySP drum models rolled by the B8 toggle, four pattern banks (one Grids' own, three derived here from the Groove MIDI Dataset), per-part densities and automatic clock-resolution detection, based on Mutable Instruments Grids (**GPL-3.0-or-later**). Runs `BOOT_SRAM`, so it needs the Daisy bootloader.
- `daisy_braids_oled/` – **Joy** — macro oscillator (48 models) with 64x48 OLED menu navigation, based on Mutable Instruments Braids; on-module V/Oct calibration (hold B7 at power-up)
- `daisy_joy_lite/` – **Joy Lite** — screenless sibling: a curated 16 Braids models (the ones Plaits doesn't cover) in two toggle banks, model number shown by LED blink
- `daisy_multifx_oled/` – Multi-effect processor with 64x48 OLED: 16 effects in a 4×4 grid (Reverb / Delay / Tone / Misc banks), built on the shared `multifx_core` library. Its hand-built Daisy Seed sibling, `daisy_multifx_seed/`, was retired on 2026-11-11 as too noisy (`eurorack_electronics/docs/noise_test.md`); its code and `NOISE.md` are at the tag `multifx-seed-final`
- `daisy_fm4op/` – 4-op FM synth (standalone build, and the FM4OP engine for `daisy_multiosc`)
- `daisy_interval_osc/` – **INTVL** — Nick Donaldson's IntervalOsc: dual oscillator with quantized interval offset ([ndonald2/DaisyPatches](https://github.com/ndonald2/DaisyPatches), MIT — see [`daisy_interval_osc/LICENSE-daisypatches.txt`](daisy_interval_osc/LICENSE-daisypatches.txt)). His patch and README are kept as written; the multiosc engine is a port of that DSP onto the universal panel
- `daisy_scanned/` – scanned-synthesis engine source for `daisy_multiosc` (no standalone build)
- `daisy_neural/` – **Mirth** and **Mirth Lite**, **released v1.1.0, 2026-10-29** (v1.0.0 2026-10-03): neural networks on the patch.init, in three banks off one microSD card. AMPS runs NAM A2-Lite captures, at 64% CPU, built `BOOT_SRAM` with the Daisy bootloader. NOT-AMPS is nineteen captures and random networks bent inside the network, with one steer control each. FILTERS is seven networks of the rack's Doepfer Wasp and Behringer Swords, with cutoff and resonance as knobs. All three have a dry/wet mix and a drive. The A2 engine is from [bkshepherd/DaisySeedProjects](https://github.com/bkshepherd/DaisySeedProjects) (MIT — see [`daisy_neural/LICENSE-daisyseedprojects.txt`](daisy_neural/LICENSE-daisyseedprojects.txt)). The captures it ships are a CC0/CC BY starter set, credited in [`STARTER_CAPTURES.md`](daisy_neural/STARTER_CAPTURES.md), and the filters are CC BY 4.0, credited in [`FILTERS.md`](daisy_neural/FILTERS.md). See its [README](daisy_neural/README.md) and [CLAUDE.md](daisy_neural/CLAUDE.md), and [CAPTURE.md](daisy_neural/CAPTURE.md) to capture a module of your own
- `daisy_beads/` – **Wish** — **released v1.0.0, 2026-10-12**: a granular texture synthesizer for the Hermetic Modular **Alchemy Lab** (V2), based on Mutable Instruments **Beads**, from the source Émilie Gillet published on 2026-10-12. Beads' own DSP behind six knobs on two layers (the attenuverters become randomisers on a held-B3 layer), three buttons and six CV/gate jacks. Built like Secret on the Alchemy SDK, with a Mac render check (`make host-test`). See its [README](daisy_beads/README.md)
- `daisy_beads_patch_init/` – **Wish on Daisy patch.Init()** — **released v1.1.0, 2026-12-18** (v1.0.0 2026-10-12): Wish on a **stock** patch.init(), no screen. The same Beads DSP, pot laws and load governor as `daisy_beads/`, which it builds from; four knobs on three layers (PLAY, TONE, and RANDOM while B7 is held), FREEZE on B7, SEED and FREEZE on the gate inputs, Beads' grain gates on GATE OUT 1, and Joy's V/OCT calibration. See its [README](daisy_beads_patch_init/README.md)
- `daisy_chaos/` – **Secret** — **released v1.3.0, 2026-12-17** (v1.2.0 2026-12-10, v1.1.0 2026-10-12, v1.0.0 2026-10-02), twenty-four models on two buttons: chaotic-attractor oscillator for the Hermetic Modular **Alchemy Lab** (V2), with V/Oct and a TAME control that settles each model on one of its own periodic orbits (delayed feedback control). Successor to the Teensy **Chaos** module in `eurorack_modules`. Unlike the other apps it builds against the Alchemy SDK's own pinned libDaisy (`deps/alchemy-sdk`, MIT). See its [README](daisy_chaos/README.md) and [docs/SECRET.md](docs/SECRET.md)
- `legio_chaos/` – **Secret on Legio** — **released v1.1.0, 2026-12-28**: Secret's twenty-four models on Noise Engineering's 6HP **Legio**. It has two knobs with CV, an encoder and two three-way switches; the encoder picks the models, CHAR, TUNE or the AD and SR envelope, as the switches say. The left LED shows the bank and the right one the model, or what is being edited. It builds on Noise Engineering's open-legio (`deps/open-legio`, MIT) rather than libDaisy, with their pinned GCC 13.3.1, and fits their 128 KB limit at 110,500 bytes. `make test-host` checks the panel on a computer. See its [README](legio_chaos/README.md)
- `legio_braids/` – **Joy on Legio** — **released v1.0.0, 2026-12-28**: all 48 of Joy's models, in its eight banks, on the **Legio**, with Secret on Legio's gestures. The left switch picks banks 1–4 or 5–8 and the encoder steps through them, or sets FM depth, TUNE or the attack and decay, as the switches say. The left LED shows the bank and the right one the model. TIMBRE and COLOR are on the knobs, FM on In L, its depth starting at none. Braids' DSP runs unchanged at its own 96 kHz, on open-legio like Secret, and fits at 122,020 bytes. `make test-host` checks the panel, the pitch and every model on a computer. See its [README](legio_braids/README.md)
- `noise_test/` – **temporary test firmware, not a module**: one schedule of output silence, a tone and pass-through, with the screen off, still and redrawing, for the stock patch.init, the OLED patch.init and the hand-built Seed module, for the noise comparison in `eurorack_electronics/docs/noise_test.md`. See its [README](noise_test/README.md)
- `seed_check/` – **a bench check, not a module**: is a Daisy Seed alive after it comes off a board? On USB alone it checks the clock, all 64 MB of SDRAM, two QSPI sectors, the codec and D0–D30 for shorts and solder bridges, and reboots into DFU on any byte from the PC. The Seed from the retired Seed MultiFX passes. See its [README](seed_check/README.md)

## Shared code

- `common/multiosc_core/` – host/framework for `daisy_multiosc`: the `Engine` interface, B7 gestures (tap, hold and turn, hold for the next engine), Joy's envelope, the saved settings, soft-takeover, and the OLED legend. See its [README](common/multiosc_core/README.md).
- `common/multifx_core/` – portable, DaisySP-only MultiFX DSP/UI core (reverb, delay, tone and misc effect banks, output voicing, and a Bank/Patch navigation model) shared by `daisy_multifx_oled` (and its homebrew Daisy Seed variant), and intended for reuse on other Daisy boards. See its [README](common/multifx_core/README.md).
- `common/chaos_core/` – platform-independent chaotic-attractor DSP (`<math.h>` only): the `ChaosBase` interface, twenty-four RK4 attractors in two lists of twelve (pitched and wild), the `Voice` renderer, and host tools (`characterise`, `periodmap`, `pitchmap`). Moved here from `eurorack_modules`. See its [README](common/chaos_core/README.md).
- `common/voct_cal.h` + `common/joy_dsp.h` – shared by **Joy** and **Joy Lite**: the two-point V/Oct calibration math, and the envelope + fixed-point DSP helpers. Only each build's front-end (OLED navigator vs screenless LED/toggle) differs.
- `common/` also holds the shared `oled_soft_i2c` SSD1306 driver used by the OLED projects.
- `common/tools/` – host-side **panel checks** (`make check`): builds the real OLED driver and the real legend/menu layout with a PC compiler and asserts nothing falls off the 64x48 screen. The panel fails silently — a row one pixel too low draws nothing at all — so this catches layout bugs without a bench cycle. See its [README](common/tools/README.md).

## Credits & Licenses

This repository combines original code with several third-party ports. Original
code and integration work is MIT-licensed (see [`LICENSE`](LICENSE)). Vendored
and submoduled sources retain their own licenses and copyright headers, which
are kept intact. Names below are trademarks/marks of their respective owners;
the ports here are community works and are not official or endorsed.

| Component | Author / upstream | License |
| --- | --- | --- |
| libDaisy, DaisySP | Electrosmith | MIT |
| DaisySP-LGPL (linked by `daisy_interval_osc`, `daisy_multiosc`) | Electrosmith + upstreams | LGPL-2.1 |
| Alchemy SDK (`deps/alchemy-sdk`, linked by `daisy_chaos` / **Secret** and `daisy_beads` / **Wish**) – Alchemy Lab board support and framework | Hermetic Modular ([`alchemy-sdk`](https://github.com/hermetic-modular/alchemy-sdk)) | MIT. Everything compiled into `secret.bin` and `wish.bin`, with the notices a binary must carry: [`daisy_chaos/NOTICES.txt`](daisy_chaos/NOTICES.txt), [`daisy_beads/NOTICES.txt`](daisy_beads/NOTICES.txt) |
| open-legio (`deps/open-legio`, linked by `legio_chaos` / **Secret on Legio** and `legio_braids` / **Joy on Legio**) – Legio board support, linker script and build tools | Noise Engineering ([`open-legio`](https://github.com/noiseeng/open-legio)) | MIT. Everything compiled into `secret_legio.bin` and `joy_legio.bin`, newlib's few routines included: [`legio_chaos/NOTICES.txt`](legio_chaos/NOTICES.txt), [`legio_braids/NOTICES.txt`](legio_braids/NOTICES.txt) |
| `daisy_chaos/panel/` (**Secret** faceplate) – the KiCad front-panel template it is made from | Hermetic Modular ([`alchemy-sdk/panel`](https://github.com/hermetic-modular/alchemy-sdk)) | MIT ([notice](daisy_chaos/panel/LICENSE-hermetic.txt)) |
| `daisy_braids_oled` (**Joy**), `daisy_joy_lite` (**Joy Lite**) and `legio_braids` (**Joy on Legio**) – Braids DSP | Émilie Gillet (Mutable Instruments, [`eurorack`](https://github.com/pichenettes/eurorack)) | MIT |
| `daisy_beads` (**Wish**) and `daisy_beads_patch_init` (**Wish on Daisy patch.Init()**) – Beads DSP, and the one header it changes ([`src/upstream/`](daisy_beads/src/upstream/)) | Émilie Gillet (Mutable Instruments, [`eurorack`](https://github.com/pichenettes/eurorack)) | MIT |
| `daisy_interval_osc` (**INTVL**) – IntervalOsc patch + the DSP behind the multiosc engine | Nick Donaldson ([ndonald2/DaisyPatches](https://github.com/ndonald2/DaisyPatches)), after Electrosmith DaisyExamples | MIT ([notice](daisy_interval_osc/LICENSE-daisypatches.txt)) |
| `daisy_neural` (**Mirth**) – NAM A2 runtime | Keith Shepherd ([bkshepherd/DaisySeedProjects](https://github.com/bkshepherd/DaisySeedProjects)), after forum code by nadavb | MIT ([notice](daisy_neural/LICENSE-daisyseedprojects.txt)) |
| `daisy_neural` (**Mirth**) – the twelve starter captures, and the compiled-in fallback (Orange TH100) | their authors on TONE3000, each credited in [`STARTER_CAPTURES.md`](daisy_neural/STARTER_CAPTURES.md) | CC0 or CC BY, per capture. Captures are never committed; the starter set ships as a release asset |
| `daisy_grids` (**Sorrow**) – Grids pattern generator | Émilie Gillet (Mutable Instruments) | **GPL-3.0-or-later** |
| `daisy_multiosc` (host + SCAN engine), `daisy_scanned`, `daisy_fm4op`, `daisy_multifx_*`, `daisy_chaos`, `legio_chaos`, `legio_braids`, `daisy_beads`, `common/`, integration and the ports of the above | David Baghurst | MIT |

Notes:

- **Modifications.** Ported sources have been modified for this hardware (for
  example, replacing the panel toggle switch with an OLED screen and on-screen
  control legends). Modifications are noted in the relevant file headers
  alongside the original copyright notices; the original notices are never
  removed.
- **GPL (Sorrow).** Mutable's **Grids is GPL-3.0-or-later** — unlike most of the
  `eurorack` sources, which are MIT. So `daisy_grids` (**Sorrow**) is copyleft:
  distributing it, source or binary, obliges you to pass on the complete
  corresponding source under the GPL. It cannot be relicensed to MIT/CC0. The full
  GPL text is [`daisy_grids/COPYING`](daisy_grids/COPYING).
- **Notices with every release binary.** A `.bin` is our code compiled together with
  libDaisy, ST's HAL and CMSIS (and, by app, the Alchemy SDK, DaisySP or Braids), or for
  Secret and Joy on Legio with open-legio, and with the parts of newlib, the compiler's C library,
  that it uses. Those licences ask for their notices to go with a binary as well as with
  the source. [`common/tools/notices.py`](common/tools/notices.py) writes
  `<app>/NOTICES.txt` from the licence files in the sources each build uses, and newlib's
  from the files the build's link map shows it took. Each release attaches it as
  `<tag>-NOTICES.txt` (Secret, Joy, Joy Lite and Sorrow since 2026-10-02; Wish, Wish
  patch.Init(), Secret on Legio and Joy on Legio from their first releases).
- **LGPL.** `daisy_interval_osc` links Electrosmith's `DaisySP-LGPL`. Because
  full source is published here, LGPL relinking obligations are satisfied. If
  you distribute prebuilt binaries (e.g. attaching `.bin` files to a release),
  include a pointer to this source so the LGPL portions can be relinked.
- **Trademarks vs. copyright.** The licences above grant rights to the *code*,
  not to product names ("Braids", "Grids", "Beads", "Mutable Instruments", "Daisy").
  Released modules therefore carry their own names (**Sorrow**, **Joy**); the
  originals are cited only to describe lineage. These are community works and do
  not imply endorsement.
