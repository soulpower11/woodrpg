Card driver for Acekard 2 / 2.1 / 2i and cards with the same hardware: R4iTT, r4ids.cn, r4i3d.com and others which start `_ds_menu.dat` of BL2CK OS.

**Never use a kernel for DSTT on these cards, or this one on a DSTT:** commands which are harmless on one write to the start chip of the other,
and the card does not start again. The driver only works if the id of the card is right, and `rpg/` has all commands it can send.
Writes of many sectors do not work right on r4dspro.com and break the file system there
(https://sanrax.github.io/flashcart-guides/cart-guides/r4dspro/), R4iDeluxe may have the same. So `build_blocksds.sh r4dspro` only writes
sectors one by one, and its driver for homebrew is `__rpg/ak2_sd_singlewrite.dldi`. On the other cards the menu and homebrew write many
sectors at once. Code in games always writes one by one.

`rpg/` is taken (one function added to `iorpg.c`) from https://github.com/DS-Homebrew/DLDI (`blocksds/`, commit 7821772), zlib license:
driver (C) 2023 lifehackerhansol, libtwl (C) 2024 Gericom. `__rpg/ak2_sd.dldi` for homebrew is built from the same files, see `dldi/ak2_sd`.
