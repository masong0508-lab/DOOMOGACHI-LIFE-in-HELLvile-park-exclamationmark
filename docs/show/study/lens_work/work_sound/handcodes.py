# Hand codes from my own full read of all 482 sound notes (sound lens).
# Tags: S places a long wordless or quiet stretch in a named kind of scene
#       M music inside the story (song, tune, insert song, chant, sung gag, motif, radio, jingle)
#       Q what the score does (stops, drops, quiet, sting, music-led)
#       H handover: how the opening or ending song meets the scene next to it
#       A a world sound named (cicadas, rain, footsteps, bell, crowd)
#       V a voice used as a sound device (narrator bookend, catchphrase, repeated chant or line, announcer)
#       E eyecatch, bumper, intermission, part or title card as a structural beat
#       K the note says it rests on memory or general knowledge, not the source
USABLE = {
 'g02-01':'SM','g02-02':'M','g02-04':'SE','g02-05':'E','g02-06':'HE','g02-07':'SHE','g02-08':'SE','g02-09':'E',
 'g04-07':'S','g04-10':'H','g05-11':'M','g05-12':'M','g07-01':'S','g07-02':'H','g07-07':'E','g07-08':'E',
 'g07-10':'ME','g07-11':'ME','g08-01':'V','g08-02':'V','g08-03':'SM','g08-07':'VH','g08-11':'H',
 'g09-01':'HMQ','g09-02':'HV','g09-03':'H','g09-06':'V','g09-07':'AK','g09-09':'SA','g09-10':'H','g09-12':'H',
 'g10-01':'SME','g10-02':'E','g10-03':'M','g11-01':'S','g11-03':'SV','g11-04':'VH','g11-05':'V','g11-06':'VE',
 'g11-07':'M','g11-09':'H','g11-10':'E','g11-11':'EV','g11-12':'VE','g12-04':'V','g12-05':'V','g12-06':'M',
 'g12-07':'SAE','g12-08':'SA','g12-09':'S','g13-01':'HQ','g13-02':'S','g13-04':'S','g13-05':'S','g13-06':'SQ',
 'g13-07':'V','g14-01':'HM','g14-02':'HQE','g14-03':'EQ','g14-04':'H','g14-05':'QM','g14-06':'MV',
 'g15-10':'AH','g16-02':'V','g16-04':'EH','g16-05':'E','g16-06':'E','g17-04':'M','g17-05':'M','g17-06':'MS',
 'g17-07':'S','g17-08':'S','g17-09':'S','g17-11':'VH','g18-07':'SV','g18-08':'SV','g18-09':'SV',
 'g19-01':'EVH','g19-03':'MV','g19-04':'V','g19-10':'EHV','g19-11':'V','g19-12':'V','g20-01':'V','g20-02':'S',
 'g20-05':'SQ','g20-07':'H','g20-10':'H','g21-07':'M','g21-10':'H','g22-01':'V','g22-03':'S','g22-06':'S',
 'g22-07':'AQ','g22-08':'V','g23-01':'HQ','g23-05':'QS','g23-06':'H','g23-07':'QK','g23-08':'QVK','g23-11':'QK',
 'g23-12':'QK','g24-01':'H','g24-03':'S','g25-01':'H','g25-06':'S','g25-09':'S',
 'h01-01':'EV','h01-04':'S','h01-07':'VE','h01-08':'E','h01-10':'V','h01-11':'V','h02-01':'MSV','h02-02':'MS',
 'h02-03':'M','h02-04':'SM','h02-05':'S','h02-06':'S','h02-07':'M','h02-08':'M','h02-09':'M','h02-10':'SM',
 'h02-11':'SM','h02-12':'S','h03-01':'MH','h03-03':'MS','h03-08':'H','h03-09':'H','h03-10':'QMAH','h03-11':'Q',
 'h03-12':'QM','h04-01':'V','h04-02':'S','h04-03':'S','h04-07':'M','h04-08':'M','h04-11':'VH','h04-12':'H',
 'h05-01':'HQ','h05-02':'SQ','h05-03':'SH','h05-05':'S','h05-09':'V','h05-12':'S','h06-02':'V','h06-04':'V',
 'h06-05':'VQ','h06-06':'S','h06-08':'V','h06-10':'H','h07-01':'HS','h07-02':'V','h07-03':'S','h07-04':'HS',
 'h07-06':'S','h07-10':'S','h08-03':'H','h08-10':'V','h09-01':'QHK','h10-04':'S','h10-05':'S','h10-06':'S',
 'h10-07':'S','h10-09':'S','h10-10':'S','h10-11':'S','h10-12':'S','h11-01':'VEH','h11-03':'QA','h11-04':'A',
 'h11-07':'M','h12-04':'V','h12-07':'VM','h12-08':'V','h12-09':'V','h13-01':'HQ','h13-02':'S','h13-03':'S',
 'h13-05':'S','h13-06':'V','h13-09':'VQ','h13-10':'S','h13-11':'AQ','h13-12':'H','h14-07':'S',
 'h14-10':'V','h14-11':'V','h14-12':'V','h15-01':'VH','h15-02':'VH','h15-03':'VH','h15-04':'SHV','h15-05':'SH',
 'h15-06':'H','h15-07':'VH','h15-08':'V','h15-09':'V','r01-01':'SA','r01-02':'AS','r01-03':'A','r01-04':'V',
 'r01-07':'SA','r01-08':'AH','r01-09':'H','r01-11':'Q','r02-04':'QEK','r02-06':'S','r02-07':'VE','r02-09':'E',
 'r03-01':'HV','r03-02':'VA','r03-04':'HM','r03-05':'SM','r03-07':'S','r03-10':'H','r04-01':'SH','r04-04':'V',
 'r04-05':'MV','r04-06':'MV','r04-07':'M','r04-08':'SM','r04-09':'V','r04-10':'AE','r04-11':'E','r04-12':'H',
 'r05-02':'M','r05-09':'V',
}

