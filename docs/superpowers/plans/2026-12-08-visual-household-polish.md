# BOREagotchi and Universe's Hoof visual and household pass

## Authorized scope

Continue from main `100d7cb7d40ec1370d3b64d7fe9e79ec7ee53911`.
The user confirmed that the second game is Universe's Hoof, not BORE2.
Apply shared art, gameplay and creation changes across the existing GBA,
PlayStation, PlayStation 2, Dreamcast and native implementations.

The requested outcomes are:

- Remove the strong screen-space stipple in the invaded-night and park-night
  views, retaining readable night lighting and meaningful warning colours.
- Make selected common demons smaller and more consistent with the citizen
  art, preserving their animation states, grounding and collision readability.
- Improve the creation screens and lock manual household creation until a
  story milestone unlocks it. Existing people and saved households remain
  editable and playable.
- Extend chance encounters into persistent shared households, with accessible
  encouragement and waiting choices for the player.
- Add playable household/community content to both games and continue measured
  performance work while preserving the full scene and the 120x80 3D floor.

## Implementation decisions

Uniform ROM palette maps replace whole-scene Bayer selection at intermediate
night/tint strengths. Low-level coverage for transparent sprites remains;
UI overlays and partial viewports retain their existing boundaries. GBA
prelit assets and cache keys must change together with the renderer.

Manual creation uses the existing persisted Chapter 1 Welcome Home milestone
(unlock 644). Later-story saves receive the compatible catch-up. New story
protagonists and editing existing residents remain separate from new-home
creation. All entry points and the final mutation must enforce the same gate.

Shared-home state uses the relationship record's unused flag bits, with no
new resident IDs or larger save records. The implementation must expose real
membership and visiting behaviour; a hidden relationship flag alone is not
enough. Existing story actors retain their identity and plot placement.

The creator gains an optional review page and useful navigation shortcuts,
while retaining the established finish controls and the current draft on
Back/Cancel. Empty-island setup must explain the story lock before it can
strand the player without residents.

## Validation and completion

1. Characterize uniform surfaces under night and atmospheric tint before the
   renderer change; verify the new mapping, prelit generation and cache reuse.
2. Review generated demon sheets and in-game daytime/nighttime captures.
   Check all eight states, mirrors, anchors and packed-art consumers.
3. Exercise locked creation, story unlock, old saves, cancellation, review,
   autonomous formation, player steering and shared-home visits.
4. Run ordinary GBA movement and Hoof routes with unchanged timing gates.
   Keep correctness/replay runs separate from performance measurements.
5. Build and run the relevant native, GBA, PS1, PS2 and Dreamcast checks,
   including save/restart and their platform input prompts.
6. Review the combined changes, publish verified work to main under the
   user's existing authorization, and provide updated playable artifacts with
   source IDs, hashes, results and any remaining limitations.

The cathedral analysis found a small exact light-boundary dispatch candidate
and a larger one-row-span candidate that first needs IWRAM space. Neither has
a measured gain in this pass yet; do not report the analysis as an FPS fix.
