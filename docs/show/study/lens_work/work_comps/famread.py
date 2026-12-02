# Reading-based family for each of the 68 comp series (episode 1). A = hides, the turn is the hook (Aw warned audience, Ab blind);
# B = on the table at once and played for comedy; S = dark shown early and played straight; N = no dark.
FAM = {
 'Squid Girl':'B','Puella Magi Madoka Magica':'Aw','School-Live!':'Ab','Higurashi: When They Cry':'Ab','Made in Abyss':'Aw',
 'Zombie Land Saga':'B','Dorohedoro':'B','Wonder Egg Priority':'S','Toilet-Bound Hanako-kun':'B','Kemono Friends':'Ab',
 'Shadows House':'Aw','Tamagotchi!':'N','Kirby: Right Back at Ya!':'B','From the New World':'Aw','Dropkick on My Devil!':'B',
 'Mieruko-chan':'B','Princess Tutu':'Aw','Humanity Has Declined':'Ab','Shiki':'Aw','Another':'Aw','Hell Teacher Nube':'B',
 'The Promised Neverland':'Ab','Summer Time Rendering':'Aw',
 "Hozuki's Coolheadedness":'B','The Devil Is a Part-Timer!':'B','Dandadan':'B','Mob Psycho 100':'B','Soul Eater':'B','Paranoia Agent':'S',
 "Girls' Last Tour":'B',"Natsume's Book of Friends":'B','Mushishi':'S','xxxHolic':'B','Mononoke':'S','Yo-kai Watch':'B',
 'The Morose Mononokean':'B','Erased':'Aw','Odd Taxi':'Ab','Kyousougiga':'S','Welcome to Demon School! Iruma-kun':'B',
 'The Demon Girl Next Door':'B','Mawaru Penguindrum':'Aw','Sarazanmai':'B','Angel Beats!':'B','Death Parade':'Ab',
 'Magical Girl Raising Project':'Ab','Yuki Yuna Is a Hero':'Ab','Sayonara Zetsubou Sensei':'B','Welcome to the N.H.K.':'B',
 'Arakawa Under the Bridge':'B','Haibane Renmei':'Ab','Dennou Coil':'Ab','Ghost Stories':'B','Ghost Hunt':'B',
 'Dusk Maiden of Amnesia':'Ab','Land of the Lustrous':'B','To Your Eternity':'S','Sonny Boy':'S','Kaiba':'S','Gabriel DropOut':'N',
 'Beastars':'S','Is This a Zombie?':'B','Beelzebub':'B','Nyaruko: Crawling with Love':'B','Panty & Stocking with Garterbelt':'B',
 'Sgt. Frog':'B','Chainsaw Man':'S','Hell Girl':'S',
}
def famof(series):
    key=series.split(' (')[0]
    if key in FAM: return FAM[key]
    for k in FAM:
        if series.startswith(k): return FAM[k]
    raise KeyError(series)
