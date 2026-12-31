Wood is a menu and game loader for DS flashcards. This version is built from source with BlocksDS. Unofficial, not made by the authors of Wood, and not related to the Wood R4iDS Gold kernels of r4ids.cn.

## Supported cards
Download the zip for your card. **A file for another card can damage yours**, so look at the name on the card first.

| Card | File | Tested on a real card |
|---|---|---|
| Ace3DS+, R4iLS | `Wood_1.66_Ace3DS.zip` | Yes |
| r4i-sdhc.com | `Wood_1.66_r4i-sdhc.zip` | Yes |
| DSTT | `Wood_1.66_DSTT.zip` | Yes |
| SuperCard DSONE SDHC, DSONEi | `Wood_1.66_DSONE_SDHC.zip` | Yes |
| EZ-Flash Parallel | `Wood_1.66_EZ-Flash_Parallel.zip` | Yes, a few games |
| DSpico | `Wood_1.66_DSpico.zip` | Yes, very few games |
| EDGE (edge-ds.cn), not iEDGE or EDGEi | `Wood_1.66_EDGE.zip` | Yes, few games |
| CycloDS Evolution, not iEvolution | `Wood_1.66_CycloDS_Evolution.zip` | Yes, few games |
| Gateway Blue (blue DS card of the Gateway 3DS) | `Wood_1.66_Gateway_Blue.zip` | Yes |
| Original R4 (the first one, memory cards up to 2 GB) | `Wood_1.66_R4.zip` | Yes, very few games |
| R4 SDHC (r4sdhc.com, ndslr4.com) | `Wood_1.66_R4SDHC.zip` | Yes, few games |
| N5 (dsn5.com) | `Wood_1.66_N5.zip` | Yes, few games |
| r4-dsl.net | `Wood_1.66_r4-dsl.net.zip` | Yes |
| r4dsl.net | `Wood_1.66_r4dsl.net.zip` | Yes, one game |
| EX4DS | `Wood_1.66_EX4DS.zip` | **No** |
| Acekard 2 / 2.1 / 2i | `Wood_1.66_Acekard2.zip` | Yes |
| r4ids.cn | `Wood_1.66_r4ids.cn.zip` | Yes |
| R4iTT and other clones of Acekard 2 (list below) | `Wood_1.66_Acekard2_Clones.zip` | Only r4ids.com |
| Amaze3DS | `Wood_1.66_Amaze3DS.zip` | **No** |
| EDGEi | `Wood_1.66_EDGEi.zip` | **No** |
| R4DSPro (r4dspro.com) | `Wood_1.66_R4DSPro.zip` | Yes |

The ones with **No** were only tested in an emulator. Please report if they work.

## Install
Back up your saves and old kernel files first, then copy everything in the zip to the root of your memory card.

