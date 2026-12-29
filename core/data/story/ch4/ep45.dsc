# ch4/ep45.dsc - Chapter 4: Ep 4.5 "Find the Boreagotchi" (owner: S3;
# story_final.md sec.3, sec.13): Gatekeeper Grumbleguts at the sealed gate
# (Hell Breach 7, the Underbelly), the Pump room and the 900-page contract,
# the pet-care boss (SCENE_PET under fire), the pet turning its back, and the
# Mayor saying it right. GURGLE lines are plain text (SF sec.3).
@pack ep45 kind=episode chapter=4 minutes=35

string O45_GATE "Follow the beeps to the Sealed Gate (E)"
string O45_BOTTOM "Find @E at the bottom (Sealed Gate, E)"

# why the goal is the goal: after "Last time:" on a load, under the goal in the log (story_recap.c)
string WHY_45_GATE "It's dawn. The night shift has the gate. Below it: beep."
string WHY_45_BOTTOM "The contract is torn up. @E is one floor down."

script s45_grumble
  sfx SFX_SCRATCH
  say nar "Anvil and the night shift / hold the gate up. Across / the gap: Grumbleguts, rear//first, admiring himself in / a puddle of lava. The lava / looks impressed."
  [R5]
  say grumble HAPPY "Well, hello, fresh meat. / {..}You're cute when you're / scared."
  [R13]
  say grumble HAPPY "Padre. Come up and see my / gate sometime."
  [R13]
  say fuzz SHOCK "{d}No."
  [R8]
  say grumble NEUTRAL "Playing hard to get. I / respect it."
  [R5]
  say nar "GURGLE: gurgle?" [GURGLE]
  [R5]
  say grumble NEUTRAL "Not now. We're being / menacing."
  [R5]
  say nar "GURGLE: gurgle." [GURGLE]
  [R8]
  sfx SFX_WHOOSH
  say nar "BOSS FIGHT! He unbuckles / his belt with a long, / dramatic sigh."
  [R21]
  [HOLD 13]
  say nar "He sucks the gut in..."
  shake SHK_POW
  sfx SFX_BOING
  say nar "...and OUT. {r}"
  [R5]
  say grumble ANGRY "{big}Nobody passes my gate!{/} {..}Nobody ever tries, honestly."
end

script s45_fed
  sfx SFX_THUD
  say nar "He sits down. Heavily. / The gate groans. So does / the floor."
  [R5]
  say grumble SAD "...Is there dessert?"
  [R8]
  say nar "GURGLE: gurgle." [GURGLE]
  [R13]
  say grumble SAD "There's a THING down there. / It beeps. {..}It ate my lunch. / {d}Nobody eats my lunch."
  [R5]
  say grumble SAD "Kept this gate ten years. / Nobody came up to see it."
  [R13]
  say nox NEUTRAL "Brimstone Bites needs a / line cook. You'd have to / wear a shirt."
  [R8]
  say grumble SHOCK "...A TIGHT shirt? {r}"
  [R5]
  say nar "GURGLE: gurgle." [GURGLE]
  [R5]
  say grumble HAPPY "He says go on, darlin'. / We're open late."
  [R13]
  say nar "He straightens a harness / strap and winks at the / gate. The gate blushes."
end

script s45_pump
  sfx SFX_THUD
  say nar "The Pump room: the old / contract's engine. Twelve / soul bottles in a rack."
  sfx SFX_WELD
  say rivet ANGRY "Main valve. Mine now."
  [R5]
  say nar "Tallyworn, Clinker and / Ploddy put their backs into / the wheel. It turns."
  [R13]
  say nar "Vex, late and out of breath, / opens every bottle. By / hand. One at a time."
  [MUTE 40]
  [HOLD 26]
  sfx SFX_CHOIR
  say nar "Twelve wisps rise through / the cracks in the roof, / toward both towns." [HEART]
  [R21]
  say ID_SIGNHERE NEUTRAL "Excuse me. This is in / breach of page 412."
  [R5]
  say nar "Signhere holds up the / labour contract. All nine / hundred pages. It thuds."
  [R13]
  say nar "Everyone in the room tears / out one page. It takes / a while. Worth it."
  sfx SFX_CONFETTI
  [HOLD 26]
  say ID_SIGNHERE SHOCK "...That's never happened / before. {..}I'm keeping a / page. For my scrapbook."
