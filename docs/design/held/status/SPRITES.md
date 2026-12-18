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

* (none yet)