- **R4i SDHC with V2.10T or V2.20T on the label**: use `Wood_1.66_r4i-sdhc.zip`. The card also needs `_DS_MENU.DAT` of the maker next to `R4.DAT`, without it the screen stays white. It is not in the zip: keep the one you have, or see the [guide for this card](https://sanrax.github.io/flashcart-guides/cart-guides/v2_10T/). **Do not use the R4SDHC zip on it**
- **DSTT**: some clones start another file name. Add a copy of `TTMENU.DAT` with that name and keep `TTMENU.DAT`
- **SuperCard DSONE**: not for the first DSONE without SDHC
- **DSpico**: keep the folder `_pico`. The card needs `picoLoader7.bin` and `picoLoader9.bin` in it to start (`Pico_Loader_DSPICO.zip` of [Pico Loader](https://github.com/LNH-team/pico-loader/releases))
- **EDGE**: keep `EDGE.DAT` and its folders, and start `WOOD.NDS` from the menu of the card. An SDHC memory card is better: save states are slow with 2 GB or less. The menu makes a `.sav` file for `WOOD.NDS`, ignore it
- **CycloDS Evolution**: keep the files of the card, and start `WOOD.NDS` from its menu. To start Wood when the console is switched on, name it `autoload.nds`. An SDHC memory card is better: save states are slow with 2 GB or less
- **R4 SDHC, N5, r4dsl.net, r4-dsl.net**
  - Copy every file of the zip, also over the stock ones. The program for the controller of the card is in them
  - Keep a copy of the old files. With them on the memory card the stock kernel is back, nothing is written to the card itself
  - Memory cards with more than 4 GB must be FAT32
  - There are several kinds of hardware with the same name. The zip is for all of them
  - Some N5 cards stop at "Loading..." with a memory card of 32 GB, with every kernel. Use a smaller one there, 2 GB and 4 GB work
- **r4-dsl.net or r4dsl.net**: the label of the card has no website, so it can be hard to know which one you have. Try `Wood_1.66_r4-dsl.net.zip` first. If it does not work, try `Wood_1.66_r4dsl.net.zip` and copy all its files over the ones of the first try
- **Acekard 2, r4ids.cn and clones of Acekard 2**
  - Boot files: `AKMENU4.NDS` for Acekard 2, `_DS_MENU.DAT` for r4ids.cn. The clones start one or the other, so their zip has both
  - Clones: r4ids.com, r4i3d.com (2012 and newer), r4igold.cc 3DS, r4i-gold.me (2013 - 2015), r4isdhc.hk (before 2020, or without a year), r4isdhc.com (2013 and newer, Dual-Core), r4i-drive.com, r4infinity Dual-Core, r4isdhc.in, r4ixds, r4sdhc.com V3DSU, R4 Ultra, R4iTT
  - **Not for** Amaze3DS, EDGEi and R4DSPro (they have their own zips), R4iDeluxe and the original R4. On R4DSPro it would break the files on the memory card
  - The first test should be on a card you can afford to lose. **Never use a kernel for DSTT or r4i-sdhc.com on these cards**, it can break them for good
- **R4DSPro**: only use its own zip, and make the first test with a memory card that has nothing important on it. Never use YSMenu or a kernel for DSTT on this card, it can break it for good
- Ace3DS+, Gateway Blue, original R4, R4 SDHC, N5, r4dsl.net, r4-dsl.net, EX4DS, r4ids.cn, clones of Acekard 2, Amaze3DS and R4DSPro use the same file names: only one of them can be on a memory card. The other cards can share one with each other and with one of these, but not Acekard 2 with its clones

## New in 1.66
**Happy New Year!** This release is about the menu, with many features known from AKAIO. [Pictures](https://github.com/soulpower11/woodrpg/blob/v1.66/README.md#features)

- **Saves** (Y on a game, then L): four save slots with dates, three backups for each, and restore. Saves go along when a game is copied, moved or deleted
- **Open with**: more than one program for a file type, `.gba` too. Set them in `__rpg/associations.ini`
- **Text reader** with bookmarks, and icons for music, pictures, video and games of other consoles
- **Moving icons** of DSi games, on a DS and DS Lite too
- **Shortcuts** for cheats, reset and save states of a game. Help in the START menu shows all keys
- New settings: sorting, hide file endings, scrolling with the stylus, start last game at power on, and the keys of the in-game menu
- **Skins** can have their own font, and 24-bit and 32-bit pictures. Without a skin the menu has a look of its own
- CycloDS Evolution: saving in a game is much faster

Fixed:
- Kim Possible - Kimmunicator stopped at a reset, Luminous Arc 2 at the first start without a save
- In-game menu: wrong music or a stop after saving a state in games such as Zelda - Spirit Tracks, and games that froze after a cheat was changed
- Errors when a game was copied in a folder with many games, and "Fragmented file" after a copy
- Safe Mode can be turned off in the menu again

> [!IMPORTANT]
> - The setting "Save States" is called **"Real Time Save"** now. Your setting is taken over
> - Do you use **Wood Loader** too? Update it to 1.2, older ones do not know the new name
> - Copy the whole folder `__rpg` with the boot file, not only the boot file

Known problem, not new:
- A save state made while the game is writing its own save can hang after loading. Wait until the game has finished writing before you make one

The in-game menu (L+R+Select) and save states (Select+X saves, Select+Y loads) are off by default: turn on "Real Time Save" in the settings, page "Patches".

All changes, also of older versions: [CHANGELOG.md](https://github.com/soulpower11/woodrpg/blob/v1.66/CHANGELOG.md)

## Credits
yellow wood goblin and the others who made Wood R.P.G., LNH team, lifehackerhansol, DS-Homebrew, Gericom, Chishm and WinterMute. Details: [README](https://github.com/soulpower11/woodrpg/blob/v1.66/README.md#credits)

## AI notice
Most of the changes since Wood R.P.G. 1.25 were written by an AI (Claude by Anthropic), directed and tested by soulpower11. There can be mistakes, so please report problems.

## License and source
GPL3, see [license.txt](https://github.com/soulpower11/woodrpg/blob/v1.66/license.txt). The source code is in [this repo](https://github.com/soulpower11/woodrpg/tree/v1.66).