end

script s45_bottom
  [MUTE 26]
  sfx SFX_BEEP
  say nar "The bottom of Hellvile. / @E is here."
  [HOLD 21]
  say nar "Horned. Huge. A swollen / purple shape. Something / inside it is talking." [HEART]
  [R5]
  say nar "???: {d}Hee. Hee. They'll / never forgive you."
  [R13]
  say nar "Move the heart left or / right to BLOCK the skulls. / Press A when @E calls."
  say rivet NEUTRAL "Fill that bar. I'll hold / the pipe. If you need a / hand, I've got another."
end

# v1 is the care result, handed straight back by the pet scene.
script s45_turn
  jlt v1 1 help
  say nar "The meter fills. / @E nudges your thumb / off the button."
  [R8]
  say nar "A little paw presses A. / You get fed a crumb."
  say nar "PLAYER CARE. / Apparently you needed it."
  befriend mayor 1
  jmp turn
help:
  say nar "Your thumb slips. / The meter sticks. / Someone takes your elbow."
  jifn SF_HOUSE_HELD rivet
  say nar "Four knocks travel down / the pipe. The four guests / you kept safe at home."
  say nana NEUTRAL "A spoon for you. One / for me. Leave a gap / for the little one."
  sfx SFX_TINK
  choice nar "Nana leaves a gap." { "Tap the pipe" ; "Let the pet answer" -> answer }
  sfx SFX_TINK
  say nar "You tap once. Upstairs, / four spoons go flying."
  jmp together
answer:
  sfx SFX_BEEP
  say nar "A single beep. A very / long way up, Nana laughs."
  jmp together
rivet:
  say rivet NEUTRAL "Take my hand. / No, the other one. / That one's a spanner."
  choice nar "Rivet braces the pipe." { "Cup the little paws" ; "Offer your hand" -> offer }
  say nar "Two paws in your hands. / One of Rivet's round / both of yours."
  jmp together
offer:
  say nar "You wait. One little / paw. Then the other."
together:
  say nar "The meter starts moving / again. This time nobody / looks at it."
turn:
  [MUTE 26]
  say nar "The fear speaks in the / Mayor's voice. @E looks / at it. Then at you."
  [R5]
  say nar "@E: bep?"
  [HOLD 13]
  sfx SFX_SCRATCH
  say nar "@E turns its back on the / fear. {r}"
  [R13]
  say nar "The Mayor steps in front of / you, every feather shaking. / He followed you down."
  [R5]
  say mayor SAD "That's mine. That's my fear. / Give it back, little one."
  [R5]
  say mayor SAD "I was scared. Of them. Of / me. Of what I did."
  [R13]
  say mayor SAD "{d}I'm still scared.{..} You / can let go now." [HEART]
  [HOLD 21]
  shake SHK_FWOOMP
  sfx SFX_WHOOSH
  [FLASH W8,4]
  say nar "FWOOMP."
end

script s45_fine
  native CB_C34 C34A_PET 2
  say nar "@E is pet-sized again. / With horns. Little ones. / They suit it."
  [R2]
  say nar "@E: beep."
  [R8]
  say nar "@E: {d}...it's fine."
  [R13]
  music SONG_HELLVILE
  sfx SFX_BOING
  say nar "This time it IS fine. A / real beep! With a hop." [HEART]
  native CB_C34 C34A_PACIFIST
  [R21]
  say mayor NEUTRAL "I'm going to see Nox. I / just need my good hat. It's / at home. Far, far away."
  [SCRATCH]
  say nar "Grumbleguts, in a VERY / tight shirt, carries the / next course up the stairs.//It's on a forklift."
  [R5]
  say grumble HAPPY "Light snack."
end
