# Wood R.P.G. 1.62

The Wood R.P.G. 1.25 source, brought to the level of the official Wood 1.62 for R4, R4iDSN and Acekard R.P.G. Menu, game
loader and the `__rpg` folder are built from source. It is not made by the authors of Wood. What is not included is listed in
the changelog.

- [CHANGELOG.md](CHANGELOG.md): fixes on top of the official 1.62, and what was added since 1.25
- [BUILDING.md](BUILDING.md): how to build it

New features (save states, in-game menu) are in the branch `main`, for Ace3DS+ / R4iLS and r4i-sdhc.com cards only.

## Cards
| Card | Files for the memory card | State |
| --- | --- | --- |
| Ace3DS+ / R4iLS | `_DS_MENU.DAT`, `_DSMENU.DAT`, `__rpg` | partly tested on a real card |
| original R4 | `_DS_MENU.DAT`, `__rpg` | **not tested on real cards**, only in an emulator |
| Acekard R.P.G. | `akmenu4.nds`, `__rpg` | **not tested on real cards** |
| R4iDSN | `_DSMENU.DAT`, `__rpg` | **not tested on real cards**, see the warning |

**Warning for R4iDSN: starting a game writes to the flash memory of the card. A mistake there can break the card for good.
The addresses are checked, but nobody has tried it on a card yet. Use it only with a card you can lose.** It is not part of the
releases until somebody has tested it.

Acekard 2i is not supported.

## Install
Take the zip for your card and copy everything in it to the memory card. Keep a copy of your old files, and of your save files.
`globalsettings.ini` is the one of the official Ace3DS+ package and sets the skin gbatemp: do not copy it if you want to keep
your settings.

## AI notice
The changes since Wood R.P.G. 1.25 were mostly written by an AI (Claude by Anthropic), directed and tested by
[soulpower11](https://github.com/soulpower11). This includes the code that was recovered from the official 1.62 kernels. Most
tests were made in emulators, only some on real hardware, so there can be mistakes. Keep copies of your save files, and please
report problems.

See `license.txt` for the license (GPL3).
