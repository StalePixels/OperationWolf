# OperationWolf

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/OperationWolf.nex`. `make release` builds `build/release/OperationWolf.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

`docs/map.md` has the original's data and rules. Read it before you change `src/rules/`.

| Path | What it is |
|---|---|
| `src/game/` | main memory: the state (`state.c`), the interrupt, time, sound and controls (`machine.c`), the player of tunes and effects (`tune.c`), and the ways to the banks (`ways.c`) |
| `src/rules/` | bank `rules`, 16: the rules. They change the state and never draw |
| `src/view/` | bank `view`, 17: the ground and the palettes (`view.c`), things and the sight (`people.c`), texts (`text.c`), the panel (`panel.c`). It reads the state |
| `src/flow/` | bank `flow`, 18: title, menu, stages and ends (`flow.c`), the loads (`load.c`), the best scores (`scores.c`) |
| `data/game.bin` | our differences and palettes, after the program in the NEX. `tools/pack_data.py` writes it, `src/game/data.h` and `gfx/palettes/panel.nxp` |
| `tools/art/` | the programs that paint: sprites (`people.py`), ground (`places.py`), title (`front.py`) |
| `tools/map/` | the map of the original, and tools that read it |

`src/game/pages.h` has the plan of the RAM. The whole original and all pictures are in RAM after `load_all`, so the game never reads the card again. From then on bank 5 has the tilemap and page 10 is not NextZXOS's any more: call nothing that needs the card.

**The original's bytes** come through `orig_byte`, by their own addresses. The part of a stage's bank that the rules read is in `lev`, with the last 64 bytes in `lev_end`.

**Time.** A pass of the rules is 3 frames of 1/50 s. The interrupt counts time in 1/300 s, so 60 Hz has the same speed. `VIEW_FRAME` makes a picture for each frame of a pass, with everything between its old place and its new one.

**The ground** is 16 columns of 16 pixels on Layer 2, and the scroll register moves them. A column of the map comes in outside of the play area. Layer 2 is clipped at 184x160.

**Things** are 4-bit tiles on hardware sprites. Pattern RAM is a cache of the tiles. A sprite of the original that is a moved copy of another one uses the tiles of that one. Each picture has one of 9 palettes, the sight has the next two.

**Texts and the panel** are on the tilemap, under Layer 2. A cell has the original's colour, 0 to 7, as its palette, so the original's changes of colour work as they did. 8 to 15 are for the icons of the panel.

**Our pictures** are stored as the difference from the original's. The ground has a byte for each pixel, XORed with the original's bits as 0 and 255. A sprite has a half byte for each pixel, XORed with 0 for nothing, 1 for dark and 2 for light.

**Sound.** The rules ask for effects. Which one is heard is part of the rules, because the original's grenade depends on it. The interrupt plays tunes. In play, `sound_pass` makes one step in each pass.

### Rules for a change

- A change in `src/rules/` or `tune.c` must stay equal to the original: run `test/rules/rules.py`.
- `rules.c`, `state.c` and `tune.c` also compile on a computer with `-DHOST`. Keep the Next out of them.
- The order of the bytes in `obj_t`, and of `left` to `clock` in `game_t`, is the original's. Its records use them as numbers.
- Faults of the original that a player can see stay, with a comment.
- Only main memory names a function of a bank. Go through `rules_do` and `view_do`.
- After a change in `tools/art/`, run `tools/pack_data.py`.
- `make` does not compare the pages of the banks with `src/game/pages.h`. Do it yourself.
- An index into an array of a 16K bank makes z80asm warn "integer range". The sites with `WORKAROUND(z88dk bank-array-integer-range)` say what to do.
