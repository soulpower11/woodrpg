# Wood R.P.G. for DS flashcards

The Wood R.P.G. 1.25 source, brought to the level of the official Wood 1.62 for R4, R4iDSN and Acekard R.P.G., and made for
the cards below. Menu, game loader and the `__rpg` folder are built from source. It is not made by the
authors of Wood. What is not included is listed in the changelog.

- [CHANGELOG.md](CHANGELOG.md): 1.62 to 1.64.1, and the changes after it
- [blocksds/BUILDING.md](blocksds/BUILDING.md): how to build it with BlocksDS
- [akloader/patches/rts/README.md](akloader/patches/rts/README.md): in-game menu with save states and cheats, off by default
- [libiodstt/README.md](libiodstt/README.md): r4i-sdhc.com, DSTT and DSONE SDHC cards. The same for
  [EZ-Flash Parallel](libioezp/README.md) and [DSpico](libiodspico/README.md)

## Supported cards
| Card | Build | Boot file | Tested on a real card |
|---|---|---|---|
| Ace3DS+, R4iLS | `ace3dsp`, `out/` | `_DS_MENU.DAT`, `_DSMENU.DAT` | Yes |
| r4i-sdhc.com | `dstt`, `out-dstt/` | `R4.DAT` | Yes |
| DSTT | `ttmenu`, `out-ttmenu/` | `TTMENU.DAT` | Yes |
| SuperCard DSONE SDHC, DSONEi (not the first DSONE without SDHC) | `scfw`, `out-scfw/` | `SCFW.SC` | Yes |
| EZ-Flash Parallel | `ezp`, `out-ezp/` | `EZDS.dat` | Yes, a few games |
| DSpico | `dspico`, `out-dspico/` | `_picoboot.nds` | Yes, very few games |
| Gateway Blue (blue DS card of the Gateway 3DS) | `gateway`, `out-gateway/` | `_DSMENU.DAT` | **No** |
| Original R4 (the first one, memory cards up to 2 GB) | `r4`, `out-r4/` | `_DS_MENU.DAT` | **No** |
| EX4DS | `ex4ds`, `out-ex4ds/` | `_DS_MENU.DAT` | **No** |

`./build_blocksds.sh <build>` makes them. Ready zips are in the [releases](https://github.com/soulpower11/woodrpg/releases).

## Install
Copy the boot file and the folder `__rpg` of your card to the root of the memory card. **A file for another card can damage yours.**
- DSpico also needs `picoLoader7.bin` and `picoLoader9.bin` of [Pico Loader](https://github.com/LNH-team/pico-loader/releases) in the
  folder `_pico`, see [libiodspico/README.md](libiodspico/README.md)

Keep a copy of your old files, and of your save files. Files of an existing 1.62 `__rpg` still work. `globalsettings.ini` is the one of the official
package and sets the skin gbatemp: do not copy it if you want to keep your settings. `backlight.ini` is
not included, the menu writes it.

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
- lifehackerhansol and [DS-Homebrew/DLDI](https://github.com/DS-Homebrew/DLDI): drivers for Ace3DS+, DSTT hardware and EZ-Flash Parallel.
  The header for Gateway Blue is described in [flashcard-bootstrap](https://github.com/lifehackerhansol/flashcard-bootstrap)
- Gericom: libtwl
- Michael Chisholm (Chishm) and Dave Murphy (WinterMute): DLDI

Their copyright notices are in `third_party.txt`.

## License
GPL3, see `license.txt`.
