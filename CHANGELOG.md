# Changelog

Unofficial continuation of the Wood R.P.G. 1.25 source (GPLv3, yellow wood goblin and others). It is not made by the
authors of Wood, and not related to the Wood R4iDS Gold kernels of r4ids.cn, which use the numbers up to 1.64 as well.

- 1.62: the source is brought to the level of the official Wood 1.62, for Ace3DS+
- 1.63: built with BlocksDS, r4i-sdhc.com cards
- 1.64: in-game menu with save states
- 1.64.1: DSTT and SuperCard DSONE SDHC cards
- 1.65: EZ-Flash Parallel, DSpico, Gateway Blue, original R4, EX4DS, Acekard 2, R4iTT, Amaze3DS, EDGEi and R4DSPro cards
- 1.65.1: R4 SDHC of r4sdhc.com and ndslr4.com
- 1.65.2: N5, r4dsl.net and r4-dsl.net
- 1.65.3: EDGE and CycloDS Evolution
- 1.65.4: important fix for save states on CycloDS Evolution, start with nds-miniboot
- 1.65.5: own build for r4-dsl.net, faster writing on CycloDS Evolution

## Next version

- The menu has a look of its own if there is no skin on the memory card, for example because `__rpg/ui` was deleted: the colors of the in-game menu, with
  clock and calendar. Before, the upper screen was white, names were hard to read and the START menu could not be seen. With a skin nothing changes
  - The settings show "Built-in" as the style then. Before, with an empty folder `ui` or `language` the settings of that page were mixed up
- Without the folder `__rpg/language`, or if a text is missing in the file of a language, the English text is shown. Before there were words such as "title"
  and "text"
- CycloDS Evolution: saving in a game is much faster. Games write parts that did not change, and many parts twice. Wood now looks first and only
  writes what is different. The save file is the same as before. A new save, or one where everything changes, takes as long as before
- All cards: Wood has a place of 32 KB for a driver (DLDI). If the menu of the card or another program puts its driver there, the menu of Wood uses it,
  and Help shows its name. Without one nothing changes. Games always use the driver of Wood
  - **CycloDS iEvolution**: the menu of the CycloDS build starts there now, tested on a real card. Games and homebrew do not start yet, there is a message
  - Do not use a build for another card because of this, some of them stop when a game is started
- Fixed: folders with many games. Copying a game ended with "Memory allocation error" from about 200 games on, and the menu crashed with 300 and more.
  Each file in the list takes much less memory now
- Fixed: "Fragmented file" after a copy. Wood looks for a place on the memory card where the new file fits in one piece, also for saves, backups and new save
  files. Before, small free places were filled first and the file could have too many pieces
  - A save in too many pieces is put together at the start of the game. For a game Wood asks first, this needs free space for one more file of its size
- A menu that is opened from another one is shown alone, for example "Saves". Before, the other one could be seen behind it
- File list: capital letters do not matter for the order any more, "alpha" is before "Zeta". New setting "Sorting" on the page Interface settings: A-Z or Z-A
- New setting "Hide file endings" on the page Interface settings: the list shows "Game" and not "Game.nds". Only for games, saves and other files keep theirs
- New setting "Start last game at power on" on the page System settings. Hold B at power on to come to the menu. It was only in the file before (`autorunWithLastRom`)
  - Exit and reset in a game or homebrew go to the menu. Before, the last game started again
- Saves go along with a game, with those of other slots and backups
  - Cut and Copy ask for the saves after Paste. If there are other saves of the game in the new folder, Wood asks before it replaces them
  - Delete asks for the saves, and then for the file of the save states. A deletes them, B keeps them
  - Settings "Copy/Cut saves with game" and "Delete saves with game" on the page File system settings: ask, yes or no. The second is for save states too
  - A file `<game>.sav` that can be the save of other game in the same folder too, is not deleted
- Save slots and backups have their own window: Y on a game, then L or "Saves". File information shows the slot in use and its date
  - "Save slots": A uses the slot, X copies it to other one. The slots have the numbers 1 to 4 now, the names of the files are the same as before
    (slot 2 is `<game>.nds.1.sav`)
  - "Back up": three backups for each slot, `<save file>.1.bak` to `<save file>.3.bak`. L/R or Y changes to "Restore", X deletes a backup
  - "Restore": the current save stays as "Old save" (`<save file>.bak`) and can be put back. A load of a save state writes it too
  - The date is the last start of the game with this save. Backups and copies keep it
  - "Rename" is shown if the game has saves with the ending which is not selected in the settings (`.nds.sav` and `.sav`), and gives them the selected one
  - The old file is only deleted when the new one is complete
