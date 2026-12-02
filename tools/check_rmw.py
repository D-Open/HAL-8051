#!/usr/bin/env python3
"""
check_rmw.py - verify that shared GPIO registers are only modified with a
single read-modify-write instruction in SDCC generated assembly.

Rule (N76E003 datasheet 7.5, same for MS51):
  A port register (P0, P1, P3) holds pins that may be owned by different
  code (main loop, ISRs, other modules). It must be changed with ORL / ANL /
  XRL direct (one instruction, reads the LATCH) and never with
  "MOV _Px,..." (a read-compute-write in C reads the PIN with "MOV A,Px",
  so external levels leak into the latch, and an ISR between the read and
  the write is lost). The same applies to the mode, input-type, slew-rate
  and pin-interrupt registers, which hold 8 independent pins each.

Exception: none so far. Whole-register writes would have to be listed here
with a justification.

Usage: check_rmw.py <build-dir>     (scans every *.asm below it)
Exit status 0 = no violation.
"""
import pathlib
import re
import sys

SHARED = ["P0", "P1", "P3",
          "P0M1", "P0M2", "P1M1", "P1M2", "P3M1", "P3M2",
          "P0S", "P1S", "P3S", "P0SR", "P1SR", "P3SR", "P2S",
          "PICON", "PINEN", "PIPEN", "PIF"]
WRITE = re.compile(r"^\s+(mov|movx|setb|clr|cpl|inc|dec|djnz|xch|pop)\s+_(%s)\b"
                   % "|".join(SHARED), re.I)
ALLOWED = re.compile(r"^\s+(orl|anl|xrl)\s+_(%s)\s*," % "|".join(SHARED), re.I)


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    files = sorted(pathlib.Path(argv[1]).rglob("*.asm"))
    errors = 0
    rmw = 0
    for f in files:
        for no, raw in enumerate(f.read_text(errors="replace").splitlines(), 1):
            line = raw.split(";", 1)[0]
            if ALLOWED.match(line):
                rmw += 1
            elif WRITE.match(line):
                errors += 1
                print(f"{f}:{no}: non-RMW write to shared register: {line.strip()}")
    print(f"check_rmw: {rmw} RMW writes in {len(files)} files, {errors} errors")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
