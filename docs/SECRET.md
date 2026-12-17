# Secret — chaos on the Alchemy Lab: port plan, pitch taming, algorithm catalogue

*Seven for a secret, never to be told.* A deterministic system you still can't
predict. **Secret** is the release name; the firmware folder is
[`daisy_chaos/`](../daisy_chaos/) and the DSP is
[`common/chaos_core/`](../common/chaos_core/).

It succeeds the Teensy 4.1 **Chaos** module in `eurorack_modules`. `chaos_core` moved
here from `eurorack_modules/libs/chaos_core` on 2026-09-30, so this copy is the live
one. Since 2026-11-11 the Chaos hardware runs Secret too (`src/teensy_chaos/` there,
`docs/TEENSY_CHAOS.md`), from a copy of this library's firmware files; Chaos's own
firmware is at that repo's tag `teensy-chaos-final`.

> **Status: released, v1.1.0 (2026-10-12, tag `secret-v1.1.0`)**, with TAME as delayed
> feedback control (section 2); v1.0.0 (2026-10-02, tag `secret-v1.0.0`). It has run on the
> Alchemy Lab since 2026-09-30, with twelve models since 2026-10-01. Bench state is
> kept in [`daisy_chaos/README.md`](../daisy_chaos/README.md).
> This document began as the plan, written before any of it ran. Follows on from
> [TEENSY_CHAOS_V2.md](https://github.com/Eight4aWish/eurorack_modules/blob/main/docs/TEENSY_CHAOS_V2.md) (in `eurorack_modules`), which left the platform undecided. This
> takes the Alchemy Lab (Hermetic Modular, in the rack; see `MODULES.md`) as the
> target, adds a pitch-tracking strategy borrowed from Ogham, and replaces the
> scattered algorithm lists in the older docs with one catalogue.

## 1. Teensy build vs Alchemy Lab

| | Homebrew Teensy (`teensy_chaos`) | Alchemy Lab |
| --- | --- | --- |
| MCU | i.MXRT1062, M7 @ 600 MHz | STM32H750 (Daisy Seed 2 DFM), M7 @ 400 MHz as measured on the board (480 MHz is the part's ceiling) |
| Budget @ 1 voice | ~13,600 cyc/sample @ 44.1k | ~8,300 cyc/sample @ 48k (~4,200 @ 96k) |
| RAM | 1 MB on-chip | 1 MB on-chip + **64 MB SDRAM** (enough for long delay lines) |
| Audio out | SGTL5000, 16-bit / 44.1k, AC-coupled | Codec, 24-bit, **DC-coupled** J9/J10 (audio *or* CV) |
| Audio in | SGTL5000 line in (unused) | J1/J2, AC-coupled |
| Pots | 4 (CHAOS, RATE, CHAR, DEPTH), ENV on a second page | **6, each with a 16-LED ring** |
| Buttons | 1 (short/long press) | 3 + chords |
| CV in | 4 × ADS1115, **~200 Hz per channel**, I²C, blocks `loop()` | Up to 6 × 16-bit, **1 kHz** through the SDK's smoothed `AnalogControl`, ±10 V (~2.7 codes/cent) |
| CV out | 2 × MCP4822, 12-bit | J7/J8 STM32 DAC, 12-bit, **<1 µs**; J3–J6 MCP4728, ~70 µs |
| Gate in | via ADS1115, up to 5 ms jitter | any J3–J8, 1 ms (not J1/J2: AC-coupled; those give edges at audio rate) |
| Display | 128×64 OLED with live **phase plot** | 102 RGB LEDs, no screen |
| Storage | none used | 16-slot CRC'd preset store, microSD |
| USB | Serial (USB audio vestigial) | USB-C MIDI |
| Framework | own (~600 lines) | `alchemy-sdk`, MIT, **beta**: `CvRouter`, `VirtualButton().Selector()`, `Presets` |
| Status | breadboard/prototype, pins "TBD" | built, in the rack — **V2 hardware** (confirmed) |

**What the port gains:** V/Oct and gates at 1 kHz with 1 ms timing instead of
200 Hz and up to 5 ms (the biggest single fix), every control live with no page,
24-bit DC-coupled outs, presets, and SDRAM for delay-based systems. *(Corrected
2026-09-30, from the SDK source: CV is read at the 1 ms control tick, not at
audio rate as first written here. Audio-rate FM would need to read the ADC
buffer from the audio callback.)*

**What it loses:** the phase-space plot, the one feature the Teensy has that the
Lab can't reproduce. The nearest substitute is colour and brightness on the rings
driven from state (x → hue, |v| → brightness), which the SDK encourages.

**CPU is not the constraint.** `chaos_core` is ~88 cycles per RK4 step for
Rössler-class systems, so 16 steps/sample of oversampling is ~15% at 48 kHz.
Run at **48 kHz**, not 96: the headroom is better spent on oversampling and a
decimation filter (V2 doc, "Audio quality direction") than on a higher output rate.

**The code is already portable.** `chaos_core` depends only on `<math.h>`, and
`Voice` renders to float buffers at any sample rate. The port is a new platform
layer: audio callback, CV/gate reads, LEDs, presets.

### Proposed I/O mapping

This differs from the V2 doc's six-pot mapping in one place: LEVEL gives way to a
new **TAME** control (section 2). A fixed-level codec output doesn't need a trim,
and one can live in Settings if it's missed.

| Control | Assignment | Why here |
| --- | --- | --- |
| P1 | **TUNE**, exponential | |
| P2 | **CHAOS**, the bifurcation parameter | |
| P3 | **CHAR**, the secondary parameter | |
| P4 | **TAME**, from free chaos to locked pitch | new, see section 2 |
| P5 | **AD** envelope macro | |
| P6 | **SR** envelope macro | |
| B1 | model select (bank-of-4 selector across the rings) | |
| B2 | lock mode: Scale / Force / Sync (section 2) | built as Auto / Force / Sync; removed with SYNC 2026-10-09, B2 now idle |
| B3 | **FREEZE**: capture the current cycle as a wavetable | |
| J1 | **EXT DRIVE**: audio into a forced system | AC coupling is fine for audio |
| J2 | **SYNC** in (edge-triggered reset) | AC coupling passes edges |
| J3 | **V/OCT** | 16-bit in; calibrate per unit |
| J4 | **GATE** | DC path needed for a held gate. Next to V/OCT: the pair a sequencer drives (moved from J6 after the first bench session) |
| J5 | CHAOS CV | |
| J6 | CHAR or TAME CV, via `CvRouter` | |
| J7 / J8 | **X / Y CV out** | fast STM32 DAC: audio-rate CV |
| J9 / J10 | audio L / R | 24-bit DC-coupled |

Every jack is used. J1 and J2 get jobs because AC coupling is harmless for audio
and for edges. The Teensy build had nothing like EXT DRIVE: an external signal as
the forcing term of Duffing, Ueda or forced Van der Pol turns the module into a
chaotic resonator. Check `CvRouter` before hard-coding J6; it may make CHAR CV and
TAME CV both routable for free.

## 2. Taming for pitch: what Ogham does, and what chaos needs

**What Ogham does.** A bytebeat isn't a pitched source either: it's a formula in
`t`, periodic only by accident of its shifts. Ogham's V/Oct (`SetPitchSync`,
in Ogham's `firmware/src/bytebeat_engine.cpp`) runs an internal accumulator at
the V/Oct frequency and **hard-syncs the master phase every time it wraps**. The
output is exactly periodic at the requested pitch, and the Rate knob stops being
pitch and becomes timbre: it now sets how much of the formula fits in one cycle.

A chaotic flow can be tamed the same way, but it doesn't always need to be:
some of these systems are already nearly pitched. I measured that on the host
first, because it decides which technique suits which algorithm.

### Measurement: natural frequency and phase coherence

Method: run each shipping algorithm at mid CHAR and sweep CHAOS (`pitchmap` does the full CHAOS × CHAR plane). Measure the mean
upward zero-crossing rate of X per unit of simulated time (`f_nat`), and the
coefficient of variation of the crossing intervals (the jitter: 0 means
perfectly periodic, ~0.3 or more means no pitch).

| Algorithm | f_nat across CHAOS | Jitter | Class |
| --- | --- | --- | --- |
| Rössler | 0.175–0.179, **±1.2% (~20 cents)** | 0.00–0.22 | **coherent** |
| Coupled Rössler | 0.170–0.175 | 0.00–0.18 | **coherent** |
| Van der Pol | 0.159 → 0.062, **1.35 octaves** of drift | ≤0.005 | periodic, drifts with μ |
| Duffing | **0.175 = ω/2π** (the drive), or ÷3 / ÷5 | 0.00–0.27 | **forced**, drive-locked |
| Lorenz | 0.46–1.52, erratic | 0.00–0.45 | incoherent |
| Chua | 0.07–0.44, erratic | 0.00–0.47 | incoherent |

This gives three families, each with its own way to tame it:

1. **Coherent (Rössler-type spirals): scale compensation.** The rotation rate
   hardly moves as CHAOS sweeps from periodic to fully chaotic: ~20 cents at mid
   CHAR, before any correction. CHAR is a different story. The full-plane map
   (`common/chaos_core/tools/pitchmap.cpp`) has Rössler's `f_nat` spanning 0.61
   octaves as `a` rises from 0.10 to 0.36. The top-right corner (high `a`, high
   `c`) reaches jitter 0.3–0.46, where it stops being pitched; 67 of 91 points
   stay under 0.25. So the table has to be 2-D, and that corner will want sync
   rather than scaling. Set
   `simRate = f_target / f_nat(chaos, char)` from a small 2-D table the host tool
   generates, and pitch tracks while the chaos stays audible, as jitter around a
   stable fundamental. Nothing is reset, so it can't click. Van der Pol belongs
   here too: it's perfectly periodic, but without the table it would drift 1.35
   octaves as μ changes.
2. **Forced (Duffing, Ueda, forced VdP, driven pendulum): drive the pitch.** The
   response locks to the drive oscillator, so pitch follows the drive phase
   increment, which V/Oct can set directly. Chaos then appears as **subharmonics**:
   Duffing's period-3 and period-5 windows put the fundamental a twelfth or two
   octaves and a major third below. That's a musical interval, not noise. EXT
   DRIVE on J1 replaces the internal oscillator with an outside signal.
3. **Incoherent (Lorenz, Chua, double scrolls): Ogham-style sync.** Nothing in
   the dynamics holds a pitch, so impose one: re-seed the state every 1/f. Two
   refinements over a raw reset:
   - **Re-seed from a snapshot on the attractor**, captured at a Poincaré
     crossing, not from `init()`. That removes the initial transient, and a
     snapshot taken at an upward zero crossing of x makes the reset nearly
     continuous in x. A 16–32 sample crossfade removes what's left.
   - **Sync every N cycles** (N = 1, 2, 4, 8): the loop repeats every N periods,
     which gives sub-octaves and longer, evolving patterns. This is the same
     bar-structure effect bytebeat gets from powers of two.

   As in Ogham, TUNE then becomes timbre: it sets how much simulated time fits in
   one cycle.

### The lesson from Lorenz and Chua: don't tame too far

Twice, clean has lost to character. Lorenz's old ρ 24–32 was all chaos,
so it read as noise everywhere. Widening it to 24–180 brought in the 148–166
period-doubling cascade. It also brought in fragile islands like ρ 104.5 /
σ 6.69, a plucked-string voice on a period-2/4 island. Before that, the Chua
clamp removed every guard trip and was reverted after playing it, because the
stutter was the point. The sweet spots are at the **edges** of periodic windows,
where the system is nearly periodic but keeps slipping out. That is *intermittency*,
and it's where "gritty but pitched" lives.

So TAME must not be a correction applied everywhere:

- **Default 0.** A fully free voice keeps today's behaviour, including the
  sweet-spot hunt.
- **The middle of the knob is the target, not the end.** Weak coupling gives
  exactly the edge-of-locking behaviour: pitched, with phase slips. The aim is to
  make that region reachable on every model instead of on a 0.4%-wide island.
  Full lock is the far end, for when a clean note is wanted.
- **Sync keeps the grit inside the cycle.** Re-seeding every 1/f imposes the
  period but leaves the trajectory within each cycle as raw as before.
- **Make the islands findable instead of removing them.** Warp the CHAOS taper
  from `periodmap` data so windows and their edges get more pot travel. The ρ≈100
  window is currently 0.4% of the knob. Presets can store bench-found spots like
  ρ 104.5 exactly.

Lorenz is therefore not simply "incoherent". It has real windows, and sync is
for the chaotic stretches between them.

### TAME: one control across all three (built and measured, 2026-09-30)

*Superseded on 2026-10-09 by "TAME without sync", below: the pull described here is
gone. Kept because the measurements still stand.*

The plan here was a coupling strength `k·(A·cos φ_ref − x)` on every coherent
system. Building it changed three things. `common/chaos_core/README.md` ("Pitch
and TAME") has the detail, and `tools/tametest.cpp` holds the numbers.

- **Forcing, not diffusive coupling.** The `−k·x` half of diffusive coupling is
  extra damping, which moved Rössler's own frequency up to 160 cents flat before
  it locked. A pure drive, `+F·cos φ_ref` on dX, leaves the system alone.
- **Drive only goes so far.** Up to ~5–7.5% of X's own rate, forced Rössler and
  Coupled Rössler **phase-lock with their chaos intact**: the crossing rate is
  exact while the waveform's clarity stays at 0.6–0.85. That's the pitched,
  gritty middle, and it's a known effect in forced Rössler systems (phase
  synchronisation of chaos). Past ~10% the drive breaks the lock into period-2
  and chaos instead of tightening it.
- **So the knob hands over.** FORCE runs the drive over TAME 0–0.5, then fades
  in SYNC's per-cycle pull over 0.5–1. Lorenz and Chua don't entrain to forcing
  at all, as expected, so they use SYNC across the whole knob, with a
  `1 − (1 − t)²` taper. That puts their pitched-gritty zone (pull ~0.8–0.97,
  clarity 0.75–0.9 on Chua) around TAME 0.6–0.8.

Measured at A1–A5 (55–880 Hz), three CHAOS settings each:

| Model | TAME 0 (scale only) | Middle | TAME 1 |
| --- | --- | --- | --- |
| Rössler | 0–16 cents (crossing rate), clarity ~0.7 | locked within 0–6 cents, clarity 0.6–0.75 | exact |
| Coupled Rössler | 0–3 cents, clarity ~0.85 | locked, clarity ~0.85 | exact |
| Van der Pol | 1–26 cents, periodic | locked from TAME 0.125 | exact |
| Duffing | on its ÷3 / ÷5 subharmonics, by design | locks from ~0.625 | exact |
| Lorenz | chaotic; pitch 80–180 cents off | locks from ~0.75, sometimes the octave below at 0.6 | exact |
| Chua | chaotic | exact pitch at 0.62–0.88, clarity 0.75–0.9 | exact |

One knob goes from "noise" to "note" on every model, and **TAME 0 is the old
voice**, with its sweet spots. Two ear questions stay open, and the renders exist
for them (`tools/tamerender.cpp`):
- whether SYNC's lower half (a jump each cycle into chaos that stays chaotic) is
  useful grit or just noise;
- whether FORCE's period-2 band around TAME 0.6 (an octave-down undertone) is a
  feature.

A later refinement is a **phase-locked loop.** For coherent systems,
`φ = atan2(y, x)` is a good phase estimate. A PLL that trims the step rate to hold
φ to the reference gives exact pitch with no coupling term and no reset, leaving
the amplitude chaos untouched. It's worth trying if the drive colours the tone too
much.

### TAME without sync (2026-10-09)

*The push described here was replaced the next day by delayed feedback, below:
faithful, but inaudible on most models.*

A critical review found that SYNC, the per-cycle pull back to a snapshot, was hard
sync: the pitch came from the reset clock and the output was a looped slice of the
attractor. It took the most from the models it was used on most. Lorenz and Chua
never switched lobes or scrolls inside a cycle, and Lorenz–Lü–Chen lost the same.
Hindmarsh–Rose's slow variable was reset every cycle too, so its bursts never
happened. David's call: no hard sync, and models left less tamed where that is
their nature. So:

- **TAME is the push alone,** across the whole knob, rising with TAME² to a
  per-model ceiling (`ChaosBase::tameDriveMax`): 7.5% of X's own rate by default,
  10% for Moore–Spiegel, and **0 for Lorenz and Chua**. They never lock, and a
  push lowered their clarity from ~0.5 to ~0.2, so TAME leaves them exactly as
  they are (`tametest` checks that they are bit-identical).
- **B2 has no job.** It chose Auto / Force / Sync; it is kept for a later one.
- **The driven models play in their real register.** Duffing and the driven
  pendulum sound at their drive in 39 of 63 cells of their pot range; their other
  cells are subharmonic windows, intervals below the note, as designed. The forced
  Brusselator sounded at **half** its drive in 50 of 63: its limit cycle entrains
  1:2. It is now tuned to ω/4π, and reads in tune in 46 cells
  (`tools/registermap.cpp`). An earlier "Duffing is an octave below" came from
  `tametest`'s three sample points landing in subharmonic windows.

Push-only, at A1–A5 (55–880 Hz), three CHAOS settings each, |error| in cents by
zero crossings, and clarity:

| Model | TAME 0 | TAME 1 |
| --- | --- | --- |
| Rössler | 1–19, clarity ~0.7 | 1–5, clarity ~0.6, chaos intact |
| Coupled Rössler | 0–3, ~0.85 | 0–2, ~0.8 |
| Van der Pol | 1–26, periodic | exact |
| Moore–Spiegel | 210–280, ~0.85 | 0–1 (5 by McLeod), ~0.77 |
| Lorenz–Lü–Chen | ~11, ~0.75 | 0–23, ~0.75 |
| Hindmarsh–Rose | 2–6, bursts intact | 0–4, bursts intact |
| Forced Brusselator | within a cent by McLeod, 0.97 | within a cent, 1.00 |
| Duffing, pendulum, Colpitts | their subharmonic and period-doubled windows | nudged, not locked |
| Lorenz, Chua | as free | identical: no push |

So the module no longer promises "noise to note on every model". It promises
what the equations do: some lock, the driven ones sing subharmonics, and two stay
wild.

### TAME as delayed feedback (2026-10-10)

Played on the module, the push felt like nothing: the scaling already puts most
models within a few cents of the note, and the push only tightened that. The
faithful way to get an audible chaos-to-tone sweep back is chaos control.
**Delayed feedback control** (Pyragas, 1992) adds `K (v(t − T) − v(t))` to one
equation, `T` one period of the note. On a periodic orbit of the equations with
period `T` the term is zero, so what it settles the voice on is one of the
system's own unstable orbits: a genuine solution, not a looped slice. Rössler and
Duffing, its first two demonstrations, are the two it works best on here.

How it was chosen, on the host, per model:

1. Feed the term into X's equation at gains 0.1, 0.3, 1 and 3 (× 2π fNat), and
   measure clarity and **effort**: the control's mean size against the variable's
   own rate. High clarity at low effort is an orbit found; high clarity only at
   effort near or above 100% is a waveform imposed.
2. Where X failed, feed each other equation in turn.

| Model | Through | Gain | Clarity, TAME 0 → 1 | Effort |
| --- | --- | --- | --- | --- |
| Rössler | X | 0.5 | 0.70 → 1.00 | ~3% |
| Coupled Rössler | X | 1.0 | 0.86 → 1.00 | ~5% |
| Duffing | X | 1.0 | 0.40 → 0.88, subharmonics onto the note | ~18% |
| Driven pendulum | θ, unwrapped | 3.0 | 0.54 → 0.91 | 4–13% |
| Moore–Spiegel | x″, into the jerk equation | 0.1 | 0.85 → 1.00 | 9% |
| Chaotic Colpitts | X | 0.1 | 0.81 → 0.96; the orbit sits ~3 semitones off the free voice | 8% |
| Hindmarsh–Rose | z, the slow current | 0.5 | 0.72 → 0.82: bursts regularise | 13% |
| Van der Pol, Brusselator | X | 0.3 | periodic already | ~0 |
| Lorenz | — | 0 | clarity 0.97 only at 160–230% effort, through any variable | — |
| Chua | — | 0 | never past 0.86, and only at 100–270% | — |
| Lorenz–Lü–Chen | — | 0 | nothing, or 0.9 at 26–120% | — |

So TAME is one method on every model that has it, and the push is gone from the
code. Hindmarsh–Rose's feedback costs it top range on the Alchemy Lab (its cap
went from 670k to 510k steps a second to stay under the load governor); whether
its subtle effect is worth that is an ear decision still open.

**Note starts (2026-10-10).** The envelope now runs per channel, and the voice
handles the gate itself (`Voice::setReseedOnGate`):

- **A gate re-seeds only from silence** (−60 dB). In v1.0.0 every gate re-seeded,
  and one that came before the last note had died away -- long gates with a short
  gap, a long decay -- moved the state under an open VCA: a jump of up to 0.4 of
  full scale on the host. Now such a gate retriggers the envelope from where it
  is and the trajectory carries on. A 2 ms VCA choke before the re-seed was tried
  first and was worse: a VCA cut is a click too.
- **On a re-seed the DC blocker is centred on the seed,** so the new note's output
  starts at exactly zero and its attack opens at once. Left on the old trajectory's
  mean, the first zero crossing came 15–18 ms late.
- **An overlapping note's attack waits for its channel to cross zero** (L and R
  separately, 25 ms at most), so a fast attack opens near nothing rather than onto
  a waveform mid-swing: 2–6 ms typically, 10 ms at worst (Duffing), at 110 Hz.