- Shortcuts in the file list, for the selected game. A message shows the new setting. They do nothing in Safe Mode
  - L + Up / Down: cheats on / off. L + Left / Right: reset on / off
  - L + START: Real Time Save on / off. It needs the reset, so on turns on the reset too, and reset off turns it off
  - Fixed: shortcuts with L went up a folder instead if both keys were pressed at exactly the same moment
- Own list of files and folders to hide: `hiddenFileNames = Music,readme.txt` in `[system]` of `globalsettings.ini`. L + SELECT and the setting
  "Show hidden files" show them
- The START menu can be locked: `LockStartMenu = 1` in `[system]` of `globalsettings.ini`. L + Y still opens the settings
- Help has three pages, Left / Right change them: keys of the menu, shortcuts, keys in the game. The last one shows the keys that are set now for the
  in-game menu, quick save, quick load and reset. The ones of the in-game menu are only there if Real Time Save is on, in the settings or for a game
- r4i-sdhc.com cards, DSTT and SuperCard DSONE SDHC: a read of the memory card does not wait forever any more. If an answer gets lost, for example with a bad
  contact, Wood starts the memory card again and repeats the read. It stopped at "Loading" before. If that does not help, there is the message "FAT Error".
  Only for the menu, the start of games and homebrew, not in games
- The view of the list chosen with SELECT is kept after power off. Before, only the one of the settings was kept, and saving the settings put it back
- Skins: pictures can be 24-bit and 32-bit BMP files, and 16-bit ones in 5-6-5, as image programs save them. Skins of before look the same
  - Black (0,0,0) is transparent as before. In 32-bit pictures pixels which are more than half transparent are too. A color such as (1,1,1) stays black
  - A picture of a kind which can not be read is left out. Before it was shown as noise
- Skins can have their own font: `font = name.pcf` in `[global settings]` of `uisettings.ini`. The file is in the folder of the skin or in `__rpg/fonts`
  - The in-game menu has it too
  - Letters which are not in it come from the font of the language. The name `customUnicodeFont` of AKAIO skins works too
  - Fonts can be made with `bdftopcf` without options, and the letters can be in any order
- New setting "Inverted Touch Scrolling" on the page Interface settings. On: the list follows the stylus as on a phone, as before. Off: the other way round.
  The name in `globalsettings.ini` is the one of AKAIO, `invertedScrolling`
- GBA games can have their own frame: a picture of 256 x 192 in `__rpg/frames` with the code of the game as its name, for example `BPEE.bmp`. Without one the
  frame of the skin is used (`gbaframe.bmp`) as before. For GBA cards in Slot-2 and for games started with an expansion card
- Reader for text files: A on a `.txt` file opens it. Text files are always in the list and have their own icon
  - Up / Down: one line, Left / Right: one page, or the stylus. The bar at the right goes to any place. B closes
  - X sets a bookmark at the first line, or deletes it. L / R go to the one before and the next one
  - It opens where it was closed. The places and bookmarks are in `__rpg/textmarks.ini`
  - Only the part that is shown is read, so large files open at once. Lines are broken between words. UTF-8, UTF-16 and Windows-1252
  - With a program for `.txt` in `associations.ini` Wood asks which one to use
- Icons for music, pictures, video, NES, SNES, Game Boy, Game Boy Color, Mega Drive and ZIP files. Own ones in `__rpg/icons` are used first, as before
- More than one program for a file type: one line `launcher = ` for each in `associations.ini`. A on the file opens the window "Open with"
  - X marks a program for this file (one sheet) or for all files of its type (three sheets), then A opens it at once. X again: Wood asks.
    If other program is the one for all files, X only removes the mark of this file
  - With one program it opens at once, as before. "Open with" in the file information (Y, then Y) changes the mark
  - The marks are in `__rpg/openwith.lst`. The one of a file goes along if it is moved in the menu
  - `[gba]` works too. The expansion card is in the same list if it is inserted: play, write to NOR, load to RAM. The two buttons in the file information are gone
