# Handoff: Pokémon Snap with added Pokémon

1 January 2027, branch `main`. Everything below is in test ROM 9, but for Raichu, Spearow and Pidgeotto's place to hit.

## The goal

A Pokémon Snap ROM with the 88 Pokémon the original leaves out. Models and most animations come from Pokémon Stadium,
voices from the anime and Hey You, Pikachu!. The ROM has to run in Project64.

## Where it stands

| | State |
|---|---|
| **Krabby**, Beach | Done. Played again from the new memory block: heap, direct hit, eating, photo, report, save. |
| **Room for more** (Expansion Pak memory, save space) | Built. No address of the original game moved. The ROM is 32 MB since Venonat (16 before): it is filled up to the next size a cartridge has. |
| **Ponyta**, Volcano | Done: runs, rears, stumbles, neighs, is photographed, scored, reported and saved. |
| **Cubone**, River | Done: two come over the hill behind Vileplume when the flute reaches it, watch, then walk about. Special picture while one juggles its bone: 1000. |
| **Abra**, Tunnel | Done: comes in beside Pikachu when a Pester Ball strikes it once Zapdos is out, looks it over from three sides, then hovers about. |
| **Beedrill**, River | Done: three fly through under the Metapod as the car gets there, towards it and past, then by it again from behind and away. Struck by a Pester Ball, one falls into the water and is gone. |
| **Venonat**, River | Done: with all three Beedrill struck, it comes out of the hollow log Pikachu hides in, near the end, and hops and somersaults before it. |
| **Tentacruel**, Beach | Done: a whirlpool turns in the pool beside the gate. Three Pester Balls into it, and a Tentacruel 4.3 m tall bursts out and floats there. The car waits meanwhile. |
| **Pidgeotto**, Beach | Done: with both Pidgey near the end knocked out, the Meowth they were after dances, and a Pidgeotto comes down and blows it over with Gust, twice. Special picture during the gust: 1000. |
| **Raichu**, Tunnel | Done: once the Pikachu that follows the Diglett has met a Dugtrio, a Pester Ball makes it evolve: it glows, and a Raichu stands there, then walks about. The Dugtrio turn to it and watch. Not in a test ROM yet. |
| **Spearow**, Cave | Done: three come down the waterfall's shaft with the car, wheeling in front of it, and near the bottom fly off one after the other down the side tunnel the Zubat come from. Not in a test ROM yet. |
| Test ROM 7, everything open | Oak: "CUBONE is performing with VILEPLUME!" |
| Test ROM 8, everything open | Cubone call out while they juggle; Abra; Beedrill; Venonat. 32 MB. |
| Test ROM 9, everything open | Tentacruel and its whirlpool; Pidgeotto and its special picture. 32 MB. |

All 23 host test files and the save test pass. Nothing has been run on Project64 or a real N64.

## Seen in the emulator

Apple and Pester Ball, near (rears, 1200) and direct (stumbles, 800); the neigh in a recording; report, album, gallery;
Krabby in the credits (Ponyta not waited for); save and restart; a save from the mod in the original game (the added
Pokémon are simply missing there); an album of 60 loaded as 54, "The Album is full"; 649 KB free late in the Volcano;
the Expansion Pak screen (needs `DisableExtraMem=1` in the ROM's own entry of a copy of `mupen64plus.ini`, `--datadir`, and
the accurate plugins). The saves used were partly made with `tools/mod/save.py`.

Cubone: the flute kept playing, and stopped while they run in (they arrive and walk about all the same); a flute too short for
Vileplume, and from the far side of the hill (they stay hidden); apple; Pester Ball near (stumbles) and direct (faints);
photos of the dance with Cubone and with Vileplume as the subject (Special 1000 while it juggles, doubled in the middle
of the frame; none while it only stands and watches), and of a Cubone walking about (none); the report; its cry in a recording; 624 KB free late in the River.

Abra: stays hidden on a normal pass, with a ball before Zapdos, a miss, and an apple that hits Pikachu after it; the ball that does call
it; the three looks; hovering round Pikachu until the car has gone; Pester Ball near (tumbles, then teleports) and direct
(faints, then teleports); photos, Oak's score, the album page (Course: Tunnel); its cry in a recording; 686 KB free. Each
course has its own voices in the sound list.

Beedrill: both passes from a ride out of the boot; Pester Ball near and direct (falls into the water, a splash, gone) and apple, the
swarm put at the ball's height in a save state to be hit; photo, "NEW", Oak's score; its buzz on both passes in a recording;
dashing through; Retry (they come again); the ride to the end; 585 KB free while they fly.

