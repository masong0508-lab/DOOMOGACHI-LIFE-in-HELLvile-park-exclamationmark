"""My own close-reading codes for episode 1 cold opens (READING, not the study codebook).
One row per episode 1 card whose cold open the card describes.
units   = separate scenes or modes inside the cold open (a narration counts as one; a cut to another place, time or mode starts a new one)
jobs    = separate things the card says the cold open plants (1, 2, 3 = three or more)
handoff = what the LAST beat before the song or title card leaves with the viewer:
          STATEMENT the rule, legend, premise or theme said outright (narrator, monologue, caption)
          PERSON    the lead's ordinary state, wish or flaw (a baseline to be broken)
          OPEN      an unexplained event, an arrival, a death or a danger (something is left open)
          GAG       the show's joke shown once (often the gap between a grand claim and a small truth)
          TONE      place and mood only
          TASK      the lead is handed a job, an order or an object
lead    = is the lead on screen (or the voice) in the cold open: Y, N, u
'u' = the card cannot say.
"""
R = {
 'g01-01': (1,1,'STATEMENT','Y'), # Squid Girl
 'g01-07': (2,1,'GAG','Y'),       # Nichijou
 'g02-01': (1,1,'PERSON','Y'),    # K-On
 'g02-04': (1,1,'TONE','Y'),      # Non Non Biyori
 'g02-07': (1,1,'TONE','Y'),      # Laid-Back Camp (flash-forward of the club)
 'g02-10': (1,1,'PERSON','Y'),    # Bocchi
 'g04-10': (2,1,'GAG','Y'),       # Daily Lives of High School Boys
 'g05-10': (1,1,'GAG','N'),       # Pop Team Epic
 'g07-01': (2,1,'OPEN','Y'),      # KonoSuba
 'g07-10': (1,1,'PERSON','Y'),    # Aggretsuko
 'g08-01': (1,1,'GAG','N'),       # Cromartie
 'g08-07': (1,1,'OPEN','Y'),      # Devil Is a Part-Timer
 'g08-10': (1,1,'STATEMENT','u'), # Kaguya
 'g09-01': (1,2,'OPEN','Y'),      # Madoka
 'g09-04': (1,1,'PERSON','Y'),    # School-Live
 'g09-07': (1,1,'TONE','N'),      # Higurashi
 'g09-10': (3,3,'OPEN','Y'),      # Made in Abyss
 'g10-01': (2,2,'OPEN','Y'),      # Zombie Land Saga
 'g10-04': (1,1,'OPEN','Y'),      # Dorohedoro
 'g11-01': (3,2,'GAG','Y'),       # Mob Psycho 100
 'g11-04': (1,1,'STATEMENT','N'), # Soul Eater
 'g11-07': (1,1,'TASK','Y'),      # Wonder Egg Priority
 'g12-07': (1,1,'TONE','u'),      # Girls' Last Tour
 'g13-04': (1,1,'STATEMENT','N'), # Mushishi
 'g13-07': (1,1,'STATEMENT','N'), # xxxHolic
 'g13-10': (1,1,'TONE','Y'),      # Mononoke
 'g14-01': (2,1,'OPEN','Y'),      # Blue Exorcist
 'g14-04': (3,3,'GAG','Y'),       # Noragami
 'g15-10': (1,3,'OPEN','Y'),      # In/Spectre (13 minutes)
 'g16-04': (1,1,'OPEN','Y'),      # Demon Slayer
 'g16-10': (1,1,'OPEN','Y'),      # YuYu Hakusho
 'g19-04': (1,1,'PERSON','Y'),    # Shugo Chara
 'g19-10': (1,1,'STATEMENT','u'), # Little Witch Academia
 'g20-01': (1,1,'OPEN','N'),      # Attack on Titan
 'g20-04': (1,1,'TASK','Y'),      # FMA Brotherhood
 'g20-10': (1,1,'OPEN','u'),      # From the New World
 'g21-10': (3,2,'STATEMENT','u'), # Kyousougiga
 'g22-01': (1,1,'PERSON','Y'),    # Tatami Galaxy
 'g22-04': (1,1,'STATEMENT','Y'), # Eccentric Family
 'g23-01': (3,3,'OPEN','Y'),      # Steins;Gate
 'g23-07': (1,1,'PERSON','Y'),    # Cowboy Bebop
 'g25-01': (1,2,'PERSON','Y'),    # Spy x Family
 'g25-04': (1,1,'PERSON','Y'),    # My Hero Academia
 'g25-07': (1,1,'STATEMENT','Y'), # Haikyu
 'g26-07': (1,1,'STATEMENT','u'), # Space Dandy
 'h01-01': (2,2,'GAG','Y'),       # Dropkick
 'h01-04': (2,2,'PERSON','Y'),    # Mieruko
 'h01-07': (1,1,'STATEMENT','N'), # Iruma
 'h01-10': (1,1,'TASK','Y'),      # Demon Girl Next Door
 'h02-01': (1,1,'STATEMENT','N'), # Princess Tutu
 'h02-04': (1,1,'STATEMENT','u'), # Penguindrum
 'h02-07': (1,1,'STATEMENT','Y'), # Sarazanmai
 'h03-04': (1,1,'OPEN','Y'),      # Death Parade
 'h03-10': (1,1,'PERSON','Y'),    # Yuki Yuna (synopsis card with sign-track timing)
 'h04-01': (1,2,'TASK','Y'),      # Humanity Has Declined
 'h04-04': (1,1,'GAG','Y'),       # Zetsubou Sensei
 'h04-10': (1,1,'PERSON','Y'),    # Arakawa
 'h05-07': (1,1,'OPEN','N'),      # Shiki
 'h05-10': (1,1,'STATEMENT','N'), # Another
 'h06-01': (1,1,'OPEN','N'),      # Ghost Stories
 'h06-04': (1,2,'OPEN','Y'),      # Ghost Hunt
 'h06-07': (1,1,'STATEMENT','u'), # Hell Teacher Nube
 'h07-04': (1,1,'STATEMENT','Y'), # To Your Eternity
 'h07-10': (2,1,'OPEN','Y'),      # Kaiba
 'h08-07': (1,1,'GAG','N'),       # Minami-ke (disclaimer card)
 'h08-10': (1,1,'GAG','Y'),       # YuruYuri
 'h09-01': (1,2,'OPEN','Y'),      # Dragon Maid
 'h09-04': (1,1,'PERSON','Y'),    # Gabriel DropOut
 'h09-07': (1,1,'STATEMENT','u'), # Binbougami
 'h10-01': (1,2,'PERSON','Y'),    # Shirobako
 'h10-04': (2,2,'PERSON','Y'),    # Hyouka
 'h10-07': (1,1,'PERSON','Y'),    # A Place Further than the Universe
 'h10-10': (2,1,'PERSON','Y'),    # Usagi Drop
 'h11-01': (2,1,'OPEN','Y'),      # Beastars
 'h11-10': (2,1,'GAG','Y'),       # Blood Lad
 'h12-07': (1,1,'PERSON','Y'),    # Slayers
 'h13-01': (2,1,'GAG','Y'),       # Full Metal Panic? Fumoffu
 'h13-04': (1,1,'TASK','Y'),      # Galaxy Angel
 'h13-07': (2,2,'STATEMENT','N'), # Bobobo
 'h14-01': (1,1,'GAG','Y'),       # Nozaki-kun
 'h14-04': (1,1,'PERSON','Y'),    # Ouran
 'h14-07': (1,1,'PERSON','Y'),    # Tanaka-kun
 'h15-01': (2,1,'OPEN','Y'),      # Is This a Zombie?
 'h15-04': (1,1,'OPEN','u'),      # Sankarea
 'h15-07': (3,1,'GAG','Y'),       # Beelzebub
 'h15-10': (1,1,'OPEN','Y'),      # Nyaruko
 'r01-01': (1,1,'PERSON','Y'),    # Hidamari Sketch
 'r01-04': (2,2,'PERSON','Y'),    # Tamako Market
 'r01-07': (1,1,'TONE','Y'),      # Aria
 'r01-10': (1,1,'PERSON','Y'),    # Barakamon
 'r02-07': (2,1,'GAG','Y'),       # Sgt. Frog
 'r02-10': (2,1,'OPEN','Y'),      # Hinamatsuri
 'r03-01': (1,1,'OPEN','Y'),      # Gurren Lagann
 'r03-04': (1,1,'PERSON','Y'),    # FLCL
 'r03-07': (1,1,'GAG','Y'),       # One-Punch Man
 'r03-10': (1,3,'PERSON','Y'),    # Gintama
 'r04-07': (1,1,'OPEN','Y'),      # The Promised Neverland
 'r04-10': (3,3,'PERSON','Y'),    # Summer Time Rendering
}
# Not coded (the card cannot describe the cold open, or it is not a first-episode cold open in the usual sense):
# g12-01 Hanako-kun, g12-10 Shadows House, g14-07 Jujutsu Kaisen (synopsis only, not verified); h03-07 Magical Girl Raising Project,
# h11-04 BNA (no dialogue, picture unknown); g20-07 Erased (no separate cold open); h11-07 Blood Blockade Battlefront & Beyond (season 2);
# h13-10 School Rumble (a promotional tag).
