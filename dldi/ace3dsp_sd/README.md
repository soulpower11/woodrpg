Source of `game.dldi`, the driver that lets homebrew use the memory card of Ace3DS+ / R4iLS.

Taken from https://github.com/DS-Homebrew/DLDI (`blocksds/`, commit 7821772):
driver (C) 2023 lifehackerhansol, libtwl (C) 2024 Gericom, header (C) Michael Chisholm and Dave Murphy.
Zlib license, except `iointerface.c` (CC0). See the start of each file.

Changed for Wood: `cardExt_RomReadData4Byte` waits for the end of the command. It is built with the normal ARM compiler:
`Makefile`, `dldi.ld` and `include/nds/` are new and replace the parts of BlocksDS which the original needs.
