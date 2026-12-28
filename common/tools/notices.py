#!/usr/bin/env python3
"""
notices.py — the licence notices that go with a released binary.

A release .bin is our code compiled together with other people's, and several of their
licences ask for their notices to travel with a binary, not only with the source: MIT
(Alchemy SDK, libDaisy, DaisySP, Braids, stmlib), BSD-3-Clause (ST's HAL driver),
Apache-2.0 (CMSIS) and, for Sorrow, the GPL itself. This writes <app>/NOTICES.txt for
each released firmware from the licence files and headers in the sources its build uses,
so nothing is retyped. Each release attaches it as <tag>-NOTICES.txt.

What each binary contains was read off its ELF (arm-none-eabi-nm) on 2026-10-02 and
2026-10-12: every Daisy one links ST's HAL, CMSIS and ST's USB device library; Sorrow links
DaisySP; Mirth links FatFs for its captures, and Secret and Wish link it through the
Alchemy SDK's SD-card mount in its board init; none links CMSIS-DSP. Re-check when a
build adds a library.

The Mutable copyright years are those of every Mutable file a build compiles or
includes, read off its .d files (2026-10-12), not one file's header.

newlib, the C library that comes with the compiler, is in every binary too: which of its
files, read off the build's link map, and their notices from newlib's own sources
(newlib_notices.py, which says how to add a newlib version). Each app names its compiler's
newlib and its map. Build the release first, so the map is the release's; a map from another
build can be given with --map.

    python3 common/tools/notices.py                           # every released app
    python3 common/tools/notices.py secret                    # one
    python3 common/tools/notices.py --map secret=path/to.map secret
"""

import pathlib
import sys
import textwrap

import newlib_notices

ROOT = pathlib.Path(__file__).resolve().parents[2]
DAISY = ROOT / "deps" / "daisy"
ALCHEMY = ROOT / "deps" / "alchemy-sdk"
MUTABLE = ROOT / "deps" / "mutable" / "eurorack"
OPEN_LEGIO = ROOT / "deps" / "open-legio"


def own_mit():
    """The repo's MIT licence, without its note about third-party code."""
    text = (ROOT / "LICENSE").read_text()
    return text.split("\n---\n")[0].rstrip() + "\n"


def header(path, stop):
    """A source file's leading licence comment, up to the line containing `stop`."""
    out = []
    for line in path.read_text().splitlines():
        if not line.startswith("//"):
            break
        body = line[2:].removeprefix(" ")
        if stop in body:
            out.append(body)
            break
        out.append(body)
    return "\n".join(out).rstrip() + "\n"


def file(path):
    return lambda: path.read_text()


# The libraries every Daisy build carries, from whichever libDaisy the app builds against.
def libdaisy(base):
    return [
        ("libDaisy", "Electrosmith", "MIT", file(base / "LICENSE")),
        ("STM32H7xx HAL driver (in libDaisy)", "STMicroelectronics", "BSD-3-Clause",
         file(base / "Drivers" / "STM32H7xx_HAL_Driver" / "LICENSE.md")),
        ("CMSIS core and STM32H7xx device files (in libDaisy)", "Arm Limited, STMicroelectronics",
         "Apache-2.0", file(base / "Drivers" / "CMSIS_5" / "LICENSE.txt")),
    ]



def fatfs(libdaisy=DAISY / "libDaisy"):
    """ChaN's FatFs notice, from the header of ff.c (a '/ '-prefixed comment block)."""
    lines = (libdaisy / "Middlewares" / "Third_Party" / "FatFs" / "src" / "ff.c").read_text().splitlines()
    start = next(i for i, l in enumerate(lines) if "Copyright (C)" in l and "ChaN" in l)
    out = []
    for l in lines[start:]:
        if l.startswith("/---"):
            break
        out.append(l[2:] if l.startswith("/ ") else l.lstrip("/"))
    return "\n".join(out).rstrip() + "\n"


