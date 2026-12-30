# Save states (real time save)

In-game menu with four slots for each game and one for quick keys, cards r4i-sdhc.com (`dstt`), Ace3DS+ (`ace3dsp`), EZ-Flash Parallel (`ezp`), DSpico (`dspico`), EDGE (`edge`), CycloDS Evolution (`cyclods`), original R4 (`r4ds`)
and Acekard 2 / R4iTT (`ak2`),
also in DSi enhanced games (Pokemon Black 2 works on real cards).

- Settings, page Patches: "Real Time Save" on. "Reset in Game" must be on too.
- In the game: l-r-select opens the menu, select-x saves and select-y loads the slot "Quick save". Hold the keys for a moment.
  If the game is busy, the keys are remembered for up to 1.5 seconds. Keys can be changed in the menu.
- Menu: A loads, X saves, Y deletes, B or L goes back to the game, R changes brightness. START: Cheats, Settings, Reset, Exit.
- It has the look of the skin which is selected in Wood.
- States are in `/__rpg/rts/<game>.rts`, about 30 MB for each game.
- The save file (.sav) is a part of a state, like in emulators: a load puts it back too. The one which was there is written to
  `<save file>.bak` when the game is started again from the Wood menu, if it was not from another load.

Save, load, cheats and exit from the menu work on real r4i-sdhc.com and Ace3DS+ cards.

Test changes in melonDS or on hardware: DeSmuME does not show conflicts of video memory banks. Bank I (sprites of the lower
screen in many games) is at the same place as bank D while the menu uses it, so it has to be off.

How it works:

- `stub.*` always stays in the game (1 KB at 0x23feb80). A state has addresses of this code, so its place and size of the
  parts must not change without a new `RTS_VERSION`. It checks keys in vblank, waits until card and 3D are idle, stops arm7,
  writes 64 KB of the game to the state file and reads the engine to this place.
- It also waits while the game is in the code of the loader (address on the stack of the interrupt): this code is different for
  each card. On Ace3DS+ the driver marks 0x40001a4 when a sector is ready and the game has not started to read it. If the
  game reads all the time, there can be no good moment for 1.5 seconds, then the keys have to be pressed again.
- DSi enhanced games: some have the loader at the same place as DS games, for most of them it is at 0x2000000 and the
  stub is at 0x2003780. Words shared with arm7 are used at 0x2ffff60 there: that mirror has no cache in these games.
- Some DS games use the memory at 0x23fc000, their code of reset is in itcm (0x1007c00, `SoftResetTarget`). The stub is at its
  usual place there. This 1 KB of itcm is not taken from a state.
- In a few games the driver is in itcm too (Animal Crossing - Wild World, `EType1` of DSi enhanced games). The stub is between
  it and the code of reset, at 0x1007780. Its part for arm7 is copied to 0x23fefc0, or 0x23ff7c0 for `EType1`. This is only
  done if the game does not use this itcm itself (`EndITCM`).
- After a load only the frame of `stub.s` is used from the stack of the state, so old states work with a new stub.
- `engine*` saves or loads memory, video memory, registers and memory of arm7. Empty sectors are skipped.
- `menu.c` and `cheats.c` are the menu. It is shown from video memory banks C and D, the content of the game is in the file
  meanwhile. Bitmaps and colors of the skin are put in the file by the Wood menu.
- N-Card (`ncard`) has only the menu, without states. It writes only when its settings are changed (`nand.c`), see `libioncard/README.md`.
- `akmenu4/arm9/source/statefile.cpp` makes the file before the game starts and puts the engine and the map of the file in it.

Matrices of 3D are in a state, they are read from the hardware with a trick (`matricesSave`).

Cheats change code of the game. `akmenu4/arm9/source/cheatundo.cpp` looks up the original code in the ROM before the
first start and puts it in the state file, the engine writes it back for cheats that are off.

