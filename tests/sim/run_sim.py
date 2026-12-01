#!/usr/bin/env python3
"""
run_sim.py - build tests/sim/test_delay_loops.c, run it in uCsim (s51) and
verify the iteration count of port_core_delay_loops().

Model (classic 8051 machine cycles, as simulated by s51):
    cycles(N) = C0 + 2 * (N + outer(N)) + inc(N)          for N > 0
      outer(N) = hi + 1 if lo != 0 else hi       (outer DJNZ executions)
      inc(N)   = 1 if lo != 0 else 0             ("inc r6", 1 cycle)
C0 is calibrated from N = 1, every other case must match exactly.
"""
import pathlib
import re
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
OUT = HERE / "out"
DEVICE = "n76e003"

CFLAGS = ["-mmcs51", "--model-small", "--std-c11",
          f"-I{ROOT/'config'}", f"-I{ROOT/'include'}", f"-I{ROOT/'port'}",
          f"-I{ROOT/'port'/DEVICE}", f"-I{ROOT/'port'/'common'}",
          f"-I{ROOT/'device'/DEVICE}"]


def sh(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode != 0:
        print(r.stdout, r.stderr)
        sys.exit(f"command failed: {' '.join(map(str, cmd))}")
    return r.stdout + r.stderr


def build():
    OUT.mkdir(exist_ok=True)
    srcs = [HERE / "test_delay_loops.c",
            ROOT / "port" / "common" / "port_core.c",
            ROOT / f"port/{DEVICE}/port_core_dev.c"]
    rels = []
    for s in srcs:
        rel = OUT / (s.stem + ".rel")
        sh(["sdcc", *CFLAGS, "-c", str(s), "-o", str(rel)])
        rels.append(str(rel))
    ihx = OUT / "test_delay_loops.ihx"
    sh(["sdcc", "-mmcs51", "--model-small", "-o", str(ihx), *rels])
    return ihx


def end_address(ihx):
    mapf = ihx.with_suffix(".map")
    m = re.search(r"([0-9A-Fa-f]{8})\s+_sim_end\b", mapf.read_text())
    if not m:
        sys.exit("sim: _sim_end not found in map file")
    return int(m.group(1), 16)


def run(ihx):
    # commands are fed on stdin: "run" blocks until the breakpoint is hit
    script = (f"break 0x{end_address(ihx):04x}\nrun\n"
              "dump xram 0x100 0x13f\nquit\n")
    r = subprocess.run(["s51", "-t", "8051", "-q", str(ihx)], input=script,
                       capture_output=True, text=True, timeout=120)
    return r.stdout + r.stderr


def parse(dump):
    data = {}
    for m in re.finditer(r"^0x0*([0-9a-fA-F]+)\s+((?:[0-9a-fA-F]{2}\s+){1,16})",
                         dump, re.M):
        base = int(m.group(1), 16)
        for k, b in enumerate(m.group(2).split()):
            data[base + k] = int(b, 16)
    words = []
    addr = 0x100
    while addr + 1 in data:
        words.append(data[addr] | data[addr + 1] << 8)   # little endian
        addr += 2
    return words


def main():
    words = parse(run(build()))
    try:
        end = words.index(0x5A5A)
    except ValueError:
        print("raw:", words)
        sys.exit("sim: end marker not found (program did not complete)")
    pairs = [(words[i], words[i + 1]) for i in range(0, end, 2)]
    meas = dict(pairs)

    def model(n):
        lo, hi = n & 0xFF, n >> 8
        outer = hi + 1 if lo else hi
        return 2 * (n + outer) + (1 if lo else 0)

    c0 = meas[1] - model(1)
    errors = 0
    for n, cyc in pairs:
        if n == 0:
            ok = cyc < meas[1]
            print(f"  N={n:6d}  cycles={cyc:6d}  (early exit) {'ok' if ok else 'FAIL'}")
        else:
            iters = (cyc - c0 - (1 if n & 0xFF else 0)) // 2 - \
                    ((n >> 8) + 1 if n & 0xFF else n >> 8)
            ok = iters == n
            print(f"  N={n:6d}  cycles={cyc:6d}  iterations={iters:6d} "
                  f"{'ok' if ok else 'FAIL'}")
        errors += 0 if ok else 1
    print(f"sim delay_loops: {len(pairs)} cases, {errors} failed (C0={c0})")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
