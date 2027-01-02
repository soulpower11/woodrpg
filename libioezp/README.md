Card driver for EZ-Flash Parallel, for the menu and the loader. `__rpg/ezp_sd.dldi` for homebrew uses the same `include/ezp.h`, see `dldi/ezp_sd`.

The kernel file is `EZDS.dat`, a normal `.nds` file.

Measured on a card with kernel 1.06:
- up to 4 sectors for each command, more give wrong data. 851 KB/s with single sectors, 2107 KB/s with 4. Games read single ones
- 4 sectors have to be read at once, in parts the card gives the first one again
- the card keeps a request until it is fetched and ignores other ones. A fetch of 4 bytes is enough to throw it away
- it signals an interrupt all the time while the console sleeps: `PatchCard7()` in the loader takes this out of games

**The card starts from a 4 MB chip which is on the bus of the save chip, without write protection. A write there breaks the card.**
`PatchCard7()` takes the register for it away from every game. Homebrew is not changed: do not use programs which write to
the save chip of a game card.

**After a write the card answers "ready" for a moment too long.** Measured with the timing of the save driver in games: 22% of the
reads right after a write gave data of the read before, and writes right after each other were lost. So all four places which write
(`ezp.h`, `sd_write.s`, `card_ezp.h`, and by that the save files, homebrew and save states) make a pause after a write, read the
sectors back and write them again if they are wrong. A write takes 10 to 14 ms, for 1 to 4 sectors.
The sectors should be in one block of 4 of the card (first sector / 4 without a rest): others take 21 to 24 ms.
They also read before the first write, and write nothing if the card has the same data already.
The menu leaves this read out for new data in a row, see `ezpWrite()`. And a backup of a save is written over the old one, which is
the same for the most part: 0.4 instead of 4 seconds for 512 KB in the simulator.

**The place for an added driver is locked.** The card starts with a program in its chip, which loads `EZDS.dat` with the usual loader for homebrew. This
loader writes the driver (DLDI) of the chip into every program that has a place for one. That driver can only read: its function for
writing returns "done" and does nothing. Wood has such a place since 1.66 and uses an added driver first, so in 1.66 and 1.66.1 the menu
could not write on this card. So `pack.py` locks the place, with the mark of the tool `dldinoap`. To use another driver: `dldinoap EZDS.dat`,
then `dlditool driver.dldi EZDS.dat`, then `dldinoap EZDS.dat` again. Without the last step the card writes its own driver into the
place, and Wood does not use it (`isAdded()` in `blocksds/arm9/filesystem.c`). The official kernel has no usable place either, and brings its own driver.

**More sectors in one request.** 4 at most, for reads and writes. A write of 8 leaves only the last 4, twice. A request for 1 sector
takes 0.56 ms, for 4 sectors 0.64 ms, but they have to be fetched with one transfer of 2048 bytes: each fetch starts at the first
sector again (8 8 8 8, not 8 9 10 11). Games ask
for 512 bytes at a time, so Wood changes their loop to get up to 4 sectors, see `akloader/patches/include/ezp/multi.s`.

**End of a write.** The next data must not be sent before the write has ended. The card has to be asked without pauses (every 0.3 ms is
too seldom already), otherwise the end is missed and it takes much longer.

**Infrared.** Games with an infrared port in their card (Pokemon HeartGold, SoulSilver, Black, White, Black 2, White 2) use the bus of
the save chip from arm9 as well. `PatchCard7()` changes the main program, `unprot_014.s` each overlay after it was loaded. There is
no infrared port in this card, so these functions of the games do nothing.
