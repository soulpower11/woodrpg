# N-Card and its clones

For N-Card, Ultra N-Card, DSLinker, DS Fire Link, K6 and NeoFlash MK5. They have the same hardware. **Not ready.** Tested on a DSLinker: menu, games,
small saves, and saves of 4 Mbit with two Pokemon games. Pokemon Black and White save slowly.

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
- A game that also reads the card with own code, not with the function of Nintendo, can get wrong data

## Saves of 4 Mbit (Pokemon)

The memory has only 256 KB, half of it. The other half is in the flash memory, in one of two places ("banks") of 256 KB between 0x400000 and
0x600000. The game gets a patch for its save (`akloader/patches/ncard`), which changes the halves when the game needs the other one. This takes
2 to 3 seconds in the emulator, mostly once for each save.

- XMenu and Wood look for two good places on each card and write them to `DSYSTEM/SAVETYPE.SDB`. If they are missing, the menu asks at the
  start of such a game, then tests and erases places in this area. Never copy this file from other cards
- The bank of the half in the memory is empty. So after a power cut it is clear where each half is
- The save file before the last one stays as `__rpg/oldsave.sav`

## Back to the menu from a game

Works on a DSLinker with Pokemon Black 2, other games are only tested in an emulator. L+R+A+B+Down, or the keys from the settings.

The driver is too big for this. So the menu puts its own file (`xmenu.dat`) into the table of the game, and the card shows it like a part of the
game. It is after the end of the game, or in empty space at the end of it. The menu reads this space first, it has to be all FF. The code in the
game only starts the file (`akloader/patches/include/ncard`). The table is written again only if one of the files has moved.
While a save of 4 Mbit goes to the flash memory the keys do nothing.

A game without empty space needs one more table for the file. There are only 4 to 8 blocks for tables, and some can be bad. The game gets its
place first. If no other block is good, the game starts without the way back, and the menu says so. Messages have a code: the step, then a letter
for each block (see `ncardTableStates` in `ncard.h`).

## What does not work

- Games bigger than 512 MB, saves of 8 Mbit or more, and 4 Mbit if the card has no places for them. The menu shows a message
- In-game menu and save states: files can not be used while a game runs. Their settings are not in the menu
- The way back to the menu from homebrew
- Homebrew needs 16 KB for its driver. Very old programs can have less, they start without files

If the battery is empty, a save is lost when the DS is off.

## Source

- `nrio/`: driver from [XuluMenu](https://github.com/ApacheThunder/XuluMenu) (`arm9/nrio-driver`, commit 692550e), 0BSD by its README. It
  was made from the original driver, ask its authors before a release. Changes: smaller tables, so it has space in homebrew
- `source/ncard.c`: table and save memory, own code. The commands are as described in XuluMenu
- `./build_blocksds.sh ncardtest`: never writes or erases, for a first test. It shows the type of the chip, if a game has the right place, and the places for saves of 4 Mbit
- `./build_blocksds.sh ncarddual`: test for games of more than 256 MB. Only writes the two tables, then reads with the code for games. It also looks for places where a game reads the card with own code
