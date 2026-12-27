# Program for the controller of R4 SDHC, N5 and clones of N5

These cards have a small controller (8051) between the DS and the memory card. A start program in the card loads the real one from the memory card,
at every start. The programs here are written new for Wood, with nothing of the stock kernel in them. How the hardware works was found with tests
on cards and by reading the stock programs.

Nothing is written to the card itself. With the old files on the memory card the stock kernel is back.

| Card | Build | Program is in | Made by | Programs |
|---|---|---|---|---|
| R4 SDHC (r4sdhc.com, ndslr4.com) | `r4sdhc` | `_DS_MENU.DAT` | `../pack_r4sdhc.py` | `own_a`, `own_b`, `own_c` |
| N5 (dsn5.com) | `n5` | `_AX_MENU.DAT` | `../pack_n5.py` | `own_n5b`, `own_n5c`, `own_n5d` |
| r4dsl.net, r4-dsl.net | `r4dsl` | `_R4__III.DAT` | `../pack_n5.py` | `own_n5b`, `own_n5c` |

Cards with the same name can have different hardware. So each file has a program for every kind, and the card takes its own.

## Programs

| Program | Hardware | Version | Real card |
|---|---|---|---|
| `own_a.bin` | no second chip, the controller moves the data by itself | 574F043A | R4 SDHC |
| `own_b.bin` | a second chip drives the memory card | 574F0400 | R4 SDHC |
| `own_c.bin` | like B with other pins and another clock | 574F040C | R4 SDHC |
| `own_n5b.bin` | like B, some wires at other places | 574F0400 | not known, see below |
| `own_n5c.bin` | like C, some wires at other places | 574F040C | N5, 2 GB and 32 GB |
| `own_n5d.bin` | no second chip, the controller drives the memory card | 574F0451 | N5, 2 GB and 4 GB |

The clones of N5 run Wood on real cards, but it is not known which of their two programs they took. `own_n5b.bin` is not tested on an N5.

| Source | |
|---|---|
| `card.c` | commands of the DS, memory card, FAT16 and FAT32, where the boot file is |
| `bus.asm`, `pins_*.asm` | the side of the DS for `own_b`, `own_c`, `own_n5b` and `own_n5c` |
| `bus_a.asm`, `bus_n5d.asm` | the same for `own_a` and `own_n5d` |
| `build.sh` | makes the programs, needs `sdcc`. Only needed after a change |

## Commands

They are the ones of the original R4: B0 information, B8 id, B9 and BA read a sector, BB and BC write one, B4 to B7 read a file. B0 with 57 as the
last byte gives the version.

Addresses are numbers of sectors, the answer B56801F4 to B0 tells Wood about it. The stock programs of N5 and its clones use bytes and can only
reach the first 4 GB of a memory card. Files behind 4 GB are tested on R4 SDHC, but not on N5 and its clones yet.

## Differences

- **Hardware A** has its data ready later: the DS has to wait 0x18 clocks before the data (bits 16 to 21 of 0x40001a4). With 1, which games had
  before, they stay white
- **Entry**: the start program loads the program to address 0 of the controller. With `own_b.bin` it jumps to 0 then, with `own_n5d.bin` to 000F.
  `bus_n5d.asm` has an entry at both places, without it the card stops at "Loading..."
- **N5 with `own_n5d.bin`** stops at "Loading..." with a memory card of 32 GB, also with the stock kernel and YSMenu. This is the start program in
  the card, no file can change it. It knows SDHC and works with 4 GB, but gives up if the memory card is not ready after 1500 tries. It is
  not known if this is the reason