On the host, with fast attacks, the largest step in a note's first 30 ms falls to
the waveform's own size on Rössler, Duffing and Van der Pol. Lorenz from silence
still ticks: its seed sits off the attractor and the trajectory swings onto it
fast, the percussive transient the Teensy design re-seeds for.

**FREEZE (B3)** covers the case these don't: capture N cycles of the tamed output
into a buffer and play it as a wavetable. That's Ogham's decouple/drone applied to
chaos. The wavetable tracks V/Oct perfectly, and the live attractor can keep
running into the other output.

## 3. Algorithm catalogue

This merges three sources: the 14-algorithm roadmap in [`TEENSY_CHAOS.md`](https://github.com/Eight4aWish/eurorack_modules/blob/main/docs/TEENSY_CHAOS.md), the
"parked" list in the V2 doc (Sprott A–S, the named 3-D attractors, Thomas, forced
VdP), and the Fractal Bits maps. Additions are marked **new**. Every entry is
tagged with the taming family from section 2, since that now decides how it
plays. Cost classes:

- **P**: polynomial, Rössler class (~90 cycles/step)
- **T**: one or more transcendental calls per step (Duffing class, 3–6×)
- **D**: needs a delay line (SDRAM)
- **M**: a map, one iteration per sample or per tick

The coherent and forced classes below come from the measurement in section 2;
the other classes are expected, not yet measured.

### Shipping (6)

| Algorithm | Pitch class | Cost | Notes on the port |
| --- | --- | --- | --- |
| Rössler | coherent | P | best candidate for the first tamed build |
| Coupled Rössler | coherent | P×2 | stereo; coupling `k` already exists |
| Van der Pol | periodic, drifts with μ | P | **make it forced**: CHAR = drive amplitude, which also fixes its dead CHAR |
| Duffing | forced | T | pitch = ω; move ω onto V/Oct, CHAR → damping δ |
| Lorenz | incoherent | P | sync; range already widened to ρ 24–180 |
| Chua | incoherent | P | sync; keep the stutter corner (deliberate) |

### Continuous flows to add

| Algorithm | Equations (brief) | Pitch class | Cost | Character |
| --- | --- | --- | --- | --- |
| **Forced Van der Pol** | `ÿ − μ(1−x²)ẏ + x = A cos ωt` | forced | T | relaxation → chaotic, sub-harmonic jumps |
| **Ueda** (new) | `ẍ + kẋ + x³ = B cos t` | forced | T | Duffing without linear stiffness; wild period-n windows |
| **Driven pendulum** (new) | `θ̈ + γθ̇ + sin θ = A cos ωt` | forced | T | rotation vs libration: a hard timbral switch |
| **Forced Brusselator** (new) | chemical oscillator + `A cos ωt` | forced | T | gentle, bell-like locking |
| Sprott A–S | 19 minimal polynomial flows | mostly coherent (measure) | P | a dozen cheap, structurally distinct voices; Sprott A is the Nosé–Hoover case |
| **Sprott jerk** (new) | `x''' = −A x'' − x' + |x| − 1` | coherent | P | simplest chaotic jerk; buzzy |
| **Arneodo** (new) | `x''' = −a x'' − x' + b x − x³`… | coherent | P | Rössler-like spiral, brighter |
| **Genesio–Tesi** (new) | jerk family, quadratic | coherent | P | clean spiral, period-doubling cascade |
| Chen | Lorenz-family | incoherent | P | harsher two-lobe |
| Lü | between Lorenz and Chen | incoherent | P | one parameter morphs Lorenz ↔ Chen |
| **Shimizu–Morioka** (new) | Lorenz-like, lobe switching | incoherent | P | slower switching; rhythmic |
| Halvorsen | cyclic, quadratic | incoherent | P | three-fold symmetric |
| Thomas | `ẋ = sin y − bx` (cyclic) | incoherent | T | `b` sweeps order → chaos → "random walk" |
| Aizawa | 6 params, torus-like | semi-coherent (measure) | P | smooth, breathy |
| Dadras, Rikitake | multi-scroll / dynamo | incoherent | P | Rikitake gives slow polarity reversals, good for CV |
| **Rabinovich–Fabrikant** (new) | cubic, multiple attractors | incoherent | P | dramatic; tight stability range |
| **Colpitts** (new) | the transistor oscillator ODE | coherent | T (exp) | a *real* circuit's chaos, analogue-sounding |
| **Hindmarsh–Rose** (new) | neuron model, slow/fast | bursting | P | spike bursts: **percussive** and rhythmic |
| **Hyperchaotic Rössler** (new) | 4-D | semi-coherent | P | two positive exponents; denser than Rössler |
| **Moore–Spiegel** (new) | `x''' = −x'' − (T − R + Rx²)x' − Tx` | coherent | P | "stellar" oscillator; smooth to gritty |

### Pitch-exact by construction (new family)

These put the pitch in a structure the chaos can't move: a delay length, or a
phase increment. They track V/Oct exactly with no taming at all, which makes
them the closest match to what Ogham achieves.

| Algorithm | Idea | Cost | Character |
| --- | --- | --- | --- |
| **Mackey–Glass** (new) | delay differential equation, `ẋ = βx_τ/(1+x_τⁿ) − γx`; delay τ ∝ 1/f | D | chaos locked to a delay-line period; Karplus-like but self-exciting |
| **Chaotic Karplus–Strong** (new) | delay loop with a logistic or tanh map in the feedback | D + M | plucked → screaming as the map gain rises |
| **Ikeda DDE** (new) | the optical-cavity delay form of Ikeda | D + T | metallic, ring-mod-like |
| **Circle map oscillator** (new) | `θ ← θ + Ω − (K/2π) sin 2πθ`, out = `sin 2πθ`, Ω from V/Oct | M + T | *the* model of mode locking: K < 1 locked, K > 1 chaotic phase distortion |
| **Chaotic phase distortion** (new) | a sine at f, with its phase modulated by a logistic or Hénon orbit, reset per cycle | M | pitch exact; the chaos lives entirely in the timbre |

### Discrete maps (from the Fractal Bits list)

Logistic, Hénon, Ikeda map and the standard map, clocked at `iteration rate =
n·f` in a period-n window and re-seeded every n iterations. That's the map form
of sync, so they can join the oscillator suite and don't need a percussion mode.
Mandelbrot/Julia and cellular automata stay out: their pitch comes from orbit
length, which V/Oct can't set.

### Prior art, searched properly (2026-10-01)

This replaces a quick check from 2026-09-30 that overstated what was new. Five
parallel searches covered the whole catalogue: the web, all 565 VCV Library
plugin manifests (cloned and grepped), GitHub code, the SuperCollider sources,
and DAFx/NIME/ICMC papers. One question was asked of every candidate: is there a
**V/Oct-pitched audio oscillator in Eurorack hardware** running this system?
Audio rate versus slow CV, and calibrated V/Oct versus a free rate knob, were
kept separate. Most chaos in Eurorack is slow CV.

**Coverage limits.** ModWiggler, lines, Reverb and Perfect Circuit returned 403,
and ModularGrid's search only renders in a browser (single module pages loaded).
The session's 200-search cap ran out, so Reddit, Hackaday, the Electro-Smith
forum, Buchla/Serge/5U, pedals and the disting NT community plugins went largely
unsearched. "No instance found" means none in what could be reached.

**The headline.** "A V/Oct chaotic oscillator with a tame control" is not new.
Joranalogue **Orbit 3** (2021) is an analogue double scroll with calibrated V/Oct,
22 Hz–22 kHz, hard sync, and a TAME/WILD switch. What is still open is narrower:

1. **TAME as one continuous control** that ends with the attractor itself locked
   to the V/Oct note. No instance found; the neighbours are listed below.
2. **Named systems that nobody has pitched in hardware.**

| Where it stands | Candidates |
| --- | --- |
| **No instance in any format** | Coupled Rössler · driven damped pendulum · forced Brusselator · chaotic Colpitts · Mackey–Glass with τ ∝ 1/f · Ikeda delay equation · Genesio–Tesi · Moore–Spiegel · Sprott D, E, G–K, N–R |
| **Papers, or control-rate software, only** | Circle map (Essl, DAFx 2006; no product) · Lü, and the Lorenz–Lü–Chen morph (chaosrack, browser) · Shimizu–Morioka and Rikitake (math-sonify, 120 Hz control rate) · hyperchaotic Rössler (chaosrack) · discrete maps re-seeded every period (none; Nozori's de Jong VCO has V/Oct but never re-seeds) |
| **Pitched audio in software, not hardware** | Forced Van der Pol with audio forcing (TriggerFish VDPO, VCV, 2018) · Hindmarsh–Rose (Coalescent Neuron·Soma, VCV, 2026) · Arneodo and Aizawa (among 36 in Attrattore, VST3) · Rössler with an uncalibrated V/Oct (ZetaCarinae Rossler Rustler) · Duffing with audio forcing (SuperCollider DoubleWell3, Gutter Synthesis) |
| **In Eurorack hardware, but CV or unpitched audio** | Lorenz and Rössler (O&C Low-rents, disting NT Chaos) · Chen, Halvorsen, Aizawa, Dadras, Nosé–Hoover, Sprott B/C (Voltage Foundry ChaosForge, Pigatron OctaSource, 4ms MetaModule running Sapphire Zoo and Glee) · Thomas (Nozori 84, audio range, unpitched) · jerk circuits (NLC Sloth family as CV; IFM Sprott, omiindustriies Ah Jerk and Zlob Triple Cap Chaos at audio without V/Oct) · driven Duffing (Ian Fritz Double Well, Elby ChaQuO) · Ueda, which is exactly Gutter Synthesis's equation (forsitan `guttur`, on MetaModule) |
| **Taken: pitched in Eurorack hardware** | Chua / double scroll (Orbit 3) · chaotic Karplus–Strong (Dobson & Fitch, ICMC 1995; Mutable Elements' tube model, Strymon Magneto, NLC Is Carp Lust Wrong?) |
| **Taken as an idea** | EXT DRIVE (ChaQuO and Double Well in analogue; VDPO, `guttur`, stoermelder RAW in software) · chaotic phase distortion (SuperCollider FBSine, HetrickCV) |

**The shipping six, reread.** Coupled Rössler has no instance anywhere.
Rössler, Lorenz, Van der Pol and Duffing are new only as calibrated V/Oct audio
voices in hardware. Chua is the one that has been done.

**TAME's neighbours.** None found is a continuous control that ends in a
guaranteed lock to the note:

- **Orbit 3:** a binary TAME/WILD switch that changes the scrolling, and a reset
  input used as hard sync. Patching its equilibrium output into reset forces a
  stable oscillation.
- **Sapphire Chaops** (VCV): trigger recall of a stored state, which is Sync at
  100%.
- **R_Ware Attractor Oscillator** (Cherry Audio): "tamed" by resetting the
  trace, with a CHAOS knob that reintroduces chaos.
- **Attrattore** (Creature From The Black, VST3): keeps 36 systems in tune
  through an FM carrier locked to the MIDI note, with a CHAOS control from tame
  to full. The musical idea is the same; the mechanism is not.
- **Newfangled/Eventide Pendulate and Generate**: fade from a sine to chaos.
  Generate's is a crossfade; Pendulate's mechanism is unpublished.
- **`guttur` and VDPO**: lock as a side effect of high drive.
- **chaosrack**: periodic windows "lock into tones".
- **US 6,137,045** (University of New Hampshire, 2000, expired): steers a Chua
  circuit onto periodic orbits for pitched waveforms.
- **Weingartner, DAFx 2025**: lists forcing tunable nonlinear oscillators as
  future work.

**Two engineering notes** for the structurally new ideas:

- A **circle map** iterated at the sample rate falls to a fixed point, which is
  silence, at low pitch: at 440 Hz / 48 kHz once K exceeds about 0.06. Essl
  reports the same. Run it at n·f with Ω near 1/n, so V/Oct sets the clock.
- **Delay loops** (Mackey–Glass, Ikeda, chaotic Karplus–Strong) oscillate near
  2τ plus the filter's lag, and period-double: Dobson & Fitch saw 3–4×L. Exact
  pitch from τ ∝ 1/f has to be engineered, not assumed.

**Key sources:**
- [Orbit 3 manual](https://cdn.shopify.com/s/files/1/1594/2421/files/orbit-3-user-manual.pdf)
- [TriggerFish VDPO](https://github.com/JTriggerFish/TriggerFish-VCV)
- [forsitan `guttur`](https://github.com/gosub/forsitan-modulare)
- [Coalescent](https://github.com/jeremycg/coalescent)
- [Attrattore](https://www.kvraudio.com/product/attrattore-tetra---four-chaotic-attractor-synthesizer-by-creature-from-the-black)
- [chaosrack](https://github.com/0magnet/chaosrack)
- [Essl, DAFx 2006](https://dafx.de/paper-archive/details/n86HtWSo8MPOrwDvKC6Mhg)
- [Dobson & Fitch, ICMC 1995](https://purehost.bath.ac.uk/ws/portalfiles/portal/665673/fractal_rev.html)
- [Elby ChaQuO manual](https://www.analoguehaven.com/elby-designs/chaquo/manual.pdf)
- [Mudd, xCoAx 2019](https://2019.xcoax.org/pdf/xCoAx2019-Mudd.pdf)
- [Weingartner, DAFx 2025](https://dafx25.dii.univpm.it/wp-content/uploads/2025/09/DAFx25_paper_68.pdf)
- [US 6,137,045](https://patents.google.com/patent/US6137045A/en)

### Checked again, 2026-12-10

David asked for a fact check before the video: are a few of the twenty-four really new
to Eurorack, and is TAME someone else's idea to acknowledge or something of ours. The
search above covered the first twelve models and the old TAME, so it was run again.

**Read first-hand:** Pyragas's 1992 paper (the PDF, all eight pages); the abstracts of
five later papers on its limits, and the first two pages of Pyragas and Novičenko (2013);
every manifest in the VCV Library repository (642 plugins, grepped for each system's name
and for "Pyragas", "delayed feedback" and "chaos control"); the READMEs or docs of the
chaos plugins that turned up; the release notes of the firmware below; ModWiggler's "All
Eurorack Chaos modules" thread from the Wayback Machine (its June 2024 copy); and
thirteen web searches.

**TAME.**

- It is Pyragas's method, unchanged in form. The paper (Physics Letters A 170, 421–428)
  adds `K[y(t − τ) − y(t)]` to the equation of one variable, with `τ` the period of the
  orbit wanted, and its main results are on Rössler with 0.2, 0.2 and 5.7: Secret's
  constants. Delayed feedback is shown there on Rössler and on a driven Duffing
  oscillator; Lorenz appears only under the paper's other method, an external
  oscillator.
- **What is ours** is the musical use: the delay is always one period of the played note,
  with the model's own clock scaled so that its turn matches; the gain is a knob and a
  CV; and which variable is fed, and how hard, was chosen per model by measurement. He
  fed y at a fixed delay; Secret feeds x on Rössler.
- **No other synthesizer was found that does this.** Nothing in the 642 manifests names
  the method, the web searches returned only physics, and GitHub's repositories matching
  "pyragas" are simulations. The neighbours in the list above stand, with two more from
  research: Rodet's time-delayed Chua's circuit as an instrument model (IEEE Trans. CAS,
  1993), where the delay is a resonator and not a control term, and US 6,137,045, which
  steers a double scroll onto periodic orbits by a different method.
- **Lorenz is a known hard case, which corrects our own explanation.** The animation
  first said Lorenz has "no one turn to repeat". It has: the 1992 paper itself holds Lorenz's
  period-two orbit, with its other method. What the literature says is that plain delayed feedback cannot hold them.
  Pyragas and Novičenko (2013) take Lorenz at 10, 28 and 8/3, Secret's numbers, as their
  example of orbits with one real Floquet multiplier above one, "considered as
  uncontrollable by time-delayed feedback methods", and design a special feedback matrix
  to hold one; Chua is their second example. (The theorem behind that, Nakajima's, was
  refuted for autonomous systems by Fiedler et al. in 2006 and corrected by Hooton and
  Amann in 2012; Postlethwaite and Silber, 2007, hold a Lorenz orbit near its subcritical
  Hopf bifurcation with a chosen gain matrix.) So the models the host measurements of
  2026-10-10 left free include the two the physicists use as hard cases.
- **Stopping on a fixed point is in the 1992 paper too:** between the delays that match
  an orbit, the method "can stabilize unstable fixed points as well". That is what the
  Lorenz take in the video does: it ends at (8.49, 8.49, 27), the middle of one wing.

**The models.** The question, as before: a pitched oscillator in a Eurorack module.

- **Found nowhere**, in hardware, in the 642 manifests or on the web, where the searches
  return Secret itself: forced Brusselator, chaotic Colpitts, Moore–Spiegel,
  Genesio–Tesi. These four are the ones the video names.
- **Also in no module and no VCV plugin:** coupled Rössler, the driven pendulum,
  Rikitake, Shimizu–Morioka, Arneodo, Ueda by name, and Sprott G, H, K and P. The
  pendulums in VCV are double pendulums giving CV (OhMyPendulum, vanTies Sjoegele,
  SignalFunctionSet Gravity), not a driven one played as a voice.
- **New neighbours since October's table:** Tides Symbiote (leandrob13, 2024) puts
  Lorenz, Rössler, Thomas and Chua on a Mutable Tides "as noise oscillators"; its 1 V/oct
  tracking is claimed for its other two modes. JulioChaos (VCV, 2025) has Rössler, Chua
  and Lorenz-84 on a Rate knob. wiqid's anomalies (VCV) has Halvorsen, Lorenz, Thomas,
  Sakarya, Dadras and Sprott–Linz F as LFOs. Coalescent's Soma is confirmed as a
  Hindmarsh–Rose voice with a V/OCT input and open-loop pitch, in VCV only.
- No chaos firmware for the Alchemy Lab other than Secret was found.

**Coverage limits.** ModWiggler still refuses automated reading, so its catalogue was
read from a 2024 copy, and the ModularGrid rack it points to was not read. The VCV
Library's API wants a login; the repository of manifests was used instead. A module
released in the last weeks, or one that never names its equations, would not show up.
So the video says "I can't find", not "nobody has".

**Sources added:**
- [Pyragas 1992](https://doi.org/10.1016/0375-9601(92)90745-8)
- [Pyragas and Novičenko 2013](https://arxiv.org/abs/1305.1507)
- [Fiedler et al. 2006](https://arxiv.org/abs/nlin/0609056)
- [Hooton and Amann 2012](https://arxiv.org/abs/1109.1138)
- [Postlethwaite and Silber 2007](https://arxiv.org/abs/0706.3687)
- [VCV Library manifests](https://github.com/VCVRack/library)
- [Tides Symbiote](https://github.com/leandrob13/eurorack/releases/tag/v0.1.0-tides)
- [JulioChaos](https://github.com/JulioArgudo/JulioChaos-modules)
- [Rodet 1993](https://cnmat.berkeley.edu/node/4470)

### A first 16, in four banks

*Drawn up on 2026-09-30 from the quick check. The search above changes its
premise: Banks B and D were meant to be the distinctive ones, but forced Van der
Pol, Ueda, Duffing with audio forcing and chaotic Karplus–Strong all turn out to
exist. See the novelty-first proposal below.*

The V2 doc sets 16 as the ceiling (`DrawSlotIndicator`). One bank per family, so
B1 + a ring picks the family and the TAME behaviour is predictable within a bank:

| Bank | Slots |
| --- | --- |
| **A: Spiral** (scale-tamed) | Rössler, Coupled Rössler, Arneodo, Sprott jerk |
| **B: Driven** (drive-tamed) | Duffing, Forced Van der Pol, Ueda, Driven pendulum |
| **C: Scroll** (sync-tamed) | Lorenz, Chua, Lü, Thomas |
| **D: Locked** (exact) | Mackey–Glass, Chaotic Karplus–Strong, Circle map, Hindmarsh–Rose |

### Banks of six; bank 2 chosen by ear (2026-10-01)

**Banks of six**, heading for six banks (36 models). *Superseded 2026-10-09, twice.
First by David's design: B1 short press steps, long press switches between the bank
and patch levels, B1's top LED shows the bank and its bottom LED the patch, in one
sequence of six colours. It was built and flashed, and dropped the same day once
played: B1 stays one list of twelve, and more models come as another **volume** of
twelve, a separate firmware, rather than as banks. The volumes went in turn on
2026-12-08: twelve models on each of B1 and B2 (below).* The first idea, kept for the
record: in
bank-select mode each ring can show one model of the bank in its colour, and B1's
colour coding carries straight over. Each bank is balanced between FORCE and SYNC
models, so TAME stays predictable within a bank. Bank 1 is the shipping six.

**Bank 2** was picked by ear from nine measured candidates. All nine were written
into `chaos_core` (`Candidates.h`, host tools only, so the firmware is untouched
until a model is promoted), characterised, given pitch tables, passed `tametest`,
and rendered by `tools/audition.cpp`:

| Model | Equations, CHAOS / CHAR | TAME | Cost | Notes |
| --- | --- | --- | --- | --- |
| **Driven pendulum** | θ″ + 0.5θ′ + sin θ = g cos φ, φ′ = ω; g 0.9–1.55 / ω 0.4–0.8 | FORCED | T (`sin`, `cos`) | Chaos at ω 0.44–0.72, laced with period 3/5/7 windows; period-1 above ~0.76 |
| **Lorenz–Lü–Chen** | Lü, Chen et al. 2002 unified system; α 0–1 / r 24–130 | SYNC | P | α morphs Lorenz → Lü (0.8) → Chen (1). CHAR crosses from chaos into a period-doubling cascade at every α |
| **Moore–Spiegel** | x‴ = −x″ − (T − R + Rx²)x′ − Tx; R 10–40 / T 4–9 | FORCE | P | The richest map: a period-3 plateau, then bands of period 5–8 marching into chaos. Its Y (x′) is bright |
| **Forced Brusselator** | Tomita & Kai's set, A 0.4, B 1.2; F 0.02–0.2 / ω 0.6–1.0 | FORCED | T (`cos`) | Mostly period 1–2, chaos only near resonance: the gentle one |
| **Chaotic Colpitts** | Maggio, De Feo & Kennedy 1999, k 0.5; g 2–6 / Q 1–3 | FORCE | T (`exp`) | A period-doubling cascade into chaos as the loop gain rises; one stutter corner at g 6 |
| **Hindmarsh–Rose** | the neuron model; I 1.35–4 / r 0.001–0.02 | SYNC | P | Spikes in bursts: rhythm under the pitch. Silent below I ~1.3, so the range starts above it |

**In reserve, measured and ready for a later bank:** Rikitake dynamo (chaos below
μ ~2.2, a period-3 band above 2.6; its CHAOS runs downwards so turning it up is
more chaotic), Shimizu–Morioka (period 1-2-4 cascade into chaos as λ rises),
Genesio–Tesi (a small escape corner kept as a stutter edge, as Chua's is).

**Measured unplayable:** the **hyperchaotic Rössler** in Rössler's 1979 form stays
bounded at only 3 of 117 points on a fine grid near a = 0.25, d = 0.05, swinging
to ~170 even there, and escapes to infinity everywhere else.

Two fixes came out of the auditions: `Voice`'s SYNC never engaged on a model
whose range runs downwards (the snapshot tolerance went negative; now `fabsf`),
and Hindmarsh–Rose's outputs are centred on their measured means, because its
membrane rests near −0.93 and the output DC blocker pushed its spikes past full
scale.

**On the module, 2026-10-01: one list of twelve.** Bank 2 follows bank 1 on B1,
twelve colours on both of its LEDs. (More models were to come as a second
volume; since 2026-12-08 they go on B2, below.) The
six moved from `Candidates.h` into the registry (`Bank2.h`, sharing `OdeModel.h`'s
stepper, tables in `PitchTablesBank2.h`), and the reserve three stayed behind.

### Twenty-four on two buttons: B1 pitched, B2 wild (2026-12-08)

David's design, in place of volumes: one firmware, twenty-four models. **B1 steps
through twelve that hold a pitch, B2 through twelve that don't**, and whichever
button was pressed last owns the voice. Agreed with it:

- Each button keeps its place in its own twelve. The first press of the other
  button switches to that button's model without stepping; further presses step.
- The active button is lit in its model's colour and the other is dark. Both
  lists use the same twelve colours.
- B2 was free: it has had no job since SYNC went on 2026-10-09.

This is not the banks dropped on 2026-10-09. Those were two levels on B1, with a
long press between them; here B1 is still one flat list.

**Secret (Teensy) gets the same models**, with a different way to choose them
(David, 2026-12-08). To design: it has a screen and one button.

The split, with what exists today:

| | B1: pitched (coherent and forced) | B2: wild (lobe switching, bursting) |
| --- | --- | --- |
| Shipping in v1.1.0 | Rössler, Coupled Rössler, Van der Pol, Duffing, Pendulum, Brusselator, Colpitts, Moore–Spiegel | Lorenz, Chua, Lorenz–Lü–Chen, Hindmarsh–Rose |
| In reserve since 2026-10-01 | Genesio–Tesi | Shimizu–Morioka, Rikitake |
| Open | 3 | 6 |

So B1's order changes from v1.1.0's: four of its twelve move to B2.

**Twelve candidates for the nine open slots**, written into `Candidates.h` (host
tools only), each with its range set from `periodmap`, levels from
`characterise`, a pitch table, a TAME gain from a sweep of gains and variables,
and a pass from `tametest`. "Free clarity" is the McLeod clarity (1 is exactly
periodic) of the untamed voice at the model's chaotic spot, at 110 and 220 Hz:
the measure of which bank a model belongs in. For scale, the shipping models run
from Duffing's 0.40 to Coupled Rössler's 0.86.

| Model | Equations; CHAOS / CHAR | Free clarity | TAME | Cost | Notes |
| --- | --- | --- | --- | --- | --- |
| **Sprott K** | dx = xy − z, dy = x − by, dz = x + az; a 0.18–0.38 / b 0.6–1.3 | 0.87 | through z, 1% control | P | A period 1-2-4 cascade into chaos as a rises. For B1 |
| **Sprott jerk** | x‴ = −Ax″ − Bx′ + \|x\| − 1; A 0.80–0.56 (reversed) / B 1.0–1.12 | 0.81 | through x, 1% | P | The simplest chaotic circuit's equation. Period doubling as A falls; B moves where it happens. For B1 |
| **Ueda** | x″ + kx′ + x³ = B cos t; B 2–13 / k 0.02–0.3 | 0.70 | through x, under 1% | T (`cos`) | Duffing with no linear spring; pitch is the drive's. Chaos between B 6 and 12. For B1 |
| **Aizawa** | the Langford torus; c 0.48–1.0 / d (the spin) 1–6 | 0.71 | through x, under 1% | P | Two rates at once, the spin and the slow cycle through the tube. Either bank |
| **Rabinovich–Fabrikant** | dx = y(z − 1 + x²) + γx, dy = x(3z + 1 − x²) + γy, dz = −2z(α + xy); γ 0.4–0.78 / α 1.02–1.2 | 0.73 | through y, 13% | P | Bounded only in a strip; the published point (γ 0.87, α 1.1) escapes in single precision. A stutter corner at high γ, low α, which moves with pitch. Either bank |
| **Thomas** | dx = sin y − bx, cyclic, with z's damping scaled by c; b 0.28–0.08 (reversed) / c 0.5–1.4 | 0.80 at b 0.19 | free | T (three `sin`) | A limit cycle, then chaos, then at low b a walk through a lattice of cells. The costliest per step. Either bank |
| **Halvorsen** | dx = −ax − 4y − cz − y², cyclic; a 2.4–1.35 (reversed) / c 3.2–5.6 | 0.60 | through x, 20% | P | Three-fold symmetric. For B2 |
| **Sprott P** | dx = ay + z, dy = −x + y², dz = x + by; a 3.0–2.63 (reversed) / b 0.82–1.0 | 0.34–0.52 | through x, 26% | P | Period 1 over most of the plane, chaos only at the end of CHAOS with CHAR up. For B2 |
| **Sprott G** | dx = ax + z, dy = xz − by, dz = −x + y; a 0.2–0.43 / b 0.7–1.9 | 0.30 | through x, 6% | P | The widest change under TAME: 0.30 to 1.00. For B2 |
| **Dadras** | dx = y − ax + 2.7yz, dy = cy − xz + z, dz = 2xy − 9z; c 1.2–2.8 / a 1.5–5 | 0.17 | through y, 17% at the spot; 0.15 → 0.42 over the range | P | Chaos over the upper two thirds of CHAOS. For B2 |
| **Arneodo** | x‴ = −x″ − bx′ + ax − x³; a 3.0–5.4 / b 3.3–4.5 | 0.16 | free | P | Expected to be a clean spiral; it is a double scroll that switches lobes. For B2 |
| **Sprott H** | dx = −y + z², dy = x + ay, dz = x − bz; a 0.24–0.5 / b 0.8–1.5 | 0.13 | free | P | Loud with both knobs at the top. For B2 |

What the measuring changed:

- **The classes in the catalogue above were expectations, and three were wrong.**
  Arneodo is wild, not coherent. Aizawa, Thomas and Rabinovich–Fabrikant hold a
  pitch about as well as Rössler does.
- **A second knob has to be a real parameter.** Rescaling x, y, z and time absorbs
  four coefficients, so a five-term flow has one parameter and a six-term flow two.
  A knob on an absorbed coefficient changes level and speed and nothing else: its
  rows in `periodmap` come out identical. Found on Sprott O and Sprott G, and on
  Halvorsen, whose usual a and b are one parameter (the map depends on a / b
  alone); its CHAR is now the split between its two couplings.
- **Dropped before audition:** Sprott D (five terms, so one parameter) and Sprott O
  (its chaos is a sliver on the edge of escape). Sprott G and Sprott P took their
  places.
- `periodmap` now marks a point where the divergence guard re-seeded with `x`,
  which is what the ranges were set from.

**Auditions**: `tools/audition.cpp <dir> 12` renders the three in reserve and the
twelve candidates, files `13_rikitake.wav` to `27_sprott_h.wav`. All fifteen have
signal in every section; two reach full scale, Arneodo once where section 3
starts and Sprott H at the end of its CHAR sweep.

**Chosen by ear (David, 2026-12-08)**, from the fifteen files: four for B1, eight
for B2, three left out. That filled every open place exactly.

- **For B1:** Sprott K, Ueda, Thomas, Aizawa.
- **For B2:** Genesio–Tesi, Sprott P, Sprott G, Shimizu–Morioka, Rikitake,
  Arneodo, Dadras, Sprott H. Genesio–Tesi was marked for B1 in the table above
  and went to B2 by ear.
- **Left out**, and kept in `Candidates.h` as the reserve: Sprott jerk,
  Halvorsen, Rabinovich–Fabrikant.

**The two lists, as built.** A slot is a colour, the same twelve on both buttons,
and the first twelve models keep the slot and colour they had in v1.1.0,
whichever button they are on now. The new ones fill the gaps.

| Slot | Colour | B1: pitched | B2: wild |
| --- | --- | --- | --- |
| 1 | orange | Rössler | *Genesio–Tesi* |
| 2 | yellow | Van der Pol | *Sprott P* |
| 3 | blue | *Sprott K* | Lorenz |
| 4 | magenta | *Ueda* | Chua |
| 5 | green | Duffing | *Sprott G* |
| 6 | white | Coupled Rössler | *Shimizu–Morioka* |
| 7 | red | Driven pendulum | *Rikitake* |
| 8 | cyan | *Aizawa* | Lorenz–Lü–Chen |
| 9 | violet | Moore–Spiegel | *Arneodo* |
| 10 | lime | Forced Brusselator | *Dadras* |
| 11 | pink | Chaotic Colpitts | *Sprott H* |
| 12 | teal | *Thomas* | Hindmarsh–Rose |

The order is one table, `kPanel` in `Registry.h`, so it is cheap to change.

**Promoted the same day.** The twelve moved from `Candidates.h` into
`SecondTwelve.h`, with their tables in `PitchTablesSecondTwelve.h`
(`pitchmap --emit-second`; regenerated after the move and identical, value for
value, to the tables they were auditioned with). `N_ALGOS` is 24. A model's index
in `algos[]` is its identity and never changes: 0–11 are the first twelve as
before, 12–23 the second twelve (Rikitake, Shimizu–Morioka, Genesio–Tesi,
Arneodo, Ueda, Sprott K, Sprott G, Thomas, Dadras, Aizawa, Sprott P, Sprott H),
and the tools' candidates follow at 24–26. The panel order is `kPanel`, apart
from that. So the audition files' numbers, written before the promotion, are not
today's indices. `tametest` passes on all twenty-seven.

**TAME on the three that came from the reserve.** They had no gain when they
were auditioned. Swept the same way as the others: Genesio–Tesi locks through y
at gain 0.1 (clarity 0.58 → 1.00 at its spot, within 2 cents of the note across
its range), and has it. Rikitake and Shimizu–Morioka each lock at their one
published point and not across their range (Rikitake settles two octaves from
the note; Shimizu–Morioka stays at 0.40–0.48), so TAME leaves them free, as it
does Lorenz. Five of B2's twelve are free that way: Lorenz, Chua,
Lorenz–Lü–Chen, Rikitake and Shimizu–Morioka, with Arneodo and Sprott H a sixth
and seventh; on B1 only Thomas.

**Secret 1.2.0-dev has both buttons** (`daisy_chaos/src/secret.cpp`): B1 and B2
are each a twelve-way selector with a tap handler, the handler switching lists on
the first press and stepping after it, and a render hook darkens the button that
is not playing. **Flashed to David's module on 2026-12-08**: it boots, reports
1.2.0-dev over HostLink and starts on Rössler on B1. The buttons and the twelve
new models have not been played on it yet.

**Step caps of the second twelve, measured on the board the same day**
(`make BENCH=1`, 480 MHz), the way the first twelve's were: each set so its worst
block, at the cap, takes about 65% of its time. A second run at the new caps
read 60–65% for all twelve, and 52–66% for the first twelve, unchanged. The
models on the shared `OdeModel` stepper cost about 400–490 cycles a step against
250–280 for the first six's hand-written ones.

| Model | Cycles per step | Cap (steps/s) | Top pitch, mid settings |
| --- | ---: | ---: | ---: |
| Rikitake | ~400 | 730,000 | ~1.0 kHz |
| Shimizu–Morioka | ~383 | 770,000 | ~1.6 kHz |
| Genesio–Tesi | ~430 | 550,000 | ~4.6 kHz |
| Arneodo | ~401 | 730,000 | ~3.7 kHz |
| Ueda | ~923 (`cos`) | 290,000 | ~2.3 kHz |
| Sprott K | ~416 | 580,000 | ~4.2 kHz |
| Sprott G | ~394 | 600,000 | ~4.7 kHz |
| Thomas | ~1980 (three `sin`) | 140,000 | **~560 Hz** |
| Dadras | ~459 | 530,000 | **~510 Hz** |
| Aizawa | ~488 | 500,000 | ~5.6 kHz |
| Sprott P | ~388 | 600,000 | ~6.1 kHz |
| Sprott H | ~382 | 770,000 | ~2.6 kHz |

Top pitch is from each model's own pitch table, at the median cell of its
CHAOS × CHAR grid; above it a note plateaus. Two top out inside the playing
range, as four of the first twelve do. Dadras takes small steps (0.005) and is
slowest where it barely turns: about 80 Hz at its slowest cell. Thomas is the
costliest step of the twenty-four, three sines a stage, and it is on the pitched
button: about 240 Hz at its slowest cell. A polynomial sine would cut its step
to perhaps 800 cycles and lift its top to about 1.4 kHz, at a small change to
the model David auditioned. Not done; his call.

**Played, 2026-12-09.** David: "the new models sound great." Thomas stays as it
is. **No presets for Hermetic's web page** (David, the same day).

**Four families, from the pictures.** Every model drawn from the real engine at
its best-known setting (X against Y, and both outputs against time, free and at
TAME 1) sorts into four kinds by how its shape makes its wave. Six each, and the
first two are B1's twelve, the last two B2's:

| | Family | Models | What TAME does |
| --- | --- | --- | --- |
| A | **Loops**: one loop that does not quite close, so each turn is a little bigger or smaller than the last | Rössler, Coupled Rössler, Sprott K, Colpitts, Van der Pol, Moore–Spiegel | closes it into one loop |
| B | **Driven**: a clock inside the equations sets the note. Aizawa and Thomas have no clock but the same steady note with something slower under it | Duffing, Ueda, Driven pendulum, Forced Brusselator, Aizawa, Thomas | falls into step with the clock (Thomas: free) |
| C | **Butterflies**: two wings, and no telling when it crosses | Lorenz, Lorenz–Lü–Chen, Shimizu–Morioka, Rikitake, Chua, Arneodo | none: all six stay free |
| D | **Wild spirals and bursts** | Genesio–Tesi, Sprott P, Sprott G, Sprott H, Dadras, Hindmarsh–Rose | the biggest changes: one loop (Sprott G, Dadras), a two-turn loop (Genesio–Tesi, Sprott P), steadier bursts (Hindmarsh–Rose); Sprott H free |

Two things the pictures show that a video has to say. The X and Y outputs are two
of each model's three variables, and not always the ones called x and y: Lorenz,
Lorenz–Lü–Chen, Shimizu–Morioka, Chua, Aizawa and Sprott K, G and H send z to Y,
Colpitts sends its second and third, and Coupled Rössler sends one x from each of
its two halves. And the flat picture hides the third variable, which is why its
lines seem to cross.

**Animation sketch for the video (2026-12-09)**, not agreed yet: a dot moves
round the X–Y shape with the arrow the equations give it, its two shadows draw
the Y output to the right and the X output below, and a scope view shows the
same two. For TAME, the variable it watches is drawn now and one note ago, with
the gap between them shaded: that gap is the push, and it closes as the orbit
starts to repeat. One real take per model (free, TAME rising, TAME full) drives
it. The proposal is three animations: equations to waves on a ladder of Van der
Pol, Rössler, Lorenz; the four families; and TAME on Rössler against Lorenz.

**Secret (Teensy), 2026-12-13: the menu below is gone.** After playing it David asked
for the Alchemy Lab's two lists of twelve and no menu: one button, tap for the next
model, hold for the other list, longer hold for the envelope page
(`eurorack_modules/docs/TEENSY_CHAOS.md`). What follows is the record of the menu.

**Secret (Teensy): David's direction, 2026-12-09**, to be worked through before
it is built: a long press opens a main menu; its items are four banks, A to D, of
six models each, and Settings, which holds the envelope. The four families above
are offered as the four banks. The Teensy runs each model at about half a block
at caps measured for the Alchemy Lab's 65%, so its caps can be 30% higher: the
models that top out would reach four to five semitones further.

**Agreed, 2026-12-09** (David, yes to all four): the four families are the
Teensy's banks A to D; a bank opens straight onto the play screen and a short
press steps through its six, each bank keeping its place; in the menu CHAOS moves
the highlight through A, B, C, D and Settings, a short press opens and a long
press goes back; and the three animations. The families are in `Registry.h` as
`kFamily` and `kFamilyNames`, beside `kPanel`.

**More of the block, 2026-12-09.** David: use more of the processor's headroom on
both modules; Mirth runs higher (its README: 64% with a capture, up to 76% on a
filter). The caps in the model files stay as measured, each putting its model's
worst block at about 65% of the Alchemy Lab's, and a platform now scales them
once at start-up with `scaleStepCaps()`:

| | Share of a block at the cap | Scale on the caps | Top notes |
| --- | --- | --- | --- |
| Secret on the Alchemy Lab | about 80% (was 65%) | × 1.23 | about 3.5 semitones higher |
| Secret (Teensy) | about 80% (was at most 51%) | × 1.57 | about 8 semitones higher than before, 4 above the Alchemy Lab |

Both governors moved with it: they throttle above 92% of a block (was 75%) and
give the steps back under 70% (was 50%). Load is close to proportional to steps,
so the shares are the bench figures scaled; each bench build prints what it
actually gets.

**Measured on the Alchemy Lab, 2026-12-09** (`make BENCH=1` at the scaled caps):
the worst block of every one of the twenty-four is between 63% (Van der Pol) and
80% (the pendulum and Sprott G) of its time, and 72–80% for twenty-two of them.
The playing build is on David's module (`10c7df8`). Not yet read from the audio
callback itself with a model held at its cap, where the callback's own work adds
a few percent. **Secret (Teensy), the same day** (`teensy_chaos_bench`): 65% (Van der
Pol) to 82% (the pendulum), and its playing build is on David's module; the table is in
`eurorack_modules/docs/TEENSY_CHAOS.md`. The step-cap tables in this file are at the 65%
caps: multiply a top pitch by the scale.

**The video's animations, 2026-12-09**, built and not yet seen by David: three
Remotion compositions in `eight4awish-video` (`src/SecretChaos.tsx`, spec
`slides/secret-animations.md`), driven by `common/chaos_core/tools/animtakes.cpp`.
Two things the recordings measured. Rössler at c 5.7, a 0.2, playing 111 Hz: with
TAME brought up over 48 note periods the orbit closes within about 45, and the
feedback term settles at 0.8% of x's own rate of change (RMS over RMS, per
period). And Lorenz at ρ 28, σ 10, given a gain it does not ship with: at 0.05 it
stays chaotic and the term never fades; at 0.2, 0.3, 0.5, 1 and 2 it is drawn
onto the fixed point at the centre of one wing (x = y = ±8.49, z = 27) and stays
there, which is silence. That is the picture the third animation uses for why the
butterflies have no TAME.

**Released as v1.2.0 on 2026-12-10** (tag `secret-v1.2.0`), lettered **B1 PITCHED, B2 WILD** (David,
that day) on the site's render and in the panel files (`daisy_chaos/panel/`; the boards made for
v1.1.0 read MODEL and leave B2 blank). The Teensy's menu was played the same day: "teensy menu
works fine. module continues to sound awesome" (David).

### Tuning by the knob (2026-12-12)

David, after playing 1.2.0 on both modules: "it is quite hard to tune any of the chaos
models using the coarse tuning knob." Two causes, and they are separate.

**The knob.** TUNE ran five octaves, 27.5–880 Hz, in one turn with no fine control:
about 5° of the pot to a semitone, and on the Teensy's 10-bit pot a count was 6 cents,
with a count or two of noise. No model can be put on a note by hand like that, Van der
Pol included.

**The models.** `tools/tunewalk.cpp` plays one note, 220 Hz, at 81 knob positions
(9 CHAOS × 9 CHAR, 5% to 95% of each pot) and measures the pitch heard with McLeod's
method, searching two and a half octaves either side. A position is *clear* if its
clarity is 0.8 or more (the same clarity as the "free clarity" above: 1 is exactly
periodic), *on the note* if it is clear and within 50 cents of 220 Hz, and *octave
below* if it is clear and within 50 cents of 110 Hz. Out of 81, step caps lifted:

| Model | TAME 0: clear / on the note / octave below | TAME 0.5 | TAME 1 |
| --- | --- | --- | --- |
| Van der Pol | 81 / 81 / 0 | 81 / 81 / 0 | 81 / 81 / 0 |
| Coupled Rössler | 80 / 67 / 0 | 81 / 81 / 0 | 81 / 81 / 0 |
| Aizawa | 80 / 23 / 16 | 81 / 41 / 14 | 81 / 79 / 0 |
| Forced Brusselator | 78 / 61 / 10 | 81 / 65 / 12 | 81 / 77 / 0 |
| Ueda | 77 / 53 / 1 | 80 / 63 / 0 | 81 / 75 / 0 |
| Driven pendulum | 56 / 41 / 4 | 53 / 53 / 0 | 74 / 71 / 0 |
| Duffing | 55 / 44 / 3 | 67 / 46 / 6 | 74 / 62 / 0 |
| Sprott G | 68 / 31 / 29 | 80 / 55 / 2 | 81 / 61 / 0 |
| Rössler | 56 / 37 / 9 | 81 / 45 / 1 | 81 / 54 / 0 |
| Sprott K | 72 / 18 / 43 | 78 / 27 / 29 | 81 / 51 / 0 |
| Hindmarsh–Rose | 69 / 41 / 7 | 73 / 41 / 1 | 57 / 41 / 1 |
| Sprott P | 77 / 45 / 28 | 81 / 39 / 36 | 81 / 40 / 36 |
| Lorenz–Lü–Chen | 42 / 35 / 0 | 42 / 35 / 0 | 42 / 35 / 0 |
| Genesio–Tesi | 66 / 28 / 28 | 77 / 29 / 30 | 78 / 34 / 26 |
| Moore–Spiegel | 69 / 31 / 1 | 69 / 30 / 0 | 75 / 30 / 0 |
| Chaotic Colpitts | 50 / 13 / 12 | 67 / 19 / 8 | 71 / 24 / 0 |
| Thomas | 64 / 20 / 6 | 64 / 20 / 6 | 64 / 20 / 6 |
| Rikitake | 24 / 17 / 0 | 24 / 17 / 0 | 24 / 17 / 0 |
| Arneodo | 40 / 16 / 17 | 40 / 16 / 17 | 40 / 16 / 17 |
| Shimizu–Morioka | 25 / 14 / 3 | 25 / 14 / 3 | 25 / 14 / 3 |
| Sprott H | 53 / 12 / 28 | 53 / 12 / 28 | 53 / 12 / 28 |
| Lorenz | 16 / 11 / 0 | 16 / 11 / 0 | 16 / 11 / 0 |
| Chua | 32 / 7 / 6 | 32 / 7 / 6 | 32 / 7 / 6 |
| Dadras | 22 / 11 / 1 | 25 / 10 / 1 | 27 / 4 / 1 |

- **Ten models hold a note over most of their plane once TAME is up** (the first ten
  rows, 51 to 81 positions of 81), so TAME is already the tuning control: tune with it
  up, then back it off.
- **Where a clear position is not on the note it has mostly jumped, not drifted**: an
  octave below where a period has doubled, a twelfth or two octaves below where it has
  tripled or quadrupled. Sprott K, Sprott P, Sprott H and Genesio–Tesi sit an octave
  down over about a third or more of their planes. That is the sound of period doubling, a
  sub-octave arriving under the note, and it is left alone: the pitch tables could be
  re-referenced so the note stays and an overtone appears instead, but that is a
  change of voicing, David's to ask for.
- **Three are off by no musical interval.** Moore–Spiegel is two to three semitones
  from the note over half its plane (`tametest`: 211–279 cents by zero crossings, about
  340 by McLeod, at every pitch), and Chaotic Colpitts and Thomas wander. Their pitch
  tables follow the zero-crossing rate to somewhere the ear does not. Measuring those
  three tables by heard pitch is a host experiment not yet run.
- **Seven have no note to tune** (Lorenz, Chua, Rikitake, Shimizu–Morioka, Arneodo,
  Sprott H, Dadras: 4 to 17 positions on the note). Nothing short of forcing a pitch
  on them would change that, and hard sync was ruled out on 2026-10-09. On those TUNE
  is register and speed.

**Decided (David, 2026-12-12): "three octaves with the semitone settle on both."**
TUNE now spans A1 to A4, 55–440 Hz, about 8° to a semitone. While it is turned the
pitch follows it; when it has been still for a quarter of a second the pitch glides
onto the nearest semitone (A = 440 Hz) and stays until the knob is turned again.
V/OCT adds to it unquantised, and reaches the octaves below 55 Hz and above 440 Hz
that the knob no longer does. The law is `chaos_core/TuneKnob.h`, shared by both
firmwares, and `tools/tunetest.cpp` checks it on the host against a pot with the
Teensy's steps and noise: a pot at rest plays one pitch exactly on a semitone, a
sweep (3 s or 20 s) follows the pot with no jump and never settles on the way, and a
stop lands on the nearest semitone within half a second. Built for both modules as
**1.3.0-dev**, and 1.2.0 is still the release. **On David's Alchemy Lab since
2026-12-12** (`28f3f16`): its `tune` gauge read exactly 20 semitones with the knob at
rest and followed the knob when he turned it. **On the Teensy since the same day**
(`eurorack_modules` `f5bee8f`). Neither has been played for a verdict: the first listen
on the Alchemy Lab was through a mis-patched V/OCT (−3.1 V and falling), three octaves
below the knob.

**Played, and changed again (David, 2026-12-13):** "the tuning is quantised but usually
off pitch by 20-40 cents", and "the extent to which the sound is off key depends on the
model". The knob landed on a semitone and the model then missed it by its own amount:
the pitch tables above, which count anything within 50 cents as on the note. In
`tunewalk` most of the pitched models have a median within 5 cents of the note, and a
few sit further off at some TAME settings (Rössler 23 cents flat at TAME 0.5, Aizawa 20
flat at 0.5, the pendulum 19 flat at TAME 1, Sprott K 16 sharp at TAME 1). So the
settle bought nothing, and what the knob has to do is trim each model by ear. His
decision: "the tuning knob needs to be fine tuning up and down say one whole note. If I
want to move up or down further than that I would mess with the thing which is creating
the 1v/oct pitch information."

**TUNE is now a fine tune**: two semitones either side of its centre, even in cents,
unquantised. The centre is C3 (130.81 Hz) with 0 V on V/OCT, the convention
`daisy_multiosc` already uses, and V/OCT sets the note and the octave. A count of the
Teensy's 10-bit pot is 0.4 cents, where it was 6 on three octaves. `tunetest` checks the
new law: C3 at the centre, 200 cents to each end, a noisy pot at rest within 0.5 cents,
and a tenth of the pot worth 40 cents anywhere on its travel. Built for both modules on
2026-12-13. **On David's Alchemy Lab since that day** (`d183bba`, `make program-live`): it
reports that commit, and its `tune` gauge read −0.18 semitones with the knob near its
centre. Played by him there the same day: "that works". On the Teensy since then too
(`eurorack_modules` `af6b0f9`). David, of both: "the tuning work really well". Outside its reach: Moore–Spiegel, Colpitts and Thomas,
which sit two semitones or more from the note over much of their planes (above), and the
octave drops, which are the sound.

**Released as v1.3.0 on 2026-12-17** (tag `secret-v1.3.0`), with one more change, David's
idea that day: TAME's ring stays dark on the eight models it has no hold on
(`tameGain` 0). On his module the same day: "the dark ring is clear". The Teensy shows
`TAME --` on the same eight.

### Step caps, measured on the board (2026-10-01)

`make BENCH=1` times every model at its step cap at power-on, before audio
starts, at TAME 0 and TAME 1. The first run showed the Teensy-era caps don't carry
over at all. This chip needs 2–3× the Teensy's cycles per step (Rössler 249 against
an estimated ~88), and TAME adds up to half again, because FORCE's drive and the pull
run every step. At the old caps ten of the twelve needed more than a whole
audio block, from Lorenz at 209% to Moore–Spiegel at 400%. That is what froze Chua
in the first build, before the governor moved into the audio callback.

Every cap is now set so the worst block, at the cap with TAME 1, takes about 65%
of its time. Measured after setting them: 64–71% for all twelve.

| Model | Cycles per step, TAME 1 | Cap (steps/s) | Top pitch, mid settings |
| --- | ---: | ---: | ---: |
| Rössler | ~466 | 550,000 | ~9.9 kHz |
| Van der Pol | ~392 | 650,000 | ~9.5 kHz |
| Lorenz | ~298 | 860,000 | ~2.5 kHz |
| Chua | ~335 | 770,000 | **~410 Hz** |
| Duffing | ~844 | 300,000 | ~5.3 kHz |
| Coupled Rössler | ~631 | 410,000 | ~7.0 kHz |
| Driven pendulum | ~1675 | 150,000 | ~1.4 kHz |
| Lorenz–Lü–Chen | ~432 | 600,000 | ~5.0 kHz |
| Moore–Spiegel | ~567 | 450,000 | **~730 Hz** |
| Forced Brusselator | ~1136 | 225,000 | ~2.9 kHz |
| Chaotic Colpitts | ~1130 | 225,000 | **~570 Hz** |
| Hindmarsh–Rose | ~472 | 550,000 | **~200 Hz** (44 Hz at worst) |

**At 480 MHz** (2026-10-09, released in 1.1.0) every cap was re-measured, scaled to
the same ~65% of a block, and set per model; eleven rose, by 16% (Colpitts) to 47% (Rössler).
Hindmarsh–Rose's fell, 550k to 510k, to pay for delayed-feedback TAME. The four bold
tops move with their caps, to about 190 Hz (Hindmarsh–Rose), 520 (Chua), 660
(Colpitts) and 880 (Moore–Spiegel): scaled from the table, not re-measured.

Above its top a note plateaus. The four in bold top out inside the playing range
because they take many small steps per cycle. Probed on the host, all four stay
bounded at 3–4× their step, and pitch holds on average: median shift 0 cents for
Colpitts, 9–30 for the others. A few settings on the edge of a periodic window
tip into the neighbouring pattern, though, so a bigger step changes the sound in
places. That is a call for the ear: A/B renders exist (`step_ab`). Undecided.

The bench also found a fault in `Voice`. SYNC's reference runs in real time at
the requested note, so above the cap, where the attractor can't follow, it pulled
on every step instead of once a cycle, taking Lorenz to 107% of a block. The
clock is now held to the pitch the attractor actually reaches, and only when the
cap is what limits it, so every note below the cap is computed exactly as before.

## Visualising on Tiliqua

Tiliqua's **`xbeam`** bitstream is a vectorscope: `in0` = X, `in1` = Y,
`in2` = intensity, `in3` = colour, with per-channel scale and offset. It replaces
the Teensy's OLED phase plot, and at a much larger size.

- **Patch J7/J8 (X/Y CV out) to scope X/Y, not the audio outs.** J9/J10 have been
  through the output chain: a `tanh` soft-limiter flattens the lobes, the 4.9 Hz
  DC blocker skews the shape at slow rates, and the envelope scales it. J7/J8
  carry raw state times `cvScaleX/Y` on the fast DAC, updated once per audio
  block (2 kHz), so they show the true attractor. 12 bits is plenty for a picture.
  On the bench (2026-10-02), both J7/J8 and the audio on J9/J10 drew on `xbeam`.
- **What each model draws** (current `getX()`/`getY()` pairs): Rössler x–y, the
  spiral. Lorenz x vs z−ρ, the butterfly. Chua x–z, the double scroll. Van der
  Pol x–y, a limit cycle. Duffing x–ẋ. Coupled Rössler is the exception: x₁ vs x₂
  is two oscillators against each other, so it draws a Lissajous figure that
  beats towards a diagonal as they sync, not an attractor.
- **Colour wants a third variable.** A 3-D attractor on an X/Y scope loses z;
  putting z on `in3` gives the missing depth. Every jack is currently allocated,
  but on V2 any of J3–J6 can be an output. So a "scope" setting could turn one
  input (J6, the CHAR/TAME CV) into a Z out. Decide once there's hardware.
- **The scope is also a tuning aid.** A locked pitch draws a stationary closed
  figure, and slips show as the figure precessing. A sync reset draws a jump,
  which is the crossfade's job to hide.

## 4. Order of work

1. **Host first, no hardware. Done.** `pitchmap --emit` writes `PitchTables.h`.
   Every new algorithm gets characterised with `characterise`, `periodmap` and
   `pitchmap` before it gets a slot.
2. **TAME in `Voice`. Done**, and measured by `tametest`: see section 2. Next is
   listening to the `tamerender` WAVs and settling the two ear questions there.
3. **Alchemy platform layer. Flashed 2026-09-30**
   ([`daisy_chaos/`](../daisy_chaos/)): audio at 48 kHz / 24-sample blocks, the
   six pots, V/Oct on J3, gate on J4, CHAOS and TAME CV on J5/J6, X/Y CV out on J7/J8,
   model / TAME mode / envelope on B1–B3 (B2 and B3 swapped 2026-10-02, so each sits by its knobs), and a load governor. Released as
   v1.0.0 on 2026-10-02. The scope, V/Oct and TAME bench checks were done that day.
   TAME brings every model under some form of control.
4. **Bank 2. On the module 2026-10-01** (section 3): driven pendulum,
   Lorenz–Lü–Chen, Moore–Spiegel, forced Brusselator, chaotic Colpitts,
   Hindmarsh–Rose, after bank 1 as one list of twelve. Step caps measured on the
   board for all twelve. Open: a bigger step for the four that top out low.
5. **A series of firmwares, not one.** See below. The next banks need engine
   code the ODE flows don't (delay lines, discrete maps, audio-in forcing), so
   each family can be its own firmware on the shared platform layer.
   **The ODE flows grow inside Secret first** (2026-12-08): twelve on B1, twelve
   on B2, twelve of them new (section 3). Chosen by ear and promoted on
   2026-12-08, with step caps measured on the board, and 1.2.0-dev is on David's
   module; next is playing it, then the same models on Secret (Teensy).
6. Constant-rate oversampling and decimation (V2 doc), then FREEZE, EXT DRIVE and
   the LED state display.

### A series of firmwares (direction, 2026-10-01)

David's direction, after bank 2: rather than one firmware that grows to 36
models, a series. The catalogue's next families need different engine code:

- the **pitch-exact** ones (circle map run at n·f, maps re-seeded every period,
  Mackey–Glass) iterate maps or run delay lines in SDRAM, not RK4 flows;
- **EXT DRIVE** turns the module into a processor: audio in J1/J2 becomes the
  forcing term.

Each family is a firmware of its own, the way Hermetic ships Echoa, Spagyros and
Capicola on the same hardware. The ODE flows (banks 1 and 2, and the reserve) stay
**Secret**. What they would share is the platform layer that exists now in
`secret.cpp`: the panel, TAME's UI, the envelope, HostLink, the governor, the click
log and the bench. That could become a common library when the second firmware
starts. Not before, while there is only one to shape it from. Switching between
them is a reflash today (`make program-live`, no buttons). The SDK's README
suggests, as a possible future feature, using `System::ResetToBootloader` to keep
several firmwares in flash and switch without reflashing.

## Open questions

- **How good is V/Oct on the stock calibration?** The factory calibration
  measures each jack's zero code and the board's VDDA, but the input gain is a
  design constant (`CvInput::SetCalibration`), so octave scale is only as good as
  the resistors. *Settled for now, 2026-10-02:* pitch follows J3 on the bench.
  The scale was not measured against a tuner, and David's view is that strict
  1 V/oct doesn't matter for a chaotic voice. If it ever does, the fix is a
  two-point calibration like Joy's `common/voct_cal.h`.

*Resolved:* the build. The SDK repo itself builds with CMake, but its
recommended project,
[`alchemy-template`](https://github.com/hermetic-modular/alchemy-template), is a
standard Daisy Makefile, so `daisy_chaos` is one too. It builds against the SDK's
pinned libDaisy (`deps/alchemy-sdk/vendor/libDaisy`, `08f2965`), not this repo's
(`f044cdc`).
