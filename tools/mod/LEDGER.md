# SDD ledger — plan: reconstructed Krabby plan (original plan file was lost with the old container)
Steps: 1 verify build, 2 test additions, 3 save room, 4 convert Krabby, 5 place on Beach, 6 voice, 7 apple/Pester Ball, 8 scoring/album/report, 9 deliver ROM; then one independent review.

Ruling: work from the nine steps in the session summary — written plan/design not in container, Drive or repos — cost if wrong: details of the approved design may differ; tell the user.
Task 1: complete (unmodified rebuild byte-identical; boots to title in mupen64plus)
Ruling: Krabby's movement follows the anime where it can be studied (user request 2026-12-30) — Stadium has no walk clip, so a sideways walk is made by hand — cost if wrong: re-author clips.
Movement facts from Pokedex text (search results, not episode viewing): sideways walk, pincers for balance; burrows in sand; foams when threatened.
Open: anime video sites blocked by network policy; Krabby voice clip missing.
Ruling: Stadium clips are kept as Krabby's main animation set; only what Stadium lacks (sideways walk) is hand-made, guided by the anime — user 2026-12-30: "Still use some of stadiums animations for them" — cost if wrong: swap clips in one table.
Finding: Stadium's and Snap's joint matrices are the same (row vectors, scale*RPY*translate; 65536 = 2 pi), so clips convert 1:1.
Task 4 (part): converter tools/stadium_import/convert.py + tests; clips as linear keys (cubic keys were bigger). Clip 0 = 1 (same data).
Ruling: clips used: 1 idle, 2 claw display (happy/apple), 5 hurt (hit), 4 faint (Pester Ball); 3 (lunge) left out for size — cost if wrong: add it back, ~14 KB.
Finding: photo screens' heaps all end at window_VRAM 0x80369F80; Beach heap 0x801B0310..0x802C40A0. Title screen attract mode plays the Beach.
REQUIREMENT (user 2026-12-30): "have there be 2 mounds of sand along the first beach line. When you throw a [P]ester ball at them Krabby will dig itself up from the mound and begin walking around". Replaces the earlier simple Beach placement and the Pester Ball reaction while buried.
Ruling: one Krabby under each mound (two in all) — wording fits either; two mounds each worth a throw — cost if wrong: make one mound empty.
Ruling: only a Pester Ball digs him up; apples on a mound do nothing to it — literal reading — cost if wrong: one table row.
Note: Pester Balls are unlocked later than the first Beach visit, so Krabby is a return-visit Pokemon.
Task 2 (part): tools/build.sh [test] (test copy starts on the Beach), tools/finish_rom.py (+tests), tools/ram.py. Normal build still byte-identical with the switch in the source.
Finding: Beach heap 323260 used of 1129872, steady over 20 s. 
Ruling: Krabby's block is linked once at 0x80251000 (above every photo screen's VRAM_END, max 0x80250950); the Beach heap ends there, photo screens' heaps start after it — cost if wrong: a screen runs out of heap (PANIC); must measure each photo screen.
CORRECTION: the 323260-byte Beach heap figure is from a frozen test run; not valid until re-measured in a running level.
RULE (found by two crashes): no symbol of the original game may move, in any segment (raw bins hold absolute addresses, the Beach's height map too). tools/check_moves.py enforces it. New code and data live only in the Krabby segment; edits to original files must keep every function's size.
Task 2: Beach test ROM runs (no fault). VALID heap figure: 487056 used, up to 0x802271A0, steady between 11 s and 25 s; 171 KB left under 0x80251000.
USER 2026-12-30: when Krabby is in, send a test ROM with EVERYTHING UNLOCKED (all courses, items, dash engine).
Ruling: a Pester Ball bursting within 150 units (1.5 m) of a heap opens it too, not only a direct hit - the heaps are small and the car moves - cost if wrong: one table row.
2026-12-30 Task 4+5: DONE in the emulator (scratchpad r7): two heaps on the first shoreline ((-5,12) and (-10.5,21.5) m), a Pester Ball bursts one, Krabby digs out. Segment krabby at 0x80251000 (0x1AC60 bytes), 0 original symbols moved. Beach loads him through func_8009B40C (a kiosk self-test cartridges never run).
tools: try.sh (play a script), unlock.py (all courses/items), pokemon_state.py, ground.py.
2026-12-30: Krabby walks (two prototypes were missing: floats arrived as garbage; try.sh now fails on that IDO warning for our files).
Ruling: Krabby's block moved to 0x80271000 (was 0x80251000: only 16,892 bytes of Beach heap left late in the level). Now 149 KB free in the Beach at its fullest seen, about 130 KB for the photo screens (779,176 seen used) - cost if wrong: PANIC when a heap runs out.
Measured: the emulator (Rice) never writes the picture to RDRAM, so NO Pokemon is ever recognised in a photo, in the untouched original either (6 photos, 0 recognised). CORRECTED: with the accurate plugins (plugins/, EMU_GFX + EMU_RSP) recognition works, so scoring is checked in the emulator.
Krabby and heaps have flags 0 (no POKEMON_FLAG_4): photos of him count as "no Pokemon" until step 8 (scoring) is built. STEP 8 MUST SET FLAG_4 (and look up FLAG_1/20).
Test ROM sent: unlocked-build/snap-krabby-unlocked.z64 (build.sh unlocked -> unlock.py -> finish_rom.py). Unlock is baked into the ROM, not the save.
2026-12-30 Step 8 (scoring, album, report, gallery, credits, save): DONE in the emulator with accurate plugins; not on Project64.
Ruling: heaps are photo object 152, so they show in saved photos but count as no Pokemon - cost if wrong: one number.
Ruling: the report is complete at 64 species, not 63 - cost if wrong: one number.
Ruling: pose scores: claws up 1300, digging out 1000, hurt/faint 800, idle/walk by the game's own facing rule - cost if wrong: one table.
Ruling: Krabby's saved report photo keeps 2 Pokemon and no thrown items/smoke (only 92 spare bytes in the save) - cost if wrong: a new save layout.
Ruling: the kiosk printing screen (AA18E0) is not adapted: cartridges never run it - cost if wrong: Krabby missing from a printed sticker.
Found and fixed: the credits ran out of memory with Krabby's block loaded; their 0x78000 text heap now sits below his block. Checked beside the original with a 63-slot save (tools/save.py, scene.py, threads.py).
Checked: 0 symbols moved; report after a cold start (5 kinds, 10100); Continue; the same save in the untouched original; album; gallery; end screen. Free memory: gallery 132,800, report/album ~149,000, credits ~167,000.
Not checked: his apple/eating pose score, a second Pester Ball's pose score, real Project64.
2026-12-30 Step 6 (voice): DONE. Clip re-downloaded from Modrinth (user approved the hosts; sha512 checked). 34,038 bytes on the cartridge, records behind the photo buffer (permanent), sounds 398 "Krabby!" and 399 the whole clip, which were silent.
Ruling: full call when he digs out; one "Krabby!" when he raises his claws or is hit; the same, lower, when knocked out by a Pester Ball - cost if wrong: one line each in krabby.c.
Ruling: the clip is evened out in loudness to sit with the other cries - cost if wrong: LEVEL in krabby_voice.py.
Checked by correlating a recording of the game with the clip: 0.60 and 0.81 with the voice, at most 0.09 without. Not listened to by a person; not on Project64.
2026-12-31 Ponyta + room for more: added Pokemon live in one block at 0x80400000 (Expansion Pak), loaded once at boot by addedLoad (src/sys/dma.c, in the room of a dead unpacker). Cartridge 32 MB. 0 original symbols moved.
Ruling: without the Expansion Pak a message screen stops the game - cost if wrong: the mod can't run on 4 MB. THE SCREEN HAS NOT BEEN SEEN: mupen64plus ignored Core[DisableExtraMem]=1 here.
Ruling: added species' report photos take the album's last page (11 a place; Krabby stays at 0x1F2A4), so the album holds 54, not 60 - cost if wrong: a new save layout.
Ruling: check_moves.py ignores func_80003530, which nothing calls and whose room addedLoad has - cost if wrong: a crash in whatever calls it.
Ruling: Ponyta runs 120 units left of its Rapidash on path 1 and 120 right on path 2 (tools/test_ponyta_path.py, limit 80 units above the Rapidash's ground) - cost if wrong: two numbers, sBeside in ponyta.c.
Ruling: Ponyta scale 2.3, drawn with fog, two of them, never faints, ignores the flute - cost if wrong: a line each in ponyta.c.
Fixed: green patches on Ponyta (seam vertices loaded with lighting off); emit.py leaves lighting on. Test in test_convert.py.
Fixed: Camera Check offered 60 album places; now ALBUM_PLACES. Built, NOT yet seen in the emulator.
Seen in the emulator (Volcano test ROM): both Ponytas gallop beside their Rapidash; apples stop the pair and Ponyta waits; Pester Balls burst among them (a direct hit on Ponyta and its hurt/rear clips NOT confirmed); camera check names PONYTA; Oak scores it (220 for a distant one); report 2 kinds, 1270 points.
Learned: throws do nothing unless unlock.py has been run on the test ROM; photo screens are black or garbled without EMU_GFX/EMU_RSP (accurate plugins).
Ruling: an added species' report photo keeps the nearest of its own kind, else the nearest other - cost if wrong: with two Ponyta in view, Rapidash is missing from the report's picture.
Ruling: hidden album photos move to free places at boot and as the Volcano starts, not while Oak stores photos - cost if wrong: one overwritten photo.
Fixed after the review: stale report and gallery lists, gallery limit 68, neigh cut by the new clip, Krabby's eating pose, Oak's lab counting 60 places.
Learned: the photo goes to the Pokemon under the red dot, else to the best visible one, usually the larger: aim down at Ponyta. Not a fault of ours.
2026-12-31 Cubone + quieter Ponyta. Asked for: two come over the hill behind Vileplume when the flute is played for it, watch the dance, then walk about; also if the flute stops while they come; a bonus for a picture of them watching.
Ruling: only a flute played from Vileplume's side (car south of z -20 m) calls them - cost if wrong: HIDDEN_FROM in cubone.c. From behind the hill they would appear out of nothing.
Ruling: the bonus is Oak's own Special (number 13, 1000 points, "CUBONE watching a dance"), for Cubone or Vileplume as the subject, both visible, only while it dances - cost if wrong: DANCE_BONUS and cuboneScore in src/cubone/photo.c.
Ruling: a watching Cubone's pose scores 800 or 1400 from any side: its best place to watch has its back to the car - cost if wrong: pose() in cubone.c.
Ruling: a special picture of Cubone keeps Vileplume in the report's photo, not the other Cubone (room for two) - cost if wrong: the same-Pokemon bonus is missing when Oak compares it later.
Learned: a sound's volume counts squared (half: -12 dB), and the hearing range changes the loudness at any distance. Ponyta: volume 110 to 70, range 30 to 22. Measure with a recording (EMU_AUDIO_DELAY=20).
Learned: Vileplume asleep is not a Pokemon to the camera; so in the original game.
Asked for: the bonus only while they juggle the bone. Now the Cubone itself has to juggle if it is the subject; with Vileplume as the subject, any Cubone in sight.
Asked for: Oak says Cubone is performing with Vileplume. His own "Wow! Isn't this" does not fit it, so this picture has a sentence of its own (addedSpecialWow/What, src/added/photos.c), then "Their performance has a value of 1000pts!".
Asked for: they call out while they juggle. Once a juggle each (CALL_TICK, cubone.c), so about every 3 s; in no numbered test ROM yet - cost if wrong: too much chatter.
2026-12-31 Abra. Asked for: in the "Cave", it teleports in beside Pikachu when a Pester Ball is thrown at Pikachu after it summons Zapdos, inspects it, then hovers around. Zapdos and its Pikachu are only in the Tunnel, so it is there - cost if wrong: ask.
Ruling: only a ball that strikes Pikachu calls it, not one that lands near, nor an apple - cost if wrong: pesteredAfterZapdos in abra.c.
Ruling: struck by a ball or apple itself, it tumbles or faints and then teleports to another place near Pikachu - cost if wrong: abraFlinch, abraFaint.
Asked for: Abra's voice from Hey You, Pikachu! (clip 135), not the anime's. Volume 105, which makes it as loud as the anime clip was at 120.
Ruling: voices are put in for each course, as the four free sound numbers are used up; Abra shares 396 with Ponyta - cost if wrong: two such Pokemon in one course would say the same.
Fixed: Abra's cry as it arrives and after its look was cut off by the next clip (sound category 0; now 1). The recordings before had only its cry when struck. Hearing range 14 to 20, as it hovers 11 to 18 m away - cost if wrong: two numbers in say(), abra.c.
2026-12-31 Beedrill. Asked for: Beedrill fly through the Metapod's part of the River as the car goes through it, at a middling speed.
Ruling: three of them, at 4.5 m a second (the car does 1.3), towards the car and past, then by it again from behind and away - cost if wrong: NUM_BEEDRILL with sPlaces, FLY_SPEED, beedrillWay in beedrill.c.
Ruling: they start once the car is past the rock that hides them (COME_AT); nothing the player does is needed - cost if wrong: one number.
Ruling: a ball that strikes one brings it down for a while, a ball near or an apple only knocks it about; the others fly on - cost if wrong: sAbout in beedrill.c.
Ruling: its voice is the anime's buzz, once every 0.65 s for each, in sound 396; Hey You, Pikachu! has no Beedrill - cost if wrong: the clip and its volume (voice.c).
Learned: Beedrill's joints in Stadium keep their scale to themselves, which Snap's can't. The converter leaves it out: in the hover the body and abdomen no longer swell and shrink (the abdomen is up to 4 % of its size off); the dodge and the faint match Stadium's.
Learned: its wings are the first see-through parts converted; they have to be drawn last (_drawn_order in convert.py).
Asked for: struck by a Pester Ball, a Beedrill falls into the water. It splashes, sinks and is gone for that ride; over a bank it lies there and takes off again - cost if wrong: sink and beedrillFall in beedrill.c. This replaces the ruling that it takes off again.
Ruling: a Beedrill's hit ball is 0.75 m instead of 0.53, so that its wings count too, and one that is stumbling can be struck - cost if wrong: one number, sTumbling.
Asked for: with all three Beedrill hit, a Venonat comes out of the log a hidden Pikachu is in. That is the hollow log near the River's end.
Ruling: hit means struck by the ball itself, each of the three, in the same ride; a ball near or an apple doesn't count - cost if wrong: sHit in beedrill.c.
Ruling: it comes out as the car gets within 21 m, by the end the hidden Pikachu runs out of, then hops between four places on the grass and turns somersaults for the car - cost if wrong: COME_WITHIN, sPlaces in venonat.c.
Fixed: the hit centres of Cubone (1.0 m up, it is 0.85 m tall) and Abra (1.25 m of 1.26) were at the top of them: now at the middle (found with Venonat's, 3 m up). Cubone struck since: it falls. Abra only by a ball near it.
2027-01-01 Tentacruel. Asked for: a whirlpool in the small pool by the Beach's gate; three Pester Balls into it, and a Tentacruel bursts out, decently large.
Ruling: it is 4.3 m tall (the Pokedex has 1.6), and floats there from then on, its face to the car - cost if wrong: TENTACRUEL_SCALE.
Ruling: the car waits 6 s after each ball that lands in the whirlpool, and 11 s after the third; the gate waits too. The pool is in sight for five seconds, a ball takes 1.5 s - cost if wrong: HOLD_BALL, HOLD_SHOW in tentacruel.c.
Ruling: a ball counts within 3.2 m of the middle, once, however often it bounces; apples don't - cost if wrong: REACH.
Ruling: struck, it stumbles or faints and then floats on; it doesn't go under - cost if wrong: struck() in tentacruel.c.
Learned: the whirlpool can't be a hole: the pool is drawn solid. It is a disc with a raised rim; under 10 cm over the water it flickers.
Fixed: the picture hung with six splashes at once (the Beach's list for see-through things was full). Splashes made fewer and the list larger.
2027-01-01 Pidgeotto. Asked for: with the Pester Ball used on both Pidgey that fly at the Meowth near the Beach's end, a Pidgeotto comes down on it as it celebrates and uses Gust; a bonus for a picture of it in the middle of that.
Ruling: what calls it is what makes the Meowth dance in the original: both Pidgey struck, by ball or by apple - cost if wrong: the apple's hit told apart in func_beach_802C8AAC.
Ruling: it comes as the car gets within 7.5 m of the Meowth, where the rock at the bend no longer hides it, and gusts twice - cost if wrong: COME_WITHIN, GUSTS in pidgeotto.c.
Ruling: the Meowth stays down, as after the Pidgey's gust. Pidgeotto then hovers there, and struck it comes up again - cost if wrong: blow(), struck().
Ruling: the bonus is 1000 (the Pidgey's own is 500), for Pidgeotto as the subject, from its wings spread until the wind is over: 2.3 s of each gust - cost if wrong: GUST_BONUS, GUST_FROM, GUST_TO.
2027-01-01 Raichu. Asked for: in the Tunnel, have Pikachu follow Diglett until it turns into Dugtrio, then a Pester Ball at Pikachu makes it evolve into Raichu; Dugtrio turns to face it; Raichu walks around after.
Ruling: "Cave" was taken as the Tunnel, where the Diglett are - cost if wrong: none seen.
Ruling: it counts from the moment a Dugtrio has come up, and stays so when it goes down again; an apple doesn't evolve Pikachu - cost if wrong: raichuHide.
Ruling: every Dugtrio that is up watches Raichu from then on, staying up; with none up the nearest comes up - cost if wrong: raichuDugtrio.
Ruling: its walk is out of Stadium's clip where it is knocked about and walks back, slowed to 0.55 - cost if wrong: WALK_SPEED.
Ruling: it walks only where the car sees it, and never on the track ahead: the car stops for what is there - cost if wrong: goodPlace, clear.
Ruling: no bonus for it: none was asked for - cost if wrong: photo.c.
Fixed: Pidgeotto's place to hit was at its feet; it is now in the middle of its body.
2027-01-01 Spearow. Asked for: in the Cave, three come down with the player as they descend the waterfall, and fly off into the cave out of view.
Ruling: they wheel in front of the car on the way down, so they can be pictured from every side, and go off down the side tunnel the Zubat use, whose bend hides them - cost if wrong: inCircle, spearowWay.
Ruling: they leave one after the other from a car height of 22.5 m, where the cave has come into view - cost if wrong: LEAVE_AT.
Ruling: size as the Beach's Pidgey, 0.65 m; no bonus for it: none was asked for - cost if wrong: SPEAROW_SCALE, photo.c.
Ruling: struck itself, one falls; on a bank it gets up and follows the others, in the water it is gone - cost if wrong: spearowMove.