- Help shows the keys of "Universal sleep" for GBA games while it is on: L + R + START sleeps, SELECT + START wakes up
- Fixed: the START menu opened and closed again and again while START was held
- Safe Mode can be turned off in the menu: START, Y and L + Y ask for it. Before, only `safemode = 0` in `globalsettings.ini` did it
- The question at "Slot2 Card" has three answers: A for NDS mode, X for GBA mode and B to go back. Before, B started the card in GBA mode
- Moving icons of DSi games, on a DS and DS Lite too: all on the screen play, in the file list and in the file information
  - They start when the list stops. The selected one zooms too, as those of other games. Own icons in `__rpg/icons` are used first
  - The setting "Animation" turns off both
- New file list types: "NDS + SAV" shows games and saves, "NDS/SAV/BAK" the backups too
- Fixed: the save from before a save state was loaded came to the wrong slot if other slot was selected before the next start of the game
- In-game menu:
  - Its keys, quick save, quick load and "Ask before replacing" can be changed in the settings of Wood too, page "In-game menu". The page is there
    while Real Time Save is on, in the settings or for a game
  - The setting "Save States" is called "Real Time Save" now, in all languages. In `globalsettings.ini` it is `rts`, was `savestates`.
    Your setting is taken over. Wood Loader 1.1 only knows the old name, use the new one with this Wood
  - Fixed: music with echo was wrong after the menu, in Zelda - Spirit Tracks there was a buzz or a loud beep
  - Fixed: after saving a state in Zelda - Spirit Tracks there was a beep and the game stopped. Its states have the echo now too, before there could be no
    sound after a load. Save such states again
  - Fixed: games could freeze after a cheat was changed in the menu. A cheat that is turned off only puts code back now. Values such as "sword" stay until the
    game changes them. The first start of a game with cheats makes its list again, this takes a moment
  - Fixed: on EZ-Flash Parallel, DSpico, R4 SDHC, r4dsl.net, r4-dsl.net, EDGE and CycloDS Evolution, saving a state in games with echo could write over memory of
    the menu itself
  - Keys are written as in the settings of Wood: `l-r-select`
- Fixed: Kim Possible - Kimmunicator stopped at a reset and at Exit
- Fixed: Luminous Arc 2 stopped at "Initializing data" at the first start without a save file
- Fixed: wrong pixels at the card icon in the menu while it flashes

## 1.65.5

- **r4-dsl.net** has its own build now, `r4-dsl`. The one for r4dsl.net is not for this card any more
  - The card is a clone of R4 SDHC and takes the program for its controller from `_DS_MENU.DAT`. The old build had it in `_R4__III.DAT`, which the card
    does not read, so the program for memory cards with more than 4 GB was not used
  - Commands to the card are not encrypted. In a DSi it stops with the first encrypted one, and Wood said "The memory card can not be used"
  - Only `_DS_MENU.DAT` and `__rpg` are needed. `_R4__III.DAT` of the old build can be deleted
- **CycloDS Evolution** with an SDHC memory card: save states and copying files in the menu are much faster. Many sectors are written at once now, as on the EDGE.
  One sector takes 0.19 ms this way and not 74 ms, measured on a real card
  - Saves of games are as fast as before. Memory cards of 2 GB or less too
  - Save states of 1.65.4 still work

## 1.65.4

**Important for CycloDS Evolution with an SDHC memory card:** do not use the in-game menu or save states of 1.65.3 there.

- Each time the in-game menu was opened or a state was saved or loaded, 128 sectors were written with a wrong distance: most of them into other places
  of the state file, and up to 12 behind its end. Other files on the memory card can be damaged. Games could freeze after a state was loaded
- Memory cards of 2 GB or less and all other cards are not affected. Save states are off by default, without them nothing was written
- After the update delete the folder `__rpg/rts` on the memory card, its states can be damaged. If a game or a save does not work any more, copy it from
  a backup
- Fixed. Save states are tested on a real card with SDHC

R4i SDHC with V2.10T or V2.20T on the label:

- They work with the files for r4i-sdhc.com, if `_DS_MENU.DAT` of the maker stays on the memory card. Tested on a real card

All cards:

