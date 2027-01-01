# N-Card and its clones

For N-Card, Ultra N-Card, DSLinker, DS Fire Link, K6 and NeoFlash MK5. They have the same hardware. **Not ready.** Tested on a DSLinker: menu, games,
games of more than 256 MB (Pokemon Black 2), small saves, saves of 4 Mbit (Pokemon) and 8 Mbit (Zelda - Spirit Tracks), cheats, in-game menu and homebrew.

Build: `./build_blocksds.sh ncard`. The result is `out-ncard/xmenu.dat` and the folder `__rpg`. uDisk 1.45 has to be in the card, it starts
`xmenu.dat`. Make a backup of the whole card with [nrioTool](https://github.com/ApacheThunder/nrioTool) first, and keep the old `xmenu.dat`.

## How it works

| | |
|---|---|
| Files | There is no microSD card. Files are in the flash memory (NAND) of the card, with a FAT12 or FAT16 file system. The menu shows it as "Flash Memory", as on the Acekard R.P.G. |
| Games | The card reads them by itself with a table: up to 16384 addresses, each for 16 KB. The menu writes the table to one of the places from 0x300000 to 0x3FFFFF |
| Saves | 256 KB memory with a battery, it works as the save chip of the game. The menu copies the file there before the game starts, and back at its next start |

- `DSYSTEM/LASTSAVE.SDB` has the name of the save which is in the memory. XMenu and XuluMenu use the same file, so they can be used too
- At the start of the menu the memory is read two times. The old save file is there until the new one is complete, and the data stays in the memory
  until then. So the power can be off at any time
- If the save can not be written to its file, no other game with a save starts. If the file name is not known, the save goes to `__rpg/lastsave.sav`
- The driver never writes below 0x40000: the programs which start the card are there

## Games of more than 256 MB
Tested on a DSLinker with Pokemon Black 2. Restart, Pokedex and Wi-Fi settings of this game are tested in an emulator. White 2 is not tested.

The card shows a game with a table of 256 MB. Bigger games get two tables, and code in the game changes them before it reads something in the
other half (`akloader/patches/ncard/dual.c`). The way to do it is from XuluMenu.
- Both tables are compared with the flash memory before the game starts. If something is wrong, or the read function of the game is not
  known, the game does not start
- If the card gives no answer while the game runs, the change is tried again. After that the game stops with a red picture, because wrong
  data could get into the save
- The last 48 KB of a full 512 MB game have to be empty, the card can not show all of them
- A game that also reads the card with own code, not with the usual function of the SDK, can get wrong data

## Saves of 4 Mbit (Pokemon)

The memory has only 256 KB, half of it. The other half is in the flash memory, in one of two places ("banks") of 256 KB between 0x400000 and
0x600000. The game gets a patch for its save (`akloader/patches/ncard`), which changes the halves when the game needs the other one. This takes
2 to 3 seconds in the emulator, mostly once for each save.

- XMenu and Wood look for two good places on each card and write them to `DSYSTEM/SAVETYPE.SDB`. If they are missing, the menu asks at the
  start of such a game, then tests and erases places in this area. Never copy this file from other cards
- The bank of the half in the memory is empty. So after a power cut it is clear where each half is
- The save file before the last one stays as `__rpg/oldsave.sav`

## Saves of 8 and 16 Mbit (Zelda - Spirit Tracks)

The save is much bigger than the memory. So it stays in its file, and the file is in the table of the game after the game. The game gets a patch
(`akloader/patches/ncard/pages.c`): it reads the file, and the memory only gets the pages of 256 bytes which the game changes. The game never
writes to the flash memory. Wood puts the pages into the save file at its next start.

- There is room for about 240 KB of changes until Wood starts again (220 KB with 16 Mbit). After that the game gets an error for its save. To copy a
  file in Spirit Tracks changes 33 KB. A page which has changed before needs no new space. Reset puts the pages into the file if half of the
  space is used
- A page is written completely before the list has it. If the power goes off, each page is the old one or the new one, or partly written if it was
  changed before, as in a real chip
- The memory keeps the pages until the save file is complete, so a power cut in this time is no problem
- If XMenu or XuluMenu starts first, it copies the memory to `__rpg/bigsave.sav`. Wood uses this file at its next start. Do not play the game in between
  or change its save file, the changes would be put into the wrong one

## Back to the menu from a game

Works on a DSLinker, tested with Pokemon Black 2. L+R+A+B+Down, or the keys from the settings.

The driver is too big for this. So the menu puts its own file (`xmenu.dat`) into the table of the game, and the card shows it like a part of the
game. It is after the end of the game, or in empty space at the end of it. The menu reads this space first, it has to be all FF. The code in the
game only starts the file (`akloader/patches/include/ncard`). The table is written again only if one of the files has moved.
While a save of 4 Mbit goes to the flash memory the keys do nothing.

A game without empty space needs one more table for the file. There are only 4 to 8 blocks for tables, and some can be bad. The game gets its
place first. If no other block is good, the game starts without the way back, and the menu says so. Messages have a code: the step, then a letter
for each block (see `ncardTableStates` in `ncard.h`).

## In-game menu

Turn on "In-Game Menu" in the settings (page Patches), or for one game with Y. "Reset in Game" has to be on too. L+R+Select opens it, also while
an arrow is held. It is the same menu as on other cards (`akloader/patches/rts`), only without save states. It works on a
DSLinker with Pokemon Diamond, Black and Black 2, and Zelda - Spirit Tracks.

On other cards this menu writes a part of the memory to the card each time it opens. Here only a change in "Settings" writes:

- The menu runs in 256 KB of the memory where the code of the game is (0x2010000 to 0x204FFFF), because this code never changes. The two pictures of
  video memory which it needs are kept there too
- Games with a small program (Zelda - Spirit Tracks) use 0x2001000 to 0x2040FFF. The menu is built two times for this (`rts_engine_low.bin`,
  `rts_stub_low.bin`). A program of less than 268 KB is too small, then there is no menu
- `__rpg/rts/menu.bin` (352 KB) has the menu and the skin for all games. `__rpg/rts/<game>.rts` (512 KB, 384 KB if the blocks have 128 KB) has the
  cheats and settings of one game and a copy of this code. Both are in the table of the game, after `xmenu.dat`. At the end the
  card gives the code back, and its sum is compared
- The loader writes the copy, because it knows all changes in the code. It uses the same blocks of the chip again (`ncardStore()`), so the
  table stays right. This is only at the first start, or if the code is different
- Cheats can change this code. The small part in the game compares it with the copy, remembers what is different and puts it back at the end. With
  more than 63 different words (191 if the save is 4 Mbit) the menu does not open
- Cheats are read from `usrcheat.dat`, the part with the game is in the table too (up to 768 KB). What you choose there is not written to the file: it
  is there until the game ends. Choose cheats in Wood (Y) to keep them
- "Settings" has the keys that open the menu. They are kept in `__rpg/rts/settings.bin`, for all games. The game can not use the driver, it is too
  big. So Wood gives it the address of one complete block in this file (`menuSettings()`), and OK erases and writes only this block
  (`akloader/patches/rts/nand.c`), after a check that it is still a block of this file. If the power goes off at that moment, the keys are L+R+Select again
- Reset goes back to Wood, which starts the game again by itself. The save stays in the save memory of the card then, and nothing is written. The next
  normal start of Wood copies it to the `.sav` file. If the game can not start again, or its save there is not complete, it is copied at once

Games with no empty space at the end (Pokemon Black has 256 MB, as much as a table can show) get one more table with `xmenu.dat` and the files of the
menu. The small part in the game changes to this table when the menu opens, and back at the end.

Games without this menu: a program of less than 268 KB. Or no empty space, and no good block for one more table: Wood says so at the start.

## Save states

They are turned off for N-Card for now. A build with one slot for each game worked on a DSLinker with Pokemon Black 2 (commit b85f0e0, "N-Card: save
states"). Files of that build, `__rpg/rts/<game>.sts` (11 MB each), are not used any more and can be deleted.

## Way back from homebrew

"Exit" in a homebrew starts Wood again, and with "Reset in Homebrew" (settings, page Patches) the reset keys do too. As in games the driver is too
big for this, so the card shows the boot file through a table (`bootstub.s`, `NCardHomebrew()`).

- A homebrew can write files, and the driver moves a complete block then. So Wood keeps a copy of the boot file in blocks where nothing else is:
  `__rpg/menucopy.bin` (up to 1 MB). It is made at the first start of a homebrew and after an update of Wood
- The program is checked with a sum before it starts. If it is wrong, the DS turns off

## Driver for homebrew

`dldi/ncard_sd`, from the same source as the menu. Wood puts it into each homebrew which has 16 KB for a driver.

- New homebrew (BlocksDS) runs it on arm7. There is no cache there, so the loops that read and write are ARM code, and the check of a sector
  is written in assembler
- Every sector is checked when it is read, and read again if it is wrong. The stock driver and the one of
  [DLDI-REA-Decomp](https://github.com/nextcode4u/DLDI-REA-Decomp) do not check what a homebrew reads
- BlocksDS uses the end of the 16 KB for its files and crashes if less than 512 bytes are free. So the build fails if the driver gets
  too big
- Speed in an emulator, 1 GB card, reading / writing 64 KB each time, in KB/s. Only the values for arm7 are exact, the emulator does not know
  the cache of arm9:

| | arm7 | arm9 |
|---|---|---|
| Wood | 1119 / 361 | 3301 / 779 |
| stock driver | 1018 / 334 | 3390 / 774 |
| DLDI-REA-Decomp (c7d54b7) | 1360 / 334 | 3871 / 774 |

On a DSLinker with 2 GB and a DS Lite: arm7 1104 / 287, arm9 3522 / 716.

## Speed of games

Games do not use the driver, the card reads through the table. The time in the header of the game (`KNCardTimingGame`, 766 + 24 clocks) can not be
changed: with less time (700 to 0), and also with more (766 + 63), every read was wrong on a DSLinker with 2 GB. The card sends the data after a
fixed count of clocks. With the right time it is 2.5 MB/s, without a mistake in a long test.

## Wear of the chip

A block can be erased about 100000 times or less, so Wood writes as little as possible. Erases for one round (start of the menu and of the game, the
game saves each time), counted with an emulator, 1 GB with blocks of 256 KB, second and third round:

| | Wood | XMenu 2.56 | XuluMenu (b500e2d) |
|---|---|---|---|
| the same small game each time | 9 | 12 | 45 |
| two small games in turn | 10 | 11 | 57 |

- `LASTSAVE.SDB` and `lastsave.ini` always have 512 bytes, so only one sector changes and not their folder and the FAT (`NCardWriteNote()`)
- The driver does not erase a block again which it has erased since its start
- `menu.bin` is made in memory and written once and in order. The first start of a game needs about 22 erases, once, and the
  very first one about 8 more for `settings.bin` (XMenu about 6, XuluMenu
  about 19). The list for turning cheats off is written at once too, a few more. Most of them are for changes of one sector in the FAT, the folders and the notes: each one copies a block

## What does not work

- Saves of 64 Mbit (2 games), and 4 Mbit if the card has no places for them. The menu shows a message
- Save states, see above
- Homebrew needs 16 KB for its driver. Very old programs can have less, they start without files

If the battery is empty, a save is lost when the DS is off.

## Source

- `nrio/`: driver from [XuluMenu](https://github.com/ApacheThunder/XuluMenu) (`arm9/nrio-driver`, commit 692550e), 0BSD by its README. It
  was made from the original driver, ask its authors before a release. Changes: smaller tables, so it has space in homebrew, and a faster check. The
  ways without divisions are from DLDI-REA-Decomp (cd6df28)
- `source/ncard.c`: table and save memory, own code. The commands are as described in XuluMenu
- `./build_blocksds.sh ncardtest`: never writes or erases, for a first test. It shows the type of the chip, if a game has the right place, and the places for saves of 4 Mbit
- `./build_blocksds.sh ncarddual`: test for games of more than 256 MB. Only writes the two tables, then reads with the code for games. It also looks for places where a game reads the card with own code
