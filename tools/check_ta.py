#!/usr/bin/env python3
"""
check_ta.py - verify Timed Access (TA) sequences in SDCC generated assembly.

Rule (N76E003 datasheet ch.19, same for MS51):
  1. "mov _TA,#0x55" must directly follow "mov _TA,#0xaa".
  2. The instruction directly after "mov _TA,#0x55" must be the single
     write to the protected SFR, and must take <= 4 clocks:
        mov  _SFR,Rn      (3 clocks)
        mov  _SFR,#imm    (3 clocks)
        mov  _SFR,a       (2 clocks)
        mov  _SFR,_direct (4 clocks)
        orl/anl _SFR,#imm (4 clocks)
        orl/anl _SFR,a    (2 clocks)
     Anything else (a register load first, a call, a label, ...) closes the
     window before the write and the write is silently discarded.

Usage: check_ta.py <build-dir>     (scans every *.asm below it)
Exit status 0 = all sequences valid.
"""
import pathlib
import re
import sys

INSTR = re.compile(r"^\s+([a-z]+)\s+([^;]*?)\s*(;.*)?$", re.IGNORECASE)
LABEL = re.compile(r"^\s*[\w$]+:")

PROTECTED_WRITE = [
    re.compile(r"^mov\s+_\w+\s*,\s*(r[0-7]|#.+|a|_\w+)$", re.I),
    re.compile(r"^(orl|anl)\s+_\w+\s*,\s*(#.+|a)$", re.I),
]


def code_lines(path):
    """Yield (line_no, kind, text): kind = 'instr' | 'label'."""
    for no, raw in enumerate(path.read_text(errors="replace").splitlines(), 1):
        line = raw.split(";", 1)[0].rstrip()
        if not line.strip():
            continue
        if LABEL.match(line):
            yield no, "label", line.strip()
            continue
        if line.lstrip().startswith("."):
            continue                       # assembler directive
        yield no, "instr", " ".join(line.split()).replace(", ", ",")


def check_file(path):
    errors = []
    seq = list(code_lines(path))
    count = 0
    for i, (no, kind, text) in enumerate(seq):
        if kind != "instr" or not re.match(r"mov\s+_TA,#0x55$", text, re.I):
            continue
        count += 1
        prev = seq[i - 1] if i > 0 else None
        if prev is None or prev[1] != "instr" or not re.match(
                r"mov\s+_TA,#0xaa$", prev[2], re.I):
            errors.append(f"{path}:{no}: 0x55 not directly preceded by 0xAA")
        nxt = seq[i + 1] if i + 1 < len(seq) else None
        if nxt is None or nxt[1] != "instr" or not any(
                p.match(nxt[2]) for p in PROTECTED_WRITE):
            what = nxt[2] if nxt else "<eof>"
            errors.append(f"{path}:{no}: TA window not used by a single "
                          f"protected write (next: '{what}')")
    return count, errors


def main():
    root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "build")
    files = sorted(root.rglob("*.asm"))
    if not files:
        print(f"check_ta: no .asm files under {root}")
        return 1
    total, errors = 0, []
    for f in files:
        n, e = check_file(f)
        total += n
        errors += e
    for e in errors:
        print(e)
    print(f"check_ta: {total} TA sequences in {len(files)} files, "
          f"{len(errors)} error(s)")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
