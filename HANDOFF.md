# Handoff: Pokémon Snap with added Pokémon

31 December 2026, branch `krabby`. Work was stopped part-way through "Finish Ponyta".

## The goal

A Pokémon Snap ROM with the 88 Pokémon the original leaves out. Models and most animations come from Pokémon Stadium,
voices from the anime. The ROM has to run in Project64.

## Where it stands

| | State |
|---|---|
| **Krabby**, Beach | Done and delivered (test ROM 3). His hit area has been corrected since; that fix is built but not play-tested. |
| **Room for more** (Expansion Pak memory, 32 MB cartridge, save space) | Built. No address of the original game moved. |
| **Ponyta**, Volcano | Runs beside Rapidash, can be photographed, is scored by Oak and counted in the report. Not finished: see below. |
| Ponyta test ROM | **Not made or sent yet.** |

All 9 host test files passed on 31 December.
Nothing has been run on Project64 or a real N64.

## Left to do for Ponyta

1. Rebuild the Volcano test ROM (the last build was interrupted).
2. Look at Camera Check's "You can save N more pictures": it must now start at 54. It said 60; the fix is built but unseen.
3. Hit Ponyta directly with an apple and a Pester Ball: see the rear and hurt clips, and their pose scores.
4. Hear its voice in a recording of the game.
5. See Ponyta in the report, album, gallery and credits, and after saving and starting again.
6. Measure free memory in the Volcano late in the level.
7. See the screen that asks for the Expansion Pak. `Core[DisableExtraMem]=1` had no effect in our emulator.
8. Play the Beach again: Krabby, with direct hits, and his photo screens, since his code moved to the new memory block.
9. Load an old save in the new ROM, and a new save in the original ROM. Fill the album to its limit.
10. Build the unlocked ROM. The user asked for it with everything open, plus a screenshot and an mp3 of the in-game voice.
11. One independent review of the whole branch (agreed with the user), after the above.

The user should be told with the ROM: set Project64's memory to 8 MB, and back up the Snap save first. The album holds 54
pictures instead of 60, because its last page stores the added Pokémon's report photos.

## What the code needs that is not in it

- **Pokémon Snap (US) ROM** as `pokemonsnap.z64` in this folder. Never commit it.
- **Pokémon Stadium (US) ROM** and the Stadium tools, `tools_pkm/`, which are not public:
  `export STADIUM_TOOLS=<folder>/tools_pkm`.
- **The voice clips**, from a Modrinth sound pack. `tools/voice_import/voice.py` turns one into the game's format.
- `assets/krabby/` and `assets/ponyta/` are generated from those and git-ignored. Make them with
  `tools/stadium_import/krabby_files.py` and `ponyta_files.py` (argument: the output folder), and `voice.py`.
- `uv`, `ninja`, MIPS binutils. For the emulator checks: mupen64plus with the angrylion-plus and cxd4 plugins.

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