NADAVB = "https://forum.electro-smith.com/t/nam-a2-on-daisy-seed/9186"


def nam_runtime():
    return ("Based on code nadavb shared on the Daisy forum, " + NADAVB + ", offered there\n"
            "as: \"Free to use. You can just point this forum thread as reference in the\n"
            "header.\" The runtime's header does so.\n\n"
            + (ROOT / "daisy_neural" / "LICENSE-daisyseedprojects.txt").read_text())


def fallback_capture():
    """The credit block generate into daisy_neural/nam/fallback_capture.h, with the licence link."""
    lines = (ROOT / "daisy_neural" / "nam" / "fallback_capture.h").read_text().splitlines()
    credit = [l[2:].strip() for l in lines if l.startswith("//   ")]
    return ("One capture is compiled into the firmware as its fallback:\n\n  "
            + "\n  ".join(credit)
            + "\n\nCC BY 4.0: https://creativecommons.org/licenses/by/4.0/\n"
            "The twelve starter captures are a separate download; each is credited in the\n"
            "STARTER_CAPTURES.md that comes with them.\n")


def mirth_components(title):
    return [
        (title, "David Baghurst", "MIT", own_mit),
        ("NAM A2 runtime", "Keith Shepherd (bkshepherd/DaisySeedProjects), after nadavb", "MIT", nam_runtime),
        ("Built-in capture: Orange TH100", "tupalosa", "CC BY", fallback_capture),
        ("FatFs (in libDaisy)", "ChaN", "FatFs licence (BSD-style)", fatfs),
        *libdaisy(DAISY / "libDaisy"),
    ]

USB_NOTE = ("STM32 USB Device Library (in libDaisy), STMicroelectronics, SLA0044 (Ultimate\n"
            "Liberty). Its clause 2 asks for no notices with a binary that is a software\n"
            "update for an STMicroelectronics device, which this is. Listed for completeness.")

def mit_years(years, path):
    """A Mutable MIT notice: the given copyright years, then the permission text from
    @p path's header (the same text in every Mutable MIT file)."""
    text = header(path, "THE SOFTWARE.")
    return f"Copyright {years} Emilie Gillet.\n\n" + text[text.index("Permission is hereby granted"):]


# Joy, Joy Lite and Joy on Legio: the 19 Braids and stmlib files in each build are 2012-2014.
BRAIDS = ("Mutable Instruments Braids and stmlib", "Emilie Gillet", "MIT",
          lambda: mit_years("2012-2014", MUTABLE / "braids" / "macro_oscillator.cc"))

def beads_notice():
    """Beads' MIT notice, with the copyright years of every Mutable file in wish.bin.

    The 52 Beads and stmlib files the build compiles or includes (its .d files, read
    2026-10-12) are all Emilie Gillet's, MIT, dated 2012 to 2021. One header shadowed
    in daisy_beads/src/upstream/ copies a struct from Beads' drivers/codec.h, whose
    holder is Fred's Lab and Mutable Instruments, so that line is here too."""
    notice = mit_years("2012-2021", MUTABLE / "beads" / "dsp" / "processor.cc")
    first, rest = notice.split("\n", 1)
    return (first + "\nCopyright 2018 Fred's Lab and Mutable Instruments (beads/drivers/codec.h:\n"
            "the Codec::Frame declaration only).\n" + rest)


def gcc_note(libs):
    """GCC's own runtime archives in the link: no notices asked for, listed for completeness."""
    names = " and ".join(n for n, a in (("libgcc", "libgcc.a"), ("libstdc++", "libstdc++")) if any(l.startswith(a) for l in libs))
    return textwrap.fill(f"{names} (GCC's runtime support), the Free Software Foundation, GPL-3.0 "
                         "with the GCC Runtime Library Exception, which asks for no notices with a "
                         "binary compiled by GCC. Listed for completeness.", 76)


BEADS = ("Mutable Instruments Beads and stmlib", "Emilie Gillet; Fred's Lab", "MIT", beads_notice)

