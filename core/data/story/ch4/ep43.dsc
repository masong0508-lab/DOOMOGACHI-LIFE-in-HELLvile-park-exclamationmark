# ch4/ep43.dsc - Chapter 4: Ep 4.3 "Mother Nox's Three Favours" (owner: S3;
# story_final.md sec.13): Sootkin's sunflower, Lady Smog (the last exorcism,
# the two-faith rite), Anvil and Rivet. Any order. L_help_done branches on
# Smog's outcome (SF sec.13b).
@pack ep43 kind=episode chapter=4 minutes=40

string O43_NOX "Ask Mother Nox to open the gate (chapel, NW)"
string O43_FAVOURS "Win 3 helpers for the gate (arrow, @0/3)"
string O43_FLOWERS "Pick flowers for Sootkin (HaHaland, N)"
string O43_BACK "Tell Mother Nox (chapel, NW)"

# why the goal is the goal: after "Last time:" on a load, under the goal in the log (story_recap.c)
string WHY_43_NOX "The pumps stopped. But the gate below only opens for Nox."
string WHY_43_FAVOURS "That gate takes many hands. Nox knows three who need help."
string WHY_43_FLOWERS "Sootkin's sunflower has never seen real sun. Or a friend."
string WHY_43_BACK "You did all three favours. Mother Nox keeps her word."

script s43_nox
  sfx SFX_DOOR
  say nar "Mother Nox's chapel / kitchen. A pot of bone soup. / Two bowls on the table."
  sfx SFX_TINK
  say nar "She sets a third bowl / without looking up."
  [R5]
  say nox NEUTRAL "So you are the one who / popped Vapula like a / balloon."
  [R5]
  say nox NEUTRAL "Hillvile frosting on your / sleeve. {..}Giggs still bakes / those?"
  npc nox STILL
  [MUTE 21]
  [HOLD 21]
  say nar "She turns back to the / soup. That's her whole / answer. It's a big pot."
  npc nox THAW
  [R8]
  say nox NEUTRAL "You want the gate below / open. That takes many / hands. All of them ours."
  say nox NEUTRAL "Three of mine need help. / Do it, and Hellvile might / trust Hillvile. Might."
  [R5]
  say nox NEUTRAL "Sootkin by the gate, who / keeps a secret. Lady Smog, / still full of old smoke."
  [R5]
  say nox SAD "And Anvil, at the forge. / Sets a plate each night / for a daughter who ran."
  [R13]
  say nar "Wisp drifts over to the / second bowl and sniffs it."
  [R5]
  say nox NEUTRAL "{d}That one's not yours."
end

script s43_nox_idle
  say nox NEUTRAL "Sootkin, Lady Smog, Anvil. / The soup will keep. / It always keeps."
end

# ---- 1. Sootkin's sunflower ----
script s43_sootkin_ask
  say sootkin SHOCK "Oh! A Hillvile person! / Please don't tell. I grow a / sunflower under the gate."
  [R5]
  say sootkin SAD "It has never seen real sun. / Could you bring it some / Hillvile flowers?"
  [R5]
  say nar "QUEST: pick flowers from a / bed in HaHaland. Bring them / to Sootkin. Don't eat them."
end

script s43_sootkin
  take ITEM_FLOWERS 1
  sfx SFX_SPARKLE
  say sootkin HAPPY "Oh! They're so BRIGHT! / Look, sunny, you have / friends now!"
  [R8]
  say nar "Tucked in the bunch: a / paper packet of seeds. It / says GRAMPY'S, in shaky pen."
  [R13]
  say sootkin SHOCK "...Those are MY seeds. / I threw them over the fence / ten years ago!"
  jif SF_GRAMPY_LOST alone
  say grampy HAPPY "The mouse! You're the / mouse! You whistled!"
  [R8]
  sfx SFX_PLUCK
  say nar "They whistle together. / Badly. Perfectly." [HEART]
  [HOLD 21]
  jmp done
alone:
  [R13]
  say sootkin SAD "...Somebody kept them. All / this time. I'll plant them / for him."
done:
  setf SF_C4_SOOTKIN
  befriend sootkin 4
end

script s43_sunflower
  sfx SFX_CREAK
  say nar "The replanted sunflower / turns to face Hillvile. / Then, slowly, back."
  [R13]
  say sootkin NEUTRAL "{d}It can't decide."
end

