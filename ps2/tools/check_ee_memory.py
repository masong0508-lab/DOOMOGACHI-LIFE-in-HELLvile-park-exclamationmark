#!/usr/bin/env python3
"""Audit EE PT_LOAD memory, not compressed ISO size or runtime heap availability."""
import argparse
import sys
from check_disc_elf import loaded_elf

EE_RAM = 32 * 1024 * 1024

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf")
    parser.add_argument("--min-headroom-mib", type=int, default=8)
    args = parser.parse_args()
    if not 0 <= args.min_headroom_mib <= 32:
        parser.error("headroom must be between 0 and 32 MiB")
    entry, segments, disk = loaded_elf(args.elf)
    spans = []
    for vaddr, paddr, filesz, memsz, flags, align, digest in segments:
        if vaddr >= EE_RAM or memsz > EE_RAM - vaddr or paddr != vaddr:
            raise ValueError("unexpected EE LOAD address or out-of-RAM segment")
        spans.append((vaddr, vaddr + memsz))
    spans.sort()
    for a, b in zip(spans, spans[1:]):
        if a[1] > b[0]:
            raise ValueError("overlapping EE LOAD ranges")
    if not any(start <= entry < end for start, end in spans):
        raise ValueError("entry is outside loadable EE segments")
    image_end = max(end for start, end in spans)
    mem = sum(end - start for start, end in spans)
    files = sum(s[2] for s in segments)
    remaining = EE_RAM - image_end
    print(f"PS2_EE_MEMORY file={disk} loaded={mem} file_backed={files} "
          f"zero_fill={mem-files} image_end=0x{image_end:08x} "
          f"above_image={remaining} ({remaining/1048576:.2f} MiB)")
    print("Static range above linked image only: not measured free heap, stack, GS or IOP RAM.")
    if remaining < args.min_headroom_mib * 1048576:
        raise ValueError("EE image leaves less than the configured static headroom floor")

if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as exc:
        print(f"FAIL PS2 memory audit: {exc}",file=sys.stderr)
        sys.exit(1)
