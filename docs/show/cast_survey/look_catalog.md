| slot (creator row) | stored in | bits | live | hidden | test | catalog file |
|---|---|--:|--:|--:|--:|---|
| Species (`species`) | the hot `species` byte | - | 26 | 0 | 0 | `core/data/parts/catalog/species.txt` |
| Body type (`body`) | gene `body` | 4 | 16 | 0 | 0 | `core/data/parts/catalog/body.txt` |
| Fur patterns (`fur_pattern`) | gene `fur_pattern` | 5 | 25 | 0 | 0 | `core/data/parts/catalog/fur_pattern.txt` |
| Head shape (`head`) | gene `head_shape` | 5 | 24 | 0 | 1 | `core/data/parts/catalog/head.txt` |
| Eyes (`eyes`) | gene `eye_style` | 6 | 48 | 0 | 1 | `core/data/parts/catalog/eyes.txt` |
| Pupils (`pupil`) | gene `pupil` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/pupil.txt` |
| Eye whites (`sclera`) | gene `sclera` | 4 | 16 | 0 | 0 | `core/data/parts/catalog/sclera.txt` |
| Lashes (`lash`) | look pool `DF_LASH` | - | 4 | 0 | 0 | `core/data/parts/catalog/lash.txt` |
| Eyelids (`lid`) | look pool `DF_LID` | - | 4 | 0 | 0 | `core/data/parts/catalog/lid.txt` |
| Eyeliner (`liner`) | look pool `DF_LINER` | - | 4 | 0 | 0 | `core/data/parts/catalog/liner.txt` |
| Eye bags (`bags`) | look pool `DF_BAGS` | - | 1 | 3 | 0 | `core/data/parts/catalog/bags.txt` |
| Brows (`brows`) | gene `brow_style` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/brows.txt` |
| Nose (`nose`) | gene `nose_style` | 5 | 24 | 0 | 0 | `core/data/parts/catalog/nose.txt` |
| Mouth (`mouth`) | gene `mouth_style` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/mouth.txt` |
| Ears (`ears`) | gene `ears` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/ears.txt` |
| Ear fold (`ear_fold`) | gene `ear_fold` | 3 | 8 | 0 | 0 | `core/data/parts/catalog/ear_fold.txt` |
| Blush (`blush`) | gene `blush_style` | 4 | 16 | 0 | 1 | `core/data/parts/catalog/blush.txt` |
| Freckles (`freckle`) | look pool `DF_FRECKLE` | - | 1 | 3 | 0 | `core/data/parts/catalog/freckle.txt` |
| Moles (`mole`) | look pool `DF_MOLE` | - | 1 | 3 | 0 | `core/data/parts/catalog/mole.txt` |
| Scars (`scar`) | look pool `DF_SCAR2` | - | 1 | 3 | 0 | `core/data/parts/catalog/scar.txt` |
| Hair (`hair`) | gene `hair_style` | 6 | 64 | 0 | 0 | `core/data/parts/catalog/hair.txt` |
| Facial hair (`beard`) | gene `facial_hair` | 4 | 16 | 0 | 0 | `core/data/parts/catalog/beard.txt` |
| Horns (`horns`) | gene `horns` | 5 | 26 | 0 | 0 | `core/data/parts/catalog/horns.txt` |
| Tail (`tail`) | gene `tail` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/tail.txt` |
| Wings (`wings`) | gene `wings` | 5 | 24 | 0 | 0 | `core/data/parts/catalog/wings.txt` |
| Halo (`halo`) | gene `halo` | 4 | 16 | 0 | 0 | `core/data/parts/catalog/halo.txt` |
| Markings (`marking`) | gene `marking` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/marking.txt` |
| Aura (`aura`) | gene `aura` | 5 | 24 | 0 | 0 | `core/data/parts/catalog/aura.txt` |
| Top (`top`) | gene `top` | 6 | 49 | 0 | 0 | `core/data/parts/catalog/top.txt` |
| Outer layer (`outer`) | gene `outer` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/outer.txt` |
| Print (`print`) | gene `pattern` | 5 | 8 | 0 | 0 | `core/data/parts/catalog/print.txt` |
| Bottom (`bottom`) | gene `bottom` | 5 | 12 | 0 | 0 | `core/data/parts/catalog/bottom.txt` |
| Legwear (`legwear`) | gene `legwear` | 4 | 16 | 0 | 0 | `core/data/parts/catalog/legwear.txt` |
| Shoes (`shoes`) | gene `shoes` | 5 | 12 | 0 | 0 | `core/data/parts/catalog/shoes.txt` |
| Hat (`hat`) | gene `hat` | 6 | 36 | 0 | 0 | `core/data/parts/catalog/hat.txt` |
| Hood (`hood`) | look pool `DF_HOOD_HEAD` | - | 1 | 3 | 0 | `core/data/parts/catalog/hood.txt` |
| Glasses (`glasses`) | gene `glasses` | 5 | 5 | 0 | 0 | `core/data/parts/catalog/glasses.txt` |
| Accessory (`accessory`) | gene `accessory` | 5 | 22 | 0 | 0 | `core/data/parts/catalog/accessory.txt` |
| **total: 38 slots** | | | **774** | **15** | **3** | |

**Species** (`species`, core/data/parts/catalog/species.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Human, 1 Imp, 2 Cherub, 3 Ghoul, 4 Skeleton, 5 Slime, 6 Hellhound, 7 Cacoblob, 8 Batling, 9 Robot, 10 Plushie, 11 Ghost, 12 Mummy, 13 Mothkin, 14 Frogling, 15 Bunnykin, 16 Catfolk, 17 Foxkin, 18 Bearkin, 19 Pupkin, 20 Mousekin, 21 Sheepkin, 22 Raccoonkin, 23 Owlkin, 24 Turkey, 25 Animatronic.

**Body type** (`body`, core/data/parts/catalog/body.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Average, 1 Round, 2 Lanky, 3 Stocky, 4 Tiny, 5 Hunched, 6 Buff, 7 Noodle, 8 Pear, 9 Top-Heavy, 10 Athletic, 11 Gangly, 12 Bean, 13 Brick, 14 Willowy, 15 Bobble.

**Fur patterns** (`fur_pattern`, core/data/parts/catalog/fur_pattern.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Tabby Stripes, 2 Leopard Spots, 3 Cow Patches, 4 Dalmatian Dots, 5 Tiger Bands, 6 Bandit Mask, 7 Blaze, 8 Half and Half, 9 Freckle Dust, 10 Brindle, 11 Temple Patches, 12 Brow Star, 13 Heart Patch, 14 Speckles, 15 Zebra Bars, 16 Giraffe Tiles, 17 Eyebrow Dots, 18 Paw Print, 19 Harlequin, 20 Skunk Stripe, 21 Temple Swoops, 22 Camo Blobs, 23 Patch Eye, 24 Checkerboard.

**Head shape** (`head`, core/data/parts/catalog/head.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Round, 1 Oval, 2 Square, 3 Heart, 4 Triangle, 5 Pear, 6 Bean, 7 Skull, 8 Star, 9 Blob, 10 Diamond, 11 Mochi, 12 Lemon, 13 Hexagon, 14 Cloud Head, 15 Acorn, 16 Bell Head, 17 Brick, 18 Teardrop, 19 Shield, 20 Whiskerface, 21 Pumpkin Head, 22 Capsule, 23 Ghost Sheet, 31 M1 Demo Tuft (test).

**Eyes** (`eyes`, core/data/parts/catalog/eyes.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Dot, 1 Round, 2 Anime, 3 Sleepy, 4 Angry, 5 Happy Arc, 6 Cat, 7 Goat, 8 Spiral, 9 Star, 10 Heart, 11 X, 12 Button, 13 Void, 14 Lashes, 15 Droopy, 16 Wide, 17 Squint, 18 Sparkle, 19 Demon Slit, 20 Cross, 21 Hollow, 22 Glow, 23 Compound, 24 Bean, 25 Wide Oval, 26 Teardrop Eyes, 27 Half Moon, 28 Gem Eyes, 29 Dash, 30 Plus Eyes, 31 Smile Cups, 32 Ring Eyes, 33 Starburst, 34 Square Eyes, 35 Peak Eyes, 36 Dagger Eyes, 37 Crescent Eyes, 38 Comma Eyes, 39 Slot Eyes, 40 Chomp, 41 Twin Dots, 42 Lens Flare, 43 Sleepy Slit, 44 Heart Iris, 45 Flame Eyes, 46 Clover Eyes, 47 Bolt Eyes, 63 M1 Demo Eyes (test).

**Pupils** (`pupil`, core/data/parts/catalog/pupil.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Normal, 1 Slit, 2 Pinpoint, 3 Wide, 4 Bar, 5 Heart Pupil, 6 Star Pupil, 7 Diamond Pupil, 8 Cross Pupil, 9 Ring Pupil, 10 Double Dot, 11 Crescent Pupil, 12 Keyhole, 13 Square Pupil, 14 Peak Pupil, 15 Drop Pupil, 16 Flower Pupil, 17 Hourglass, 18 Bow Tie Pupil, 19 Fat Slit, 20 Rect Bar, 21 Needle, 22 Stack, 23 Swirl Pupil, 24 Trio, 25 Teardrop Pupil, 26 X Pupil, 27 Slash, 28 Sparkle Pupil, 29 Wave Pupil, 30 Note Pupil, 31 Eclipse.

**Eye whites** (`sclera`, core/data/parts/catalog/sclera.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Plain, 1 White, 2 Shaded, 3 Big Round, 4 Almond Whites, 5 Tall Oval, 6 Square Whites, 7 Diamond Whites, 8 Top Rim, 9 Lower Rim, 10 Double Ring, 11 Heart Whites, 12 Star Whites, 13 Dark Whites, 14 Bloom Whites, 15 Cat Whites.

**Lashes** (`lash`, core/data/parts/catalog/lash.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Flicks, 2 Wing Lashes, 3 Lower Lashes.

**Eyelids** (`lid`, core/data/parts/catalog/lid.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Heavy Droop, 2 Half-Lidded, 3 Double Crease.

**Eyeliner** (`liner`, core/data/parts/catalog/liner.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Thin Liner, 2 Winged Liner, 3 Waterline.

**Eye bags** (`bags`, core/data/parts/catalog/bags.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 One Line*, 2 Two Lines*, 3 Smudged*.

**Brows** (`brows`, core/data/parts/catalog/brows.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Thin, 2 Thick, 3 Angry, 4 Worried, 5 Unibrow, 6 Arched, 7 Bushy, 8 Dots, 9 Scarred, 10 Flat, 11 Raised, 12 Soft Arc, 13 Rise, 14 Fall, 15 Stub, 16 Long Line, 17 Double, 18 Wedge, 19 Zigzag, 20 Dashes, 21 Broken, 22 Block, 23 Swoop, 24 Curl, 25 Question, 26 Comb, 27 High Float, 28 Sprout, 29 Pips, 30 Crown Brows, 31 Bar and Dot.

**Nose** (`nose`, core/data/parts/catalog/nose.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Dot, 2 Button, 3 Pointy, 4 Round, 5 Piggy, 6 Skull, 7 Hook, 8 Wide, 9 Long, 10 Kitty, 11 Clown, 12 Snub, 13 Beak, 14 Triangle Nose, 15 Heart Nose, 16 Two Dots, 17 Bulb, 18 Cone Nose, 19 Snout, 20 Cat Y, 21 Plaster Nose, 22 Wet Nose, 23 L Nose.

**Mouth** (`mouth`, core/data/parts/catalog/mouth.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Smile, 1 Grin, 2 Flat, 3 Frown, 4 Open, 5 Kitty, 6 Teeth, 7 Shark, 8 Tongue, 9 Smirk, 10 Pout, 11 O, 12 Wavy, 13 Stitched, 14 Beak, 15 Fangy, 16 Drool, 17 Lipstick, 18 Big Grin, 19 Void, 20 Cat Mouth, 21 Zigzag, 22 Slash, 23 Dot Mouth, 24 Toothy Block, 25 Crooked, 26 Wail, 27 Gap Tooth, 28 Grille, 29 Fang Pair, 30 Wobble, 31 Zipper.

**Ears** (`ears`, core/data/parts/catalog/ears.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Normal, 1 None, 2 Pointy, 3 Elf, 4 Cat, 5 Dog, 6 Bat, 7 Fin, 8 Bunny, 9 Fox, 10 Bear, 11 Mouse, 12 Sheep, 13 Floppy Pup, 14 Owl Tufts, 15 Raccoon, 16 Disc Ears, 17 Hound Flaps, 18 Studs, 19 Dishes, 20 Leaf Ears, 21 Fin Pair, 22 Bolt Ears, 23 Heart Ears, 24 Cable Ears, 25 Fan Ears, 26 Jug Ears, 27 Goblin Droop, 28 Tuft Cat, 29 Ripples, 30 Clouds, 31 Horns Up.

**Ear fold** (`ear_fold`, core/data/parts/catalog/ear_fold.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Upright, 1 Tip Fold, 2 Half Lop, 3 Full Lop, 4 Left Down, 5 Right Down, 6 Both Down, 7 Crumpled.

**Blush** (`blush`, core/data/parts/catalog/blush.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Round, 1 Slashes, 2 Wide Round, 3 Dots, 4 Low Bar, 5 Soft Oval, 6 Tall Oval, 7 Twin Bars, 8 Heart Cheek, 9 Twinkle Cheek, 10 Ring Cheek, 11 Trio Dots, 12 Smear, 13 Diamond Cheek, 14 Plus Cheek, 15 Flush, 31 M1 Demo Blush (test).

**Freckles** (`freckle`, core/data/parts/catalog/freckle.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Sparse Cheeks*, 2 Nose Band*, 3 Heavy*.

**Moles** (`mole`, core/data/parts/catalog/mole.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 By the Mouth*, 2 Under the Eye*, 3 Cheek*.

**Scars** (`scar`, core/data/parts/catalog/scar.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Cheek Slash*, 2 Eye Scar*, 3 Nose Scar*.

**Hair** (`hair`, core/data/parts/catalog/hair.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Bald, 1 Buzz, 2 Short, 3 Spiky, 4 Mohawk, 5 Bob, 6 Long, 7 Ponytail, 8 Twintails, 9 Bun, 10 Afro, 11 Curly, 12 Mullet, 13 Emo Fringe, 14 Pompadour, 15 Braids, 16 Side Shave, 17 Wild, 18 Locs, 19 Pigtails, 20 Hime, 21 Wavy, 22 Bowl, 23 Liberty Spikes, 24 Slicked, 25 Messy, 26 Odango, 27 Drills, 28 Flame, 29 Tentacles, 30 Slime Drip, 31 Crown Braid, 32 Pixie, 33 Shag, 34 Space Buns, 35 Top Knot, 36 Braid Pair, 37 Curtains, 38 Beehive, 39 Bouffant, 40 Rattail, 41 Fauxhawk, 42 Undercut, 43 Bubble Pony, 44 Side Pony, 45 Half Up, 46 Victory Rolls, 47 Pageboy, 48 Flip, 49 Mop Top, 50 Cloud Puff, 51 Cat Tufts, 52 Icicle Spikes, 53 Waterfall, 54 Pom Tufts, 55 Bedhead, 56 Lampshade, 57 Spiral Curls, 58 Crescent Sweep, 59 Mini Mohawk Row, 60 Fringe Curtain, 61 Wisp Ponytail, 62 Long Droop, 63 Star Spikes.

**Facial hair** (`beard`, core/data/parts/catalog/beard.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Stubble, 2 Mustache, 3 Goatee, 4 Full Beard, 5 Handlebar, 6 Mutton Chops, 7 Wizard, 8 Chin Puff, 9 Chinstrap, 10 Van Dyke, 11 Horseshoe, 12 Braided Beard, 13 Pencil Stache, 14 Sea Captain, 15 Cloud Beard.

**Horns** (`horns`, core/data/parts/catalog/horns.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Nubs, 2 Ram, 3 Bull, 4 Devil, 5 Unicorn, 6 Antlers, 7 Goat, 8 Oni, 9 Spiral, 10 Broken, 11 Crown Spikes, 12 Antennae, 13 Tall Devil, 14 Many, 15 Halo Horns, 16 Candy Cane Hooks, 17 Stair Horns, 18 Trident Prongs, 19 Rhino Nub, 20 Bone Fork, 21 Flame Tips, 22 Leaf Sprouts, 23 Lollipop Swirls, 24 Crescent Moons, 25 Imp Tips.

**Tail** (`tail`, core/data/parts/catalog/tail.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Devil, 2 Cat, 3 Fox, 4 Lizard, 5 Bunny, 6 Spiked, 7 Tentacle, 8 Skeletal, 9 Flame, 10 Bear Nub, 11 Waggy Pup, 12 Mouse, 13 Sheep Puff, 14 Ringed Raccoon, 15 Feather Fan, 16 Squirrel Plume, 17 Pig Curl, 18 Scorpion, 19 Spade Tail, 20 Zigzag Tail, 21 Pompom Rope, 22 Fish Fin, 23 Dino Plates, 24 Ghost Wisp, 25 Bow Tail, 26 Looped Tail, 27 Chain Tail, 28 Skunk Plume, 29 Candy Cane Tail, 30 Beaver Paddle, 31 Twin Tails.

**Wings** (`wings`, core/data/parts/catalog/wings.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Bat, 2 Angel, 3 Butterfly, 4 Bone, 5 Fly, 6 Dragon, 7 Tiny Bat, 8 Mech, 9 Flame, 10 Cherub Mini, 11 Moth, 12 Raven, 13 Dragonfly, 14 Paper Wings, 15 Balloon Wings, 16 Leaf Wings, 17 Jet Fins, 18 Cloud Puffs, 19 Heart Wings, 20 Stained Glass, 21 Crystal Shards, 22 Ribbon Streamers, 23 Parasol Wings.

**Halo** (`halo`, core/data/parts/catalog/halo.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Halo, 2 Broken Halo, 3 Flame Ring, 4 Stars, 5 Thorns, 6 Double Ring, 7 Heart Halo, 8 Square Halo, 9 Neon Glitch, 10 Flower Ring, 11 Saturn Ring, 12 Vinyl Record, 13 Candle Crown, 14 Cloud Wisp, 15 Orbit Ring.

**Markings** (`marking`, core/data/parts/catalog/marking.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Stripes, 2 Spots, 3 Tribal, 4 Skull Paint, 5 Cheek Hearts, 6 Stitches, 7 Cracks, 8 Star Freckles, 9 Clown, 10 Eyeliner, 11 Third Eye, 12 Pentagram, 13 Tears, 14 Patches, 15 Scales, 16 Fur Muzzle, 17 Fur Belly, 18 Fur Socks, 19 Fur Mask, 20 Tabby, 21 Calico, 22 Tipped Ears, 23 Moon Mark, 24 Temple Rings, 25 Diamond Brow, 26 Whisker Marks, 27 Sprinkles, 28 Plaster, 29 Tally Marks, 30 Flame Brow, 31 Rune Row.

**Aura** (`aura`, core/data/parts/catalog/aura.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Sparkles, 2 Flames, 3 Flies, 4 Hearts, 5 Smoke, 6 Bubbles, 7 Glitch, 8 Orbit Dots, 9 Rain Cloud, 10 Music Notes, 11 Snowflakes, 12 Star Ring, 13 Sleepy Zzz, 14 Spirit Wisps, 15 Petals, 16 Fireflies, 17 Circling Bats, 18 Falling Leaves, 19 Question Marks, 20 Sweat Drops, 21 Floating Eyes, 22 Confetti, 23 Embers.

**Top** (`top`, core/data/parts/catalog/top.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 T-Shirt, 2 Hoodie, 3 Tank Top, 4 Sweater, 5 Suit, 6 Dress, 7 Robe, 8 Armor, 9 Leather Jacket, 10 Overalls, 11 Kimono, 12 Lab Coat, 13 Crop Top, 14 Sweater Vest, 15 Cloak, 16 Band Tee, 17 Priest, 18 Nurse, 19 Maid, 20 Spacesuit, 21 Plate Armor, 22 Hazmat, 23 Pajamas, 24 Pageant Sash, 25 Breton Stripes, 26 Turtleneck, 27 Polo, 28 Henley, 29 V-Neck Tee, 30 Sailor Top, 31 Peter Pan Blouse, 32 Ruffle Blouse, 33 Tracksuit Top, 34 Jersey, 35 Star Tee, 36 Heart Tee, 37 Pocket Tee, 38 Tunic, 39 Waistcoat Shirt, 40 Fisherman Knit, 41 Rugby Shirt, 42 Bib Shirt, 43 Raglan Tee, 44 Lace-Up Top, 45 Sequin Top, 46 Hawaiian Shirt, 47 Scrubs, 48 Cheer Top.

**Outer layer** (`outer`, core/data/parts/catalog/outer.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Open Cardigan, 2 Poncho, 3 Apron, 4 Puffer Vest, 5 Denim Jacket, 6 Raincoat, 7 Trench Coat, 8 Varsity Jacket, 9 Bomber, 10 Shawl, 11 Short Cape, 12 Lab Smock, 13 Overall Bib, 14 Bolero, 15 Suspenders, 16 Cross Harness, 17 Tabard, 18 Fur Stole, 19 Ruff Cape, 20 Blanket Wrap, 21 Tool Vest, 22 Life Vest, 23 Haori, 24 Long Cape, 25 Chef Jacket, 26 Letter Vest, 27 Fringe Vest, 28 Shrug, 29 Pauldrons, 30 Tinsel Boa, 31 Starry Mantle.

**Print** (`print`, core/data/parts/catalog/print.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Solid, 1 Stripes, 2 Polka Dots, 3 Plaid, 4 Flames, 5 Skulls, 6 Hearts, 7 Camo.

**Bottom** (`bottom`, core/data/parts/catalog/bottom.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Pants, 2 Shorts, 3 Skirt, 4 Long Skirt, 5 Ripped Jeans, 6 Cargo, 7 Leggings, 8 Kilt, 9 Tutu, 10 Sweats, 11 Robe.

**Legwear** (`legwear`, core/data/parts/catalog/legwear.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Knee Socks, 2 Thigh Highs, 3 Striped Socks, 4 Leg Warmers, 5 Tights, 6 Argyle Tights, 7 Ankle Socks, 8 Shin Wraps, 9 Polka Tights, 10 Striped Tights, 11 Ruffle Socks, 12 Shin Guards, 13 Spats, 14 Pom Socks, 15 Ankle Bows.

**Shoes** (`shoes`, core/data/parts/catalog/shoes.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 Barefoot, 1 Sneakers, 2 Boots, 3 Sandals, 4 Heels, 5 Clogs, 6 Combat Boots, 7 Slippers, 8 Hooves, 9 Rollerskates, 10 Platforms, 11 Claws.

**Hat** (`hat`, core/data/parts/catalog/hat.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Cap, 2 Beanie, 3 Top Hat, 4 Witch Hat, 5 Crown, 6 Propeller, 7 Cowboy, 8 Beret, 9 Marine Helmet, 10 Horned Helmet, 11 Bunny Ears, 12 Cat Ears, 13 Headphones, 14 Bandana, 15 Chef Hat, 16 Party Hat, 17 Nun Veil, 18 Fez, 19 Flower Crown, 20 Tiara, 21 Skull Cap, 22 Traffic Cone, 23 Bucket, 24 Gumdrop Hat, 25 Stovepipe, 26 Sun Bonnet, 27 Pillbox, 28 Starry Wizard, 29 Captain's Cap, 30 Bow Beret, 31 Garden Sun Hat, 32 Bell Crown, 33 Tricorn, 34 Lantern Helmet, 35 Lure Bucket.

**Hood** (`hood`, core/data/parts/catalog/hood.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Pushed Back*, 2 Hood Up*, 3 Drawstrings*.

**Glasses** (`glasses`, core/data/parts/catalog/glasses.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Round Frames, 2 Square Frames, 3 Half-Rim, 4 Cat-Eye.

**Accessory** (`accessory`, core/data/parts/catalog/accessory.txt). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo.
0 None, 1 Glasses, 2 Sunglasses, 3 Monocle, 4 Eyepatch, 5 Mask, 6 Bowtie, 7 Cross Necklace, 8 Skull Necklace, 9 Scarf, 10 Bandages, 11 Earrings, 12 Nose Ring, 13 Pacifier, 14 Gas Mask, 15 Cape, 16 Backpack, 17 Rosary, 18 Chains, 19 Teddy, 20 Explorer Satchel, 21 Pearl Necklace.
