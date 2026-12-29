# Wood R.P.G. for DS flashcards

The Wood R.P.G. 1.25 source, brought to the level of the official Wood 1.62 for R4, R4iDSN and Acekard R.P.G., and made for
the cards below. Menu, game loader and the `__rpg` folder are built from source. It is not made by the
authors of Wood. What is not included is listed in the changelog.

- [CHANGELOG.md](CHANGELOG.md): 1.62 to 1.65.3
- [blocksds/BUILDING.md](blocksds/BUILDING.md): how to build it with BlocksDS
- [akloader/patches/rts/README.md](akloader/patches/rts/README.md): in-game menu with save states and cheats, off by default
- [woodloader/README.md](woodloader/README.md): Wood Loader, the game loader for other launchers: how it works and how a launcher can use it. It has its own releases
- [libiodstt/README.md](libiodstt/README.md): r4i-sdhc.com, DSTT and DSONE SDHC cards. The same for
  [EZ-Flash Parallel](libioezp/README.md), [DSpico](libiodspico/README.md), [EDGE and CycloDS Evolution](libioedge/README.md) and [Acekard 2 and its clones](libioak2/README.md)
- [blocksds/r4sdhc/README.md](blocksds/r4sdhc/README.md): program for the controller of R4 SDHC, N5, r4dsl.net and r4-dsl.net

## Supported cards
| Card | Build | Boot file | Tested on a real card |
|---|---|---|---|
| Ace3DS+, R4iLS | `ace3dsp`, `out/` | `_DS_MENU.DAT`, `_DSMENU.DAT` | Yes |
| r4i-sdhc.com | `dstt`, `out-dstt/` | `R4.DAT` | Yes |
| DSTT | `ttmenu`, `out-ttmenu/` | `TTMENU.DAT` | Yes |
| SuperCard DSONE SDHC, DSONEi (not the first DSONE without SDHC) | `scfw`, `out-scfw/` | `SCFW.SC` | Yes |
| EZ-Flash Parallel | `ezp`, `out-ezp/` | `EZDS.dat` | Yes, a few games |
| DSpico | `dspico`, `out-dspico/` | `_picoboot.nds` | Yes, very few games |
| EDGE of edge-ds.cn, not iEDGE or EDGEi | `edge`, `out-edge/` | `WOOD.NDS`, started from the menu of the card | Yes, few games |
| CycloDS Evolution, not iEvolution | `cyclods`, `out-cyclods/` | `WOOD.NDS`, started from the menu of the card, or as `autoload.nds` | Yes, few games |
| Gateway Blue (blue DS card of the Gateway 3DS) | `gateway`, `out-gateway/` | `_DSMENU.DAT` | Yes |
| Original R4 (the first one, memory cards up to 2 GB) | `r4`, `out-r4/` | `_DS_MENU.DAT` | Yes, very few games |
| EX4DS | `ex4ds`, `out-ex4ds/` | `_DS_MENU.DAT` | **No** |
| Acekard 2 / 2.1 / 2i | `ak2`, `out-ak2/` | `AKMENU4.NDS` | Yes |
| r4ids.cn | `r4ids`, `out-r4ids/` | `_DS_MENU.DAT` | Yes |
| R4iTT and other clones of Acekard 2 | `ak2clone`, `out-ak2clone/` | `_DS_MENU.DAT`, `AKMENU4.NDS` | Only r4ids.com |
| Amaze3DS | `amaze3ds`, `out-amaze3ds/` | `_DS_MENU.DAT` | **No** |
| EDGEi | `edgei`, `out-edgei/` | `DSEDGEI.DAT` | **No** |
| R4DSPro (r4dspro.com) | `r4dspro`, `out-r4dspro/` | `_DS_MENU.DAT` | Yes |
| R4 SDHC (r4sdhc.com, ndslr4.com) | `r4sdhc`, `out-r4sdhc/` | `_DS_MENU.DAT`, `_DS_MENU.INI` | Yes, few games |
| N5 (dsn5.com) | `n5`, `out-n5/` | `_DS_MENU.DAT`, `_DS_MENU.INI`, `_AX_MENU.DAT` | Yes, few games |
| r4dsl.net (N5 clone) | `r4dsl`, `out-r4dsl/` | `_DS_MENU.DAT`, `_R4__III.DAT` | Yes, one game |
| r4-dsl.net (R4 SDHC clone) | `r4-dsl`, `out-r4-dsl/` | `_DS_MENU.DAT` | Yes |