Venonat: comes out after three real hits in one ride (the swarm put at the ball's height, one behind the other), stays in with only two; hops, somersault; Pester
Ball near and direct, apple near and direct (it was put before the car in a save state for the ball); photo and Oak's score; its cry in a
recording; 580 KB free. Three hits on their real way have not been played: they fly high and fast, so it takes good aim.

Tentacruel: one ball and two (nothing but a splash, and the car goes on), three (it bursts out); Pester Ball (stumbles or faints) and apple;
photo, "NEW", "This is a fighting pose"; its cry in a recording; Retry while the car is held; balls thrown all the way to the end;
the gate's ending, with and without it; 466 KB free.

Pidgeotto: both Pidgey struck on their real way in four rides with seven aims tried; missed, they blow the Meowth over as ever and it stays hidden.
Its way down, both gusts, the Meowth knocked over; Pester Ball (faints, falls, comes up again) and apple (knocked about); photo, "NEW",
"Wow! Isn't this Gust-using PIDGEOTTO!?!", 1000, doubled in the middle of the frame; none for the Meowth, nor for Pidgeotto before it gusts; its cry in a recording;
Retry during the gust; the ride to the end; Tentacruel called with it there; 466 KB free.

Raichu: the three Diglett photographed in one ride, the ball thrown at Pikachu where it stops for the first Dugtrio, and where it stops for the
next two; the Dugtrio that is up keeps its face to Raichu (0 degrees off), and with none up the nearest comes up; a ball before any Dugtrio and an
apple after it only hurt Pikachu. Raichu walks, rests, stays in sight of the car; Pester Ball near (knocked about) and direct (faints), apple eaten; photo,
"NEW", Oak's score (1000 for the pose); its cry in a recording; Retry; the course left and begun again; the ride to the end; 682 KB free.

Spearow: down with the car in every ride, off into the tunnel and gone past its bend; Pester Ball near and apple (knocked about, and back into the circle), direct
(falls, lies on the bank a while, then flies off after the others; into the water: a splash, and gone); photo, "NEW", Oak's score (1000 for the pose), "same Pokémon" bonus for three;
its cry in a recording; Retry; the course begun again from Oak's lab; the ride to the end; 368 KB free. The fast graphics plugin now and then shows a picture without Pokémon and
buttons, with or without Spearow there; the accurate one never does.

The review found, and these are fixed: old entries left in the report's and gallery's lists after starting a new game (a
crash; fixed but not replayed), hidden album photos lost with room free, the neigh cut off, Krabby's eating pose impossible
to photograph, the gallery's last page one or two short. Also fixed: Oak's lab counted 60 album places.

## Left

- Run it on Project64.
- With all 54 album places full, an old save's six photos past them stay hidden and go one by one as species that keep
  their photo there are added (now Ponyta's, Cubone's, Abra's, Beedrill's, Venonat's, Tentacruel's, Pidgeotto's, Raichu's and Spearow's, all in place 60).
- The next of the 78 missing Pokémon.

The user should be told with the ROM: set Project64's memory to 8 MB, and back up the Snap save first. The album holds 54
pictures instead of 60, because its last page stores the added Pokémon's report photos.

**Ask the user before making a numbered test ROM to send**: they want to gather several changes in one. Builds for our own checks
need no asking and get no number.

## What the code needs that is not in it

- **Pokémon Snap (US) ROM** as `pokemonsnap.z64` in this folder. Never commit it.
- **Pokémon Stadium (US) ROM** and the Stadium tools, `tools_pkm/`, which are not public:
  `export STADIUM_TOOLS=<folder>/tools_pkm`.
- **The voice clips**, from the Modrinth pack `original-anime-cries-for-cobblemon` 1.0.0 (Krabby with volume 0.55; how loud each is played: `src/added/voice.c`). `tools/voice_import/voice.py` turns one into the game's format.
- **Hey You, Pikachu! (US) ROM**, for Abra's voice: `tools/voice_import/hey_you.py <ROM> 135 abra.wav`, then `voice.py`. It holds one standard sound bank (control 0x84F5F0, samples 0x860C80), 310 clips at
  16 kHz; Pokémon are clips 115 to 247. Missing from Snap and in it: Caterpie, Dodrio, Venusaur, Abra, Oddish, Fearow.
- `assets/krabby/`, `assets/ponyta/`, `assets/cubone/`, `assets/abra/`, `assets/beedrill/`, `assets/venonat/`, `assets/tentacruel/`, `assets/pidgeotto/`, `assets/raichu/` and `assets/spearow/` are generated from those and git-ignored. Make them with
  `tools/stadium_import/krabby_files.py`, `ponyta_files.py`, `cubone_files.py`, `abra_files.py`, `beedrill_files.py`, `venonat_files.py`, `tentacruel_files.py`, `pidgeotto_files.py`, `raichu_files.py` and `spearow_files.py` (argument: the output folder), and `voice.py`.
- `uv`, `ninja`, MIPS binutils, `pigment64` (cargo), and once `uv run configure.py --setup`. For the emulator checks: mupen64plus with the angrylion-plus and cxd4 plugins.

## Building

`tools/mod/` holds copies of scripts that expect to sit in a `tools/` folder *next to* this repository:

    work/pokemonsnap/   this repository
    work/tools/         copy of tools/mod/

    tools/build.sh                              # the ROM
    tools/build.sh unlocked                     # then unlock.py and finish_rom.py: the ROM to send
    SCENE=SCENE_VOLCANO tools/build.sh test     # starts in the Volcano; never send this one
    python3 tools/check_moves.py pokemonsnap/build/pokemonsnap.map   # needs baseline/original.map

A build ends with "computed checksum did NOT match". That is expected: it is no longer the original game. Any other
error is real. `baseline/original.map` is the map file of an unmodified build of commit 49e0b80.

## Rules that cost us crashes

- **Nothing of the original game may move**, in any segment: some data holds fixed addresses. Run `check_moves.py` after
  every build. When an edited function shrinks, a pad after it fills the gap; `shifts.py` shows which pad is off.
- New code and data go in `src/added/` and a folder for each Pokémon, which load at 0x80400000. A new folder also goes in
  `configure.py` (`ADDED_DIRS`) and in three places of `tools/mod/build.sh`.
- Declare every function that takes a float. The compiler otherwise passes garbage and says only "No prototype" in
  `ninja.log`.
- In the test ROM, items work only after `unlock.py`. Photo screens draw only with the accurate plugins (`EMU_GFX`,
  `EMU_RSP`).
- Starting a clip stops the Pokémon's sounds of category 0. A cry that has to outlast it needs category 1 (Abra's). A hidden
  Pokémon that appears needs `Pokemon_CalcDistanceToPlayer` before its first sound.
- The game has only four unused sound numbers (396 to 399), all in use. Pokémon of different courses share them: each course's
  own `addedVoices(PokemonID_X)` puts in its own.
- In a PokemonInitData the hit centre is divided by the scale and then used as plain units (100 a metre): write metres * 100 * scale.
- Each scene has a list of its own for what is seen through, and nothing stops it running over: then the picture hangs, with no fault. The
  Beach's 3072 bytes held six splashes; `beachSetupScene` (tentacruel.c) makes it 8192. Other courses still have theirs.
- Emulator save states work only with the exact ROM that made them.

## Where things are

- `src/added/`: list of added Pokémon, photo tables, save records, voices
- `src/ponyta/ponyta.c`: behaviour. `sBeside` is its side and distance from Rapidash, `PONYTA_SCALE` (ponyta.h) its size
- `src/cubone/cubone.c`: behaviour. `sWays` holds the places each goes to, in the level's metres; `photo.c` has the bonus
- `src/abra/abra.c`: behaviour. `pesteredAfterZapdos` is what calls it, `LOOKS` how many sides it looks from
- `src/beedrill/beedrill.c`: behaviour. `beedrillWay` is their way in the level's metres, `COME_AT` where the car calls them, `FLY_SPEED` how fast; the River's own list is made in `cubone.c`
- `src/venonat/venonat.c`: behaviour. `beedrillAllHit` calls it, `sOut` is its way out of the log, `sPlaces` where it hops about
- `src/tentacruel/tentacruel.c`: behaviour, the whirlpool, and the car's waiting. `BALLS`, `REACH`, `HOLD_BALL`, `HOLD_SHOW`; `TENTACRUEL_SCALE` (tentacruel.h) is its size
- `src/pidgeotto/pidgeotto.c`: behaviour. `COME_WITHIN` is how near the car calls it, `FROM_`, `HOVER_` its way down, `GUSTS`; `photo.c` has the bonus
- `src/raichu/raichu.c`: behaviour, the glow, and what the Dugtrio do. `raichuHide` is what calls it, `sInTheWay` and `sTrack` what it keeps off, `RAICHU_SCALE` (raichu.h) its size
- `src/spearow/spearow.c`: behaviour. The circle (`HIGH_`, `LOW_`, `ROUND_TICKS`), `LEAVE_AT` the car's height as they go, `spearowWay` their way off, `SPEAROW_SCALE` (spearow.h) its size
- `src/krabby/`: Krabby and his sand heaps
- `src/sys/dma.c`, `addedLoad`: loads the new block, or asks for the Expansion Pak
- `tools/stadium_import/`: Stadium model and animation converter, the hand-made gallop and waddle, and their tests
- `tools/mod/LEDGER.md`: every decision made so far, and what it costs if wrong

## Repository

`https://github.com/xXDankeyKongXx/pokemon-snap-mod`, branch `main`. It is **public**: never commit a ROM, anything taken
from one (`assets/` is git-ignored), a voice clip, or a save.

It is built on `ethteck/pokemonsnap`, someone else's public project. **Never push there.**