- Started with nds-miniboot, some games stayed white, such as Pokemon Diamond. Its file `r4.dat` clears memory where the console keeps the id of the card, and
  these games look at it. Wood now writes missing values again before a game starts. Tested with one real card, the
  others in a simulator
- nds-miniboot can start Wood of every card. Before, it stopped with "Not enough space" with all but the one for CycloDS Evolution
- In-game menu: "Cheats are turned off." if there are cheats for the game but they are off. Before, it said that there are none
- The button "Cheats" and the setting for cheats of a game are only there if `usrcheat.dat` has cheats for this game
- The zips have no `__rpg/globalsettings.ini` any more, so an update does not reset the settings. Wood makes the file when settings are saved. The
  skin of a new installation is zelda now, others can be selected in the settings

## 1.65.3

New cards:

- **EDGE** of edge-ds.cn, not iEDGE or EDGEi (build `edge`, `WOOD.NDS`): games, saves, cheats, homebrew, soft reset, in-game menu and save states.
  Tested on one real card with a few games, with SDHC and with a memory card of 2 GB
  - Wood is started from the menu of the card, `EDGE.DAT` stays as it is. Nothing is written to the card itself
  - Save states are slow on memory cards of 2 GB or less, about two minutes or more for the first one. Writes of many sectors are not safe
    there, so data is compressed and what is on the memory card already is not written again. SDHC is much faster
  - The menu of the card makes a `.sav` file for `WOOD.NDS`. It is not used
  - Its driver for homebrew is `__rpg/edge_sd.dldi`
- **CycloDS Evolution**, not iEvolution (build `cyclods`, `WOOD.NDS`): the same functions as on the EDGE. Tested on one real card with firmware 2.3 in a
  DSi: the menu and games. Reset, the in-game menu, save states and homebrew are only tested in a simulator
  - Wood is started from the menu of the card, or when the console is switched on if the file has the name `autoload.nds`. nds-miniboot works too
  - Each sector is written on its own and checked, so the first save state is slow, with SDHC too
  - Its driver for homebrew is `__rpg/cyclods_sd.dldi`

All cards:

- Going back to the menu from a game finds Wood under any name in the root of the memory card. Before, it always started the usual boot file of the
  card. On DSpico `_picoboot.nds` can be another menu, such as Pico Launcher, and Wood was not started again then. Tested in an emulator
- Wood can be in a folder too. The place is kept in `__rpg/globalsettings.ini`, as `woodLocationDspico` for example: menus such as Pico Launcher
  and nds-miniboot tell it, with others Wood looks for its file. `__rpg` stays in the root

## 1.65.2

New cards:

- **N5** of dsn5.com (build `n5`): games, soft reset and save states. There are three kinds of hardware with this name, the files are for all of
  them. Two kinds run on real cards, the third is only tested in a simulator
  - One kind works with 32 GB. Another one works with 2 GB and 4 GB, but stopped at "Loading..." with 32 GB. The stock kernel and
    YSMenu stop there too
- **r4dsl.net and r4-dsl.net**, clones of N5 (build `r4dsl`): Wood runs on real cards of both, r4dsl.net with a memory card of 32 GB
- Both have new programs for the controller of the card, nothing of the stock kernel is needed. Files behind the first 4 GB of a memory card are
  not tested yet

R4 SDHC, N5, r4dsl.net and r4-dsl.net:

- The first save state in a slot is made faster: there are fewer changes between reading and writing. On one kind of N5 the program for the
  controller also reads and writes many sectors with one command. Tested on a real N5
- The driver for homebrew, `__rpg/r4sdhc_sd.dldi`, asks the card only once how addresses are counted, not before every read. One wrong
  answer can not make a read go to the wrong place any more

## 1.65.1

New card:

- **R4 SDHC** of r4sdhc.com and ndslr4.com (build `r4sdhc`, `_DS_MENU.DAT` and `_DS_MENU.INI`): games, saves, sleep, soft reset, in-game menu and
  save states. There are three kinds of hardware with the same name, A, B and C. The boot file is for all of them, and games run on real cards of each
  - The controller in the card takes its program from the boot file at every start. Wood has its own, written new, in `blocksds/r4sdhc`.
    Nothing of the stock kernel is needed, and nothing is written to the card itself
  - Memory cards bigger than 4 GB work, they must be FAT32. Tested with 32 GB
  - Its driver for homebrew is `__rpg/r4sdhc_sd.dldi`

