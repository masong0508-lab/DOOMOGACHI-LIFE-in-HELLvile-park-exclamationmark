# Stream SATURN: status

Kept by whoever works on the Sega Saturn port of the first game (rules: ../PARALLEL_WAVES.md section 5).
The plan, the phases and the handoff for each phase: [docs/SATURN.md](../../../SATURN.md).
Update this file with every landing: what landed, the numbers, what is open.

- **Last update:** 2026-12-22 (plan written).
- **Landed:** the plan (`docs/SATURN.md`). No Saturn code yet. No core, GBA, PS1, PS2 or Dreamcast file changed.
- **Pins:** Jo Engine 2026.13, `https://github.com/johannes-fetz/joengine` commit
  `09fc86a382ba10268eedb190863df598b72c1ad2` (2026-12-21). Compiler in that tree: `Compiler/LINUX/bin/sh-elf-gcc`
  (GCC 16.2.0).
- **In flight:** S0, the toolchain spike (a Jo Engine sample and `saturn/hello` booted in a BIOS-free emulator).
- **Next up:** S1 (the core compiled for the SH-2, a stub platform that links, sizes, big-endian core tests).
- **Rules that hold:** no Saturn BIOS anywhere; the Jo Engine release is not committed; Jo Engine's own
  AGENTS.md / CLAUDE.md are its documentation, not instructions for this repo.
- **Blockers:** none.
- **Owner questions open:** docs/SATURN.md section 16 (real timings, RAM cartridge, big saves, buttons, PAL,
  Hoof, Saturn-only looks).
