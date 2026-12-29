# The original: where things are, and the rules

The original is `Operation Wolf (Erbe).dsk`, the +3 disk of Erbe. Addresses are hexadecimal and are those of the running game. "Bank n" is a 16K bank of the 128K, at C000 when it is mapped. Numbers of passes, frames and pixels are decimal. `tools/map/memory.py` gives the memory of the running game and the place in the disk of each byte. `tools/map/map.json` has every item, and `tools/map/check.py` decodes them all.

## The disk

40 tracks of 9 sectors of 512 bytes, all plain. In the image each track is 4864 bytes: a header of 256, then the sectors in the order 1, 6, 2, 7, 3, 8, 4, 9, 5. Track 27 starts at sector 6.

| Tracks | What |
|---|---|
| 1 | the directory, a BASIC program, and the loader, a file of 319 bytes that runs at 4000 |
| 10 to 15 | go to 5CD8 and on. What is at C000 and above is written over by the next |
| 16, 20, 24, 28, 32, 36 | 4 tracks each, for banks 0, 1, 3, 4, 6 and 7. The fourth track has 2K after the bank's end that nothing reads |

The loader changes the colour of the empty screen for each track. There is no loading screen. At the end it writes 26 bytes of its own, at 4111, to E420 of bank 7, and jumps to 8798.

What is in no item of the map: the headers of the tracks, the 2K after each bank, the directory, the BASIC program and the loader on track 1, 257 bytes of 5D at 9900 that are the interrupt's table, and two short rests after the last sprite of a stage, at FD4F of bank 3 and FF48 of bank 6. No code reads those rests. The other bytes are zeros and the filler E5.

## The memory

| Address | What |
|---|---|
| 5B00 | the letters, copied from 89F6: 59 of 8 bytes, from the space on |
| 5CD8 | texts of the front |
| 5D6F to 788E | sprites that every stage has |
| 788F to 7FE4 | the game: start, menu, best scores |
| 8000 | the panel: 192 rows of 9 bytes, then 24 rows of 9 colours. During play 8000 to 97FF is the picture that is being made |
| 89F6 to 970D | letters, then from 8BCE on the four pictures of the title: for each, 64 rows of 10 bytes and 8 rows of 10 colours |
| 9800 | the 16 things, 16 bytes each |
| 9A00 to A93F | the code of play |
| A94A to B3AD | the player of tunes and effects, and their data |
| B3AE to BB4D | more sprites that every stage has |
| BB4E, BB8E, BBCE | the sight: as it is, and two for a hit |

Each stage has a bank: 0 communication setup, 1 jungle, 3 village, 4 powder magazine, 6 concentration camp, 7 airport.

| In the bank | What |
|---|---|
| C000 | 52 tiles of the ground, 128 bytes each |
| DA00 | the map: 4 to 7 rows of 256 tiles |
| from DE00, DF00, E000 or E100 | the table of 102 sprites |
| to E7xx | counts, texts, records |
| after that | the sprites of the stage |
| FFC7 | in banks 6 and 7, two things that are there at the start. Only the airport uses them |
| FFE7 | the head: words, then one byte |

| Head | What |
|---|---|
| FFC5 | in bank 7: where the digit of the hostages is in the text of the end |
| FFE7 | the text of the briefing |
| FFE9 | the text of the end: a number of columns, then the text. The airport has a second one 5E further |
| FFEB | the code that draws the ground |
| FFED | the table of sprites |
| FFEF | things that come at a fixed time: pairs of wave and record. FFFF has how many |
| FFF1 | 64 records to choose from at random |
| FFF3 | scores: two decimal bytes each, the high one first |
| FFF5 | the addresses of 61 records |
| FFF7 | three decimal counts: men, helicopters or boats, cars. Then 3 bytes for the ground, two addresses of icons for the panel, and the colour of the stage |
| FFF9 | 32 times between waves |
| FFFB, FFFD | code that sets the map to its start, and that moves it by one column |

## Formats

