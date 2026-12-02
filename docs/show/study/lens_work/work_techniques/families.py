# Technique families for the TECHNIQUE BANK lens (pass 2: 29 families).
# Each family: (code, name, weight, [regex patterns]).
# Score = weight per matching pattern; a match in the first 40 chars (the main
# verb phrase) adds 1.5 x weight. Highest score wins; ties go to the family
# listed first. OVERRIDES (tid -> code, in overrides.json) come from close reading.
import re

FAMILIES = [
 ("OPEN", "Cold open and the first minute", 1.6, [
   r"\bavant", r"cold open", r"pre-?title", r"prologue",
   r"first (minute|shot|line|seconds|\d+ seconds|frame|image)", r"^open(s)? (on|with|the episode|by|in)",
   r"\bin the first \d+", r"opening (minute|seconds|scene|shot|image)", r"^start (on|with|the|at|by)"]),
 ("TITLE", "Where the title and the songs sit", 1.6, [
   r"title (card|drop|only|after|at the end|comes|lands)", r"(put|place|hold|delay|move|withhold|cut to|skip|drop)\w* (the|its) (series )?(title|opening song|opening|ending song|song|op\b|ed\b|credits)",
   r"opening song", r"ending song", r"\bop\b", r"\bed\b", r"\bcredits", r"theme song", r"\bthen cut to the", r"eye-?catch"]),
 ("NARR", "Narrator, caption, storybook, text on screen", 1.3, [
   r"narrat", r"voice-?over", r"caption", r"story ?book", r"picture.?book", r"on-screen (text|card)",
   r"text card", r"chapter card", r"diary", r"\bletter\b", r"\bsigns?\b", r"written",
   r"reads? (out|aloud)", r"inner voice", r"monologue", r"\bcards?\b", r"\blegend\b", r"fairy.?tale", r"\bfable"]),
 ("EXPO", "Exposition folded into an activity (tour, lesson, game, pitch)", 1.0, [
   r"exposition", r"explain", r"explanation", r"lecture", r"\bteach", r"lesson", r"tutorial", r"\btour\b",
   r"briefing", r"world fact", r"world.?building", r"\brules?\b", r"\binfo", r"sales pitch", r"\bquiz",
   r"in passing", r"newcomer asks", r"\blore\b"]),
 ("CAUSE", "Cause and cost: an act sets off the trouble; the rule shows by its price", 1.5, [
   r"\bcaus", r"consequence", r"backfire", r"\bfault", r"careless", r"\bmistake", r"accident", r"\btrigger",
   r"sets? off", r"\bblame", r"chain reaction", r"knock-?on",
   r"(rule|law|premise|power|curse|limit)\w*\b.{0,60}(cost|break|broken|punish|penalt|price|fail)",
   r"(cost|break|broken|punish|penalt)\w*\b.{0,60}(rule|law|curse|premise)", r"\bprice\b", r"\bdebt\b",
   r"shown by breaking", r"premise (is|as) a consequence", r"demonstrat", r"\bbreaks? (the|a|one) "]),
 ("WANT", "The lead's want made visible early", 1.5, [
   r"\bwants?\b", r"\bgoal", r"desire", r"\bdream(s)?\b", r"\bwish", r"ambition",
   r"reach(es)? for", r"motivat", r"\bneeds?\b", r"objective", r"\bplan\b", r"\bdrive(s|n)?\b"]),
 ("INTRO", "Cast economy: introduce each by one trait in action", 1.4, [
   r"introduc", r"\bcast\b", r"ensemble", r"each (member|character|cast|of the|person|resident)", r"one at a time",
   r"name card", r"roll.?call", r"visit each", r"supporting", r"side character", r"new (character|arrival|member)",
   r"meets? (each|the cast|everyone)", r"chain of (visits|meetings)", r"\bflaw", r"\btrait", r"personalit",
   r"signature", r"quirk", r"\bhabit", r"temperament", r"in one (gesture|action|line|act)"]),
 ("FOIL", "Foil and partner: the pairing that makes scenes", 1.4, [
   r"\bfoil", r"partner", r"\bpair", r"odd couple", r"\bduo\b", r"sidekick", r"companion", r"\bbuddy", r"double act",
   r"straight man", r"tsukkomi", r"\bguide\b", r"\bmentor", r"\btwo (of them|leads|characters)", r"\bshare a"]),
 ("RGAG", "Repeat with a change: running gag, callback, rule of three, replay", 1.4, [
   r"running", r"recurring", r"call ?back", r"\brepeat", r"repetit", r"\bagain\b", r"three times", r"third time",
   r"rule of three", r"\btwice\b", r"refrain", r"catchphrase", r"verbal tic", r"each time", r"every time", r"\breplay",
   r"\breuse", r"\bloop"]),
 ("PLANT", "Plant and pay off (object, prop, line)", 1.3, [
   r"\bplant", r"pay(s)? ?off", r"\bpayoff", r"\bprops?\b", r"\bobjects?\b", r"\bset ?ups?\b", r"\bitem",
   r"seen early", r"early .{0,40} later", r"chekhov", r"comes? back", r"returns? (later|at the end|in the)"]),
 ("ECHO", "Bookend, mirror, visual echo", 1.4, [
   r"mirror", r"bookend", r"\becho", r"rhyme", r"same (shot|image|place|line|framing|words|setting|song)", r"parallel",
   r"exact (image|shot|line|place)", r"framing device", r"frame story", r"return(s)? to the (first|opening)",
   r"opening image", r"book-?end", r"full circle", r"reprise"]),
 ("TONE", "Tone switch: cute frame, wrong detail, joke against horror", 1.4, [
   r"undercut", r"deflat", r"puncture",
   r"(joke|gag|laugh|comic|comedy|funny)\w*\b.{0,50}(dark|horror|death|scare|gore|blood|grief|sad|dread|terror)",
   r"(dark|horror|death|scare|gore|blood|grief|sad|dread|terror|grim)\w*\b.{0,50}(joke|gag|laugh|comic|comedy|funny)",
   r"comic relief", r"tonal", r"\btone (shift|turn|change)", r"switch(es)? (tone|register)", r"two registers",
   r"light and dark", r"whiplash", r"\bturns? (dark|grim|serious|sad)",
   r"\bcute", r"wrong detail", r"\bcheer", r"pastel", r"\bbright", r"\bsweet", r"\bmask", r"innocen", r"adorable",
   r"\bsmil", r"chibi", r"lullaby", r"nursery", r"\bcandy", r"\bpretty", r"idyll", r"\bwholesome",
   r"\bhappy\b", r"happiest", r"\bkid\b|children'?s", r"\bcontrast"]),
 ("CALM", "Horror treated as routine (calm, deadpan, bureaucracy)", 1.4, [
   r"\bcalm", r"deadpan", r"matter-of-fact", r"bureaucra", r"paperwork", r"\boffice", r"\broutine", r"\bpolite",
   r"as (normal|ordinary|routine)", r"\bmundane", r"\bordinary", r"everyday", r"domestic", r"\bchore", r"\bclerk",
   r"customer", r"\bwork(place|day)", r"\bshrug", r"\bflat\b", r"\bdry\b", r"understate", r"casual"]),
 ("PACE", "Rhythm: silence, held beats, hard cuts, montage", 1.4, [
   r"silen", r"\bquiet", r"hard cut", r"\bcut (to|away|back|from|between)", r"smash cut", r"\bhold(s|ing)?\b", r"\bheld\b",
   r"long take", r"\bpause", r"\bbeat of", r"dead air", r"stillness", r"music stops", r"no music", r"freeze",
   r"\blinger", r"\bslow(ly)?\b", r"\bpacing", r"\btiming", r"montage", r"compress", r"time ?skip", r"\bbreather",
   r"\bseconds\b", r"\bfast\b", r"\brhythm", r"\bspeed"]),
 ("WORDLESS", "Wordless image and gesture carry the story", 1.4, [
   r"wordless", r"without (words|dialogue|a word|speech|lines|talking|speaking)", r"no (spoken )?(lines|dialogue|words)",
   r"\bmime", r"gesture", r"physical", r"\bfaces?\b", r"expression", r"\bbody\b",
   r"show(s|n)? (it|this|that)? ?(instead|rather)", r"in pictures", r"visual", r"\bsilent (hero|lead|character|protagonist)",
   r"never speaks", r"\bmute", r"show, ?not tell", r"instead of (telling|saying|dialogue|explaining)"]),
 ("MUSIC", "Music and song inside the story", 1.4, [
   r"\bsong", r"\bsing(s|ing|er|ers|along)?\b", r"\bsung\b", r"music", r"\btune", r"\bhum(s|med|ming)?\b", r"\bscore\b",
   r"insert", r"melod", r"\bband\b", r"instrument", r"anthem", r"jingle", r"\bchant", r"karaoke", r"soundtrack",
   r"leitmotif", r"\bsound", r"\bbells?\b", r"\bdanc", r"lyric", r"\bpiano", r"\bdrum"]),
 ("ESCAL", "Set pieces: escalation, clocks, chases", 1.3, [
   r"escalat", r"\bbigger", r"\bworse", r"\braise", r"\bstakes", r"step by step", r"\bgrows?\b", r"snowball", r"spiral",
   r"more and more", r"compound", r"\bladder", r"\btier", r"\blarger", r"each (step|stage|attempt|try)", r"build(s)? (to|up)",
   r"\bclimb", r"countdown", r"deadline", r"\bclock", r"timer", r"\bfight", r"\bchase", r"\bbattle", r"\baction\b",
   r"\bcombat", r"\bduel", r"\brescue", r"\bescape", r"\brace\b", r"choreograph", r"staircase", r"set piece"]),
 ("TWIST", "Reveal, reversal, subverted expectation", 1.2, [
   r"\breveal", r"\btwist", r"\brevers", r"\bflip", r"turns? out", r"\bactually\b", r"subvert", r"expectation", r"misdirect",
   r"surprise", r"\brug\b", r"recontextual", r"\breframe", r"wrong about", r"\binvert", r"upend", r"\bpivot",
   r"outward label", r"\bdissolves?"]),
 ("CLIMAX", "Climax decided by the lead's own act or choice", 1.3, [
   r"\bclimax", r"\bdecid", r"decisive", r"\bchoice", r"\bchoos", r"own (action|hand|act|choice|skill)", r"sacrific",
   r"confront", r"\bresol", r"\bsolution", r"\bsolves?\b", r"\bwins? (by|with|the)", r"the (lead|hero) (acts|does|must)",
   r"\bactive", r"\bagency", r"takes? (charge|action)", r"step(s)? in", r"\bfinal (act|move|stand)", r"\bweapon"]),
 ("ENDING", "Ending image and final beat", 1.4, [
   r"^end(s)?\b", r"\bend (on|with|the episode|by)", r"\bends (on|with)", r"final (image|shot|line|beat|scene|moment)",
   r"last (shot|image|line|scene|beat|word|moment|minute)", r"^close\b", r"close (on|with|the episode)", r"\bclosing",
   r"\bending\b(?! song| theme)", r"\bbutton", r"\bresolution", r"\bdenouement", r"\bepilogue", r"\blast thing"]),
 ("HOOK", "Hook, cliffhanger, tag, preview", 1.5, [
   r"cliffhanger", r"\bhook", r"next episode", r"next week", r"\bpreview", r"after the (ending|credits|ed\b|end|song)",
   r"c-part", r"post-?(credit|song)", r"\bcoda", r"\bsting", r"\btag\b", r"teaser", r"leave .{0,40} open", r"unanswered",
   r"to be continued", r"next one", r"following episode", r"series question", r"\bseries\b"]),
 ("MYSTERY", "Information control: secrets, withheld answers, the audience knows more", 1.3, [
   r"myster", r"\bsecret", r"\bquestion", r"withh", r"unexplained", r"\bhint", r"\bclue", r"\bhid(e|es|den|ing)\b",
   r"conceal", r"\bunknown", r"enigma", r"puzzle", r"never (named|explained|shown)", r"\bdelay",
   r"audience knows", r"viewers? knows?", r"knows more", r"dramatic irony", r"\birony", r"\bironic", r"point of view",
   r"\bpov\b", r"perspective", r"eyes of", r"misunderst", r"mistaken", r"\bmisread", r"\bassum",
   r"does not (know|realise|realize|recognise|recognize|notice)", r"\bunaware", r"\bpretend", r"\blies?\b", r"\blying\b",
   r"cover (up|story)", r"\bdeni(al|es)\b", r"\bdeny", r"\bforbidden"]),
 ("FORMAT", "Episode format: segments, A/B plots, recap, act breaks", 1.1, [
   r"segment", r"\bsketch", r"chapter", r"anthology", r"\bcase\b", r"\bformat", r"procedural", r"structure", r"\bhalf\b",
   r"halves", r"two-part", r"a-plot", r"b-plot", r"subplot", r"\brecap", r"previous episode", r"last episode",
   r"episode (2|3|two|three)", r"second episode", r"third episode", r"midpoint", r"\bact (one|two|break)",
   r"\bthirds?\b", r"cross-?cut", r"intercut", r"\bthreads?\b", r"\bhinge", r"\bsplits?\b"]),
 ("THREAT", "Monster, villain and threat design", 1.1, [
   r"villain", r"antagonist", r"monster", r"\bdemon", r"\bghost", r"yokai", r"\bspirit", r"\benem", r"\brival",
   r"\bthreat", r"creature", r"\bcurse", r"possess", r"zombie", r"\bwitch", r"\bkill", r"murder", r"\bdeath", r"\bdies?\b",
   r"\bgore", r"\bblood", r"horror", r"\bscare", r"dread", r"\bfear", r"\bmenace"]),
 ("RITUAL", "Ritual, cure, naming, procedure", 1.5, [
   r"ritual", r"\bcure", r"exorcis", r"\brites?\b", r"procedure", r"ceremon", r"\bnaming", r"true name", r"\bname\b",
   r"\bspell", r"contract", r"\bseal", r"incantation", r"prayer", r"offering", r"bargain", r"\bdeal\b", r"\bwish-?grant",
   r"\btest\b", r"\btrial\b", r"\bexam", r"\bduty"]),
 ("TOWN", "The community: crowd, public event, festival", 1.2, [
   r"\btown", r"\bcrowd", r"\bpublic", r"festival", r"village", r"communit", r"everyone", r"neighbo", r"\bschool",
   r"\bclass\b", r"classmates", r"onlooker", r"bystander", r"\bparty", r"\bfair\b", r"\bmarket", r"parade", r"\bstall",
   r"\bfamily", r"household", r"society", r"\bcity", r"\bresidents"]),
 ("STRAIGHT", "Play it straight: sincerity inside the comedy", 1.2, [
   r"straight\b(?! man)", r"sincer", r"serious", r"earnest", r"emotional", r"heartfelt", r"\bwarm", r"tender", r"\btears",
   r"\bgrief", r"lonel", r"kindness", r"genuine", r"\bheart", r"\bfeel", r"\bbond", r"\bhonest", r"\bsad", r"\bcry",
   r"comfort", r"\bhug", r"\bgrace"]),
 ("COMIC", "Comic mechanics: gap, wordplay, parody, gag build", 1.0, [
   r"\bboke", r"\bgags?\b", r"\bjokes?\b", r"\bpuns?\b", r"wordplay", r"parody", r"\bmeta\b",
   r"fourth wall", r"slapstick", r"\bcomic", r"\bcomedy", r"\bfunny", r"absurd", r"\bgap\b", r"\bpunchline", r"\blaugh",
   r"\bspoof", r"\bgenre", r"pratfall"]),
]

NAMES = {c: n for c, n, w, p in FAMILIES}
ORDER = [c for c, n, w, p in FAMILIES]
_COMP = [(c, w, [re.compile(x) for x in p]) for c, n, w, p in FAMILIES]


def scores(text):
    t = text.lower()
    head = t[:40]
    out = {}
    for c, w, pats in _COMP:
        s = 0.0
        for rx in pats:
            if rx.search(t):
                s += w
                if rx.search(head):
                    s += 1.5 * w
        if s:
            out[c] = s
    return out


def rank(text):
    sc = scores(text)
    return sorted(sc, key=lambda c: (-sc[c], ORDER.index(c))), sc
