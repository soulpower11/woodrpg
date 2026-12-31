Card driver for DSTT hardware with SDHC support, made for r4i-sdhc.com and r4isdhc.com (2014+) cards.
The original DSTT takes the same commands and uses it too, only its boot file is different: `TTMENU.DAT`, a normal `.nds` file.
SuperCard DSONE SDHC and DSONEi as well, with `SCFW.SC`. The first SuperCard DSONE without SDHC has other commands and does not work with it.

`scds/` is taken from https://github.com/DS-Homebrew/DLDI (`blocksds/`, commit 7821772), zlib license:
driver (C) 2006 SuperCard, 2023 lifehackerhansol, libtwl (C) 2024 Gericom.
Added to `scdssdhc.c`: one function, and a limit for the time of a read. Without an answer the card is started again and the read is repeated, up to 3 times.
`__rpg/dstt_sd.dldi` for homebrew is built from the same files, see `dldi/dstt_sd`.
