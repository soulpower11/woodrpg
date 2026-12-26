# Wood R.P.G. for Ace3DS+, r4i-sdhc.com, DSTT and DSONE SDHC

The Wood R.P.G. 1.25 source, brought to the level of the official Wood 1.62 for R4, R4iDSN and Acekard R.P.G., and made for
Ace3DS+ / R4iLS, r4i-sdhc.com, DSTT and SuperCard DSONE SDHC cards. Menu, game loader and the `__rpg` folder are built from source. It is not made by the
authors of Wood. What is not included is listed in the changelog.

- [CHANGELOG.md](CHANGELOG.md): 1.62, 1.63, 1.64 and 1.64.1
- [blocksds/BUILDING.md](blocksds/BUILDING.md): how to build it with BlocksDS, `./build_blocksds.sh ace3dsp`, `./build_blocksds.sh dstt`, `./build_blocksds.sh ttmenu` or `./build_blocksds.sh scfw`
- [akloader/patches/rts/README.md](akloader/patches/rts/README.md): in-game menu with save states and cheats, off by default
- [libiodstt/README.md](libiodstt/README.md): r4i-sdhc.com, DSTT and DSONE SDHC cards

## Install
- Ace3DS+ / R4iLS: copy `_DS_MENU.DAT`, `_DSMENU.DAT` and the folder `__rpg` from `out/` to the memory card
- r4i-sdhc.com: copy `R4.DAT` and the folder `__rpg` from `out-dstt/`
- Original DSTT: copy `TTMENU.DAT` and the folder `__rpg` from `out-ttmenu/`
- SuperCard DSONE SDHC and DSONEi: copy `SCFW.SC` and the folder `__rpg` from `out-scfw/`. Not for the first DSONE without SDHC

Keep a copy of your old files, and of your save files. Files of an existing 1.62 `__rpg` still work. `globalsettings.ini` is the one of the official
package and sets the skin gbatemp: do not copy it if you want to keep your settings. `backlight.ini` is
not included, the menu writes it.

All of them are tested on real cards, but not with every game. Other cards (`rpg`, `r4`, `ak2i`, `r4idsn`) are not tested with these changes.

## AI notice
The changes since Wood R.P.G. 1.25 were mostly written by an AI (Claude by Anthropic), directed and tested by
[soulpower11](https://github.com/soulpower11). This includes the code that was recovered from the official 1.62 kernels. Most
tests were made in emulators, only some on real hardware, so there can be mistakes. Keep copies of your save files, and please
report problems.

See `license.txt` for the license (GPL3).