`./build_blocksds.sh <build>` makes them. Ready zips are in the [releases](https://github.com/soulpower11/woodrpg/releases).

## Install
Back up your save files and old kernel files. Then copy the boot files from the table and the folder `__rpg` to the root of the memory card.
**A file for another card can damage yours.**

- **R4i SDHC with V2.10T or V2.20T on the label**: use the build for r4i-sdhc.com (`R4.DAT`). The card also needs `_DS_MENU.DAT` of the maker in the
  root of the memory card, without it the screen stays white. It is not in the zip: keep the one you have, or see the
  [guide for this card](https://sanrax.github.io/flashcart-guides/cart-guides/v2_10T/). Never use the build `r4sdhc` on it
- **EDGE**: keep `EDGE.DAT` and its folders. Copy `WOOD.NDS` and `__rpg` to the root of the memory card and start `WOOD.NDS` from the menu of
  the card. See [libioedge/README.md](libioedge/README.md). The menu makes a `.sav` file for `WOOD.NDS`, it is not used
- **CycloDS Evolution**: keep the files of the card. Copy `WOOD.NDS` and `__rpg` to the root of the memory card and start `WOOD.NDS` from the menu
  of the card. To start Wood when the console is switched on, name it `autoload.nds`. On CycloDS iEvolution only the menu
  works, started from the menu of the card: it uses the driver of the card, and there is none for games yet
- **DSpico**: the folder `_pico` also needs `picoLoader7.bin` and `picoLoader9.bin` of
  [Pico Loader](https://github.com/LNH-team/pico-loader/releases), see [libiodspico/README.md](libiodspico/README.md)
- **R4 SDHC, N5, r4dsl.net, r4-dsl.net**: copy all boot files of the table, also over the stock ones. With the old files the stock kernel is back.
  Some N5 cards stop at "Loading..." with a memory card of 32 GB, with every kernel: use a smaller one there, 2 GB and 4 GB work
- **Acekard 2, r4ids.cn and clones of Acekard 2**: make the first test on a card you can afford to lose. Never use a kernel for DSTT or
  r4i-sdhc.com on them, it can break them for good
  - Clones: r4ids.com, r4i3d.com (2012 and newer), r4igold.cc 3DS, r4i-gold.me (2013 - 2015), r4isdhc.hk (before 2020, or without a year),
    r4isdhc.com (2013 and newer, Dual-Core), r4i-drive.com, r4infinity Dual-Core, r4isdhc.in, r4ixds, r4sdhc.com V3DSU, R4 Ultra, R4iTT
  - Not for Amaze3DS, EDGEi and R4DSPro, which have their own builds, and not for R4iDeluxe and the original R4. On R4DSPro it would break the
    files on the memory card

The boot file of a card can be another menu too, which starts Wood from a file with another name in the root. Going back to the menu from a
game finds Wood by a label in the file. If there are more files of Wood for the card, the one with the usual name is taken, then `wood.nds`.
Wood can also be in a folder. Some menus tell it the name of its file, as Pico Launcher and nds-miniboot do, with others Wood looks for its file when it
starts and there is none in the root. It keeps the place in
`__rpg/globalsettings.ini`, one line for each card, such as `woodLocationDspico = fat0:/apps/wood.nds`. This file comes first then. The
line can also be written by hand in `[system]`: the name of the build comes after `woodLocation`, but it is `R4ds` for `r4`, `Acekard2` for `ak2`, and
`R4sdhc` for `n5`, `r4dsl` and `r4-dsl` too. `__rpg` stays in the root.

Files of an existing 1.62 `__rpg` still work. `globalsettings.ini` and `backlight.ini` are not included, the menu writes them. So an update keeps the
settings, and a new installation starts with the skin zelda. Without any skin in `__rpg/ui` the menu has a plain look of its own.

Other cards (`rpg`, `ak2i`, `r4idsn`) are not tested with these changes.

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
- Gericom: libtwl
- Michael Chisholm (Chishm) and Dave Murphy (WinterMute): DLDI

Their copyright notices are in `third_party.txt`.

## License
GPL3, see `license.txt`.
