# Program for the controller of the R4 SDHC

The R4 SDHC (r4sdhc.com, ndslr4.com) has a small controller (8051) between the DS and the memory card. A start program in the card loads the
real one from `_DS_MENU.DAT`, at every start. It is written new for Wood, with nothing of the stock kernel in it, so the boot file is
complete. How the hardware works was found with tests on cards and by reading the stock program.

Nothing is written to the card itself. With the old `_DS_MENU.DAT` on the memory card the stock kernel is back.

| File | |
|---|---|
| `card.c` | commands of the DS, memory card, FAT16 and FAT32, where the boot file is |
| `bus.asm`, `pins_b.asm`, `pins_c.asm` | the side of the DS for hardware B and C. A second chip drives the memory card there |
| `bus_a.asm` | the same for hardware A, where the controller moves the data by itself |
| `own_a.bin`, `own_b.bin`, `own_c.bin` | the results of `build.sh`, tested on real cards |

Three kinds of hardware have the same name. The boot file has all three programs, see `../pack_r4sdhc.py`, and each card takes its own.

The commands are the ones of the original R4: B0 information, B8 id, B9 and BA read a sector, BB and BC write one, B4 to B7 read a file.
Addresses are numbers of sectors, so memory cards bigger than 4 GB work. The answer B56801F4 to B0 tells Wood about it. B0 with 57 as the last byte
gives the version: 574F0400 (B), 574F040C (C), 574F043A (A).

Hardware A has its data ready later than B and C: the DS has to wait 0x18 clocks before the data (bits 16 to 21 of 0x40001a4). With 1, which games
had before, they stay white.

`sdcc` is only needed after a change: `./build.sh`.
