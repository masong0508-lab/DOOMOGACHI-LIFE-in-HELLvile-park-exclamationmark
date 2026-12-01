# GBA combat arithmetic and chapter dialogue continuation — 2026-11-30

Base `def796414f7b53dac955bde0fc22d80865094cfb`. Its CI run [46566140636](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/46566140636) was pending, with no jobs available at the final pre-change review; do not claim its wall/save fixes passed. Last completed census at 97c633a: Cathedral 17.1/18.0 and Capital 17.5/19.6 drawn FPS; 3/24 >=22, 1/24 >=29.5, no 120x80 floor violations. Flat-group markers passed; save reload hit boot watchdog before its first tick. No new FPS measurement in this change.

## Performance

- Shared cw_trace (all ports): reuse the exact fixed-point height calculated at the previous cell transition, instead of repeating the same signed 64-bit multiplication in the next iteration; horizontal rays avoid the transition multiply. Keep the original open-sky branch, plane intersections, distance cutoff, movers, wall tests, outputs and rounding. The cost of the extra local may vary by compiler.
- GBA ARM only: reuse the existing resident gba_bb_sq routine for demon AI range decisions. Preserve the unsigned sum, near/far thresholds, windup/melee early skip, all state, RNG, ordering and non-GBA C distance path. No added resident code or persistent buffer.
- Focused actual local compilation: Clang ARM7TDMI Thumb isolated old/new distance helpers showed two __aeabi_lmul calls versus one existing gba_bb_sq call; the exact existing five-instruction ARM routine assembled. Host C/UBSan model of the existing SMULL/SMULL/ADDS/ADC matched 100,081 signed-input cases against independent 128-bit arithmetic; omitted-carry mutation failed 50,155 cases. This is not actual ARM execution or a measured game speedup.
- Host C/UBSan isolated copies of old/new trace control flow with stub static map cells matched 50,000 distances and all three hit coordinates; 46,801 early hits. Instrumented height products 122,362 -> 50,679 on these synthetic fixtures only. Native real-map integration and GBA tests remain required (stub does not simulate live doors/lifts).
- Added directed real core trace regression (downward/ceiling/raised-floor/horizontal/range-limit), plus 209 engine-ROM cases checking the existing ARM routine against shift-and-add, including INT32_MIN. These integration tests have not run locally.

## Content

Add 18 ambient lines across everyday life, invasion, Hellvile, festival, night and ghost topics, and 12 chapter-aware cast lines. Keep all 31 prior cast lines, existing topics, titles, plot, quests, geometry and mechanics. Fuzz and Rivet now offer lore-friendly Bone Cathedral bell-tower/blue-key and Bone Capital High Crown lift/forge route briefings through existing NPC dialogue; no new UI or per-combat-frame rendering. Single-pass cast lookup tracks highest earlier chapter and canonical original first line, preventing appended older content overriding later fallback. Source-data host model verified all original rows retained and all 12 new cast lines reachable; 2688 selections unchanged, 384 rotate into new text. Added real native rotation/fallback test, not yet run. Content additions were chosen to enrich existing systems without increasing active combat load; no new playable level claimed.

## Validation

Re-run exact-revision CI, including the preceding save-reload and wall tests, new actor-square marker, core/native and sanitizers, all existing FPS gates, full GBA census with sticky 120x80 floor, screenshot clarity and memory. Do not lower the 120x80 floor or relax combat FPS. Full checkout/devkitARM/mGBA not available locally; no independent reviewer, final ROM or FPS claim.
