# Tests

They need the original in `original/`, Python 3.9 or later and a C compiler (`cc`). Their output goes to `build/test/`.

| Test | What it checks |
|---|---|
| `rules/rules.py [PASSES [SEEDS]]` | On this computer, beside the original's own code in a small Z80 emulator (`rules/z80.h`): the rules, in all six stages, with keys and random numbers that are the same for both. Then every tune and effect, by the registers of the AY after each step, and the ground, by its pixels at each step of the scroll |
| `next/next.py look [SECONDS] [key=value ...]` | One run on the Next. It starts a game and saves pictures at the passes in `shots`. The other settings are in `next/look.lua`. With `disk=none` the program downloads the original |
| `next/next.py worst 60 stage=N` | 16 things on the screen in every pass. It gives the pictures in a second, those that came late, and the tiles that found no place |
| `next/next.py mouse 60` | The mouse moves the sight and stops at the edge, shoots, and throws a grenade |
| `next/next.py state 60 stage=N at=PASS`, then `next/state.py FOLDER` | A stage is held still at a pass. `state.py` puts the same picture together from the original and our colours, and compares every pixel. FOLDER has `state.txt` and the picture of the run |
| `next/next.py flow 90 way=win stage=N` | The stages are won one after the other, to the end, the name and the table. With `way=lose` the player dies, goes on, and dies again. It saves a picture every `step` seconds |
| `../tools/map/check.py` | Every item of the map of the original |

The tests on the Next start the NEX from NextZXOS on a copy of the SD card, and read its memory through the link map. They need `OPERATIONWOLF_HARNESS`, the folder of pinesy-harness. `OPERATIONWOLF_BUILD` is `release`, which is the default, or `debug`.
