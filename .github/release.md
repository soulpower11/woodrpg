Wood 1.64.1 for Ace3DS+ / R4iLS, r4i-sdhc.com, DSTT and SuperCard DSONE SDHC cards, built from source with BlocksDS. Unofficial, not made by the authors of Wood, and not related to the Wood R4iDS Gold kernels of r4ids.cn.

**Tested on real cards, but not with every game. Back up your saves and old kernel files first.**

## Install
Copy everything in the zip for your card to the root of your memory card.
- Ace3DS+ / R4iLS: `Wood_1.64.1_Ace3DS.zip`
- r4i-sdhc.com (DSTT hardware with SDHC): `Wood_1.64.1_r4i-sdhc.zip`
- DSTT: `Wood_1.64.1_DSTT.zip`. Some clones start another file name: add a copy of `TTMENU.DAT` with that name and keep `TTMENU.DAT`
- SuperCard DSONE SDHC and DSONEi: `Wood_1.64.1_DSONE_SDHC.zip`. **Not for the first DSONE without SDHC**

All of them can be on the same memory card.

**Updating? Do not copy `__rpg/globalsettings.ini`, it would reset your settings.**

## New in 1.64.1
- DSTT (`TTMENU.DAT`) and SuperCard DSONE SDHC / DSONEi (`SCFW.SC`)
- Nothing else has changed for Ace3DS+ and r4i-sdhc.com, no need to update from 1.64

## New in 1.64
- In-game menu: L+R+Select. **It is off by default, turn on "Save States" in the settings**, or for one game with Y on the game, Y again, second page
- Save states: four slots and a quick slot (Select+X saves, Select+Y loads). They can be used on all of these cards
- Cheats can be turned on and off in the game
- Reset, exit to menu and brightness in the game
- Each game needs about 30 MB on the memory card for its states
- The save file of the game is a part of a state: loading a state brings back the save file of that time too. The one it replaced is kept as `<save file>.bak`

## Since 1.62
1.63 has added r4i-sdhc.com cards and bug fixes, they are included too: [1.63](https://github.com/soulpower11/woodrpg/releases/tag/v1.63)

Full list: [CHANGELOG.md](https://github.com/soulpower11/woodrpg/blob/v1.64.1/CHANGELOG.md)

## AI notice
Most of the changes since Wood R.P.G. 1.25 were written by an AI (Claude by Anthropic), directed and tested by soulpower11. There can be mistakes, so please report problems.

## License and source
GPL3, see [license.txt](https://github.com/soulpower11/woodrpg/blob/v1.64.1/license.txt). The source code is in [this repo](https://github.com/soulpower11/woodrpg/tree/v1.64.1).
