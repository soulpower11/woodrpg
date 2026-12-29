Card driver for the EDGE (edge-ds.cn), for the menu and the loader. `__rpg/edge_sd.dldi` for homebrew uses the same `include/edge.h`, see `dldi/edge_sd`.
Not for iEDGE. EDGEi has the hardware of Acekard 2 and its own kernel.

**CycloDS Evolution** (build `cyclods`, not for iEvolution) has the same hardware with other first bytes, see `include/edge_commands.h`:

| EDGE | `A0` | `A1` | `A2` | `A3` | `B1` | `B2` | `A5` |
|---|---|---|---|---|---|---|---|
| CycloDS Evolution | `C0` | `C1` | `C2` | `C6` | `C7` | `C3` | `C5` |

- It writes many sectors at once with SDHC, like the EDGE. Measured on a real card: 74 ms for a sector on its own, 0.19 ms with 128 at once. 88168 sectors
  were written this way, none was wrong or without an answer. Saves of games still write one sector at a time.
- Tested on a real card with SDHC: menu, games, saves, copying files and save states. Without SDHC only in a simulator.
- Its menu takes `WOOD.NDS` for a game if the header has 0x4000 bytes. As `autoload.nds` it stopped with "save memory related error" then. With 0x200
  bytes the menu writes its own driver into the program. There was no place for it at first: "data abort". Now there are 32 KB, and the menu of Wood uses
  this driver (`blocksds/arm9/filesystem.c`). Games use the one in this folder.
- **iEvolution** has other hardware, this driver does not work there. The menu of Wood starts with the driver of the card (tested on a real one), games do not.

Tested on a real card with SDHC: reading, writing, the menu, Pokemon Diamond, Pokemon Black 2 and Animal Crossing Wild World, saves, cheats, homebrew,
the menu in the game, save states and soft reset. Later the same, with saves, on SDHC and on a memory card of 2 GB after the change of the writes below. Compressed states work on the 2 GB card.

- The header of `WOOD.NDS` has 0x4000 bytes. With 0x200 the menu of the EDGE makes no `.sav` file, but games stay white after loading. The reason is not known.
- `WOOD.NDS` is loaded to 0x2000000 from 0x4000 in the file, as other homebrew. Loaded to 0x2000450 it stopped with "data abort".
- Games get the id of the card from memory and do not ask the card. Before this change Pokemon Diamond stayed white on a real card; in an emulator this happens when the answer is wrong.
- Bytes 4 to 7 of a command are 0 if it has no address.

The boot file `WOOD.NDS` is a normal `.nds` file. It is started from the menu of the card, `EDGE.DAT` stays as it is. It can have another name in the root of the memory card, reset finds it.

The commands were found by reading the public driver `EDGEv1.0.dldi` and the ones for reading and for the start were tested on a real card. The code is new.

| Bytes | 0x40001a4 | |
|---|---|---|
| `A0 ff cc aaaaaaaa 00` | A7406000 | SD command: cc - 0x40 + number, aaaaaaaa - argument. ff - 0: no answer, 1: answer, 2: read, 3: write, A1: end of a read, A5: end of a write |
| `A0 06`, `A0 07` | A7406000 | next sector of an open read, of an open write |
| `A1` | A1406000 | fetch the answer |
| `A2` | A1406000 | fetch 512 bytes |
| `A3` | E1406000 | 512 bytes to the card, **before** the command which writes them |
| `B1` | A7406000 | status: bit 0 of one of the bytes is set when the card is ready |
| `B2 00`, `B2 04` | A0406000 | before and after the start of the memory card |

- read: CMD18, `B1` until ready, `A2`. Next: `A0 06`, `B1`, `A2`. End: CMD12
- write one sector: `A3`, CMD24, `B1`, then CMD13 until the memory card says "ready, state transfer"
- write many sectors, only SDHC: `A3`, CMD25, `B1`. Next: `A3`, `A0 07`, `B1`. End: CMD12, CMD13

A write can get no answer (`B1` never says ready). Seen with a memory card of 2 GB, never with SDHC:
- with CMD25 the card writes zeros to all sectors behind it until it is stopped, about 2000 in half a second. Other files are lost. So there is
  no CMD25 for memory cards without SDHC, and all waits for a write have a limit or can not do harm.
- CMD24 without CMD13 after each of them: 17 of 6144 got no answer.
- `B1` must not be sent all the time. CMD24 with CMD13, the same card, in turns: one `B1` every 3 us - 65 of 7200 got no answer, every 5 us - none
  of 3600, and none of 14752 in two tests before. So the code in games makes a pause: 18 us or more. With it, or with 5 us: none of 7200, without it 27 of 3600.
  Save states and saves work on a real card with it.
- the pause does not help CMD25 on this card: 4 of 36 writes of 128 sectors got no answer, and 213 sectors of the others were wrong without an
  error. So it stays at CMD24, 25 to 32 ms for a sector. To write less, save states are compressed there and what is the same is not written.
- after CMD12 alone the next data were wrong. Only a new start of the memory card helps (`edgStart`).
- the driver reads each single sector back and compares it, and writes it again after a new start if something is wrong. The code in games is too small
  for this: it stops there. Nothing else is damaged then, but the console has to be switched off.
- a read stays open between the reads of a game: 178 us for the next sector, 611 us for another place (measured on a card)
- **do not send other commands.** The card has a chip with its own program, and it is not known how that one is written
