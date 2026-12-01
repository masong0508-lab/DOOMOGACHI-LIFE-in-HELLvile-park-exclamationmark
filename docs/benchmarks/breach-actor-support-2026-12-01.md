# Breach FPS recovery — actor support-floor pass

Baseline: `3dfb460269039203e8ff9d6ecc205a9832613415`, GBA CI [46645916419](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/46645916419). Latest 120×80 census: Cathedral 16.9/18.2 FPS (first/third person), Capital 18.1/19.3, Graveyard first 14.7, Sewers first 14.8. Cathedral first-person actor ticks account for 4.9% of the profiled frame, compared with 3.8% before the wing additions. That comparison motivates the optimization, but does not establish that the additions alone caused the loss. The 30 FPS target is still unmet.

## Change

- Walkers and grounded/falling corpses use a specialized support-floor scan instead of asking the general collision/headroom function to calculate and discard ceiling clearance.
- Use the same live lift floors, maximum support height, and center-height fallback when any footprint tile is solid or outside the map.
- Avoid a cross-file safe-cell call on the ordinary in-bounds path and avoid repeated signed tile division in the single-tile footprint check.
- No actor timers, decisions, spawn triggers, knockback, lava damage, movement collision, map objects, visual resolution, or performance gates changed. All four expanded dungeon wings remain in place. No new persistent memory.

## Verification

An isolated C comparison harness compiled with host GCC and AddressSanitizer/UndefinedBehaviorSanitizer tested 600,000 randomized support queries, using the old and new control flow over synthetic 1–64-cell-per-axis maps, walls, simulated live floor and ceiling heights, fractional positions, edge cases, and radii from 0 to 255. Every support height matched. On that synthetic workload, floor reads were identical (1,445,283 each); the old implementation performed 845,283 unused ceiling reads and the new one performed zero. Old general-footprint invocations: 493,353; new support scans: 316,434, with the difference due to skipping rejected negative/edge-origin footprints before entering the scan. These counts are not hardware cycle or FPS measurements.

Added native combat regression exercising actual dormant actor gravity against the previous collision-based reference, with five real maps, sampled floor edges, varied radii, falling and settling, and live lift motion. Full native/GBA/other-port CI and the new GBA FPS census are required before claiming recovered FPS. No ROM release is asserted by this pass.