# Long wordless stretches (30 s or more) that a card places in a named scene.
# (id, seconds, start second or None, kind, short label)
# kinds: SPECTACLE (performance, dance, transformation, ritual set piece, festival, sport: music carries)
#        ACTION (fight or chase without talk)   SCENERY (scenery, travel, arrival, everyday process)
#        LOSS (death, funeral, aftermath)       DREAD (scare build, night, stalking, held breath)
#        CURE (a rite or cure carried out in quiet)  MONTAGE   THINK (search, a clue, a breath before the last act)
SILENCES = [
 ('g02-01', 58, 1152, 'SPECTACLE', 'the band plays for the lead'),
 ('g02-04', 107, 1145, 'SCENERY', 'outing under the cherry tree'),
 ('g02-04', 145, 0, 'SCENERY', 'wordless arrival in the village'),
 ('g02-07', 75, 153, 'SCENERY', 'solo camper sets up'),
 ('g02-08', 64, 1077, 'SCENERY', 'quiet before the sunrise image'),
 ('g04-07', 53, None, 'ACTION', 'comic chase to the cafe'),
 ('g07-01', 107, 1193, 'MONTAGE', 'labour montage'),
 ('g08-03', 79, 449, 'SPECTACLE', 'the class hums the tune together'),
 ('g10-01', 60, 1197, 'SPECTACLE', 'the dead wake to the music'),
 ('g11-01', 30, None, 'ACTION', 'climax fight in a silent stretch'),
 ('g12-07', 86, 0, 'SCENERY', 'wordless opening in an empty world'),
 ('g12-07', 63, 673, 'SCENERY', 'night sky before a segment card'),
 ('g13-04', 49, None, 'CURE', 'the banquet'),
 ('g13-06', 50, None, 'CURE', 'the listening cure in the snow'),
 ('g14-02', 56, None, 'LOSS', 'the guardian dies'),
 ('g17-06', 40, 705, 'DREAD', 'night scene'),
 ('g17-07', 51, 1146, 'ACTION', 'wordless climax, the pair against the flock'),
 ('g17-08', 35, 1044, 'ACTION', 'action climax'),
 ('g17-09', 116, 427, 'SCENERY', 'overnight scene'),
 ('g18-07', 45, None, 'DREAD', 'quiet library before the scare'),
 ('g18-09', 46, 1190, 'ACTION', 'capture sequence'),
 ('g20-02', 58, None, 'LOSS', 'quiet beat in the escape'),
 ('g21-07', 78, 189, 'SCENERY', 'cab ride under a radio song'),
 ('g22-03', 25, 947, 'THINK', 'breath before the last act'),
 ('g22-06', 98, 789, 'SPECTACLE', 'festival or boat-building, music-led'),
 ('g22-06', 56, 1200, 'SPECTACLE', 'the launch'),
 ('g24-03', 43, 791, 'ACTION', 'the rival shows her power'),
 ('g25-06', 90, 644, 'MONTAGE', 'training montage'),
 ('g25-09', 95, 1000, 'SPECTACLE', 'wordless sport sequence'),
 ('h01-04', 59, 0, 'DREAD', 'near-silent horror on the television'),
 ('h02-01', 35, 1211, 'SPECTACLE', 'transformation and rescue dance'),
 ('h02-02', 47, None, 'SPECTACLE', 'the dance that frees the shard'),
 ('h02-04', 47, 1112, 'SPECTACLE', 'stock transformation sequence'),
 ('h02-05', 48, 192, 'SPECTACLE', 'stock transformation sequence'),
 ('h02-06', 48, 244, 'SPECTACLE', 'stock transformation sequence'),
 ('h02-10', 83, 872, 'SPECTACLE', 'the arena rises, choir'),
 ('h02-11', 141, 897, 'SPECTACLE', 'the arena set piece, choir'),
 ('h02-12', 54, 1153, 'SPECTACLE', 'the ball dance'),
 ('h03-01', 43, 1121, 'SPECTACLE', 'band song over the heist'),
 ('h03-03', 322, 902, 'SPECTACLE', 'the concert'),
 ('h04-02', 66, 974, 'ACTION', 'chase before the climax'),
 ('h04-03', 34, 125, 'SCENERY', 'establishing hold after the song'),
 ('h05-02', 48, None, 'SCENERY', 'walk in near silence to the wall'),
 ('h05-05', 90, 1295, 'THINK', 'the last clue by picture alone'),
 ('h06-06', 70, 1170, 'LOSS', 'after the reveal, the mood lands'),
 ('h07-01', 57, None, 'ACTION', 'the poison fight'),
 ('h07-04', 61, 869, 'LOSS', 'a death'),
 ('h07-04', 86, 1222, 'LOSS', 'a death'),
 ('h10-04', 20, 742, 'THINK', 'the logic is thought through'),
 ('h10-07', 45, None, 'SCENERY', 'silent walking and travel'),
 ('h10-09', 52, 1010, 'SCENERY', 'a dream and a walk'),
 ('h10-10', 78, 877, 'LOSS', 'the cremation'),
 ('h10-11', 41, None, 'SCENERY', 'quiet walks, work montage'),
 ('h11-01', 44, None, 'DREAD', 'the first night walk'),
 ('h13-02', 32, None, 'ACTION', 'the chase'),
 ('h13-03', 26, None, 'ACTION', 'the cliff approach'),
 ('h13-10', 43, None, 'ACTION', 'closing bicycle chase'),
 ('h15-04', 47, 0, 'DREAD', 'almost wordless cold open'),
 ('h07-10', 150, 0, 'SCENERY', 'the lead wakes with no memory'),
 ('h09-01', 46, 0, 'SCENERY', 'almost wordless morning'),
 ('g09-01', 90, 0, 'DREAD', 'the dream of a wrecked city'),
 ('r01-02', 49, None, 'SPECTACLE', 'festival walk and fireworks'),
 ('r01-07', 50, None, 'SCENERY', 'water, birds, gentle music'),
 ('r02-06', 53, 870, 'ACTION', 'pure action in the war parody'),
 ('r03-05', 63, 396, 'SCENERY', 'song-driven mood sequence'),
 ('r04-01', 105, 127, 'ACTION', 'wordless fight'),
 ('r04-08', 61, 797, 'DREAD', 'night work'),
 ('g20-05', 30, None, 'CURE', 'the circle scene (several 10 s silences)'),
 ('g23-05', 30, None, 'DREAD', 'held breath at the broadcast'),
]

