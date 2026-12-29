# ch1/ep14.dsc - Ep 1.4 "Three Neighbours" (owner: S2; story_final.md
# sec.10). Meet, by name and verb, the three people who will be possessed
# later, so it hurts. Any order. Replaces the old "talk to three people"
# counter (C1_FRIENDS): quest_step bit C12_MET_* per neighbour; the third
# one queues e14_done (story_ch12.c). Also met: Bonejangles and Miss
# Lulla's kids, two beats each.
@pack ep14 kind=episode chapter=1 minutes=30

# why the goal is the goal: after "Last time:" on a load, under the goal in the log (story_recap.c)
string WHY_C1_FRIENDS "Pip wrote you on the sign in pencil. Paint takes 3 friends."

script e14_steamy
  say steamy HAPPY "Welcome to the bath house! / Towels optional. {.}Kidding. / Towels are the LAW."
  say steamy "Help me fill the tubs? / Every tub gets a duck. / That's the law. Duck law."
  choice nar "Fill the tubs?" { "Fill them!" -> fill ; "Maybe later." -> later }
later:
  say steamy "Any time! The water's / always warm. That's my / whole job. That and ducks."
  end
fill:
  sfx SFX_SPLASH
  say nar "(You fill three tubs. Three / ducks bob up, proud as / admirals.)"
  say steamy HAPPY "That's Duckworth. That's / Quackers. That's..."
  [R5]
  say steamy SHOCK "{.}I don't know that one."
  [MUTE 13]
  [HOLD 13]
  sfx SFX_SQUEAK
  say nar "(The strange duck squeaks / all by itself. It's facing / the Wall.)"
  [R8]
  sfx SFX_SQUEAK
  say nar "Steamy squeaks a duck back / at it. Politely. Duck / diplomacy."
  say steamy HAPPY "Hattie's doing jokes on the / bench. I'm banned. One of / the ducks heckled."
  say steamy HAPPY "Come for a soak any time, / @P. Everybody needs to / be warm."  [HEART]
  [R21]
  befriend steamy 4
  native CB_C12 C12A_BIT C12_MET_STEAMY
end

script e14_steamy_again
  say steamy HAPPY "Duckworth says hi! The / other one doesn't say / anything. It just looks."
end

script e14_hattie
  say hattie HAPPY "Open mic! Well, open bench. / Help me with my timing? A / comic is ALL timing."
  say hattie "Press A on the punchline. / Not before. NEVER before."
  [R13]
  push timing pattern=rimshot skin=laugh
  jge v0 3 great
  jge v0 1 okay
  sfx SFX_TIK
  say nar "(One cricket chirps. It's / heckling you.)"
  say hattie SAD "Holy shit. Tough crowd. / You ARE the crowd. {.}You're / fired."
  jmp closer
great:
  sfx SFX_HAPPY
  say nar "(A snort-laugh ripples all / the way to the back row.)"
  jmp closer
okay:
  say nar "(A polite chuckle. The kind / you give a dentist.)"
closer:
  say hattie HAPPY "Guy at the bar asked if I / do private shows. {.}I do. / My cat's a harsh critic."
  say hattie HAPPY "My closer! So I said, / 'Mayor, what's on the / other side?'"
  say hattie HAPPY "He said: 'Hee. Hee.'"
  [R8]
  sfx SFX_HAPPY
  say nar "(The whole bench howls.)"
  say hattie HAPPY "Go tell Grampy that one. / He laughs every time. {.}It's / always the first time."
  [MUTE 21]
  [R13]
  say nar "(In the back row, the mascot / doesn't laugh. Hattie's / taking that personally.)"
  befriend hattie 4
  native CB_C12 C12A_BIT C12_MET_HATTIE
end

script e14_hattie_again
  say hattie HAPPY "My act's like my love / life: short, loud, and / {.}nobody claps after."
end

script e14_grampy
  say grampy HAPPY "@P! Help an old bean / pick tomatoes? Five. My / back says five."
  choice nar "A fat red tomato." { "Pick it" }
  sfx SFX_POP2
  say grampy HAPPY "Good, @P."
  [R8]
  choice nar "Another one." { "Pick it" }
  sfx SFX_POP2
  say grampy HAPPY "Lovely, Sonny."
  [R8]
  choice nar "Another one." { "Pick it" }
  sfx SFX_POP2
  say grampy "Steady, Bunny."
  [R8]
  choice nar "Another one." { "Pick it" }
  sfx SFX_POP2
  [R5]
  say grampy NEUTRAL "{.}Careful there, Toaster."
  choice nar "The last one. It's ugly. It's trying." { "Pick it" }
  sfx SFX_POP2
  say grampy HAPPY "Five! You're a natural, / Toaster. Take a salad / home. Same thing."
  [R13]
  give ITEM_SALAD
  [R8]
  say grampy HAPPY "Look at those muddy hands! / Steamy's got tubs. Tell her / I sent you. {.}Did I?"
  say grampy NEUTRAL "These seeds came over the / fence years back. Never / asked who threw 'em."
  say grampy "He whistled. I whistled / back. Tomatoes came up. / Best chat I ever had."
  [MUTE 21]
  [R13]
  say grampy SLEEPY "...where was I?"
  befriend grampy 4
  native CB_C12 C12A_BIT C12_MET_GRAMPY
end

script e14_grampy_again
  say grampy SLEEPY "Toaster! Or... no. Hm. / You've got a toaster sort / of face. It's a compliment."
  say grampy HAPPY "Back in my day I was a / heartbreaker. {.}Mostly / the hip."
end

script e14_bonejangles
  say bonejangles HAPPY "Clack clack! Bonejangles! / I teach xylophone. I AM a / xylophone. *whirr* Hug?"
  choice nar "Hug Bonejangles?" { "Hug!" -> hug ; "Wave" -> wave }
hug:
  sfx SFX_PLUCK
  [R3]
  sfx SFX_PLUCK
  [R3]
  sfx SFX_PLUCK
  say nar "(A rib chord, then a / tinny jingle from a tape / labelled DO NOT PLAY.)"
  [R13]
  befriend bonejangles 3
  end
wave:
  say bonejangles "Clack! Waves are also / covered by my warranty. / The exorcism wasn't."
  [R8]
end

script e14_lulla
  say lulla HAPPY "Hello! Shh, the little ones / are... oh. They've seen / your Boreagotchi."
  npc lulla RIPPLE 6
  sfx SFX_BEEP
  say nar "Eleven small voices: / BEEP!"
  [R8]
  sfx SFX_BEEP
  say nar "@E, very quietly: / beep."
  say lulla NEUTRAL "Well. Nobody's napping / now. {.}Thanks SO much."
  befriend lulla 2
end

script e14_done
  [R13]
  sfx SFX_BLIP
  say nar "BZZT. A text from Nana:"
  say nana HAPPY "You made friends! Come to / the bakery for a cupcake. / xo, Nana"
  beat C1_CUPCAKE
end
