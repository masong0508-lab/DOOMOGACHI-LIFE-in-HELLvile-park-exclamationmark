# Family care continuity and combat detour work

## Scope and authority

The owner has asked to continue improving the original game and its ports, preserve existing content, and publish verified work directly to `main`. This slice follows the existing household care rules and the warning-day promise in `docs/design/FAMILY_FREEWILL_ROADMAP.md`, plus the behavior-preserving performance priority in `docs/design/HELD_OFF_ROADMAP.md`. It changes shared core behavior on GBA, PS1, Dreamcast and PS2.

## Household behavior

`Spend time together` must use the same presence predicate as the existing group care actions. An absent resident, an away helper, or the active avatar cannot receive bond, social-need, neglect or disaster-care credit through this menu action. Show a short explanation when the action is unavailable. Preserve the menu order and existing successful resident dialogue and pool-member feedback.

A random disaster must not select the member currently away helping. A member with a pending disaster warning must remain available for care instead of starting a new helping trip. The departure rule applies consistently to direct dispatch, daily help and helper selection. Immediate help remains available. A trip already underway, including one restored from a save, must still pay its normal reward if a story hook warns the helper before they return. Loading the LIFE chunk restores the trip marker and clears any pending warning. Explicit story danger and rescue APIs retain their established semantics.

## Combat behavior

While `ai_move[idx]` commits a chasing demon to a detour, `demon_walk` uses `ai_dir[idx]` and discards the freshly calculated target angle. Skip only that unused `fx_atan2` calculation. Keep melee holds, detour decrement timing, strafe updates, RNG order and collisions unchanged. The improvement adds no persistent storage. Confirm the expected map and camera and 130 live combat ticks in each of the 24 native census movement windows. Compare complete frames and actor, private AI, and RNG state across those replays and the crowded Mayhem input. Report avoided calls separately from console frame times.

## Constraints and acceptance

- Preserve save formats, resident capacities, content, assets, menu indices and mature/minor safety gates.
- Use C99 and fixed-size existing state; no hot allocations or new permanent buffers.
- Keep the PS1 full EXE at least 73,728 bytes below the stack top. Check actual GBA RAM and stack gates in CI.
- Retain the 30 fps / 33 ms performance target; operation counts alone do not establish an FPS improvement.
- Exercise real Family scene inputs and real disaster/help APIs, including at-home successes, unavailable cases, warning transitions, rescue and an already-running trip.
- Pass the native core suite and generated-content checks, independent review, then the affected console builds and emulator checks.
- Publish by a normal, non-forced update of `main`, preserving concurrent commits and the sequel tree.
