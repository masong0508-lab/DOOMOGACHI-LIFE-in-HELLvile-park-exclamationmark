# Stream SATURN: status

Kept by whoever works on the Sega Saturn port of the first game (rules: ../PARALLEL_WAVES.md section 5).
The plan, the phases and the handoff for each phase: [docs/SATURN.md](../../../SATURN.md).
Update this file with every landing: what landed, the numbers, what is open.

- **Last update:** 2026-12-22 (S0 done).
- **Landed:** the plan (`docs/SATURN.md`). No Saturn code yet. No core, GBA, PS1, PS2 or Dreamcast file changed.
- **Pins:** Jo Engine 2026.13, `https://github.com/johannes-fetz/joengine` commit
  `09fc86a382ba10268eedb190863df598b72c1ad2` (2026-12-21). Compiler in that tree: `Compiler/LINUX/bin/sh-elf-gcc`
  (GCC 16.2.0).
- **S0 landed:** `saturn/tools/` (pin, `setup_jo.sh`, `run_yabause.sh`), `saturn/hello` (game palette + font on a VDP2
  8bpp frame buffer, 320x240). Jo's `demo - minimal` and `saturn/hello` boot in Yabause 0.9.15 (`yabause-qt`, `-nb`:
  emulated BIOS, no Sega BIOS file). All 255 palette swatches in the emulator's picture equal the core's colours.
  Picture: docs/img/saturn/s0_hello.png. Linux needs `mkisofs` (apt `genisoimage`) for the disc image.
- **In flight:** S1 (the core compiled for the SH-2, a stub platform that links, sizes, big-endian core tests).
- **Next up:** S2 (the title screen on a Saturn disc).
- **Rules that hold:** no Saturn BIOS anywhere; the Jo Engine release is not committed; Jo Engine's own
  AGENTS.md / CLAUDE.md are its documentation, not instructions for this repo.
- **Blockers:** none.
- **Owner questions open:** docs/SATURN.md section 16 (real timings, RAM cartridge, big saves, buttons, PAL,
  Hoof, Saturn-only looks).
