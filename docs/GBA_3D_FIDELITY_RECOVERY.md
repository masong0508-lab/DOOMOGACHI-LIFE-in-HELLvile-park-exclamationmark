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
