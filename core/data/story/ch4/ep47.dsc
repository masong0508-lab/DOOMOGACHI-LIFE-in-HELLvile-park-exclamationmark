# ch4/ep47.dsc - Chapter 4: Ep 4.7 "Hellvile Park" (the ending; owner: S3;
# story_final.md sec.13): the united park, four festival stalls you run
# (cooking, fishing, the photo booth, the comedy tent: the refrain's third
# time), Grumbleguts at the buffet ([3x]; the belt on the Mayor's hat is the
# festival's button), the Unity Stage, the credits parade.
@pack ep47 kind=episode chapter=4 minutes=25

string O47_STALLS "Help the stall-keepers: follow the arrow (@0/4)"
string O47_STAGE "Meet the Mayor at the Unity Stage (N)"

# why the goal is the goal: after "Last time:" on a load, under the goal in the log (story_recap.c)
string WHY_47_STALLS "The Wall is down. One park now, and it's short of staff."
string WHY_47_STAGE "The stalls all work. Now the Mayor wants to count everybody."

script s47_open
  music SONG_FESTIVAL
  say nar "The Wall is rubble. The / river sparkles. The whole / park is ONE park."
  say nar "Under the last stone: two / big dents, side by side. / Older than the Wall."
  say nar "Kevin puts a flowerpot in / one of them. It's fine."
  [R5]
  say nar "Nana lays a plank across / two piles of brick. From / the far end: a cookie tin."
  say ID_CHARLOTTE HAPPY "Usually I can only fit one / through. Today you get / the tin."
  [R13]
  say nar "Soon there are four stalls. / Nana needs a cook. The lake / needs an angler..."
  [R5]
  say nar "Shutterbug needs faces. / From the comedy tent: tap, / tap. 'Is this thing on?'"
end

script s47_cook
  say nana HAPPY "Sweet pea! Charlotte / brought cookies. Burnt. / On PURPOSE. Bless her."
  [R5]
  say ID_CHARLOTTE HAPPY "Ten years of burnt cookies / through a loose brick.//She always wrote back."
  jifn SF_NANA_SPOONS cook
  say nar "Nana slides two spoons / over. You play the tin. / @E taps the last note."
cook:
  push cooking 0
  [R8]
  say nar "Both kinds of cookie on / one plate. Everybody takes / one of each. CRUNCH."
  native CB_C34 C34A_BIT C34_ST_COOK
end

script s47_fish
  sfx SFX_SPLASH
  say nar "The Lake of Fire. Hillvile / kids fish beside Hellvile / kids. Nothing bites."
  [R8]
  say ID_WHEEZLE HAPPY "Watch the float. When it / dives, pull! If it just / twitches, that's a wink."
  push minigame SMG_A_BOBBER
  jlt v0 1 away
  say nar "You reel in Gerald. He / spits out a ticket for / the comedy tent."
  say ID_WHEEZLE HAPPY "Two seats! One for me, / one for the bowl."
  befriend ID_WHEEZLE 2
  jmp release
away:
  say nar "Gerald steals the bait. / Then he comes back and / tips you a breadcrumb."
release:
  say nar "Gerald the goldfish swims / past. In the lava. He is / fine."
  [R13]
  say nar "He's having a great day. / Better than yours, frankly."
  native CB_C34 C34A_BIT C34_ST_FISH
end

script s47_photo
  call s47_frame
  sfx SFX_SHWIP
  say ID_SHUTTERBUG HAPPY "Everybody squeeze in! Both / sides! Big smiles! Bigger! / Horns in!"
  [R8]
  sfx SFX_TIK
  say nar "Flash! You get a copy of / the festival polaroid. It's / still developing."
  say bonejangles HAPPY "Clack! Am I in it? My eyes / glow in every photo. {.}It's / a feature. Not a curse."
  [R5]
  say nar "Sprinklepop's little soul / bounces in at the edge. Map / upside down, as usual."
  native CB_C34 C34A_BIT C34_ST_PHOTO
end

# (chain I done, S133: EXORCISM UNFAILED)
script s47_photo_home
  call s47_frame
  sfx SFX_SHWIP
  say ID_SHUTTERBUG HAPPY "Everybody squeeze in! Both / sides! Big smiles! Bigger! / Horns in!"
  [R8]
  sfx SFX_TIK
  say nar "Flash! You get a copy of / the festival polaroid. It's / still developing."
  say bonejangles HAPPY "Clack! Am I in it? My eyes / glow in every photo. {.}It's / a feature. Not a curse."
  [R5]
  say nar "Sprinklepop bounces in / with a heart balloon. Map / the right way up. Growth!"
  native CB_C34 C34A_BIT C34_ST_PHOTO
end

script s47_joke
  jif SF_HATTIE_LOST ghost
  jmp setup
ghost:
  say nar "Hattie's ghost floats up / to the microphone. She / tests it. It works."
  [R5]