Original R4:

- Files behind the first 4 GB of the memory card are refused. The card can not reach them, and a write would have gone to another place on the
  memory card
- Save states are compressed, and what is on the memory card already is not written again. So saving is faster, most of all in a slot
  which is used again
- The part of the in-game menu that stays in the game was built with the commands of Ace3DS+, and the address was missing in one command
- Games wait longer before the data of the card, as the menu does. These changes were only tested in an emulator on this card

R4iLS:

- Soft reset and the in-game menu did not work if only `_DSMENU.DAT` was on the memory card, the file this card starts. They needed
  `_DS_MENU.DAT` too, without a message. Either file is enough now, also for exit to menu of homebrew. Confirmed on a real R4iLS

Acekard 2, r4ids.cn and the clones of Acekard 2:

- They have their own builds: `ak2` (`AKMENU4.NDS`), `r4ids` (`_DS_MENU.DAT`) and `ak2clone` (both files, R4iTT, r4ids.com and others). Before,
  one build with both files was for all of them, and soft reset and the in-game menu always needed `_DS_MENU.DAT`: they did not work on an
  Acekard 2 with only `AKMENU4.NDS`. Now each build looks for its own file, and the one for clones is content with either. In-game menu, reset
  and save states are tested in an emulator, Acekard 2 and r4ids.cn also work on real cards

All cards:

- Mario vs. Donkey Kong - Mini-Land Mayhem! (USA, Rev 2) froze before the first level. The patch for the game was only right for Rev 1

All cards with save states:

- Games start faster when "Save States" is on. The in-game menu and its skin were written to the memory card at every start, now only when
  they have changed

Known problem, not new:

- A save state made while the game is writing its own save can hang after loading. Seen in an emulator with one game. Wait until the game has
  finished writing before you make one

## 1.65, pre-release

> **Notice: the driver for homebrew has a new name.** It was `__rpg/game.dldi` for all cards, now each card has its own, as in the
> official Wood. Copy the new `__rpg` folder together with the new boot file. `game.dldi` is not used any more and can be deleted,
> unless an older kernel is on the memory card too. Games, saves and save states are not affected.
>
> | Card | File in `__rpg` |
> |---|---|
> | Ace3DS+, R4iLS, Gateway Blue, EX4DS | `ace3dsp_sd.dldi` |
> | r4i-sdhc.com, DSTT, DSONE SDHC | `dstt_sd.dldi` |
> | EZ-Flash Parallel | `ezp_sd.dldi` |
> | DSpico | `dspico_sd.dldi` |
> | Original R4 | `r4_sd.dldi` |
> | Acekard 2, R4iTT, Amaze3DS, EDGEi | `ak2_sd.dldi` |
> | R4DSPro | `ak2_sd_singlewrite.dldi` |

New cards:

- **EZ-Flash Parallel** (`EZDS.dat`): games, saves, sleep, reset, in-game menu and save states work. Tested on a real card with
  kernel 1.06 in a DS Lite, with a few games
  - Making a save state is slow on this card: about 25 seconds the first time in a slot, about 5 seconds when the slot is used again.
    Loading one is faster
- **DSpico** (`_picoboot.nds`), DS mode only: games, saves, reset, in-game menu and save states work. Tested on a real card, but only
  with very few games
- **Gateway Blue** (`_DSMENU.DAT`), the blue DS card that came with the Gateway 3DS: the same hardware as Ace3DS+.
  It was not tested on a real card in 1.65, now it is
- **Original R4** (`_DS_MENU.DAT`), the first R4 for cards up to 2 GB: now with in-game menu and save states.
  Tested on a real card, but only with very few games
- **EX4DS** (`_DS_MENU.DAT`): the same hardware as Ace3DS+. The players for movies and music of its own kernel are not included.
  **Not tested on a real card yet**, only in an emulator
- **Acekard 2, R4iTT** and other cards for BL2CK OS (`_DS_MENU.DAT`, `AKMENU4.NDS`), with in-game menu and save states.
  Starts on a real card with the label r4ids.com, the other cards are **not tested yet**, only in an emulator. It only sends commands that are known for these cards, and does nothing if the
  id of the card is another one. The driver for homebrew is `__rpg/ak2_sd.dldi`. Never use a kernel
  for DSTT or r4i-sdhc.com on them, it can break them for good