Scroll of the backgrounds of main engine is measured: a pattern is drawn and captured (`measure.c`, windows and fade as well).
Fog of 3D is measured with polygons at many depths (`fog.c`), only if the game uses it.

Polygons themselves are not in a state. The stub waits a few frames for a moment when the game has not started its next
picture, and a load throws away the polygons of the game before it. Otherwise the old picture is seen after a load.

A console hangs when a list of polygons starts while the last polygon is not complete. The game can be stopped there, so
`gxSyncList` (`akloader/share/gxsync.h`) completes it before a load, and starts the same kind of list again for the loaded game.
A strip shares vertices with its next polygon, so it is always started again with a complete one. Emulators do not hang.
The polygons which are sent for this must not stay in memory if it was empty before: Zelda Spirit Tracks waits until there are no vertices
(0x4000606) before it draws the next picture, and would wait for ever. So they are thrown away with a new picture (`gxListStart`).

Address, length and speed of a sound can not be read. Games start streams (music) and loops only once, so they are found when a
state is saved (`engine7.c`, `soundFind`) and start again after a load, at the same position. The sdk has a table for its own
channels. Games can capture the sound, change it and play it again (`captureFind`): the position in this memory has to fit the
timers of the game exactly, and left and right have to stay together. The position and speed come from the alarm
of the sdk that does this work and from the part (one of 2, 4 or 8) the game is at (`captureAlarm`). The game never notices a lost alarm and would
work on the wrong part from then on. So its clock stands still in the menu, and until the card has restored the last memory: the
end of `engine.s` runs on the stack of arm7 and starts it. The time comes from the timers 2 and 3 of arm7, or from the clock of the
sdk (timer 0) if the game uses them (Zelda Spirit Tracks). Only captures are found then, no other sounds without end. The game can also mix the echo into its own capture, nobody makes it lower
in the menu and it gets louder until it is a beep. So the echo is empty after the menu and starts with the clock. arm9 looks for the number of the part in the memory of the game
(`echoFind`): on a console arm7 needs seconds for this. For others memory is filled with the position of each sample, and what the channel plays is captured
(`soundMeasure`); memory comes back from the state then. arm7 is slower than the sound on a console, so the capture has to be
long enough for all of it, and it has to be off before memory comes back. Sounds with an end are not in a state.

Not in a state, because the hardware can not read it: scroll and windows of sub engine, a part of 3D
settings (viewport, toon and edge colors). Games write most of them again soon.

A write takes long on EZ-Flash Parallel, original R4 and R4 SDHC, so states are compressed there (`pack.c`, version 4 in the header of a slot): pieces of 8 KB,
and groups of four of them have a fixed place. So what has not changed stays where it is, and is not written again (`cardWrite4` in `card_ezp.h`, `CARD_COMPARE` in `card_r4ds.h`). EDGE and CycloDS Evolution do this only for memory cards without SDHC (`CARD_SLOW`). All cards can load both kinds.

`build.sh <card>` builds both parts. `card_*.h` has the commands of a card. The list of registers and the order of the steps follow
[DSInGameMenu](https://github.com/juanpernett1299/DSInGameMenu) by Juan David Pernett (zlib license).

A state has code of the loader in the memory of the game: the driver for the save file with the place of this file on the
memory card, and addresses of the loader, and timing of the card in code, header and variables. A state has the list of changes, so
`session.c` can put the values of the running game back after a load, also in code which the game has moved. The id of the card is changed too, games with DSi
features compare it all the time. So a `.rts` file
can be copied to other memory cards and between all of these cards, and the save file may be moved.
Cheats use an interrupt of arm7, its address is in a state as well. `hooksKeep` finds such addresses, the ones of now stay.

## Known limits
- States of builds before 26 December 2026 have no save file. Games as Black 2 only write changed blocks, so a save in the game
  after a load of such a state is broken if the save file is not the one of that time. Save files over 1 MB are not in a state either.
- Wireless is not a part of a state: after a restart its clock and radio settings are missing.
