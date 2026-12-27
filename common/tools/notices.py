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
2026-10-12: every one links ST's HAL, CMSIS and ST's USB device library; Sorrow links
DaisySP; Mirth links FatFs for its captures, and Secret and Wish link it through the
Alchemy SDK's SD-card mount in its board init; none links CMSIS-DSP. Re-check when a
build adds a library.

The Mutable copyright years are those of every Mutable file a build compiles or
includes, read off its .d files (2026-10-12), not one file's header.

    python3 common/tools/notices.py             # every released app
    python3 common/tools/notices.py secret      # one
"""

import pathlib
import sys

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


# Joy and Joy Lite: the 19 Braids and stmlib files in each build are 2012-2014.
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


# newlib, the C library in open-legio's GCC 13.3.1 (Arm GNU Toolchain 13.3.Rel1, newlib 4.4.0).
# What Secret on Legio links was read off its map, 2026-12-27: expf, exp2f, powf, sinf, cosf and
# their tables (Arm), tanhf, expm1f and fabsf (Sun's fdlibm), memset and errno (Red Hat). The
# texts are newlib-4.4.0's own, from newlib/libm/common/sf_pow.c, newlib/libm/math/sf_tanh.c
# and COPYING.NEWLIB part (1); the toolchain ships no sources to read them from.
NEWLIB_ARM = """Copyright (c) 2017-2018 Arm Ltd.  All rights reserved.

SPDX-License-Identifier: BSD-3-Clause

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:
1. Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.
3. The name of the company may not be used to endorse or promote
   products derived from this software without specific prior written
   permission.

THIS SOFTWARE IS PROVIDED BY ARM LTD ``AS IS'' AND ANY EXPRESS OR IMPLIED
WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL ARM LTD BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED
TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
"""
NEWLIB_SUN = """Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.

Developed at SunPro, a Sun Microsystems, Inc. business.
Permission to use, copy, modify, and distribute this
software is freely granted, provided that this notice
is preserved.
"""
NEWLIB_REDHAT = """Copyright (c) 1994-2009  Red Hat, Inc. All rights reserved.

This copyrighted material is made available to anyone wishing to use,
modify, copy, or redistribute it subject to the terms and conditions
of the BSD License.   This program is distributed in the hope that
it will be useful, but WITHOUT ANY WARRANTY expressed or implied,
including the implied warranties of MERCHANTABILITY or FITNESS FOR
A PARTICULAR PURPOSE.  A copy of this license is available at
http://www.opensource.org/licenses. Any Red Hat trademarks that are
incorporated in the source code or documentation are not subject to
the BSD License and may only be used or replicated with the express
permission of Red Hat, Inc.
"""
LIBGCC_NOTE = ("libgcc (GCC's runtime support: 64-bit division and double arithmetic), the Free\n"
               "Software Foundation, GPL-3.0 with the GCC Runtime Library Exception, which asks\n"
               "for no notices with a binary compiled by GCC. Listed for completeness.")

BEADS = ("Mutable Instruments Beads and stmlib", "Emilie Gillet; Fred's Lab", "MIT", beads_notice)

APPS = {
    "secret": {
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
            ("newlib maths: expf, exp2f, powf, sinf, cosf and their tables", "Arm Ltd",
             "BSD-3-Clause", lambda: NEWLIB_ARM),
            ("newlib maths: tanhf, expm1f, fabsf (fdlibm)", "Sun Microsystems",
             "fdlibm notice", lambda: NEWLIB_SUN),
            ("newlib C library: memset, errno", "Red Hat", "newlib licence (BSD)",
             lambda: NEWLIB_REDHAT),
        ],
        "usb_note": False,          # open-legio's USB is its own code, no ST library
        "extra_notes": [LIBGCC_NOTE],
        "not_affiliated": "Noise Engineering, Electrosmith or Arm",
    },
    "wish": {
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
        "dir": "daisy_neural", "title": "Mirth", "bin": "mirth-vX.Y.Z.bin",
        "src": "daisy_neural/, common/ and deps/",
        "components": mirth_components("Mirth"),
        "out": "NOTICES-mirth.txt",
        "not_affiliated": ("Neural Amp Modeler, TONE3000, the makers of the amplifiers and pedals\n"
                           "captured, Electrosmith, STMicroelectronics or Arm"),
    },
    "mirth_lite": {
        "dir": "daisy_neural", "title": "Mirth Lite", "bin": "mirth_lite-vX.Y.Z.bin",
        "src": "daisy_neural/ and deps/",
        "components": mirth_components("Mirth Lite"),
        "out": "NOTICES-mirth_lite.txt",
        "not_affiliated": ("Neural Amp Modeler, TONE3000, the makers of the amplifiers and pedals\n"
                           "captured, Electrosmith, STMicroelectronics or Arm"),
    },
}

RULE = "=" * 80


def notices(key):
    app = APPS[key]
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
    keys = sys.argv[1:] or list(APPS)
    for k in keys:
        if k not in APPS:
            raise SystemExit(f"unknown app {k!r}; one of {', '.join(APPS)}")
        notices(k)


if __name__ == "__main__":
    main()
