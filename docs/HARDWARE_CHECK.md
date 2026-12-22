# W6 step 2 — real-hardware check (GBA / PS1 / DC)

## Hub B shortcut (LS-QA)
1. New island, give two citizens a problem (or wait for them). On the hub press **B**.
   - Expect: the care screen of the lowest-id citizen with a problem opens (SELECT sfx), no START menu.
2. **A** on Help! -> problem cleared. **B** twice to return to the hub.
3. Press **B** again -> the *next* citizen (round robin), wrapping to the first after the last.
4. Clear every problem, press **B** on the hub -> the START menu opens as before.
5. Help! on a "wants item" problem with the item NOT in the bag and enough H$: toast "Bought X: -N H$", then helped. With too little H$: "You don't have one... it's okay.", problem stays, no money lost.

## Press latch (LS-IN)
6. Hold B on the hub through the scene change: the care screen must not instantly close or re-trigger (one press = one action).
7. Mash B/A for 5 s on the hub and on the care screen: no double-open, no stuck scene, no lost input after returning.
8. Hold a direction on the hub (btn_repeat), then press B: cursor still repeats afterwards.

## Mature slots (only with Mature = "On + pack" and hellvile_after_dark.dmpk loaded)
9. Date a partner who passes the adult gate, advance days: scene slots queue, play once when the overworld is idle, return to the overworld.
10. Mature = Off / On / Censored: slots play the plain fade-to-black, never the pack text.

## Console features (December 22, [what they are](CONSOLE_FEATURES.md))
Only emulators have run these. Each needs the real part.

11. GBA, pet's screen, **L**, **A**: the screen and sound go off. L alone or R alone does nothing. L and R together wake it, with the picture, the music and the speed as before. Leave it asleep for an hour and compare the battery light.
12. GBA Hoof, open field, **L**: the zoomed view does not tear or flicker while the residents walk through it.
13. PS1, pet's screen, **L1**: with a card of other games' saves in slot 1, every save is listed. The card still loads in those games. Try with no card, and with a card put in after boot.
14. PS1 Hoof, open field, **L1**: the notes ring in a hall, and the reverb stops a moment after leaving.
15. PS2, pet's screen, **L1**: the clock matches the console's own, also with summer time on. Turn the bell on with A before an hour strikes: it rings on the hour, once.
16. PS2 Hoof at a pond with a DualShock 2: the prompt says Hold after the first gentle squeeze of L1, and the marker follows your thumb. Steady in the gold gives seven skips. An older digital pad keeps the timing bar.
17. Dreamcast: the pet is upright on the VMU's screen in the controller's window. Save while it moves: the save succeeds. Pull the VMU out and put it back: the pet returns within ten seconds.
18. Dreamcast Hoof: the needle points at the keepsake as you turn, and the Jump Pack beats faster as you get near.
