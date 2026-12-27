#!/usr/bin/env python3
"""
newlib_notices.py — the newlib part of a release's licence notices.

Every firmware here links some of newlib, the C library that comes with the compiler: malloc, printf,
memcpy, the maths functions, the system-call stubs. Its files carry their own notices, most of them
BSD-style ones that ask to travel with a binary. Which files a binary contains is read off its build's
link map; their notices come from newlib's own sources. The toolchains ship no sources, so the notices
are extracted once per newlib version, from the release tarball on sourceware.org, into
common/tools/newlib/newlib-<version>.json, which notices.py reads.

    # (re)fill the data for these builds' maps, from an unpacked newlib release
    python3 common/tools/newlib_notices.py extract 4.3.0 /path/to/newlib-4.3.0.20230120 build/a.map ...
    # print the section for one map
    python3 common/tools/newlib_notices.py show 4.3.0 daisy_chaos/build/secret.map

The newlib version is the compiler's: xPack GCC 12.3.1-1.2 carries 4.3.0, Arm's GNU Toolchain
10.3-2021.10 carries 4.1.0, and Arm GNU Toolchain 13.3.Rel1 (open-legio) carries 4.4.0. A map that
links a file the data doesn't have stops notices.py, saying to run `extract` for it.
"""

import collections
import json
import os
import pathlib
import re
import sys
import textwrap

HERE = pathlib.Path(__file__).resolve().parent
DATA = HERE / "newlib"

# The archives that are newlib's, and where their sources live in its tree. libgcc and libstdc++ are
# GCC's, under the GCC Runtime Library Exception, and are noted separately by notices.py.
LIBS = {"libc_nano.a": "newlib/libc", "libc.a": "newlib/libc", "libg_nano.a": "newlib/libc",
        "libg.a": "newlib/libc", "libm.a": "newlib/libm", "libnosys.a": "libgloss/libnosys"}
GCC_LIBS = ("libgcc.a", "libstdc++_nano.a", "libstdc++.a", "libsupc++_nano.a", "libsupc++.a")

COMPILERS = {"4.1.0": "GNU Arm Embedded Toolchain 10.3-2021.10",
             "4.3.0": "xPack GNU Arm Embedded GCC 12.3.1-1.2",
             "4.4.0": "Arm GNU Toolchain 13.3.Rel1"}

_MEMBER = re.compile(r"^\s*(?:\.\S+)?\s*\n?\s*0x[0-9a-f]+\s+0x([0-9a-f]+)\s+\S*?(lib[a-z_+]*\.a)\(([^)]+)\)", re.M)


def linked(map_path):
    """{(archive, member): bytes} for every archive member the link kept (non-empty input sections)."""
    text = pathlib.Path(map_path).read_text(errors="replace")
    body = text[text.find("Linker script and memory map"):]
    got = collections.Counter()
    for m in _MEMBER.finditer(body):
        if int(m.group(1), 16):
            got[(m.group(2), m.group(3))] += int(m.group(1), 16)
    return got


def key(lib, member):
    return f"{lib}({member})"


# ---------------------------------------------------------------------------------------------------
# extract: newlib source tree -> data
# ---------------------------------------------------------------------------------------------------

def _index(root):
    """Every C/assembler source in libc, libm and libnosys, by stem: only Arm's machine directories, no
    sys/ port, and not libm/mathfp, the alternative maths library newlib's configure leaves out."""
    index = collections.defaultdict(list)
    for base in ("newlib/libc", "newlib/libm", "libgloss/libnosys"):
        for d, _, files in os.walk(root / base):
            rel = pathlib.Path(d).relative_to(root).as_posix()
            parts = rel.split("/")
            if "machine" in parts and parts[parts.index("machine") + 1:][:1] != ["arm"]:
                continue
            if rel.startswith("newlib/libc/sys") or rel.startswith("newlib/libm/mathfp"):
                continue
            for f in files:
                stem, ext = os.path.splitext(f)
                if ext in (".c", ".S", ".s"):
                    index[stem].append(f"{rel}/{f}")
    return index


_RULE = re.compile(r"^\$\(lpfx\)([\w.+-]+)\.\$\(oext\):\s*([\w./-]+\.(?:c|S))\s*$", re.M)


def _rules(root):
    """Objects compiled from a file of another name, from the build's own rules: in 4.1.0's
    recursive Makefile.am files, `$(lpfx)nano-svfprintf.$(oext): nano-vfprintf.c` and the like."""
    out = collections.defaultdict(list)
    for base in ("newlib/libc", "newlib/libm"):
        for d, _, files in os.walk(root / base):
            rel = pathlib.Path(d).relative_to(root).as_posix()
            if "Makefile.am" in files:
                for stem, src in _RULE.findall((root / rel / "Makefile.am").read_text(errors="replace")):
                    if (root / rel / src).exists():
                        out[stem].append(f"{rel}/{src}")
    return out