- **Amaze3DS** (`_DS_MENU.DAT`) and **EDGEi** (`DSEDGEI.DAT`): the same kernel as for Acekard 2 with another boot file.
  **Not tested on a real card yet**, only in an emulator
- **R4DSPro** (r4dspro.com, `_DS_MENU.DAT`): like Acekard 2, but writes of many sectors break the files on the memory card there. This
  build writes them one by one, its driver for homebrew is `__rpg/ak2_sd_singlewrite.dldi`. The card has the same trouble with a closed
  lid as EZ-Flash Parallel, so games get the same change for sleep. It was not tested on a real card in 1.65, now it is

EZ-Flash Parallel, compared with its official kernel 1.06:

- Faster menu and loading of games: four sectors are read at once, 1.06 reads them one by one. On the card this is 2.1 MB/s instead
  of 0.85 MB/s. In an emulator with the timing of the card, "Loading" of one game takes 1.3 seconds instead of 2.3
- **Not faster: reading inside a game.** Games ask for one sector at a time, as with 1.06. A game which stutters because of that,
  in videos or music, can still do it
- Sleep: the console stays asleep with a closed lid. Players report a flickering or running console with the official kernel. The card
  sends signals all the time which wake it, games do not get them any more
- The chip which starts the card is protected from games: a game that writes its save file there can break the card. No game can
  reach this chip now, also when the game is not known. Homebrew is not changed: do not start programs that write to the save
  chip of a game card, such as Aging Card NTR
- Save files: everything that is written is read back, and written again if the card has lost it
- New: in-game menu, save states, cheats which can be turned on and off in the game
- The folder is `__rpg` and not `__ezds`: settings of 1.06 are not taken over

Games which do not start in 1.64 and work now, on all cards:

- Emily the Strange - Strangerous
- Puppy Palace

In-game menu:

- Music is not distorted any more after the menu was open, for example in Emily the Strange - Strangerous. The game wrote new sound to the
  place that was just being played, as the time went on while its alarms stood still

Menu:

- The clock does not stand still any more
- No more broken picture for a moment before "Loading" at the start of a game, on all cards
- A message is shown if the memory card can not be used, instead of an empty screen
- The boot files `_picoboot.nds` (DSpico) and `AKMENU4.NDS` (Acekard 2) are not in the list of files, they can not be started from there.
  "Show hidden files" in the settings shows them

Save states:

- States made on EZ-Flash Parallel are smaller. Every card can load them with 1.65, but 1.64 and 1.64.1 can not
- A game that needs very many patches can not break other things in memory any more

## 1.64.1

Changes since 1.64. Nothing else has changed for Ace3DS+ and r4i-sdhc.com.

- DSTT cards (`TTMENU.DAT`)
- SuperCard DSONE SDHC and DSONEi cards (`SCFW.SC`). The first DSONE without SDHC is not supported

## 1.64

Changes since 1.63.

### New
- In-game menu in the look of the selected skin: L+R+Select. Off by default, "Save States" in the settings
  - each game can have its own setting: Y on the game, Y again, second page
  - save states: four slots and a slot for quick keys (Select+X saves, Select+Y loads), with picture, date and time
  - cheats can be turned on and off in the game, with their info. Cheats that are off put the original code back
  - reset, exit to menu, brightness, settings of the keys
  - music and other sounds without end go on after a load. A save takes 2 - 3 seconds longer in games which stream their music
  - works in DS games and in most DSi enhanced games, such as Pokemon Black 2 / White 2
  - the save file of the game is a part of a state, as in emulators. The one which a load has replaced is written to
    `<save file>.bak` at the next start of the game
  - states can be copied to other memory cards and between r4i-sdhc.com and Ace3DS+
  - each game needs about 30 MB on the card for its states, `__rpg/rts/<game>.rts`. The file is made at the first start of the game,
    with a progress window. A new game has one bar for the save file and the save states

### Changed
- The progress window says what is made: save file, save states or both. In English, other languages keep their old text
- The loader is packed to save space in the kernel

## 1.63

Changes since 1.62.