# ---- 2. Lady Smog: the two-faith rite ----
script s43_smog
  say nar "Lady Smog coughs out puffs / of black vapor. Father Fuzz / came over the gate for this."
  [R5]
  say fuzz SAD "My first case. Eleven years / ago. My hands won't stop / shaking."
  insert 3 3
  [MUTE 13]
  [HOLD 13]
  say nox NEUTRAL "You're the stuffed one. We / have the same rite."
  [R5]
  say nox HAPPY "Ours goes backwards."
  choice nar "Start the rite for Lady Smog?" { "Begin the two-faith rite!" -> go ; "Not yet..." -> no }
go:
  push exorcism ID_LADY_SMOG
  jlt v0 0 lost
  jlt v0 1 holds
  setf SF_C4_LADY_SMOG
  befriend smog 4
  say smog SICK "I haven't tasted air in / eleven years."
  [R8]
  say smog HAPPY "{big}It's / DELICIOUS.{/}"
  [R5]
  say fuzz SAD "Lady Smog, eleven years / ago, I-"
  [R5]
  say smog NEUTRAL "You hugged me. {.}Nobody / else did. {d}It didn't work. / It was lovely." [HEART]
  [R13]
  say fuzz SAD "The hug was never for the / demon."
  [R13]
  say fuzz NEUTRAL "It was for the one holding / the demon." [HEART]
  [HOLD 26]
  jmp jar
lost:
  setf SF_C4_LADY_SMOG
  [MUTE 26]
  say nar "Her spirit drifts out: / smog in a ball gown. She / curtsies to Father Fuzz." [HEART]
  [HOLD 21]
  say nar "He plants Mr. Huggins the / 8th at her door. A guard / of honour. A soft one."
jar:
  [R13]
  sfx SFX_TINK
  say nar "The last puff drifts out / the window and into Vex's / jar, with the rest of him."
  end
holds:
  say nar "The smoke clings on. Lady / Smog coughs: ...again... / please..."
no:
end

# ---- 3. Anvil and Rivet ----
script s43_rivet_no
  say rivet ANGRY "I'm not going in there. / I'm busy. I'm VERY busy. / {.}I'm holding this wall up."
end

script s43_anvil
  say rivet SAD "...Fine. FINE. I'll go. / You walk in front. I'll / be behind you. Hiding."
  sfx SFX_WELD
  say nar "The forge. Anvil, at the / anvil, back to the door. / A table is set for four."
  [R8]
  say nar "One plate has never been / used. It's been set every / night for ten years." [HEART]
  npc rivet STILL
  [MUTE 64]
  [HOLD 26]
  say rivet SAD "...Mum?"
  npc anvil FREEZE
  [HOLD 21]
  say nar "The hammer stops mid-swing. / It stays up there."
  [R5]
  say anvil SHOCK "...RIVET?!"
  npc anvil THAW
  npc rivet THAW
  shake SHK_POW
  sfx SFX_THUD
  say nar "They hug like two vices / closing. Sparks fly. The / welding mask falls off."
  [R13]
  say rivet SAD "I saw the pipes. Under the / fountain. Your mark."
  [R5]
  say anvil SAD "They took my gift and made / it a drain. I couldn't stop / them."
  [R8]
  say anvil HAPPY "{..}I made you a spoon. Ten / years ago. For when you / came back."
  [R13]
  say rivet LOVE "{d}...It's a REALLY good / spoon."
  [R21]
  say nar "Dinner. Everybody passes / the dishes. Nobody passes / the salt. Nobody needs to."
  [R5]
  say ID_SPROCKET NEUTRAL "I didn't read your letters."
  [R8]
  say ID_SPROCKET SAD "...I read them every night."
  sfx SFX_TINK
  say nar "Bolt drops a wrench. On the / wall, Rivet's sign: DAYS / SINCE LAST FIRE: 0."
  [R13]
  sfx SFX_SCRATCH
  say nar "Rivet's tail is on fire / again. The sign was right."
  setf SF_C4_RIVET_HOME
  befriend anvil 4
  befriend rivet 2
end

# ---- all three: back to Nox (SF sec.13b: Smog saved or lost) ----
script s43_done
  jif SF_SMOG_LOST lost
  say nox HAPPY "You did it. Sootkin is / singing, Lady Smog is / breathing..."
  jmp anvil
lost:
  say nox SAD "Sootkin is singing. Lady / Smog is resting, at last. / We'll set her a bowl."
anvil:
  say nox HAPPY "...and Anvil is crying / into a spoon."
  [R13]
  say nox NEUTRAL "The night shift comes up at / dawn. They'll hold the gate / for you. I asked."
  say nox NEUTRAL "Till then: Wisp has tugged / my sleeve all day. Hell / Pits 13. Take some soup."
end