MALLOC_FAMILY = {"mallocr", "freer", "callocr", "reallocr", "msizer", "malignr", "malloptr", "pvallocr",
                 "vallocr", "cfreer", "mallinfor", "mallstatsr"}

_INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)


def _with_includes(root, path, nano, depth=0):
    """The file, and the source files it #includes from its own tree (Arm's wrappers pick a variant
    that way, and mallocr.c is _mallocr.c, which in a nano build is nano-mallocr.c)."""
    if path.endswith("libc/stdlib/_mallocr.c") and nano:
        path = path.replace("_mallocr.c", "nano-mallocr.c")
    out = [path]
    if depth > 3:
        return out
    text = (root / path).read_text(errors="replace")
    for inc in _INCLUDE.findall(text):
        p = os.path.normpath(os.path.join(os.path.dirname(path), inc))
        if os.path.splitext(p)[1] in (".c", ".S", ".s") and (root / p).exists():
            for q in _with_includes(root, p, nano, depth + 1):
                if q not in out:
                    out.append(q)
    return out


_WORDS = re.compile(r"copyright|permission|licen[cs]e|redistribut|spdx|public domain", re.I)
_BLOCK = re.compile(r"/\*(.*?)\*/|((?:^[ \t]*(?://|@|;).*\n)+)", re.S | re.M)


def _notice(text):
    """The licence comments at the head of a source file, comment markers removed; None if none."""
    blocks = []
    for m in _BLOCK.finditer(text[:16000]):
        raw = m.group(1) if m.group(1) is not None else m.group(2)
        if not _WORDS.search(raw):
            if blocks:
                break
            continue
        lines = []
        for line in raw.splitlines():
            line = re.sub(r"^\s*(\*+|//+|@|;)?\s?", "", line.rstrip())
            line = re.sub(r"\s*\*+\s*$", "", line)
            if re.fullmatch(r"\s*[=*-]{4,}\s*", line):       # rules drawn with = or -
                line = ""
            lines.append(line.rstrip())
        while lines and not lines[0].strip():
            lines.pop(0)
        while lines and not lines[-1].strip():
            lines.pop()
        blocks.append("\n".join(lines))
    return "\n\n".join(blocks) if blocks else None


def _default(root, name):
    """Section (1) of COPYING.NEWLIB or COPYING.LIBGLOSS: the notice for a file with none of its own."""
    text = (root / name).read_text()
    start = text.index("(1) Red Hat Incorporated")
    end = text.index("(2) ", start)
    return text[start:end].split("\n", 1)[1].strip() + "\n"


def extract(version, root, maps):
    root = pathlib.Path(root)
    path = DATA / f"newlib-{version}.json"
    data = json.loads(path.read_text()) if path.exists() else {
        "version": version, "compiler": COMPILERS.get(version, ""),
        "defaults": {}, "members": {}, "files": {}}
    data["defaults"] = {"newlib": _default(root, "COPYING.NEWLIB"),
                        "libgloss": _default(root, "COPYING.LIBGLOSS")}
    index = _index(root)
    rules = _rules(root)
    for mp in maps:
        for (lib, member) in linked(mp):
            if lib not in LIBS:
                continue
            stem = re.sub(r"^(libc_a-|libm_a-|lib_a-)", "", member)[:-2]
            cands = [p for p in index.get(stem, []) if p.startswith(LIBS[lib])]
            arm = [p for p in cands if "/machine/arm/" in p]
            srcs = arm or cands or rules.get(stem, [])
            # A nano C library's malloc family is all nano-mallocr.c, compiled once per routine
            # (4.1.0 names the objects nano-<x>; 4.3.0 reaches it through <x>.c and _mallocr.c).
            if "nano" in lib and re.sub(r"^nano-", "", stem) in MALLOC_FAMILY:
                srcs = ["newlib/libc/stdlib/nano-mallocr.c"]
            if not srcs:
                raise SystemExit(f"{mp}: no source for {lib}({member}) in {root}")
            files = []
            for s in srcs:
                for f in _with_includes(root, s, nano="nano" in lib):
                    if f not in files:
                        files.append(f)
            data["members"][key(lib, member)] = files
            for f in files:
                data["files"][f] = _notice((root / f).read_text(errors="replace"))
    DATA.mkdir(exist_ok=True)
    data["members"] = dict(sorted(data["members"].items()))
    data["files"] = dict(sorted(data["files"].items()))
    path.write_text(json.dumps(data, indent=1, ensure_ascii=False) + "\n")
    print(f"wrote {path.relative_to(HERE.parents[1])}: {len(data['members'])} members, {len(data['files'])} files")


# ---------------------------------------------------------------------------------------------------
# section: data + map -> the notices for one binary
# ---------------------------------------------------------------------------------------------------

_STATEMENT = re.compile(r"\s*((portions )?copyright\b|\(c\)|the author of this software)", re.I)
_TERMS = re.compile(r"\s*(permission|redistribution|this |the |developed|spdx)", re.I)


