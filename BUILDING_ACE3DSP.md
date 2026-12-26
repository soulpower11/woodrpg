# Building Wood for Ace3DS+ / R4iLS

Needed: `arm-none-eabi-gcc` (tested with 13.2) with newlib, make, python3, `bdftopcf`, `ndstool` and `r4denc`
(in PATH). devkitARM is not needed, `compat/` replaces the parts of it that the source used.

    ./build_ace3dsp.sh

`out/` then has `_DS_MENU.DAT`, `_DSMENU.DAT` and `__rpg`, ready for the memory card. The `.nds` files there are the same
kernels before encryption.

- `akmenu4/`: the menu. `akloader/`: the game loader, it becomes a part of the menu
- `akloader/patches/`: code that goes into games. The results are in `akloader/arm9/data/ace3dsp`,
  `akloader/patches/build_ace3dsp.sh` makes them again
- `libioace3dsp/`: card driver. `dldi/ace3dsp_sd/`: driver for homebrew, `game.dldi`
- `savesize/`: list of save sizes for `savesize.bin`

The other cards of the 1.25 source are still there, but not built or tested.
