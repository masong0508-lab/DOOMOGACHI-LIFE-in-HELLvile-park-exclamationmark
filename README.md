# The Second Bell

**BOREagotchi TIME! in HELLVILE PARK** and **Universe’s Hoof**  
13 December 2026 · [Game source at 347928a1](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/commit/347928a1fd4314286dacc10538da16e921a57666)

**PS2 edition** · [PS2 only](PS2-BOREagotchi-and-Universes-Hoof-347928a1.zip) · [Comparison film](The-Second-Bell.mp4) · [Optional checkpoints](Bell-checkpoints-347928a1.zip)

## Play the next shift

The first soup delivery made it through. The linen cart was coming the other way. The porter needs a way to tell both drivers when the bend is clear.

You can continue an existing Night Call save. To jump ahead, use **02 Market** in the checkpoint pack with an empty emulator profile. The pack contains separate Chalk and Map journeys. Follow “Start here.txt” to keep the sample household separate from your own.

| At the market | At home | At the bandstand |
|---|---|---|
| Bring the cart escort. Use L1 for the signed slip, then R1 for the bell. Select Left and press Cross to request the lane. | Leave with Circle. Go south to the avenue and west to the house. Press L1 to switch to the singer. | Walk east and press R1. When the last wheel passes the striped post, select Right and press Cross for two rings. |

On GBA and Dreamcast use L, R, A and B for L1, R1, Cross and Circle. The watch has a visual cue and no deadline. A wrong signal costs nothing. Check both posts after the crossing and try the other route for a different final note.

**Back up your existing household before upgrading.** Press Start in the field to save. The first successful ring writes HFX8 in the same 512-byte record. The new build reads old deliveries. Older builds cannot continue a bell shift. The signed duet stays available at the porter.

## Watch the comparison

The 2 minute 14 second film compares ffc51cdb with 347928a1. It uses matched controller runs through the PS2 rendering code, plus captures from mGBA and Play! 0.70. Audio comes from the games.

| Time | Scene |
|---|---|
| 0:06 | Follow the new canopy from the lawn |
| 0:27 | Freeze the same step behind a streetlamp |
| 0:40 | Hear the signed duet and start the shift |
| 1:16 | Compare the chalk and map endings |
| 1:31 | Load the 480i crossing in the 480p build |
| 1:47 | See the original town and the sprite measurement |

## Hellvile Park on PS2

The projected town now skips depth calculations for empty rows of enlarged sprites and empty translucent rows. The old and new renderers drew identical pixels on all 632 captured frames. The number of sprite rows reaching the perspective calculation went from 244,418 to 229,234. That is 6.2% fewer calculations on this step. Frame rate on a physical console remains unmeasured.

## PS2 discs

For 480i, open the ISO file under PS2. Choose PS2/480p for progressive scan. Use the first card slot. Both games were tested under Play! 0.70. Universe’s Hoof is a playable field study with an ongoing campaign. Physical consoles remain untested.
