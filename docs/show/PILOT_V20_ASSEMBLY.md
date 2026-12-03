# EP101 V20 — first uninterrupted review assembly

Base: `808db1ae6aa3391221ea3e4e828982b0c7acc7de` (V19, verified against the 18 tested handoff blobs). All 46 native targets compile. No scene or game source was replaced in this assembly pass.

## Delivered review cut

- Cold open, 98-second title (Life chorus and V19 Mayor poses), SC14–56 in order, and the tag/credits/post-credits renderer.
- 240×160 source rendered at 30 FPS, nearest-neighbor 2× export (480×320), one continuous stereo AAC stream. No interpolation, retimed shots, omitted scenes, or inserted filler.
- Picture: 40,814 frames (22:40:14 at 30 fps); audio: 65,302,400 stereo PCM sample frames before encoding. 12 chapter markers. All video packet PTS are exact; complete audio/video decode passed. The AAC stream is 0.667 ms shorter than picture.
- Full review file SHA-256: `51e00daec70b702a3742936556577f2d5287f1691076935cc2db5e93203844b9`. The title audio is the supplied provisional V19 mix; other scenes use the actual renderer scratch audio. The final voice takes and final mix are not in this build.

## Assembly and verification

From `pilot_proof`, build using the existing Makefile:

```sh
b=/tmp/bore-episode
make -j4 BUILD="$b" "$b/pilot" "$b/title" $(for i in $(seq 14 56); do printf "%s/sc%s " "$b" "$i"; done) "$b/end"
python3 tools/assemble_episode.py "$b" /path/to/approved_title_mix.mp4 /tmp/bore-review --jobs 4 --scale 2
```

The assembler renders all native frames and records their SHA-256 digests, builds exact per-scene stereo PCM lengths, concatenates homogeneous video-only streams, encodes audio once, writes chapter metadata, checks every packet PTS, decodes both streams, and writes `episode_render_report.json`. Requires Python 3, FFmpeg and ffprobe. It does not download or regenerate vocal models. Keep the rendered title audio as a separate production input.

## Actual chapter timing (mm:ss:frame, exclusive end)

| Chapter | Start | End |
|---|---:|---:|
| Cold open | 00:00:00 | 01:41:28 |
| Main title | 01:41:28 | 03:19:28 |
| Act One | 03:19:28 | 08:40:14 |
| Break One | 08:40:14 | 08:50:14 |
| Act Two | 08:50:14 | 13:05:14 |
| Break Two | 13:05:14 | 13:15:14 |
| Act Three | 13:15:14 | 17:20:14 |
| Break Three | 17:20:14 | 17:30:14 |
| Act Four | 17:30:14 | 21:25:14 |
| Morning | 21:25:14 | 22:00:14 |
| End credits | 22:00:14 | 22:30:14 |
| Post-credits | 22:30:14 | 22:40:14 |

## Timing ledger and artistic review

The older v2 screenplay/beat sheet budgets 22:00 with a 50-second opening. The newer opening is a locked 98 seconds. The current engine timing is 22:40:14, not the v2 target; e.g. cold open 101.933 s, Act One 320.533 s, SC40 40 s vs the former 50 s. Do not cut the 98-second intro or protected story holds simply to make the old runtime. Resolve the v3 outline selection and timing ledger with the owner before locking a broadcast master. The four v3 candidates are still unjudged in the handoff.

A representative image per renderer section was visually inspected. The full file was machine-decoded; this is not a claim that every frame or every performance was artistically approved. The first arrival and sign scenes (SC14–15) have visibly simpler staging than SC16 onward; next prioritize the newer Sunny rig, anchored suitcase and readable sign composition, then the cold-open acting/music-grid audit. Continue polishing transitions, physical contacts and faces. Credits still have placeholder attribution and the earlier song name; verify actual credits and replace the outdated title-song credit when the final mix is locked. Retain the canon and all existing animation.

## Scene manifest

| Renderer | Start | Frames |
|---|---:|---:|
| pilot | 00:00:00 | 3,058 |
| title | 01:41:28 | 2,940 |
| sc14 | 03:19:28 | 540 |
| sc15 | 03:37:28 | 510 |
| sc16 | 03:54:28 | 390 |
| sc17 | 04:07:28 | 435 |
| sc18 | 04:22:13 | 330 |
| sc19 | 04:33:13 | 405 |
| sc20 | 04:46:28 | 390 |
| sc21 | 04:59:28 | 1,446 |
| sc22 | 05:48:04 | 1,570 |
| sc23 | 06:40:14 | 840 |
| sc24 | 07:08:14 | 540 |
| sc25 | 07:26:14 | 600 |
| sc26 | 07:46:14 | 720 |
| sc27 | 08:10:14 | 900 |
| sc28 | 08:40:14 | 150 |
| sc29 | 08:45:14 | 150 |
| sc30 | 08:50:14 | 660 |
| sc31 | 09:12:14 | 990 |
| sc32 | 09:45:14 | 900 |
| sc33 | 10:15:14 | 1,050 |
| sc34 | 10:50:14 | 840 |
| sc35 | 11:18:14 | 1,200 |
| sc36 | 11:58:14 | 1,200 |
| sc37 | 12:38:14 | 810 |
| sc38 | 13:05:14 | 150 |
| sc39 | 13:10:14 | 150 |
| sc40 | 13:15:14 | 1,200 |
| sc41 | 13:55:14 | 450 |
| sc42 | 14:10:14 | 1,200 |
| sc43 | 14:50:14 | 1,200 |
| sc44 | 15:30:14 | 900 |
| sc45 | 16:00:14 | 1,050 |
| sc46 | 16:35:14 | 1,350 |
| sc47 | 17:20:14 | 150 |
| sc48 | 17:25:14 | 150 |
| sc49 | 17:30:14 | 600 |
| sc50 | 17:50:14 | 900 |
| sc51 | 18:20:14 | 1,350 |
| sc52 | 19:05:14 | 600 |
| sc53 | 19:25:14 | 750 |
| sc54 | 19:50:14 | 1,050 |
| sc55 | 20:25:14 | 360 |
| sc56 | 20:37:14 | 1,440 |
| end | 21:25:14 | 2,250 |
