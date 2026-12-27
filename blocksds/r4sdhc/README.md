# Program for the controller of the R4 SDHC

The R4 SDHC (r4sdhc.com, ndslr4.com) has a small controller (8051) between the DS and the memory card. A start program in the card loads the
real one from `_DS_MENU.DAT`, at every start. It is written new for Wood, with nothing of the stock kernel in it, so the boot file is
complete. How the hardware works was found with tests on cards and by reading the stock program.

Nothing is written to the card itself. With the old `_DS_MENU.DAT` on the memory card the stock kernel is back.

| File | |
|---|---|
| `card.c` | commands of the DS, memory card, FAT16 and FAT32, where the boot file is |
| `bus.asm`, `pins_*.asm` | the side of the DS for hardware B and C, and for clones of N5. A second chip drives the memory card there |
| `bus_a.asm` | the same for hardware A, where the controller moves the data by itself |
| `own_a.bin`, `own_b.bin`, `own_c.bin` | the results of `build.sh`, tested on real cards |
| `own_n5b.bin`, `own_n5c.bin` | the same for r4dsl.net and r4-dsl.net. The cards start and run Wood with them, it is not known which of the two they took |

Three kinds of hardware have the same name. The boot file has all three programs, see `../pack_r4sdhc.py`, and each card takes its own.

The commands are the ones of the original R4: B0 information, B8 id, B9 and BA read a sector, BB and BC write one, B4 to B7 read a file.
Addresses are numbers of sectors, so memory cards bigger than 4 GB work. The answer B56801F4 to B0 tells Wood about it. B0 with 57 as the last byte
gives the version: 574F0400 (B), 574F040C (C), 574F043A (A).

Hardware A has its data ready later than B and C: the DS has to wait 0x18 clocks before the data (bits 16 to 21 of 0x40001a4). With 1, which games
had before, they stay white.

## r4dsl.net, r4-dsl.net

These cards are clones of N5. They have the same kind of controller, but take the program from `_R4__III.DAT` (N5: `_AX_MENU.DAT`) and not from
`_DS_MENU.DAT`. So any .nds file can be `_DS_MENU.DAT`, and nothing starts without `_R4__III.DAT`. The stock file has two programs, for hardware
like B and like C. Only some wires are at other places, see `pins_n5b.asm` and `pins_n5c.asm`.

With the stock file addresses are bytes, so only the first 4 GB of a memory card can be used. `../pack_n5.py` makes an own `_R4__III.DAT`, with
numbers of sectors. It is in the build `r4dsl`, the kernel is the same as for the R4 SDHC. Tested on a card of r4dsl.net with a memory card of 32 GB:
Wood and a game start. The card of r4-dsl.net works with it too. Files behind the first 4 GB are not tested yet.

`sdcc` is only needed after a change: `./build.sh`.
