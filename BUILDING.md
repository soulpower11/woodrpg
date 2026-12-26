# Building Wood 1.62

Needed: `arm-none-eabi-gcc` (tested with 13.2) with newlib, make, python3, `bdftopcf`, `ndstool` and `r4denc`
(in PATH). devkitARM is not needed, `compat/` replaces the parts of it that the source used.

    ./build.sh CARD

| CARD | card | menu file |
| --- | --- | --- |
| `ace3dsp` (default) | Ace3DS+ / R4iLS | `_DS_MENU.DAT`, `_DSMENU.DAT` |
| `r4` | original R4 | `_DS_MENU.DAT` |
| `rpg` | Acekard R.P.G. | `akmenu4.nds` |
| `r4idsn` | R4iDSN | `_DSMENU.DAT` |

`out/CARD/` then has the menu and `__rpg`, ready for the memory card. `.nds` files next to a `.DAT` are the same kernels before
encryption, they are not needed on the card.

- `akmenu4/`: the menu. `akloader/`: the game loader, it becomes a part of the menu
- `akloader/patches/`: code that goes into games. The results are in `akloader/arm9/data/CARD`,
  `akloader/patches/build_card.sh CARD` makes them again
- `libioCARD/`: card driver. `dldi/`: drivers for homebrew
- `savesize/`: list of save sizes for `savesize.bin`

The Acekard 2i code (`ak2i`) of the 1.25 source is not updated and not built: its driver was never released, and there is no
official 1.62 for this card to compare with.

## R4iDSN: flash memory
This card keeps the map of the game file in its own flash memory. 0x00000-0x2ffff of it starts the card, a write there can break
the card for good. `ioRpgEraseFlash` and `ioRpgWriteFlashByte` in `libior4idsn` refuse every address outside
0x30000-0x7ffff. Keep this check inside these two functions.
