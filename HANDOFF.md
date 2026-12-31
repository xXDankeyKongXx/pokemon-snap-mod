# Handoff: Pokémon Snap with added Pokémon

31 December 2026, branch `krabby`. Ponyta is finished; its test ROM is number 4.

## The goal

A Pokémon Snap ROM with the 88 Pokémon the original leaves out. Models and most animations come from Pokémon Stadium,
voices from the anime. The ROM has to run in Project64.

## Where it stands

| | State |
|---|---|
| **Krabby**, Beach | Done. Played again from the new memory block: heap, direct hit, eating, photo, report, save. |
| **Room for more** (Expansion Pak memory, save space) | Built. No address of the original game moved. The ROM is 16 MB so far. |
| **Ponyta**, Volcano | Done: runs, rears, stumbles, neighs, is photographed, scored, reported and saved. |
| Test ROM 4, everything open | Made after the review's fixes. |

All 9 host test files and the save test pass. Nothing has been run on Project64 or a real N64.

## Seen in the emulator

Apple and Pester Ball, near (rears, 1200) and direct (stumbles, 800); the neigh in a recording; report, album, gallery;
Krabby in the credits (Ponyta not waited for); save and restart; a save from the mod in the original game (the added
Pokémon are simply missing there); an album of 60 loaded as 54, "The Album is full"; 649 KB free late in the Volcano;
the Expansion Pak screen (needs `DisableExtraMem=1` in the ROM's own entry of a copy of `mupen64plus.ini`, `--datadir`, and
the accurate plugins). The saves used were partly made with `tools/mod/save.py`.

The review found, and these are fixed: old entries left in the report's and gallery's lists after starting a new game (a
crash; fixed but not replayed), hidden album photos lost with room free, the neigh cut off, Krabby's eating pose impossible
to photograph, the gallery's last page one or two short. Also fixed: Oak's lab counted 60 album places.

## Left

- Run it on Project64.
- With all 54 album places full, an old save's six photos past them stay hidden and go one by one as species that keep
  their photo there are added (now only Ponyta's: place 60).
- The next of the 86 missing Pokémon.

The user should be told with the ROM: set Project64's memory to 8 MB, and back up the Snap save first. The album holds 54
pictures instead of 60, because its last page stores the added Pokémon's report photos.

## What the code needs that is not in it

- **Pokémon Snap (US) ROM** as `pokemonsnap.z64` in this folder. Never commit it.
- **Pokémon Stadium (US) ROM** and the Stadium tools, `tools_pkm/`, which are not public:
  `export STADIUM_TOOLS=<folder>/tools_pkm`.
- **The voice clips**, from the Modrinth pack `original-anime-cries-for-cobblemon` 1.0.0 (Krabby with volume 0.55). `tools/voice_import/voice.py` turns one into the game's format.
- `assets/krabby/` and `assets/ponyta/` are generated from those and git-ignored. Make them with
  `tools/stadium_import/krabby_files.py` and `ponyta_files.py` (argument: the output folder), and `voice.py`.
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
- New code and data go in `src/added/`, `src/krabby/` and `src/ponyta/`, which load at 0x80400000.
- Declare every function that takes a float. The compiler otherwise passes garbage and says only "No prototype" in
  `ninja.log`.
- In the test ROM, items work only after `unlock.py`. Photo screens draw only with the accurate plugins (`EMU_GFX`,
  `EMU_RSP`).
- Emulator save states work only with the exact ROM that made them.

## Where things are

- `src/added/`: list of added Pokémon, photo tables, save records, voices
- `src/ponyta/ponyta.c`: behaviour. `sBeside` is its side and distance from Rapidash, `PONYTA_SCALE` (ponyta.h) its size
- `src/krabby/`: Krabby and his sand heaps
- `src/sys/dma.c`, `addedLoad`: loads the new block, or asks for the Expansion Pak
- `tools/stadium_import/`: Stadium model and animation converter, the hand-made gallop, and their tests
- `tools/mod/LEDGER.md`: every decision made so far, and what it costs if wrong

## Repository

Until there is a repository, the work travels as `pokemon-snap-mod.bundle` (the commits only, no ROM):

    git clone https://github.com/ethteck/pokemonsnap && cd pokemonsnap
    git fetch ../pokemon-snap-mod.bundle krabby:krabby && git switch krabby


`origin` is `ethteck/pokemonsnap`, someone else's public project. **Never push there.** The user has been offered a new
private repository, `pokemon-snap-mod`; it did not exist when this was written. This clone is shallow, so run
`git fetch --unshallow origin` before pushing to a new repository.
