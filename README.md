# Operation Wolf Enhancer

Operation Wolf of 1988 for the ZX Spectrum, by Andrew Deakin, Ivan Horn and Jonathan Dunn for Ocean, as a program of its own for the ZX Spectrum Next. It is the same game: the same six stages, enemies, scores, tunes and sounds. The pictures have 256 colours, the ground and everything on it move at 50 or 60 pictures a second, and you can play it with a mouse. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/airport.png" width="256" height="192" alt="A big man with a gun on the runway, in front of a transport plane at sunset"> <img src="docs/screenshots/setup.png" width="256" height="192" alt="A helicopter, a car and soldiers between two buildings"> <img src="docs/screenshots/jungle.png" width="256" height="192" alt="A gunboat, a car and a soldier in the jungle">

One man goes in to free the hostages. Shoot soldiers, cars, boats and helicopters before they shoot you, and leave the hostages and nurses alone.

## Get the game

The game is on SPUN, the Next's package manager: [Operation Wolf Enhancer](https://spun.nextbestnetwork.com/catalogue/zyzer1). On a Next with SPUN:

```
.spun get zyzer1
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/zyzer1/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/operation_wolf](https://www.stalepixels.com/dev/spooge/operation_wolf/).

## What you need

- A ZX Spectrum Next, with 1 MB or 2 MB.
- `OperationWolf.nex`.
- The original disk file, `Operation Wolf (Erbe).dsk`, 194816 bytes. The program reads its pictures, scripts, texts and tunes from it. Put it in the folder of `OperationWolf.nex`. When it is not there and the Next is on a WiFi network, the program downloads it at the first start.

You must own the original or be allowed to use it. It belongs to its owners.

## Controls

The menu asks for them:

| Key | Control | Sight | Fire | Grenade |
|---|---|---|---|---|
| 1 | keyboard | K up, M down, Z left, X right | L | SPACE |
| 2 | Sinclair joystick 1 | the joystick | fire | SPACE |
| 3 | Kempston joystick | the joystick | fire | SPACE |
| 4 | mouse | the mouse | left button | right or middle button |
| 5 | your own keys, which 1 then uses | | | |

The mouse is in the place of the original's cursor joystick. Its sight goes to every pixel. With the others it moves in steps of 8, as in the original.

Hold fire to go on shooting. Shoot at the things that the enemies leave: a magazine, a grenade, a bottle that heals, a box that lets you shoot for a time without using bullets, and dynamite.

Q, W, E, R and T together stop the game until you press a key.

## Build

You need Docker, git, GNU make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/OperationWolf.nex
make release    build/release/OperationWolf.nex
```

The build does not need the original. The tools for the pictures, the map and the tests read it in `original/`, which git ignores.

## More

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): the original, its data and its rules.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
