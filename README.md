# Wood R.P.G. for DS flashcards

A menu and game loader for DS flashcards, built from source. It continues Wood R.P.G. 1.25 and is at the level of the official Wood 1.62,
with more features and for more cards. It is not made by the authors of Wood.

**[Download](https://github.com/soulpower11/woodrpg/releases)** · [Supported cards](#supported-cards) · [Install](#install) ·
[How to use it](#how-to-use-it) · [Changelog](CHANGELOG.md)

<img width="528" src="docs/images/menu.png" alt="The menu, and the in-game menu with save states">

## Features

### In the game
- **In-game menu** with **save states**: four slots and a quick save for each game, with picture and date
- Change cheats, reset the game or go back to the menu while you play
- It has the look of your skin, and you can choose the keys
- It is off at first, see [Turn on the in-game menu](#turn-on-the-in-game-menu)

Details are in [akloader/patches/rts/README.md](akloader/patches/rts/README.md).

### In the menu
| | |
|---|---|
| ![File information of a game](docs/images/info.png) | ![Save slots of a game](docs/images/slots.png) |
| **All about a game** with Y: saves, cheats and settings | **Four save slots** for each game |
| ![Backups of a save](docs/images/restore.png) | ![List of cheats](docs/images/cheats.png) |
| **Backups**: three for each slot, and the old save is kept | **Cheats** from `usrcheat.dat` |
| ![Icons for file types](docs/images/files.png) | ![Open with](docs/images/openwith.png) |
| **Icons** for music, pictures, video and games of other consoles | **Open with**: more than one program for a file type |
| ![Reader for text files](docs/images/text.png) | ![Small file list](docs/images/list_small.png) |
| **Text reader** with bookmarks | **Three views** of the file list, SELECT changes them |

- Moving icons of DSi games, on a DS and DS Lite too
- 16 languages
- GBA cards in Slot-2 and expansion cards, with a frame for each game if you want
- Homebrew, with a driver (DLDI) for each card

### Skins
The original skins of Wood are still included: zelda (selected at first), black, gbatemp and gbatemp.v1. You can add your own, also with their own font.
Without the folder `__rpg/ui` the menu has the plain look of the other pictures here. A font for it is inside of the menu too.

![zelda, black, gbatemp and gbatemp.v1](docs/images/skins.png)

## Supported cards
Look at the name on your card and take the zip for it from the [releases](https://github.com/soulpower11/woodrpg/releases), for example
`Wood_<version>_Ace3DS.zip`. **A file for another card can damage yours.**

| Card | Zip | Boot file | Tested on a real card |
|---|---|---|---|
| Ace3DS+, R4iLS | `Ace3DS` | `_DS_MENU.DAT`, `_DSMENU.DAT` | Yes |
| Acekard 2 / 2.1 / 2i | `Acekard2` | `AKMENU4.NDS` | Yes |
| Amaze3DS | `Amaze3DS` | `_DS_MENU.DAT` | **No** |
| CycloDS Evolution, not iEvolution | `CycloDS_Evolution` | `WOOD.NDS`, started from the menu of the card, or as `autoload.nds` | Yes, few games |
| DSpico | `DSpico` | `_picoboot.nds` | Yes, very few games |
| DSTT | `DSTT` | `TTMENU.DAT` | Yes |
| EDGE of edge-ds.cn, not iEDGE or EDGEi | `EDGE` | `WOOD.NDS`, started from the menu of the card | Yes, few games |
| EDGEi | `EDGEi` | `DSEDGEI.DAT` | **No** |
| EX4DS | `EX4DS` | `_DS_MENU.DAT` | **No** |
| EZ-Flash Parallel | `EZ-Flash_Parallel` | `EZDS.dat` | Yes, a few games |
| Gateway Blue (blue DS card of the Gateway 3DS) | `Gateway_Blue` | `_DSMENU.DAT` | Yes |
| N-Card, Ultra N-Card, DSLinker, DS Fire Link, K6, NeoFlash MK5 | `N-Card` | `xmenu.dat` | Only DSLinker |
| N5 (dsn5.com) | `N5` | `_DS_MENU.DAT`, `_DS_MENU.INI`, `_AX_MENU.DAT` | Yes, few games |
| Original R4 (the first one, memory cards up to 2 GB) | `R4` | `_DS_MENU.DAT` | Yes, very few games |
| r4-dsl.net (R4 SDHC clone) | `r4-dsl.net` | `_DS_MENU.DAT` | Yes |
| R4 SDHC (r4sdhc.com, ndslr4.com) | `R4SDHC` | `_DS_MENU.DAT`, `_DS_MENU.INI` | Yes, few games |
| r4dsl.net (N5 clone) | `r4dsl.net` | `_DS_MENU.DAT`, `_R4__III.DAT` | Yes, one game |
| R4DSPro (r4dspro.com) | `R4DSPro` | `_DS_MENU.DAT` | Yes |
| r4i-sdhc.com | `r4i-sdhc` | `R4.DAT` | Yes |
| r4ids.cn | `r4ids.cn` | `_DS_MENU.DAT` | Yes |
| R4iTT and other [clones of Acekard 2](#acekard-2-r4idscn-and-clones-of-acekard-2) | `Acekard2_Clones` | `_DS_MENU.DAT`, `AKMENU4.NDS` | Only r4ids.com |
| SuperCard DSONE SDHC, DSONEi (not the first DSONE without SDHC) | `DSONE_SDHC` | `SCFW.SC` | Yes |

The ones with **No** were only tested in an emulator. Please report if they work.

## Install
1. Back up your save files and the old kernel files
2. Read the notes for your card below, if there are some
3. Copy everything in the zip to the root of the memory card: the boot file and the folder `__rpg`

**Update**: copy the new files over the old ones. Your settings, saves and states stay. The files of an official Wood 1.62 can stay too.

### Notes for some cards

#### R4i SDHC with V2.10T or V2.20T on the label
Use the zip `r4i-sdhc`, never `R4SDHC`. The card also needs `_DS_MENU.DAT` of the maker in the root of the memory card, without it the screen
stays white. It is not in the zip: keep the one you have, or see the [guide for this card](https://sanrax.github.io/flashcart-guides/cart-guides/v2_10T/).

#### EZ-Flash Parallel
The place for an added driver (DLDI) in `EZDS.dat` is locked, or the card would put in its own one, which can only read. To use another driver,
run these on a computer, with [dldinoap and dlditool](https://www.chishm.com/DLDI/index.html#tools):

1. `dldinoap EZDS.dat` takes the lock away
2. `dlditool driver.dldi EZDS.dat` puts the driver in
3. `dldinoap EZDS.dat` locks it again. Without this step Wood uses its own driver

The help of the menu shows the name of the driver. Games always use the driver of Wood.

#### CycloDS Evolution
Keep the files of the card, and start `WOOD.NDS` from its menu. To start Wood when the console is switched on, name it `autoload.nds`.
On CycloDS iEvolution only the menu works, started from the menu of the card. There is no driver for games yet.

#### EDGE
Keep `EDGE.DAT` and its folders, and start `WOOD.NDS` from the menu of the card. That menu makes a `.sav` file for `WOOD.NDS`, it is not used.
More in [libioedge/README.md](libioedge/README.md).

#### DSpico
The folder `_pico` also needs `picoLoader7.bin` and `picoLoader9.bin` of [Pico Loader](https://github.com/LNH-team/pico-loader/releases). More in
[libiodspico/README.md](libiodspico/README.md).

#### N-Card, DSLinker and their clones
These cards have no memory card, the files are in the flash memory of the card. uDisk 1.45 has to be on it, it starts `xmenu.dat`. Before the first
test make a backup of the whole card with [nrioTool](https://github.com/ApacheThunder/nrioTool), and keep the old `xmenu.dat`.

- The save of a game goes to its `.sav` file at the next start of Wood. If the battery of the card is empty, a save is lost when the console is off
- There are no save states yet, so the setting is "In-Game Menu" there, not "Real Time Save"

More in [libioncard/README.md](libioncard/README.md).

#### R4 SDHC, N5, r4dsl.net and r4-dsl.net
Copy all boot files of the table, also over the stock ones. With the old files the stock kernel is back. Some N5 cards stop at "Loading..." with
a memory card of 32 GB, with every kernel: use a smaller one there, 2 GB and 4 GB work.

#### Acekard 2, r4ids.cn and clones of Acekard 2
Make the first test on a card you can afford to lose. **Never use a kernel for DSTT or r4i-sdhc.com on them, it can break them for good.**

- Clones: r4ids.com, r4i3d.com (2012 and newer), r4igold.cc 3DS, r4i-gold.me (2013 - 2015), r4isdhc.hk (before 2020, or without a year),
  r4isdhc.com (2013 and newer, Dual-Core), r4i-drive.com, r4infinity Dual-Core, r4isdhc.in, r4ixds, r4sdhc.com V3DSU, R4 Ultra, R4iTT
- Not for Amaze3DS, EDGEi and R4DSPro, which have their own zips, and not for R4iDeluxe and the original R4. On R4DSPro it would break the
  files on the memory card

## How to use it

### Keys
| In the menu | | In the game | |
|---|---|---|---|
| A | start | L + R + SELECT | in-game menu |
| B or L | folder up | SELECT + X | quick save of a state |
| X | favorites | SELECT + Y | quick load |
| Y | file information, settings and saves | L + R + A + B + Down | reset |
| SELECT | view of the list | | |
| L + A | add to favorites, or remove | | |
| START | copy, cut, delete, settings, help | | |

There are more shortcuts, see "Help" in the START menu. The keys in the game can be changed in the settings.

<img width="320" src="docs/images/help_shortcuts.png" alt="Help, page Shortcuts">

### Turn on the in-game menu
START, "Settings", page "Patches": set "Real Time Save" to on. "Reset in Game" goes on with it, and turning the reset off turns it off. It can be set for a single game too, with Y on the game. The next start of a game makes
a file for its states. The keys are on the page "In-game menu", which is there from then on.

<img width="320" src="docs/images/settings_igm.png" alt="Settings of the in-game menu">

### Your own files
| What | Where |
|---|---|
| Cheats | `__rpg/cheats/usrcheat.dat`. It is not included |
| Skins | one folder for each in `__rpg/ui`, choose it in the settings |
| Fonts | `__rpg/fonts` |
| Icons | `__rpg/icons`, a BMP of 32 x 32 with the name of the file (`Game.nds.bmp`) or of its type (`gba.bmp`) |
| Frames for GBA games | `__rpg/frames`, a BMP of 256 x 192 with the code of the game (`BPEE.bmp`) |
| Programs for file types | `__rpg/associations.ini`, see below |

`associations.ini` is not in the zip. It has a part for each file type, and one line for each program. An example, with programs in the folder
`emulators`:

```ini
[gba]
launcher = fat0:/emulators/GBARunner2.nds
launcher = fat0:/emulators/GBARunner3.nds
show = 1

[gb]
launcher = fat0:/emulators/gameyob.nds
show = 1

[gbc]
launcher = fat0:/emulators/gameyob.nds
show = 1

[nes]
launcher = fat0:/emulators/nesDS.nds
show = 1

[sfc]
launcher = fat0:/emulators/SNEmulDS.nds
show = 1
```

- `launcher` is the program. With more than one line, as for `gba` here, Wood asks which one to use
- With `show = 1` these files are always in the list, not only with "Show all files"
- The program has to take the name of the file from the menu ("argv")

### Wood with other menus
<details>
<summary>Start Wood from another menu, or keep it in a folder</summary>

The boot file of a card can be another menu too, which starts Wood from a file with another name. Going back to the menu from a game finds Wood by a
label in the file. If there are more files of Wood for the card, the one with the usual name is taken, then `wood.nds`.

Wood can also be in a folder. Some menus tell it the name of its file, as Pico Launcher and nds-miniboot do. With others Wood looks for its file when it
starts and there is none in the root. It keeps the place in `__rpg/globalsettings.ini`, one line for each card:

```ini
[system]
woodLocationDspico = fat0:/apps/wood.nds
```

This file comes first then. The line can also be written by hand. After `woodLocation` comes the name of the build, see
[BUILDING.md](blocksds/BUILDING.md#cards), but it is `R4ds` for `r4`, `Acekard2` for `ak2`, and `R4sdhc` for `n5`, `r4dsl` and `r4-dsl` too.
`__rpg` stays in the root.
</details>

To start games from another menu **without** the one of Wood, there is [Wood Loader](woodloader/README.md). It has its own releases.

## For developers
- [blocksds/BUILDING.md](blocksds/BUILDING.md): how to build it with BlocksDS
- [woodloader/README.md](woodloader/README.md): how a launcher can use Wood Loader
- [akloader/patches/rts/README.md](akloader/patches/rts/README.md): in-game menu and save states
- Hardware: [DSTT, r4i-sdhc.com and DSONE SDHC](libiodstt/README.md), [EZ-Flash Parallel](libioezp/README.md), [DSpico](libiodspico/README.md),
  [EDGE and CycloDS Evolution](libioedge/README.md), [Acekard 2 and its clones](libioak2/README.md), [N-Card and its clones](libioncard/README.md),
  [program for the controller of R4 SDHC, N5, r4dsl.net and r4-dsl.net](blocksds/r4sdhc/README.md)

## AI notice
The changes since Wood R.P.G. 1.25 were mostly written by an AI (Claude by Anthropic), directed and tested by
[soulpower11](https://github.com/soulpower11). This includes the code that was recovered from the official 1.62 kernels. Most
tests were made in emulators, only some on real hardware, so there can be mistakes. Keep copies of your save files, and please
report problems.

## Credits
Thanks to the people whose work this is built on:
- yellow wood goblin and the others who made Wood R.P.G. and published its source
- [LNH team](https://github.com/LNH-team): [Pico Loader](https://github.com/LNH-team/pico-loader), and the firmware and drivers of DSpico.
  The code for EZ-Flash Parallel, DSpico and DSTT hardware follows them
- lifehackerhansol and [DS-Homebrew/DLDI](https://github.com/DS-Homebrew/DLDI): drivers for Ace3DS+, DSTT hardware, EZ-Flash Parallel and Acekard 2.
  The header for Gateway Blue is described in [flashcard-bootstrap](https://github.com/lifehackerhansol/flashcard-bootstrap)
- Apache Thunder and nextcode4u: [XuluMenu](https://github.com/ApacheThunder/XuluMenu) and
  [DLDI-REA-Decomp](https://github.com/nextcode4u/DLDI-REA-Decomp). The driver for N-Card is from there, and the way to start games of more than
  256 MB and to use its save memory
- Gericom: libtwl
- Michael Chisholm (Chishm) and Dave Murphy (WinterMute): DLDI

Their copyright notices are in `third_party.txt`.

## License
GPL3, see [license.txt](license.txt).
