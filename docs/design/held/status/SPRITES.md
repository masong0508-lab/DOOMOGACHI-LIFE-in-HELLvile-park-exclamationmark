# SPRITES: the sprite audit on every port (both games)

* **Last update:** 2026-12-18 (Claude, `session_01RLcGbHBa2kju7ynbaJLHT6`).
* **Owner's ask (2026-12-18):** start from the current build, improve it and the sequel, go through every
  port, and debug any sprite problems.
* **Scope:** the original game and the sequel ("Hoof", `sequel/slice`) on GBA, PS1, Dreamcast and PS2.
  A sprite problem is anything drawn wrong: wrong depth order, a sprite cut off where it should show, rows
  or columns shifted or missing, a wrong frame or facing, a palette slip, a pop between frames, a billboard
  that jumps in size, text that overlaps text.

## Files this stream may change

Each port's own renderer and sprite code, after measuring the bug on that port:

| Port | Paths |
|---|---|
| GBA | `gba/src/**` (sprite rows, billboards, OBJ), `gba/harness/scripts/**` |
| PS1 | `ps1/src/**`, `sequel/ports/ps1/**`, `ps1/harness/**` |
| Dreamcast | `dc/src/**`, `dc/harness/**` |
| PS2 | `ps2/src/**`, `ps2/tests/**` |
| Shared | `core/src/` sprite and billboard code only when the bug is in the core; `sequel/slice/**` for Hoof |

Codex: if you are working in one of these files, a line under "Notes" below helps. Every fix keeps the
port's frame time, memory budget and pixel-parity tests, or says exactly which frames changed and why.

## Notes

* PS1 (2026-12-19): 3D billboards (`r3d.c`) and house sprites (`room.c`) used inclusive
  POLY_FT4 UVs and lost their right outline column and bottom row. Fixed with exclusive UVs
  (the image cache already pads a transparent column and row). Body continuity and `home.txt` pass.
* PS1 Hoof: no drawing glitch found. Its 240x160 frame sits 1:1 in a 320x240 screen. Proposal:
  a 640x480 interlaced mode with one GPU POLY_FT4 at exact 2x (480x320, 80 px border). That is
  aspect-correct with no field flicker and costs no CPU, but it needs a single interlaced buffer
  drawn just after vblank, plus new harness reference frames.
* 2026-12-19 (Claude, PS2 GS field): `sequel/slice/park_view.c` gained read-only accessors at the end of
  the file (`park_scene.h`: pond sections and avenue lamps). No drawing code changed. On PS2 builds made
  with `PS2_FIELD=gs` (the default) park_view.c is linked with its entry points renamed `*_soft`; the GS
  renderer in `ps2/src/hoof3d/` draws the field and reads the same scene. `PS2_FIELD=soft` keeps the
  indexed field for one release.
