# Festival continuity, December 6, 2026

These are native 240×160 scene captures from `core/tests/test_story_festival.c`.
They show the shared story, dialogue, save and rendering code. They are not
console screenshots or performance measurements.

| Scene | Capture |
| --- | --- |
| Hattie returns as a ghost after the failed rite | ![Hattie's ghost at the microphone](hattie-ghost.png) |
| Haze writes the joke down; Hattie gets a new closer | ![Hattie's ghostwritten material](hattie-punchline.png) |
| Empty Parade stage speech | ![The Mayor beside the empty parade road](empty-parade-intro.png) |
| Empty Parade credits retain the player and pet | ![The quiet parade road](empty-parade.png) |
| Empty Parade end card | ![The road is open and the chairs are empty](empty-parade-end.png) |
| The successful route still has its full parade | ![The full parade](full-parade.png) |
| The successful route's end card | ![Everyone together at the park](full-parade-end.png) |

The tests play all four festival stalls, compare living and lost Hattie,
repeat the routes after saving and loading before the festival, verify the
actual recorded ending, preserve secret-ending priority, and return from
E06 to a populated free visit. The failed rite's status and flag remain
unchanged. The test helper resolves the cooking scene without playing its
minigame; it is a scene-integration test, not a complete controller replay.

To refresh captures after building the native tests:

```sh
mkdir -p docs/media/festival
DOOMO_FESTIVAL_SHOTS="$PWD/docs/media/festival" \
  core/build/tests --tmp /tmp/bore-festival-shots test_story_festival
```
