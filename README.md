# Wood R.P.G. 1.62 for Ace3DS+

The Wood R.P.G. 1.25 source, brought to the level of the official Wood 1.62 for R4, R4iDSN and Acekard R.P.G., and made for
Ace3DS+ / R4iLS cards. Menu, game loader and the `__rpg` folder are built from source. It is not made by the authors of Wood.
What is not included is listed in the changelog.

- [CHANGELOG.md](CHANGELOG.md): fixes on top of the official 1.62, and what was added since 1.25
- [BUILDING_ACE3DSP.md](BUILDING_ACE3DSP.md): how to build it

New features (save states, in-game menu, other cards) are in the branch `blocksds`.

## Install
Copy `_DS_MENU.DAT`, `_DSMENU.DAT` and the folder `__rpg` to the memory card. Keep a copy of your old files, and of your save files.
`globalsettings.ini` is the one of the official
package and sets the skin gbatemp: do not copy it if you want to keep your settings.

## AI notice
The changes since Wood R.P.G. 1.25 were mostly written by an AI (Claude by Anthropic), directed and tested by
[soulpower11](https://github.com/soulpower11). This includes the code that was recovered from the official 1.62 kernels. Most
tests were made in emulators, only some on real hardware, so there can be mistakes. Keep copies of your save files, and please
report problems.

See `license.txt` for the license (GPL3).