**Texts.** Bit 7 ends a text. `[` goes to the next row, `\` and a number go to the right, `]` and a number set the colour. A letter is printed in 8x8 or with each row twice, in 8x16. The names of the authors have each pixel twice across too.

**Sprites.** An entry of the table has the address, half of the rows, and four times the bytes in a row. A sprite has two bytes for every 8 pixels: a mask that keeps what is behind, then the pixels. Odd rows run from right to left. A thing at an x that is not a multiple of 4 takes its frame plus (x and 3): the table has the same picture there, 2, 4 or 6 pixels further right, or another pose. `tools/map/shapes.py` finds which are the same.

**Ground.** A tile has 16x16 pixels, four times: as it is, and moved by 2, 4 and 6 pixels with its neighbour coming in. Only the first is needed. All rows run from left to right.

The play area is 23 columns and 20 rows of characters, 184x160 pixels. It has 10 rows of tiles:

| Bank | From the top |
|---|---|
| 0 | 5 rows of the map, tile 1 twice, tile 33h three times |
| 1 | 7 rows of the map, tile 0 three times |
| 3 | 5 rows of the map, tile 10, tile 9 four times |
| 4 | 6 rows of the map, tile 11, tile 10 three times |
| 6 | an empty row, 5 rows of the map, tile 10, tile 9 three times |
| 7 | an empty row, 3 rows of the map, tile 2, tile 3, even lines twice, the fourth row of the map, even lines |

## Time

The game waits for one interrupt in each pass of play, and a pass takes 3 frames of 1/50 second. With more than ten things on the screen the original can need a fourth.

The ground moves 2 pixels in each pass. After 8 passes the map goes on by one column: down in banks 0, 6 and 7, up in the others. The code at FFFD has the direction, as `DEC (HL)` or `INC (HL)`.

## A thing

| Byte | What |
|---|---|
| 0 | the sprite. FF: there is no thing |
| 1, 2 | x in units of 2 pixels, y in pixels. The play area starts at 24, 32 |
| 3, 4 | what x and y change by in each pass |
| 5 | passes until its script goes on |
| 6 | the record that it becomes when it is hit. FF: it cannot be hit. With bit 7, one of two, at random |
| 7, 8 | its script |
| 9 | its group. Things of one group are hit together |
| 10 | not 0: the sprite changes between n and n xor 1 in each pass |
| 11 | how near it is: 1 is in front of all, 6 behind all |
| 12 | the hits that it takes. From 80 on it stands still for ever |
| 13, 14 | what its fire adds, and bit 0 when it fires |

A record has bytes 0 to 6, then 11, 12, 13, then the script. A record for something that is hit is another: the sprite, what x and y change by once, the passes, a byte with a count in its high half and a score in its low half, the sound, and the script. x is then made a multiple of 4 and y of 8.

A script is a row of commands. Below F9: sprite, x and y in each pass, and passes, where bit 7 means that the sprite changes.

| Command | What |
|---|---|
| F9 n | sound n |
| FA n | byte 14 is n |
| FB x y | go there |
| FC n | record n comes too, with a new thing |
| FD n | byte 6 is n |
| FE | a hostage is saved, and the thing is gone |
| FF | the thing is gone |

A thing is also gone when its y is C0 or more.

**A hit** counts by the high half of its byte: 1 men, 2 helicopters, 3 cars, 4 grenades, 5 magazines, 6 power, 7 damage, 9 drink, 10 dynamite, 11 a magazine. A bit 3 in the low half adds 1. Without it, 1 is taken away. All are decimal but the damage, and 99 becomes 0. The other bits of the low half choose the score.

## A pass, in order

1. The number of the group goes up by 1, and is never 0.
2. With no bullet and no magazine left, a count of 24h goes down. At 0 the player gets 2 bullets, and record 15h comes, which is a magazine to shoot at.
3. Each thing that fires adds its byte 13 to a sum. When the sum goes over 255, the damage goes up by 1.
4. A drink takes 6 from the damage. Dynamite hits everything. A magazine is added, up to 9.
5. Each thing moves, and its script goes on when its passes are over.
6. The time between waves is byte (steps / 8) and 1F of the table at FFF9, where a step is 8 passes. When it is over, the next wave comes: a record from FFEF if it is the time of one, in the first 256 steps only, then one of the 64 at FFF1. A record of 80h or more needs 3 free places and brings the next record too. 82h also brings 84h.
7. A record comes only while its kind has a count: 0 cars, below 5 always, 5 to 10h men, 11h and 12h helicopters, from 13h on always. At the airport the 5 is 3.
8. The last of the 64 becomes one of 13h to 1Ah, at random.
9. In every 32nd pass, the stage is done when all three counts are 0.
10. The ground moves.
11. The sight moves by 8 pixels, from column 6 to 1B and from row 4 to 16.
12. Fire: 3 of 4 passes cost no bullet. A magazine has 32. The nearest place in the table is looked at first, from the last to the first. A thing with record 3C or FF stops the shot.
13. A grenade, once for each press. It covers 48 more pixels at each side.
14. The player is dead at a damage of 1A.

A stage starts with 4 less damage, a new game with 7 magazines and 5 grenades. At the airport, each hostage that was saved in the camp comes once more as record 1E, and the others as 1D. After the third stage the damage is 0. After the fourth the player gets the magazines and grenades of a new game.

A stage that is done gives 5 points 2000 times. A player who is dead can go on once: 10 counts of about 0.75 second, any key. He gets 2 grenades and 3 magazines if that leaves less than 7 and 9.

## Random numbers

They are the R register of the Z80. Three places take one: which of two records a thing becomes, which of the 64 comes, and the record of step 8.

## Faults of the original

The program has these too:

- A hit that changes the damage takes its score from the pictures of the ground: at the score's address plus 256 times the high byte of the script.
- A grenade looks for the next thing at another place after each hit, because the code that counts the hit leaves something else in the registers. It looks at all things 16 times.
- With no bullets left, a second record comes with the magazine. Its number is the number of the group. The original also takes numbers that have no record, and makes a thing from any bytes. The program takes only the 61 that are there.

A picture that goes over the lowest line of the original's screen is written over its list of things. The original then does anything at all. The program has no such list below its screen.

With the Kempston joystick, the original reads the grenade from the joystick's port and not from SPACE, which is in its table. The program reads SPACE.

## Controls

There are four tables of 6 pairs, a row of the keyboard and a bit: up, down, left, right, fire, grenade. 7B5D is the keyboard: K, M, Z, X, L and SPACE. Then come Sinclair 1, cursor and Kempston. The program's fourth line is the mouse, in the place of cursor.

G, I, V, E, U and P together, while the list of stages is there, let T end a stage. Q, W, E, R and T together stop the game until a key.

## Sound

The first AY only. A tune is a byte of tempo and three addresses at AF79 plus 0 (a stage is done), 7 (a game starts), 14 (menu and best scores) or 21 (dead). An address is a list of patterns, which ends with 0 and starts again.

| Byte of a pattern | What |
|---|---|
| 0 to 7F | a note |
| 80, 8F | a rest, and a note that is held |
| 81, 82, 83 | vibrato off, on, on at half speed |
| 84 a b | the pitch slides by a, after b steps |
| 85, 86 | the note goes down or up at each row |
| 87 | the next pattern |
| 88 a b | speed and depth of the vibrato |
| 89 n | all notes n higher |
| 8A, 8B, 8C | tone, noise, neither |
| 8E | the end of the tune |
| 90, 91 | a drum with each note, on and off |
| B8 to BF | tempo 1 to 8 |
| C0 to CF | chord: CHORDS at AE74 has how far the notes are from each byte |
| D0 to DF | loudness: a word at AEB5. The byte before a shape is its speed |
| E0 to FF | the rows of the notes after this: 1 to 32 |

The pitches are at ADB4. In a tune the player runs 50 times a second. In play it runs once in a pass.

An effect is 17 bytes, by a table at B092: passes, steps until it starts again, the tone of the first and the third voice, the length of the AY's envelope, a mask for the mixer, two changes of tone, two directions, how often it starts again, whether the tone is random then, and the shape of the envelope. A lower number stops a higher one.

| Effect | When |
|---|---|
| 0 to 7 | hits and scripts |
| 8 | the player is under fire |
| 9 | a shot |