# How the story hands over to the ending song, where a card says it.
# kinds: CUT_ON_LINE (the song starts right after the last spoken line)
#        HELD_SILENCE (a wordless image or a quiet beat, then the song)
#        SONG_OVER_SCENE (the song starts under the last scene)
#        NO_ED_OR_OP_AS_ED (the ending song is dropped, or the opening song closes the episode)
#        CARD (a title card is the last image, then the song)
ED_HANDOVER = {
 'g09-02':'CUT_ON_LINE','g09-03':'CUT_ON_LINE','h03-08':'CUT_ON_LINE','h03-09':'CUT_ON_LINE','h05-03':'CUT_ON_LINE',
 'h15-01':'CUT_ON_LINE','h15-03':'CUT_ON_LINE','h15-05':'CUT_ON_LINE','h15-06':'CUT_ON_LINE','h15-07':'CUT_ON_LINE',
 'g23-06':'CUT_ON_LINE','h01-04':'CUT_ON_LINE','r04-01':'CUT_ON_LINE','h04-07':'CUT_ON_LINE','h01-02':'CUT_ON_LINE',
 'g08-07':'CUT_ON_LINE','g14-01':'CUT_ON_LINE','g07-02':'CUT_ON_LINE','g08-11':'CUT_ON_LINE','g25-06':'CUT_ON_LINE',
 'h07-04':'CUT_ON_LINE','h09-01':'CUT_ON_LINE','h15-02':'CUT_ON_LINE',
 'g02-06':'HELD_SILENCE','g11-09':'HELD_SILENCE','h05-01':'HELD_SILENCE','h05-05':'HELD_SILENCE','r04-07':'HELD_SILENCE',
 'g13-10':'HELD_SILENCE','r03-02':'HELD_SILENCE','h10-06':'HELD_SILENCE','h15-04':'HELD_SILENCE','g23-03':'HELD_SILENCE',
 'g02-07':'SONG_OVER_SCENE','g13-11':'SONG_OVER_SCENE','g14-02':'SONG_OVER_SCENE','g08-03':'SONG_OVER_SCENE','g07-01':'SONG_OVER_SCENE',
 'h03-10':'NO_ED_OR_OP_AS_ED','g20-07':'NO_ED_OR_OP_AS_ED','g24-01':'NO_ED_OR_OP_AS_ED','h06-10':'NO_ED_OR_OP_AS_ED',
 'h07-01':'NO_ED_OR_OP_AS_ED','r04-12':'NO_ED_OR_OP_AS_ED','g04-10':'NO_ED_OR_OP_AS_ED',
 'h11-01':'CARD','g16-04':'CARD','g10-01':'CARD',
}

