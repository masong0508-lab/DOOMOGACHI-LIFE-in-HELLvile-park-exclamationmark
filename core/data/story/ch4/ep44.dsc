# ch4/ep44.dsc - Chapter 4: Ep 4.4 "Wisp's Room" (the house thread pays off;
# the second player line) and dream D2 "The Ninth Cloud" (owner: S3;
# story_final.md sec.13). Decorate-for runs in SCENE_HOME (HSM_DECORATE_FOR,
# layout 1 = core/data/home/layouts_s3.txt). D2 is SCENE_DREAM's scripted
# mode (DREAM_SCRIPTED_D2); its letters are stashed (SPEC C5).
@pack ep44 kind=episode chapter=4 minutes=32

string O44_PITS "The gate opens at dawn. Take Wisp home (N)"
string O44_SLEEP "Sleep till dawn: your flat, Hellvile Pits (N)"

# why the goal is the goal: after "Last time:" on a load, under the goal in the log (story_recap.c)
string WHY_44_PITS "Wisp has followed you all this way. This is their street."
string WHY_44_SLEEP "The room is right again. Wisp woke up. You got a flat."

string D2_L0 "Dear Nox, I'm sorry. I'm / sorry. I'm"
string D2_L1 "I miss the bone-flour / bread. - N."
string D2_L2 "I should have held on / longer. - F."
string D2_WAKE "Morning. The jar on your / shelf is very, very quiet."

script s44_room
  sfx SFX_DOOR
  say nar "Hell Pits 13, in Graveley's / building. A tiny imp body / is asleep in a bed."
  [MUTE 26]
  [HOLD 21]
  say nar "It's the bed that turned / up in your house. The one / you never placed." [HEART]
  [R13]
  say nar "Wisp's parents sit by the / bed. Two years now. Wisp's / mum is humming."
  sfx SFX_PLUCK
  say nar "It's the lullaby Steamy / hummed wrong. This is how / it really goes."
  [R13]
  say nar "WISP'S DAD: We cleared the / room out. To make it less / sad. {.}It didn't work."
  [R5]
  say ID_WISP SAD "it's all wrong. the chair / faced the wall. the rug was / turned. i can SHOW you."
  push home 0x4004
  home DECORATE_FOR 1
end

script s44_wake
  [MUTE 40]
  say nar "The room is right. The / thinking chair faces the / wall. The rug is turned."
  [HOLD 21]
  say nar "Wisp lies down in their / own body." [HEART]
  [HOLD 21]
  sfx SFX_TIK
  say nar "A finger twitches."
  [R13]
  say nar "WISP'S MUM: ...Wisp?"
  [R21]
  say ID_WISP SLEEPY "...i went somewhere. there / was a nice house. with a / chair." [HEART]
  [HOLD 26]
  setf SF_WISP_AWAKE
  music SONG_HELLVILE
end

script s44_ask
  say nar "The parents go to fetch / soup. Wisp sits up and / looks at you."
  player_line ID_WISP "Did they talk to me? While I was out?" { "Your mum hummed." ; "Your name, every night." ; "They kept your chair." }
  native CB_C34 C34A_WISP
  [R13]
  say ID_WISP HAPPY "...okay. okay. {..}i'm going / to remember that."
end

script s44_penpals
  sfx SFX_SPLASH
  say nar "Pip comes in behind Nana. / He unfolds a paper boat. / Sand falls into his shoe."
  [R5]
  say ID_WISP SHOCK "that's MY house. you / KEPT it?"
  [R13]
  say pip NEUTRAL "You wrote ARE YOU THERE? / on the bottom. I didn't / know where to write back."
  say ID_WISP HAPPY "here. i live here."
  [R5]
  say pip NEUTRAL "This is Mr. Flops. He's / good at scary. Patrol / loan. One night only."
  [R5]
  say pip SAD "I'll be fine. My eyes / might do a rain."
  [R5]
  say ID_WISP HAPPY "just till breakfast? / i can bring him back."
  say pip HAPPY "I'll save him a seat. / He likes toast corners."
  [R21]
  say nar "Mr. Flops's stitched heart / and the candle in Wisp's / drawing: the same pink."
  reward 0 furn=wisp_drawing_1
  [R13]
  sfx SFX_WELD
  say nar "GOT: the flat next door! / A second home. In Hell.//Back home, Rivet welds a / Hellvile Annex onto the / cottage."
  [R8]
  say nar "The seam is a big, ugly / bead. COSY: C-. Rivet / rates it A+."
  reward 0 furn=pentagram_rug
  say nar "A housewarming gift from / Charlotte: a pentagram / rug. Cursed, but plush."
  insert 4 4
  [R8]
  say nar "Your lamp has grown horns. / CURSED ITEM! It's not a / bug. It's a feature."
  [R8]
  say nar "KEVIN: ...it's fine."
end

# ---- D2 "The Ninth Cloud": night in the Hell Pits flat ----
script s44_d2
  [NIGHT]
  say nar "Your first night in the / flat. The bed is hard, and / somehow cosy. You sleep."
  stash 0 D2_L0
  stash 1 D2_L1
  stash 2 D2_L2
  stash 3 D2_WAKE
  push dream 0x4001
  setf SF_VAPULA_PLUSH
  [DAY 0]
  say nar "Next door, Wisp tucks / Mr. Flops under one arm. / At the gate, Pip has toast."
  say ID_WISP HAPPY "i wrote back. look in / his pocket."
end
