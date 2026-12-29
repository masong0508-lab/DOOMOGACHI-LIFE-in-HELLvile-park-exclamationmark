# ch4/ep42.dsc - Chapter 4: Ep 4.2 "Shift Swap" (owner: S3; story_final.md
# sec.13; replaces the old C4_PRISONERS counter). Five named workers at the
# pump yard; you take each one's bellows for a round of the rhythm (the comic
# timing game, thump skin: "Lullaby for the Wall") and they say who they were
# before the Wall. Then Haze meets Hattie, the foghorn, the jar.
@pack ep42 kind=episode chapter=4 minutes=25

string O42_SWAP "Stop 5 pumps to reach @E (W, @0/5)"

# why the goal is the goal: after "Last time:" on a load, under the goal in the log (story_recap.c)
string WHY_42_SWAP "@E is under the pumps. The stairs open when they stop."

script s42_yard
  sfx SFX_THUD
  say nar "The pump yard. Rows of / Hellvile folk on bellows. / In, out. In, out. Forever."
  [R5]
  say nar "On a crate: Hazey. Loyal, / with a foghorn. They're / only sure of the horn."
  say nar "HAZEY: NOBODY STOPS! It's / on page 412! {..}I think. / It's a very long contract."
  [R8]
  say tallyworn NEUTRAL "Swap shifts with five of / them. Rest their arms. / They'll talk. Nobody asks."
  say nar "Land two taps for extra / friendship. Miss? They / still get a break."
end

script s42_clinker
  say nar "You take Clinker's bellows. / In, out. She stretches like / a cat who got a day off."
  push timing pattern=three skin=thump
  say ID_CLINKER NEUTRAL "I write poems on the pumps. / With chalk. Forty, so far."
  [R8]
  say ID_CLINKER HAPPY "This one's about you. It / doesn't rhyme yet. {.}Five. / Needs salt."
  jlt v0 2 rest
  befriend ID_CLINKER 1
  sfx SFX_HAPPY
rest:
  befriend ID_CLINKER 2
end

script s42_ploddy
  say nar "You take Ploddy's bellows. / They sniff the air like / there's bread in it."
  push timing pattern=three skin=thump
  say ID_PLODDY NEUTRAL "Before the Wall I baked / bone bread. By the river. / For both sides."
  [R8]
  say ID_PLODDY SAD "I still smell it in my / sleep. {..}Smells like / mornings."
  jlt v0 2 rest
  befriend ID_PLODDY 1
  sfx SFX_HAPPY
rest:
  befriend ID_PLODDY 2
end

script s42_wheezle
  say nar "You take Wheezle's bellows. / In, out. In, cough. Cough. / Hack. Wheeze. Cough."
  push timing pattern=three skin=thump
  say ID_WHEEZLE NEUTRAL "I cough little ghosts out. / I name them. One went over / the Wall."
  [R13]
  say ID_WHEEZLE SAD "I called it Sprinkles. I hope somebody over there was nice to it." [HEART]
  jlt v0 2 rest
  befriend ID_WHEEZLE 1
  sfx SFX_HAPPY
rest:
  befriend ID_WHEEZLE 2
end

script s42_haze
  say nar "You take Haze's bellows. / She coughs at the smoke / like it owes her money."
  push timing pattern=three skin=thump
  say haze NEUTRAL "Shop went up. They gave me / my old job back. Bellows / four. Leave a bad review."
  say haze ANGRY "I HATE the smoke. Ten years / of it. I water the plants / when nobody's looking."
  [R8]
  say haze NEUTRAL "Somebody over there had my / breath in them. Laughing at / the wrong time. I'm sorry."
  jlt v0 2 rest
  befriend haze 1
  sfx SFX_HAPPY
rest:
  befriend haze 2
end

script s42_thumpkin
  say nar "You take Thumpkin's / bellows. He thumps the / pipe: three, then one."
  push timing pattern=three skin=thump
  say ID_THUMPKIN NEUTRAL "That's for my sister. She's / on the other side. In a / bunny suit, last I heard."
  [R13]
  say ID_THUMPKIN SAD "Three, then one. It means / 'still here'. She thumps / back. Some nights."
  jlt v0 2 rest
  befriend ID_THUMPKIN 1
  sfx SFX_HAPPY
rest:
  befriend ID_THUMPKIN 2
end

script s42_done
  jif 40 met
  jmp foghorn
met:
  jifn SF_HATTIE_LOST laugh
  say nar "Haze sees a microphone / in the lost property / box. She lifts it out."
  say haze SAD "I'll save her a spot. / First night we get off. / Front row."
  jmp foghorn
laugh:
  say nar "Hattie walks into the / yard and stops dead in / front of Haze."
  [R5]
  say hattie SHOCK "You. You were in my head. / You have GREAT timing."
  [R5]
  say haze SHOCK "{..}You were LOUD in there."
  [R5]
  say hattie HAPPY "Knock knock."
  [R5]
  say haze NEUTRAL "...Who's there."
  [R5]
  say hattie HAPPY "Fresh air."
  [R8]
  sfx SFX_POP2
  say nar "Haze snorts. Her first / laugh in ten years. The / pumps stop, one by one." [HEART]
  [R3]
  sfx SFX_THUD
  [R3]
  sfx SFX_THUD
foghorn:
  [R13]
  sfx SFX_KAZOO
  say nar "HAZEY: LORD VAPULA WILL... / um. Is he... coming?"
  [MUTE 26]
  [HOLD 26]
  say nar "Vex walks past with a jar / held up like a trophy. / From inside: ...squeak."
  [R8]
  say nar "HAZEY: {d}...Oh."
  [R13]
  say tallyworn NEUTRAL "Stairs are clear. But the / gate at the bottom only / opens for Mother Nox."
  say ID_WISP SHOCK "the sky's too red here. / i don't like it. {..}home is / that way. Hell Pits. 13."
  say tallyworn NEUTRAL "She knows the kid's family, / too. Go to the chapel. / Follow the soup."
end

script s42_worker_idle
  say nar "They keep pumping. Nobody / has told the pumps they / can stop. Somebody should."
end