# How the cold open of episode 1 ends, where the card names its last beat.
# LINE: a spoken line (vow, premise sentence, tagline, punchline, cry). EVENT: an event, reveal or shock image.
# CARD: a title card, time-jump card or text card.
AVANT_END = {
 'g02-04':'LINE','g02-01':'LINE','g19-04':'LINE','h08-10':'LINE','h15-07':'LINE','h02-07':'LINE','g01-01':'LINE',
 'h12-07':'LINE','g20-04':'LINE','h15-04':'LINE','g14-01':'LINE','h14-01':'LINE','h13-01':'LINE','h11-07':'LINE',
 'g16-04':'LINE','g14-04':'LINE','g08-10':'LINE','g11-04':'LINE','g13-04':'LINE','g13-07':'LINE','h01-07':'LINE',
 'h02-01':'LINE','h02-04':'LINE','h06-07':'LINE','h09-07':'LINE','h13-07':'LINE','g25-04':'LINE','g25-07':'LINE',
 'g22-04':'LINE','g26-07':'LINE','h05-10':'LINE','r01-07':'LINE','h13-10':'LINE','g09-04':'LINE',
 'g07-01':'EVENT','g09-01':'EVENT','g09-10':'EVENT','g10-04':'EVENT','h15-01':'EVENT','g01-07':'EVENT','h06-01':'EVENT',
 'h06-04':'EVENT','g23-01':'EVENT','g10-01':'EVENT','h05-07':'EVENT','r03-07':'EVENT','g08-07':'EVENT','h09-01':'EVENT',
 'r02-07':'EVENT','h01-01':'EVENT','g16-10':'EVENT','r01-10':'EVENT','h04-04':'EVENT','h04-01':'EVENT',
 'g07-10':'CARD','g02-10':'CARD','g19-10':'CARD','r03-01':'CARD','g12-07':'CARD','g09-07':'CARD','g15-10':'CARD',
 'r03-04':'CARD','g20-10':'CARD','h03-10':'CARD','h15-10':'CARD','h07-04':'CARD','g08-01':'CARD','h08-07':'CARD',
 'g11-07':'CARD','h01-10':'CARD','r02-10':'CARD',
}

# Break (eyecatch, chapter or intermission) position in seconds where a card gives a time.
BREAK_AT = {
 'g19-01':615,'g19-02':615,'g19-03':615,'g19-10':694,'g11-10':698,'g11-11':712,'g11-12':709,'h01-07':748,'h01-08':758,
 'h04-04':720,'r02-04':727,'r02-07':655,'r02-09':664,'g16-05':556,'g16-06':816,'g02-04':695,'g02-07':787,'g02-08':681,
 'g02-09':717,'r04-10':629,'r04-11':870,'r04-12':700,'g02-01':690,'g02-10':720,'h04-11':780,
}