### New
- r4i-sdhc.com cards (DSTT hardware with SDHC): menu, homebrew, games, saves, soft reset, exit to menu
- One memory card can be used in r4i-sdhc.com and Ace3DS+: each kernel has its own driver for homebrew
- Skins can set the place of the text in the progress window: `textX` and `textY` in `[progress window]` of `uisettings.ini`

### Fixed
- 3D of the next games was missing until power off if a game was left in the middle of a 3D command or of a polygon. It is
  ended now
- Games which ask the card if it is ready did not start on Ace3DS+: DSi enhanced games such as Mario vs. Donkey Kong -
  Mini-Land Mayhem, and DS games from about 2010 on, such as Sonic Colors and Plants vs. Zombies
- Reset of DSi enhanced games
- Long lists of cheats in Animal Crossing - Wild World wrote over data of the system. Cheats without a place are left out now
- "Fragmented file" for the save file of a new game: the menu looks for a better place on the card now. Save files with data are
  not touched
- Text of the progress window was over the frame in the skin gbatemp

### Changed
- Menu and loader are built with BlocksDS instead of devkitARM r32: `build_blocksds.sh`, see `blocksds/BUILDING.md`

## 1.62

The source of Wood R.P.G. 1.25 for Ace3DS+ / R4iLS with everything of the official 1.62. The loader has the game fixes of the
official 1.62 for R4, R4iDSN and Acekard R.P.G. too, some of them are missing in the official Ace3DS+ version.

### Fixes on top of the official 1.62

#### Games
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

#### Menu
- Crash in the list of cheats: Left on the first line
- The menu asks to turn cheats on if cheats are selected while they are off
- Noise on the bottom screen when the menu starts
- Settings file could end up empty, there is an error message now if saving fails
- Menu without a picture if the selected skin does not exist, another one is used now
- `savesize.bin` made from an open list: 7470 games. If a revision of a game is not in the list, the first version is used

#### Not included
- Wi-Fi updater
- Skin "ACE" and font `bl2ck` of the Ace3DS+ package. They can be copied from a 1.62 kernel
- A few texts of this version, such as warnings, are in English in all languages
- `associations.ini` and `backlight.ini`. Cheats are off until they are turned on

### From 1.25 to 1.62

The source of the official 1.26 - 1.62 was never released, so this was recovered from the official kernels.

#### Menu
- Small icons view, wrapping lists and spin boxes, smooth touch scrolling with inertia
- Reset hotkey (5 combinations), CRC32 tool, folder size, deleting of non-empty folders
- List position kept after copy/delete, last started game selected after restart
- File associations (`__rpg/associations.ini`)
- Skin animation (`[animation] show,x,y,duration` + `frames/*.bmp`), `monday` option of the calendar
- MoonShell 2 extlink, 3in1+ flash support
- `savesize.bin` (Wood 1.27+), lookup by game code and rom revision; `savelist.bin` still works

#### Cards
- `libioace3dsp`: driver for Ace3DS+ / R4iLS. Commands follow the zlib licensed Ace3DS+ DLDI driver, (C) 2023 lifehackerhansol

#### Game fixes, from Acekard R.P.G. 1.62
In `akloader/arm9/source/patches_pr.cpp` and `patches.h`:
- 124 new game entries in the anti-piracy tables, including 3 new tables
- PatchOverlay19, PatchOverlay20, FixPatch03
- Patch code unprot_019 and unprot_020 (new), unprot_015 and unprot_017 (revised).
  The matching .s files are raw words with a reference disassembly, not original source
- FixProtectionRegion2 is also used for BYNJ and BYSJ

Tables 5 and 7-17 and the main table match the official binary after decoding.

#### Game fixes, from the Ace3DS+ 1.62 loader
`#if defined(WOOD162)` in the code:
- FixBugs, FixIntros, repatch tables (`patches_162.h`), save routines (`patches_sd.cpp`)
- DSi enhanced games: memory layout, anti-piracy and Black/White experience fixes
- Code for Ace3DS+ that goes into games: `akloader/patches/include/ace3dsp`

#### Game fixes, from the loaders for R4, R4iDSN and Acekard R.P.G. 1.62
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

Compared with the official Ace3DS+ loader in an emulator: same changes for 979 game codes in DS and DSi mode, all 176 save
signatures, all code patterns, and same memory at the start of test programs. Differences on purpose are the fixes
listed above.