def _split(notice):
    """(copyright statements, the terms): the statements at the head of a notice, each with its
    continuation lines, and everything after them. Description lines above the first statement are
    dropped (Arm's maths files open with one, such as "Single-precision sin function.")."""
    lines = notice.splitlines()
    i = next((n for n, l in enumerate(lines) if _STATEMENT.match(l)), 0)
    head = []
    while i < len(lines):
        if not lines[i].strip():
            i += 1
            continue
        if not _STATEMENT.match(lines[i]):
            break
        stmt = [lines[i].strip()]
        i += 1
        while i < len(lines) and lines[i].strip() and not _STATEMENT.match(lines[i]) and (
                re.search(r"all rights reserved", lines[i], re.I)
                or (lines[i][:1] in (" ", "\t") and not _TERMS.match(lines[i]))):
            stmt.append(lines[i].strip())
            i += 1
        head.append("\n".join(stmt))
    rest = re.sub(r"\n{3,}", "\n\n", "\n".join(lines[i:])).strip()
    return head, rest


_HOLDERS = [("Red Hat", "Red Hat"), ("University of California", "the University of California"),
            ("Arm Ltd", "Arm"), ("ARM Ltd", "Arm"), ("Sun Microsystems", "Sun Microsystems"),
            ("Linaro", "Linaro"), ("David M. Gay", "David M. Gay"), ("FreeBSD", "the FreeBSD Project"),
            ("CodeSourcery", "CodeSourcery"), ("embedded brains", "embedded brains"),
            ("Doug Lea", "Doug Lea")]


def section(version, map_path, binary):
    """(holders, text) of newlib's notices for one binary, or None if it links none of newlib."""
    data = json.loads((DATA / f"newlib-{version}.json").read_text())
    members = [m for m in linked(map_path) if m[0] in LIBS]
    if not members:
        return None
    missing = [key(*m) for m in members if key(*m) not in data["members"]]
    if missing:
        raise SystemExit(f"{map_path} links newlib files the {version} data doesn't have: "
                         f"{', '.join(missing[:6])}. Run: python3 common/tools/newlib_notices.py "
                         f"extract {version} <newlib-{version} sources> {map_path}")
    groups = collections.OrderedDict()           # body -> [copyright lines, files]
    default_files = {"newlib": [], "libgloss": []}
    for m in sorted(members):
        for f in data["members"][key(*m)]:
            notice = data["files"].get(f)
            if not notice:
                default_files["libgloss" if f.startswith("libgloss") else "newlib"].append(f)
                continue
            head, body = _split(notice)
            g = groups.setdefault(body, [[], []])
            g[0] += [h for h in head if h not in g[0]]
            if f not in g[1]:
                g[1].append(f)
    def short(f):
        return re.sub(r"^(newlib/|libgloss/)", "", f)
    parts = []
    defaults = [(files, data["defaults"][name].rstrip()) for name, files in default_files.items() if files]
    if len(defaults) == 2 and " ".join(defaults[0][1].split()) == " ".join(defaults[1][1].split()):
        defaults = [(defaults[0][0] + defaults[1][0], defaults[0][1])]   # the same Red Hat notice twice
    for files, text in defaults:
        parts.append((sorted(set(files)), text))
    for body, (head, files) in groups.items():
        parts.append((files, ("\n".join(head) + "\n\n" + body).strip()))
    text_all = "\n".join(t for _, t in parts)
    holders = [h for needle, h in _HOLDERS if needle in text_all]
    holders = list(dict.fromkeys(holders))
    intro = textwrap.fill(
        f"newlib {version}, the C library that comes with the compiler ({data['compiler']}), supplies "
        f"the routines in {binary} that come from the files listed below. Each of newlib's files carries "
        "its own notice, reproduced here with the files it covers. A file with no notice of its own is "
        "under the notice that heads newlib's COPYING.NEWLIB, or for the system-call stubs "
        "COPYING.LIBGLOSS: Red Hat's, first below. Where one of Arm's files picks a variant by "
        "processor, every variant it can include is listed.", 80)
    out = [intro]
    for files, text in parts:
        listing = textwrap.fill("Files: " + ", ".join(short(f) for f in sorted(set(files))), 80,
                                subsequent_indent="  ", break_on_hyphens=False)
        out += ["", "-" * 80, listing, "", text]
    return holders, "\n".join(l.rstrip() for l in "\n".join(out).split("\n")) + "\n"


def gcc_runtime(map_path):
    """Which of GCC's own runtime archives the link kept, for notices.py's note."""
    return sorted({lib for (lib, _) in linked(map_path) if lib in GCC_LIBS})


def main():
    if len(sys.argv) >= 4 and sys.argv[1] == "extract":
        extract(sys.argv[2], sys.argv[3], sys.argv[4:])
    elif len(sys.argv) == 4 and sys.argv[1] == "show":
        s = section(sys.argv[2], sys.argv[3], pathlib.Path(sys.argv[3]).stem + ".bin")
        print(s[1] if s else "links nothing from newlib")
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main()
