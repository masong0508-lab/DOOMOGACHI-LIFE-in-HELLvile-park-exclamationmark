#!/usr/bin/env python3
"""ram_ledger.py GAME.MAP [--top N] - the Saturn RAM ledger (docs/SATURN.md section 6).

Reads the linker map of saturn/game.elf and prints where the boot image and the high work RAM go: the sections,
the end of the engine work area against the stack at 0x060FBC00, and the biggest objects per section.
Exit status 1 when the program does not fit the high work RAM (the boot image must, see section 6).
Plain python3, no dependencies."""
import collections
import re
import sys

STACK = 0x060FBC00
START = 0x06004000


def parse(path):
    lines = open(path, encoding="utf-8", errors="replace").read().split("\n")
    secs, syms, objs = {}, {}, collections.defaultdict(collections.Counter)
    out_re = re.compile(r"^(\.text|\.rodata|\.data|\.bss|JO_WORK|JO_LOW_WORK_RAM)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)")
    in_re = re.compile(r"^ (\.(text|rodata|data|bss)\S*|COMMON)(?:\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+))?\s*$")
    cont_re = re.compile(r"^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)")
    sym_re = re.compile(r"^\s+0x([0-9a-f]+)\s+(__jo_work_end|__bend|__etext|__edata|__jo_work_start)\b")
    cur = None
    i = 0
    while i < len(lines):
        l = lines[i]
        m = out_re.match(l)
        if m:
            cur = m.group(1)
            secs[cur] = (int(m.group(2), 16), int(m.group(3), 16))
        m = sym_re.match(l)
        if m:
            syms[m.group(2)] = int(m.group(1), 16)
        m = in_re.match(l)
        if m and cur in (".text", ".rodata", ".data", ".bss"):
            if m.group(3):
                addr, size, obj = int(m.group(3), 16), int(m.group(4), 16), m.group(5)
            else:
                m2 = cont_re.match(lines[i + 1]) if i + 1 < len(lines) else None
                if not m2:
                    i += 1
                    continue
                addr, size, obj = int(m2.group(1), 16), int(m2.group(2), 16), m2.group(3)
                i += 1
            if addr:
                objs[cur][obj.split("/")[-1]] += size
        i += 1
    return secs, syms, objs


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    top = int(sys.argv[sys.argv.index("--top") + 1]) if "--top" in sys.argv else 10
    secs, syms, objs = parse(sys.argv[1])
    kb = lambda n: f"{n / 1024:8.1f} KB"
    print("saturn RAM ledger (high work RAM 0x06004000 .. stack 0x060FBC00 = %s)" % kb(STACK - START).strip())
    for name in (".text", ".rodata", ".data", ".bss", "JO_WORK", "JO_LOW_WORK_RAM"):
        if name in secs:
            print(f"  {name:16s} {kb(secs[name][1])}  at 0x{secs[name][0]:08x}")
    end = syms.get("__jo_work_end", 0)
    over = end - STACK
    if end:
        print(f"  end of program + engine work area 0x{end:08x}: " +
              (f"{kb(-over).strip()} left before the stack" if over <= 0 else f"OVER by {kb(over).strip()}"))
    for name in (".text", ".rodata", ".bss"):
        print(f"  biggest in {name}:")
        for obj, size in objs[name].most_common(top):
            print(f"    {kb(size)}  {obj}")
    return 1 if over > 0 else 0


if __name__ == "__main__":
    sys.exit(main())
