# Changelog

Unofficial continuation of the Wood R.P.G. 1.25 source (GPLv3, yellow wood goblin and others), not made by the authors of
Wood. This branch is Wood 1.62 for Ace3DS+ / R4iLS, original R4, Acekard R.P.G. and R4iDSN with fixes, without other new
features. The loader has the game fixes of the official 1.62 for R4, R4iDSN and Acekard R.P.G., some of them are missing in the
official Ace3DS+ version. Only the Ace3DS+ version was tried on a real card.

Mostly written by an AI (Claude by Anthropic), see the AI notice in README.md.

## Fixes on top of the official 1.62

### Games
- Pokemon Black 2 / White 2: no experience points
- Cheats: games with more than 256K of cheats in `usrcheat.dat` had none
- Cheats: codes that do not fit into memory are left out, they were written over the game. There is a warning
- Files in many pieces: the loader wrote over its own code. Warning if a game is in too many pieces. A game with a
  fragmented save file is not started, saving would damage other files
- Pokemon Typing Adventure: saving used the map of the game file, not of the save file. One value in the changed code of the
  game was wrong as well
- Mario vs. Donkey Kong - Mini-Land Mayhem!: language patch
- Exit and reset of games wait until the card is free, clear the instruction cache and turn the memory protection and
  caches of the game off
- Wifi is turned off and 3D is cleaned before a game starts
- Homebrew made with current libraries can exit to the menu
- "Reset in Homebrew" works: the reset hotkey goes back to the menu, in programs made with old and new libnds and BlocksDS.
  In the official Ace3DS+ kernel this setting does nothing. Off by default
- Message if a file cannot be opened, instead of staying at "Loading"

### Menu
- Crash in the list of cheats: Left on the first line
- The menu asks to turn cheats on if cheats are selected while they are off
- Noise on the bottom screen when the menu starts
- Settings file could end up empty, there is an error message now if saving fails
- Menu without a picture if the selected skin does not exist, another one is used now
- `savesize.bin` made from an open list: 7470 games. If a revision of a game is not in the list, the first version is used

### Not included
- Wi-Fi updater
- R4iDSN: real time save of the official R4iDSN package (`rts_menu.bmp`, `rts_mark.bmp`)
- Acekard R.P.G.: `sdlist.ini`, the message about slow cards shows the number of the maker instead of the name
- Acekard 2i
- Skin "ACE" and font `bl2ck` of the Ace3DS+ package. They can be copied from a 1.62 kernel
- A few texts of this version, such as warnings, are in English in all languages
- `associations.ini` and `backlight.ini`. Cheats are off until they are turned on

## From 1.25 to 1.62

The source of the official 1.26 - 1.62 was never released, so this was recovered from the official kernels.

### Menu
- Small icons view, wrapping lists and spin boxes, smooth touch scrolling with inertia
- Reset hotkey (5 combinations), CRC32 tool, folder size, deleting of non-empty folders
- List position kept after copy/delete, last started game selected after restart
- File associations (`__rpg/associations.ini`)
- Skin animation (`[animation] show,x,y,duration` + `frames/*.bmp`), `monday` option of the calendar
- MoonShell 2 extlink, 3in1+ flash support
- `savesize.bin` (Wood 1.27+), lookup by game code and rom revision; `savelist.bin` still works

### Cards
- `libioace3dsp`: driver for Ace3DS+ / R4iLS. Commands follow the zlib licensed Ace3DS+ DLDI driver, (C) 2023 lifehackerhansol
- Original R4, Acekard R.P.G. and R4iDSN: the 1.25 versions, brought to 1.62. **Not tested on real cards**
- R4iDSN: the loader looks up the save file in the map itself and uses the plain SD commands, like the official 1.62. Writes to
  the flash memory of the card are only possible at 0x30000-0x7ffff, the part that starts the card cannot be reached. The
  loader stops with a message if the card does not answer

### Game fixes, from Acekard R.P.G. 1.62
In `akloader/arm9/source/patches_pr.cpp` and `patches.h`:
- 124 new game entries in the anti-piracy tables, including 3 new tables
- PatchOverlay19, PatchOverlay20, FixPatch03
- Patch code unprot_019 and unprot_020 (new), unprot_015 and unprot_017 (revised).
  The matching .s files are raw words with a reference disassembly, not original source
- FixProtectionRegion2 is also used for BYNJ and BYSJ

Tables 5 and 7-17 and the main table match the official binary after decoding.

### Game fixes, from the Ace3DS+ 1.62 loader
`#if defined(WOOD162)` in the code:
- FixBugs, FixIntros, repatch tables (`patches_162.h`), save routines (`patches_sd.cpp`)
- DSi enhanced games: memory layout, anti-piracy and Black/White experience fixes
- Code for Ace3DS+ that goes into games: `akloader/patches/include/ace3dsp`

### Game fixes, from the loaders for R4, R4iDSN and Acekard R.P.G. 1.62
The official Ace3DS+ 1.62 does not have these:
- Reset in game: memory is reserved for it in 31 games, such as Dragon Quest IX, Fire Emblem - Shadow Dragon and
  The World Ends with You. Other games use the same place as in the official loaders
- Animal Crossing - Wild World: memory is reserved for the code of the loader
- Rumble with 3in1+: table of 93 games and revisions
- Save fix for one more game (BN8E)
- Pokemon Typing Adventure: German version saves like the others
- Language files of the official 1.62 for R4, with Czech. Texts of its updater are in them, but not used

Compared with the official R4 loader in an emulator, for 8000 game codes: same place for the reset, same rumble changes, same
game fixes except the ones listed above and the removal of intros, which 1.62 does not have anymore.
Not tested with these games on hardware.

The same comparison for Acekard R.P.G. and R4iDSN: same game fixes, rumble changes and place for the reset. Original R4 was
started in an emulator: menu, a game, and the reset hotkey work. The code for saving on R4iDSN gives the same commands and data
as the official one on a simulated card.

Compared with the official Ace3DS+ loader in an emulator: same changes for 979 game codes in DS and DSi mode, all 176 save
signatures, all code patterns, and same memory at the start of test programs. Differences on purpose are the fixes
listed above.
