# Through the shutters

**BOREagotchi TIME! in HELLVILE PARK** and **Universe’s Hoof**  
13 December 2026 · [Game source at ffc51cdb](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/commit/ffc51cdb3873a6bff711c884af9a4ed5486dacdd)

[All consoles](BOREagotchi-and-Universes-Hoof-ffc51cdb.zip) · [PS2 only](PS2-BOREagotchi-and-Universes-Hoof-ffc51cdb.zip) · [Comparison film](Through-the-Shutters.mp4) · [Wardrobe guides and sprites](Wardrobe-ffc51cdb.zip) · [Test results](Playtest-ffc51cdb.zip)

## Try the new clothes

Start Universe’s Hoof at home. Open the notebook with Circle on PlayStation or B on GBA and Dreamcast, then press Up. Select changes the style. Use Y on Dreamcast. Left and right pick headwear. Up and down change the dye. The shoulder buttons turn both previews. Wear the outfit, leave the notebook and save with Start.

Riley and Jules each have 64 looks. The fitting draws only the visible pose at first and caches the four frames of that walk. Cancel keeps the clothes you arrived in. At home, switch residents with L1 on PlayStation or L on the other consoles.

**Keep a backup before upgrading.** This build loads older wardrobe records. Older builds cannot read the new styles. To write the previous wardrobe format, dress both residents in Park Hoodies and save again.

## The market and the music

Look north from the avenue on PS2. The copper roof and the pennant mark the grocer’s stall. The lamps and the upstairs windows light up when the broth cart leaves after dark.

After finishing the route plates case, speak to the night porter at the market. Play through the bandstand concert with at least one sung line. Switch residents at home and sing back the porter's four words. Take the cart to the shelter by the stage, unload with R1 on PlayStation or R on the other consoles, then hand over the broth. Press Cross or A on the signed receipt to hear the escort and the caller. The porter keeps that line even if you edit your score.

## Watch the comparison

The 117-second film pairs the previous build, d183721f, with ffc51cdb. The wardrobe, avenue, market and delivery scenes use the PS2 rendering path on a host computer. The options screens, cross-mode save and final two walks come from discs running in Play! 0.70. The music uses the games’ scores. At 1 minute 15 seconds you can hear the actual Night Call tones played through the Dreamcast mixer.

## Choose a console

| Console | What to launch |
|---|---|
| PlayStation 2 | Open the ISO under PS2 for 480i or the one under PS2/480p for progressive scan. Both modes of the same game share the memory-card format. Use slot one. |
| Game Boy Advance | Open the .gba cartridge. Keep the two games’ saves separate. |
| PlayStation | Open the .cue file and keep its .bin beside it. |
| Dreamcast | Open the .cdi image. |

Each ZIP includes checksums. The game packages include source and build manifests. Universe’s Hoof remains a field study with an opening district. Testing used host tools and emulators. Physical hardware has not been tested.

## Performance

On the same 632-frame Hellvile town walk, sprite depth checks fell from 8,976,808 to 4,977,129. Every frame matched the previous build. Both PS2 timing builds presented 603 frames over 20.083 seconds with zero skipped refreshes in the five sampled windows. These measurements show less depth-test work with steady frame rate. The original GBA game is byte-identical to the last release, so its Cathedral performance remains unchanged.