APPS = {
    "secret": {
        "newlib": "4.3.0", "map": "daisy_chaos/build/secret.map",
        "dir": "daisy_chaos", "title": "Secret", "bin": "secret.bin",
        "src": "daisy_chaos/, common/chaos_core/ and deps/",
        "components": [
            ("Secret and chaos_core", "David Baghurst", "MIT", own_mit),
            ("Alchemy SDK", "Hermetic Modular LLC", "MIT", file(ALCHEMY / "LICENSE")),
            ("FatFs (in libDaisy)", "ChaN", "FatFs licence (BSD-style)",
             lambda: fatfs(ALCHEMY / "vendor" / "libDaisy")),
            *libdaisy(ALCHEMY / "vendor" / "libDaisy"),
        ],
        "not_affiliated": "Hermetic Modular, Electrosmith, STMicroelectronics or Arm",
    },
    "secret_legio": {
        "dir": "legio_chaos", "title": "Secret on Legio", "bin": "secret_legio.bin",
        "src": "legio_chaos/, common/chaos_core/ and deps/open-legio/",
        "components": [
            ("Secret and chaos_core", "David Baghurst", "MIT", own_mit),
            ("open-legio (Legio board support)", "Noise Engineering", "MIT",
             file(OPEN_LEGIO / "LICENSE.md")),
        ],
        "usb_note": False,          # open-legio's USB is its own code, no ST library
        "newlib": "4.4.0", "map": "legio_chaos/build/ship/secret_legio.map",
        "not_affiliated": "Noise Engineering, Electrosmith or Arm",
    },
    "joy_legio": {
        # The same 19 Braids and stmlib files as Joy (2012-2014, MIT), read from the
        # compiler's own -M list on 2026-12-28: -isystem keeps them out of the .d files.
        "dir": "legio_braids", "title": "Joy on Legio", "bin": "joy_legio.bin",
        "src": "legio_braids/, common/joy_dsp.h, deps/mutable/eurorack/ and deps/open-legio/",
        "components": [
            ("Joy on Legio", "David Baghurst", "MIT", own_mit),
            BRAIDS,
            ("open-legio (Legio board support)", "Noise Engineering", "MIT",
             file(OPEN_LEGIO / "LICENSE.md")),
        ],
        "usb_note": False,          # open-legio's USB is its own code, no ST library
        "newlib": "4.4.0", "map": "legio_braids/build/ship/joy_legio.map",
        "not_affiliated": "Mutable Instruments, Noise Engineering, Electrosmith or Arm",
    },
    "wish": {
        "newlib": "4.3.0", "map": "daisy_beads/build/wish.map",
        "dir": "daisy_beads", "title": "Wish", "bin": "wish.bin",
        "src": "daisy_beads/ and deps/",
        "components": [
            ("Wish", "David Baghurst", "MIT", own_mit),
            BEADS,
            ("Alchemy SDK", "Hermetic Modular LLC", "MIT", file(ALCHEMY / "LICENSE")),
            ("FatFs (in libDaisy)", "ChaN", "FatFs licence (BSD-style)",
             lambda: fatfs(ALCHEMY / "vendor" / "libDaisy")),
            *libdaisy(ALCHEMY / "vendor" / "libDaisy"),
        ],
        "not_affiliated": ("Mutable Instruments, Hermetic Modular, Electrosmith,\n"
                           "STMicroelectronics or Arm"),
    },
    "wish_patch_init": {
        "newlib": "4.3.0", "map": "daisy_beads_patch_init/build/wish_patch_init.map",
        "dir": "daisy_beads_patch_init", "title": "Wish on Daisy patch.Init()",
        "bin": "wish_patch_init.bin",
        "src": "daisy_beads_patch_init/, daisy_beads/src/, common/ and deps/",
        "components": [
            ("Wish on Daisy patch.Init()", "David Baghurst", "MIT", own_mit),
            BEADS,
            *libdaisy(DAISY / "libDaisy"),
        ],
        # As Joy on libDaisy v9.0.0: seven USBH_ symbols in wish_patch_init.elf (2026-12-18).
        "usb_host": True,
        "not_affiliated": "Mutable Instruments, Electrosmith, STMicroelectronics or Arm",
    },
    "joy": {
        "newlib": "4.3.0", "map": "daisy_braids_oled/build/joy.map",
        "dir": "daisy_braids_oled", "title": "Joy", "bin": "joy.bin",
        "src": "daisy_braids_oled/, common/ and deps/",
        "components": [
            ("Joy", "David Baghurst", "MIT", own_mit),
            BRAIDS,
            *libdaisy(DAISY / "libDaisy"),
        ],
        # On libDaisy v9.0.0 the link keeps a little of ST's USB host library too
        # (arm-none-eabi-nm on joy.elf, 2026-12-18): same licence as the device library.
        "usb_host": True,
        "not_affiliated": "Mutable Instruments, Electrosmith, STMicroelectronics or Arm",
    },
    "joy_lite": {
        # Its release was built with Arm's GNU Toolchain 10.3-2021.10 (newlib 4.1.0).
        "newlib": "4.1.0", "map": "daisy_joy_lite/build/joy_lite.map",
        "dir": "daisy_joy_lite", "title": "Joy Lite", "bin": "joy_lite.bin",
        "src": "daisy_joy_lite/, common/ and deps/",
        "components": [
            ("Joy Lite", "David Baghurst", "MIT", own_mit),
            BRAIDS,
            *libdaisy(DAISY / "libDaisy"),
        ],
        "not_affiliated": "Mutable Instruments, Electrosmith, STMicroelectronics or Arm",
    },
    "sorrow": {
        # Its release was built with Arm's GNU Toolchain 10.3-2021.10 (newlib 4.1.0).
        "newlib": "4.1.0", "map": "daisy_grids/build/sorrow.map",
        "dir": "daisy_grids", "title": "Sorrow", "bin": "sorrow-vX.Y.Z.bin",
        "src": "daisy_grids/ and deps/",
        "gpl": True,
        "components": [
            ("Sorrow, including its port of Mutable Instruments Grids", "David Baghurst; "
             "Grids by Emilie Gillet", "GPL-3.0-or-later",
             lambda: "Sorrow: Copyright (c) 2026 David Baghurst, GPL-3.0-or-later.\n\n"
             "Its pattern generator is derived from Grids' pattern_generator.cc, and its\n"
             "Original drum-map bank from Grids' resources.cc (Copyright 2012 Emilie\n"
             "Gillet, under the same licence). The pattern generator's notice is:\n\n"
             + header(MUTABLE / "grids" / "pattern_generator.cc", "along with this program")
             + "\nThe GNU General Public License, version 3, is reproduced in full at the end of\n"
               "this file.\n"),
            ("DaisySP", "Electrosmith; its drum and physical-modelling voices with Emilie Gillet",
             "MIT",
             lambda: "The drum and physical-modelling voices Sorrow uses are ports of Emilie\n"
             "Gillet's Plaits and Rings; their copyright line is \"Copyright (c) 2020\n"
             "Electrosmith, Corp, Emilie Gillet\", under the MIT licence below.\n\n"
             + (DAISY / "DaisySP" / "LICENSE").read_text()),
            *libdaisy(DAISY / "libDaisy"),
        ],
        "not_affiliated": "Mutable Instruments, Electrosmith, STMicroelectronics or Arm",
    },
    "mirth": {
        "newlib": "4.3.0", "map": "daisy_neural/build/mirth.map",
        "dir": "daisy_neural", "title": "Mirth", "bin": "mirth-vX.Y.Z.bin",
        "src": "daisy_neural/, common/ and deps/",
        "components": mirth_components("Mirth"),
        "out": "NOTICES-mirth.txt",
        "not_affiliated": ("Neural Amp Modeler, TONE3000, the makers of the amplifiers and pedals\n"
                           "captured, Electrosmith, STMicroelectronics or Arm"),
    },
    "mirth_lite": {
        "newlib": "4.3.0", "map": "daisy_neural/build_lite/mirth_lite.map",
        "dir": "daisy_neural", "title": "Mirth Lite", "bin": "mirth_lite-vX.Y.Z.bin",
        "src": "daisy_neural/ and deps/",
        "components": mirth_components("Mirth Lite"),
        "out": "NOTICES-mirth_lite.txt",
        "not_affiliated": ("Neural Amp Modeler, TONE3000, the makers of the amplifiers and pedals\n"
                           "captured, Electrosmith, STMicroelectronics or Arm"),
    },
}

