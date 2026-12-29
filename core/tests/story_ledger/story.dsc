# core/tests/story_ledger/story.dsc - the seeded story of core/tools/story_ledger.py --selftest. Three short episodes;
# ledger.txt next to it holds one good entry of each kind and one bad one for each rule, marked "#! Ln".
@pack ep11 kind=episode chapter=1 minutes=1

script a_one
  say mayor HAPPY "A suitcase stands by the / door."
  say nar "A bell rings. {.}Nobody / looks up."
  choice nar "Look up?" { "Look" -> look ; "Maybe later" }
  end
look:
  say nar "It is a very small bell."
  choice nar "Ring it?" { "Ring it" -> ring ; "Leave it" -> leave }
ring:
  say nar "It says: SOUP."
  end
leave:
  say nar "It looks sad."
end

script a_one_again
  say nar "The bell is still there."
end

@pack ep12 kind=episode chapter=1 minutes=1

script b_two
  say nar "The suitcase has not moved."
  push exorcism 2
  jge v0 1 won
  say nar "Try again."
  end
won:
  say nar "A name: PLODDY."
  beat C2_RIVET
end

@pack ep13 kind=episode chapter=1 minutes=1

script c_three
  say nana HAPPY "You open the suitcase. / A bell! And soup."
  say nana HAPPY "One."
  say nana HAPPY "Two."
  say rivet NEUTRAL "One."
  say rivet NEUTRAL "Two."
  say rivet NEUTRAL "Three."
  say rivet NEUTRAL "Four."
  say rivet NEUTRAL "Five."
  say rivet NEUTRAL "Six."
  say rivet NEUTRAL "Seven."
  say rivet NEUTRAL "Eight."
  say rivet NEUTRAL "Nine."
  say rivet NEUTRAL "Ten. Nobody told you about / me."
  say tallyworn NEUTRAL "My name is Ploddy's friend."
  say vex HAPPY "Hello!"
end
