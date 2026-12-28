Wood is a menu and game loader for DS flashcards. This version is built from source with BlocksDS. Unofficial, not made by the authors of Wood, and not related to the Wood R4iDS Gold kernels of r4ids.cn.

## Supported cards
Download the zip for your card. **A file for another card can damage yours**, so look at the name on the card first.

| Card | File | Tested on a real card |
|---|---|---|
| Ace3DS+, R4iLS | `Wood_1.65.2_Ace3DS.zip` | Yes |
| r4i-sdhc.com | `Wood_1.65.2_r4i-sdhc.zip` | Yes |
| DSTT | `Wood_1.65.2_DSTT.zip` | Yes |
| SuperCard DSONE SDHC, DSONEi | `Wood_1.65.2_DSONE_SDHC.zip` | Yes |
| EZ-Flash Parallel | `Wood_1.65.2_EZ-Flash_Parallel.zip` | Yes, a few games |
| DSpico | `Wood_1.65.2_DSpico.zip` | Yes, very few games |
| Gateway Blue (blue DS card of the Gateway 3DS) | `Wood_1.65.2_Gateway_Blue.zip` | Yes |
| Original R4 (the first one, memory cards up to 2 GB) | `Wood_1.65.2_R4.zip` | Yes, very few games |
| R4 SDHC (r4sdhc.com, ndslr4.com) | `Wood_1.65.2_R4SDHC.zip` | Yes, few games |
| N5 (dsn5.com) | `Wood_1.65.2_N5.zip` | Yes, few games |
| r4dsl.net, r4-dsl.net | `Wood_1.65.2_r4dsl.net.zip` | Yes, one game |
| EX4DS | `Wood_1.65.2_EX4DS.zip` | **No** |
| Acekard 2 / 2.1 / 2i | `Wood_1.65.2_Acekard2.zip` | Yes |
| r4ids.cn | `Wood_1.65.2_r4ids.cn.zip` | Yes |
| R4iTT and other clones of Acekard 2 (list below) | `Wood_1.65.2_Acekard2_Clones.zip` | Only r4ids.com |
| Amaze3DS | `Wood_1.65.2_Amaze3DS.zip` | **No** |
| EDGEi | `Wood_1.65.2_EDGEi.zip` | **No** |
| R4DSPro (r4dspro.com) | `Wood_1.65.2_R4DSPro.zip` | Yes |

The ones with **No** were only tested in an emulator. Please report if they work.

## Install
Back up your saves and old kernel files first, then copy everything in the zip to the root of your memory card.