RULE = "=" * 80


def notices(key, maps={}):
    app = dict(APPS[key])
    app["components"] = list(app["components"])
    mp = pathlib.Path(maps.get(key) or ROOT / app["map"])
    nl = newlib_notices.section(app["newlib"], mp, app["bin"])
    if nl:
        holders, text = nl
        who = ", ".join(holders[:3]) + (" and others" if len(holders) > 3 else "")
        app["components"].append((f"newlib {app['newlib']} (the C library that comes with the compiler)",
                                  who, "BSD and similar permissive licences",
                                  lambda text=text: text))
    gcc = newlib_notices.gcc_runtime(mp)
    app["extra_notes"] = app.get("extra_notes", []) + ([gcc_note(gcc)] if gcc else [])
    out = [f"{app['title']} — licence notices for {app['bin']}", ""]
    out += [
        f"{app['bin']} is {app['title']}'s own code compiled together with the libraries",
        "below. Each keeps its own licence, and the notices that licence asks to go with a",
        "binary are reproduced here in full.",
        "",
        "Source: https://github.com/Eight4aWish/eurorack_daisy_patch_init, at the release",
        f"tag, in {app['src']}.",
    ]
    if app.get("gpl"):
        out += [
            "",
            f"{app['title']} is licensed GPL-3.0-or-later as a whole, because its pattern",
            "generator is derived from Mutable Instruments Grids. Its complete corresponding",
            "source is the repository above at the release tag; build it with `make` in",
            f"{app['dir']}/ after `git submodule update --init --recursive`.",
        ]
    out += [""]
    for name, holder, lic, _ in app["components"]:
        out.append(f"  - {name.splitlines()[0].strip()}")
        out.append(f"      {holder} · {lic}")
    notes = []
    if app.get("usb_note", True):
        usb_note = USB_NOTE
        if app.get("usb_host"):
            usb_note = usb_note.replace("STM32 USB Device Library (in libDaisy)",
                                        "STM32 USB Device and Host Libraries (in libDaisy)") \
                               .replace("Its clause 2", "Their clause 2")
        notes.append(usb_note)
    notes += app.get("extra_notes", [])
    out += ["  - " + n.replace("\n", "\n    ") for n in notes] + [""]
    out += [f"Not affiliated with, or endorsed by, {app['not_affiliated']}.", ""]
    for name, holder, lic, text in app["components"]:
        out += ["", RULE, f"{name} — {holder} — {lic}", "", text().rstrip(), ""]
    if app.get("gpl"):
        out += ["", RULE, "GNU General Public License, version 3", "",
                (ROOT / app["dir"] / "COPYING").read_text().rstrip(), ""]
    path = ROOT / app["dir"] / app.get("out", "NOTICES.txt")
    path.write_text("\n".join(out))
    print(f"wrote {path.relative_to(ROOT)} ({len(app['components'])} components)")


def main():
    args, maps = sys.argv[1:], {}
    while args and args[0] == "--map":
        app, _, path = args[1].partition("=")
        maps[app] = path
        args = args[2:]
    keys = args or list(APPS)
    for k in keys:
        if k not in APPS:
            raise SystemExit(f"unknown app {k!r}; one of {', '.join(APPS)}")
        notices(k, maps)


if __name__ == "__main__":
    main()