setup:
  sfx SFX_TIK
  say hattie HAPPY "Same deal as the bench. / You're my rimshot. / Wait for it."
  push timing pattern=rimshot skin=laugh
  jge v0 2 hit
  say nar "A cricket chirps. Haze / leans into the mic and / chirps back."
  jmp joke
hit:
  say nar "Haze catches the beat. / The front row leans in."
  befriend haze 2
joke:
  say hattie NEUTRAL "So. {..}We don't talk about / the other side."
  [R13]
  say hattie HAPPY "{big}Because we're STANDING / in it!{/}"
  npc hattie RIPPLE 6
  sfx SFX_HAPPY
  say nar "Both sides laugh. Haze / snorts. The Mayor goes:"
  [R5]
  say mayor HAPPY "Ha!"
  [MUTE 21]
  [HOLD 21]
  say nar "Everyone stares at him."
  [R5]
  say mayor SHOCK "...Ha?"
  [R8]
  sfx SFX_HAPPY
  jif SF_HATTIE_LOST ghost_note
  say nar "They laugh harder. Hattie / writes that down."
  jmp complete
ghost_note:
  say nar "They laugh harder. Haze / writes it down. Hattie's / pencil falls through her."
  say hattie HAPPY "Great. Now my material / is ghostwritten."
complete:
  native CB_C34 C34A_BIT C34_ST_JOKE
end

script s47_buffet
  [SCRATCH]
  say nar "Grumbleguts at the buffet, / back to the crowd. The / table empties around him."
  [R13]
  [SCRATCH]
  say nar "Every time you look back, / he's a bit bigger."
  [R13]
  [SCRATCH]
  say nar "Bigger. The whole crowd is / not looking. Very hard."
  [R13]
  say ID_HONKERS NEUTRAL "Napkin?"
  [R5]
  say grumble HAPPY "For you, sweetheart, I'll / use it. Nice fold. {.}Seven. / Needs salt. And a lawyer."
  [R5]
  say nar "The napkin is not / interested."
  [R21]
  sfx SFX_BOING
  say nar "His belt pings off, sails / across the park, and knocks / off the Mayor's hat. {r}"
  [R8]
  say mayor SHOCK "MY HEAD."
end

script s47_stage
  native CB_C34 C34A_EMPTY_PARADE
  jlt v2 1 crowded
  music SONG_SAD
  say nar "The stalls are packed away. / No one waits along the / parade road."
  [R13]
  say mayor SAD "I wrote a speech for / everyone. {..}I'll save it."
  [R5]
  say mayor NEUTRAL "The road is open. You can / still walk it."
  [R8]
  say nar "@E settles beside you. / One small beep. / The first step is yours."
  end
crowded:
  music SONG_FESTIVAL
  sfx SFX_FANFARE
  say mayor HAPPY "Citizens of Hillvile! / Citizens of Hellvile! / Citizens of... BOTH!"
  [R5]
  say mayor HAPPY "Population: one thousand / and one. Plus whoever / is under the buffet." [HEART]
  [R5]
  say nar "@E, horned, sits on his / hat. Beeps once. The hat / allows it."
  [R5]
  say nox NEUTRAL "Tonight there is no Wall. / There is only the park. / OUR park."
  [R5]
  say pip HAPPY "And Mr. Flops! He has felt / horns now. So his brother / doesn't feel weird."
  [R5]
  say ID_WISP HAPPY "and my chair."
  say nar "Pip lifts Wisp onto it. / A note peeks out of the / bunny's pocket: I AM HERE."
  [R5]
  say fuzz HAPPY "Bless this park! Bless / every one of you! Even / you, Vex."
  [R5]
  say vex NEUTRAL "...thanks for saying Vex."
  [R5]
  say vex SAD "I'm selling plain water / vapes now. They're terrible."
  say bonejangles HAPPY "Clack! I'm booking kids' / parties again! Pizza, cake, / a dance I can't stop."
  [R5]
  jifn SF_TALLY_THAT_WAS_ME count
  say nar "Tallyworn writes his / name first. You get to / underline it. Twice."
count:
  say tallyworn HAPPY "Day one."
  jif SF_WEAPON_BRUTAL bonk
  say rivet HAPPY "Enough speeches! Hit it!"
  end
bonk:
  say rivet HAPPY "Enough speeches! Bonk it!"
end

script s47_stall_idle
  say nar "STALL COMPLETE! The / festival runs fine without / you now. Rude, but nice."
end

# The photographer's own wish at the summit was to be in a photo.
script s47_frame
  choice nar "Who takes the photo?" { "Set the timer" -> timer ; "Let Shutterbug" -> shoot }
timer:
  say ID_SHUTTERBUG SHOCK "Wait. I'm IN this one?"
  say nar "You make room. His smile / takes up three places."
  befriend ID_SHUTTERBUG 2
  end
shoot:
  say ID_SHUTTERBUG HAPPY "I know my best angle."
  say nar "He aims at the chrome / kettle. A little grin / appears in the corner."
end