- **DSTT**: some clones start another file name. Add a copy of `TTMENU.DAT` with that name and keep `TTMENU.DAT`
- **SuperCard DSONE**: not for the first DSONE without SDHC
- **DSpico**: keep the folder `_pico`. The card needs `picoLoader7.bin` and `picoLoader9.bin` in it to start (`Pico_Loader_DSPICO.zip` of [Pico Loader](https://github.com/LNH-team/pico-loader/releases))
- **R4 SDHC, N5, r4dsl.net, r4-dsl.net**
  - Copy every file of the zip, also over the stock ones. The program for the controller of the card is in them
  - Keep a copy of the old files. With them on the memory card the stock kernel is back, nothing is written to the card itself
  - Memory cards with more than 4 GB must be FAT32
  - There are several kinds of hardware with the same name. The zip is for all of them
  - Some N5 cards stop at "Loading..." with a memory card of 32 GB, with every kernel. Use a smaller one there, 2 GB and 4 GB work
- **Acekard 2, r4ids.cn and clones of Acekard 2**
  - Boot files: `AKMENU4.NDS` for Acekard 2, `_DS_MENU.DAT` for r4ids.cn. The clones start one or the other, so their zip has both
  - Clones: r4ids.com, r4i3d.com (2012 and newer), r4igold.cc 3DS, r4i-gold.me (2013 - 2015), r4isdhc.hk (before 2020, or without a year), r4isdhc.com (2013 and newer, Dual-Core), r4i-drive.com, r4infinity Dual-Core, r4isdhc.in, r4ixds, r4sdhc.com V3DSU, R4 Ultra, R4iTT
  - **Not for** Amaze3DS, EDGEi and R4DSPro (they have their own zips), R4iDeluxe and the original R4. On R4DSPro it would break the files on the memory card
  - The first test should be on a card you can afford to lose. **Never use a kernel for DSTT or r4i-sdhc.com on these cards**, it can break them for good
- **R4DSPro**: only use its own zip, and make the first test with a memory card that has nothing important on it. Never use YSMenu or a kernel for DSTT on this card, it can break it for good
- Ace3DS+, Gateway Blue, original R4, R4 SDHC, N5, r4dsl.net, r4-dsl.net, EX4DS, r4ids.cn, clones of Acekard 2, Amaze3DS and R4DSPro use the same file names: only one of them can be on a memory card. The other cards can share one with each other and with one of these, but not Acekard 2 with its clones

**Updating? Do not copy `__rpg/globalsettings.ini`, it would reset your settings.**

> [!IMPORTANT]
> **The driver for homebrew has a new name.** It was `__rpg/game.dldi` for all cards, now each card has its own, such as `ace3dsp_sd.dldi` or `dstt_sd.dldi`. Copy the new `__rpg` folder together with the new boot file. The old `game.dldi` is not used any more and can be deleted, unless an older kernel is on the memory card too. Games, saves and save states are not affected.

## New in 1.65.2
New cards:
- N5 of dsn5.com: games, soft reset and save states. Works with 2 GB and 4 GB, and on some cards with 32 GB
- r4dsl.net and r4-dsl.net, clones of N5

Faster:
- R4 SDHC, N5, r4dsl.net and r4-dsl.net: the first save state in a slot

Fixed:
- The same cards: the driver for homebrew can not read from a wrong place any more after one wrong answer of the card

Nothing else has changed since 1.65.1.

## New in 1.65.1
New card:
- R4 SDHC of r4sdhc.com and ndslr4.com, all three kinds of its hardware: games, saves, sleep, soft reset, in-game menu and save states, also with memory cards bigger than 4 GB. The program for the controller in the card is written new, nothing of the stock kernel is needed

Fixed:
- All cards: Mario vs. Donkey Kong - Mini-Land Mayhem! (USA, Rev 2) froze before the first level
- R4iLS: soft reset and the in-game menu did not work if only `_DSMENU.DAT` was on the memory card
- Acekard 2: soft reset and the in-game menu did not work with only `AKMENU4.NDS`. Acekard 2, r4ids.cn and the clones have their own zips now
- Original R4: files behind the first 4 GB of the memory card are refused. The card can not reach them, and a write would have damaged other files

Faster:
- All cards with save states: games start faster when "Save States" is on
- Original R4: making a save state writes less

Known problem, not new:
- A save state made while the game is writing its own save can hang after loading. Wait until the game has finished writing before you make one

## New in 1.65
New cards:
- EZ-Flash Parallel. Compared with the official kernel 1.06:
  - Faster menu and loading of games. **Reading inside a game is not faster**, games that stutter because of it can still do so
  - Sleep works with a closed lid
  - Games can not write to the chip that starts the card any more, which could break it
  - Written save files are checked, and written again if needed
  - In-game menu, save states, cheats in the game. Making a save state is slow on this card: about 25 seconds the first time in a slot, about 5 seconds when the slot is used again
- DSpico, DS mode only
- Gateway Blue
- Original R4, with in-game menu and save states
- EX4DS
- Acekard 2, R4iTT and other cards for BL2CK OS
- Amaze3DS and EDGEi
- R4DSPro (r4dspro.com)
- States made on EZ-Flash Parallel can be loaded on every card with 1.65, but not with 1.64 or 1.64.1
- Only the fixes below for the cards that 1.64 and 1.64.1 already had

## Fixed from 1.64 to 1.65
On all cards:
- Emily the Strange - Strangerous did not start
- Puppy Palace did not start
- Music was distorted after the in-game menu was open
- The clock in the menu stood still
- Broken picture for a moment before "Loading" at the start of a game
- Empty screen if the memory card can not be used: now there is a message

## New in 1.64.1
- DSTT (`TTMENU.DAT`) and SuperCard DSONE SDHC / DSONEi (`SCFW.SC`)

## New in 1.64
- In-game menu: L+R+Select. **It is off by default, turn on "Save States" in the settings**, or for one game with Y on the game, Y again, second page
- Save states: four slots and a quick slot (Select+X saves, Select+Y loads). They can be used on all of these cards
- Cheats can be turned on and off in the game
- Reset, exit to menu and brightness in the game
- Each game needs about 30 MB on the memory card for its states
- The save file of the game is a part of a state: loading a state brings back the save file of that time too. The one it replaced is kept as `<save file>.bak`

## Since 1.62
1.63 has added r4i-sdhc.com cards and bug fixes, they are included too: [1.63](https://github.com/soulpower11/woodrpg/releases/tag/v1.63)

Full list: [CHANGELOG.md](https://github.com/soulpower11/woodrpg/blob/v1.65.2/CHANGELOG.md)

## Credits
yellow wood goblin and the others who made Wood R.P.G., LNH team, lifehackerhansol, DS-Homebrew, Gericom, Chishm and WinterMute. Details: [README](https://github.com/soulpower11/woodrpg/blob/v1.65.2/README.md#credits)

## AI notice
Most of the changes since Wood R.P.G. 1.25 were written by an AI (Claude by Anthropic), directed and tested by soulpower11. There can be mistakes, so please report problems.

## License and source
GPL3, see [license.txt](https://github.com/soulpower11/woodrpg/blob/v1.65.2/license.txt). The source code is in [this repo](https://github.com/soulpower11/woodrpg/tree/v1.65.2).
