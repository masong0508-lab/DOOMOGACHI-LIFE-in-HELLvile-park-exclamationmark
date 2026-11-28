# GBA 3D fidelity recovery (candidate)
Base: 795e636036d08a78029f74782513e202341d322d, integration PR #12. No release or merge authorization.

The prior ordinary-map Balanced governor can jump from 60 geometry rays
to 30 rays (120x80 to 60x40); 96x64 and 80x54 were restricted to Bone.
Use the existing 48-ray and 40-ray tiers for ordinary full-screen views
before that last resort. Keep 2-VBlank ordinary budgets, Bone budgets,
partial views, user-selected Smooth and Max, and existing FPS/TPS gates.
The 48/40-ray tiers improve geometry boundaries, depth checkpoints,
floor/ceiling projection and billboard occlusion precision relative to
30 rays; they are not just texture filtering. The independent lane
renderer is used in these tiers, and the quarter scaler handles mixed
palette indices correctly. No extra framebuffer or persistent state.

Test requirements: engine-test whole-page scaler guards, game test-3d,
test-3d-census (both cameras all maps), screenshots at identical poses,
full native and console builds, existing memory/stack budget and
persistent save compatibility. Compare actual FPS and per-frame work
against 795e636; do not lower existing regression thresholds. Verify
doors, lifts, stairs, high/low pitch, portals and sprite visibility.
The quarter tier remains a last resort, not a promise of 30 FPS.
A new ROM is not certified until CI and matched captures establish it.
This is a renderer candidate, not completion of the requested content pass.

## High geometry tier (candidate)

The 160x108 tier traces 80 independent columns (+33% vs 120x80),
with 108 source rows (+35%). It uses 45% of full 240x160 source pixels.
The governor selects it only when the measured work or conservative cost
estimate fits the selected frame budget; two consecutive misses return to
half detail. The Smooth setting and all partial view behavior are unchanged.
An in-place three-halves scaler maps to the existing 240x160 page with a
one-row crop at each end. No extra framebuffer or IWRAM overlay allocation;
8 bytes of additional governor cost state total, plus ROM lookup tables.
The engine-test reference verifies every output pixel and two guard halfwords.

A host model verified all 38,400 output pixels and 16 guard bytes; this is
not an executed ARM or mGBA test. Actual build, screenshot and FPS checks
remain mandatory before adopting the new mode as a verified improvement.

## Authored exploration expansion

- bone_cathedral: 54 newly accessible cells; 78 -> 84 authored things. New stairs, roofed galleries, unlocked side door, optional ambush, pickups and a secret relic. Map dimensions and every previously open cell remain unchanged.
- bone_capital: 67 newly accessible cells; 38 -> 44 authored things. New stairs, roofed galleries, unlocked side door, optional ambush, pickups and a secret relic. Map dimensions and every previously open cell remain unchanged.

The independent geometry audit checks standing-height round trips from the main route to every new open cell and back, valid placements, and exact generated row counts. Native map tests and real-game FPS/visual captures remain required. This pass does not certify the new areas playable yet.
