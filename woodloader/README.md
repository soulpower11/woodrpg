# Wood Loader

Wood Loader is the game loader of Wood R.P.G. as separate files, so that other launchers can start games with it. It has the patches of Wood, its saves, cheats, save states and in-game menu. The menu of Wood does not need it: the loader is in there already.

- [Files](#files)
- For players: [settings](#settings), [in-game menu and save states](#in-game-menu-and-save-states), [saves](#saves), [cheats](#cheats), [reset](#reset), [problems](#problems)
- For authors of launchers: [use it in a launcher](#use-it-in-a-launcher)
- For developers of Wood: [how it works](#how-it-works), [build](#build)

Tested on a real card: r4i-sdhc.com and Ace3DS+ (games, saves, cheats and the in-game menu). Other cards are tested only in an emulator until now. **Make a backup of your saves first.**

## Files

Take the zip **for your card** and unpack it into the root of the memory card. It has the same name as the Wood zip for this card. **A file for another card can damage yours.** The rest of Wood is not needed.

| File in `__rpg` | What it does |
|---|---|
| `woodloader9.bin`, `woodloader7.bin` | the loader, a launcher starts these |
| `woodReturn.bin` | goes back to the launcher after a reset |
| `woodStates.bin` | settings, and what the in-game menu and save states need |
| `savesize.bin` | size of the save for each game |
| `..._sd.dldi` | driver of the card, for homebrew |

Wood Loader makes these itself: `woodLauncher.txt` (the way back), `woodGame.bin` (the last game), `globalsettings.ini` and `gamedata.bin` (settings for all games and for single games, the same files as for Wood) and the folder `rts` (save states).

"Loading" in yellow on a black screen means that Wood Loader is at work. Its version is in the lower left corner.

**Update**: copy the new files over the old ones. **Remove**: delete the files above, but not `savesize.bin`, the driver, `globalsettings.ini`, `gamedata.bin` and `rts` if you use Wood too.

## Settings

Start a game and **hold SELECT** until "Wood Loader settings" is on the screen. UP and DOWN select the line, LEFT and RIGHT change it, A is OK, B is cancel. The game starts after it. It is not there for homebrew.

| Setting | |
|---|---|
| Real Time Save and in-game menu | See [below](#in-game-menu-and-save-states). It needs "Reset in Game": one goes on or off with the other |
| Reset in Game | L + R + A + B + DOWN goes back to the menu. It is on until you turn it off |
| DMA mode | Games read from the memory card with DMA. Turn it off if a game hangs or stutters. Newer games can not turn it off, "This game" does not have the line there |

All can be set for all games, and for the game which you start: "Global" is the same as "All games". Turn one off for a single game if the game has a problem with it.

If you use Wood too, these are the same settings as in its menu, for all games and for a single game. Set them in one, they count in both. The other settings of a game in the menu of Wood are not used here.

"This game" is saved in `__rpg/gamedata.bin`. "All games" is in `__rpg/globalsettings.ini`, you or your launcher can write it there too:

```
[system]
rts = 1
softreset = 1
dma = 1
```

Up to Wood Loader 1.1 and Wood 1.65.5 the name of `rts` was `savestates`. It still works.

## In-game menu and save states

They are off until you turn them on, see [settings](#settings). The first start of each game then makes a file of about 30 MB, with a bar on the screen.

| Keys in the game | |
|---|---|
| L + R + SELECT | opens the menu |
| SELECT + X | saves a state at once |
| SELECT + Y | loads it |

In the menu: A loads, X saves, Y deletes, B goes back to the game. START has Cheats, Settings, Reset (starts the same game again) and Exit (back to the launcher).

- The states are in `__rpg/rts`. They are the same for Wood and all launchers, if the game file has the same name.
- A state contains the save file of the game too, and a load puts it back. The save from before the load is in `<save file>.bak` after the next start.
- The menu has the skin which is selected in Wood, or "zelda". The skins are in `__rpg/ui`, which comes with Wood. Without this folder the menu has plain colors.
- Not for homebrew and DSiWare.

## Saves

The launcher can say where the save is. If it does not, it is `game.nds.sav` next to the game, or `game.sav` with `saveext = .sav` below `[system]` in `globalsettings.ini`. A new save gets the right size by itself, a file which is too small gets longer.

If a save is missing, the launcher looks for another name or folder: rename the save, or change it in the launcher.

## Cheats

Cheats come from the launcher. The in-game menu shows the ones in the `usrcheat.dat` of the launcher, and "OK" there writes into this file.

## Reset

**L + R + A + B + DOWN** in a game goes back to the launcher. For homebrew it depends on the launcher.

## Problems

| What you see | What to do |
|---|---|
| No yellow "Loading", or no version below it | The launcher uses another loader or an old one, see [use it in a launcher](#use-it-in-a-launcher) |
| White or black screen when a game starts | Is it the zip for your card? |
| L + R + SELECT does nothing | Save states are off, see [settings](#settings), or `woodStates.bin` is missing |
| "No save states for this start" | There is less than 30 MB of free space, or it is in too many pieces. Free some, or copy the files to the computer, format the memory card and copy them back |
| "System File is Missing" after a reset | The launcher was moved, renamed or deleted. Switch the console off and on |
| The reset does not come back to the launcher | `woodReturn.bin` is missing, or the reset is off, see [settings](#settings) |

If you report a problem, write the version of Wood Loader, your card, the launcher, the game, and if the game works from the menu of Wood. Report it where you got Wood Loader, not to the authors of the launcher.

Not there yet: DSiWare.

## Use it in a launcher

The interface is the one of [Pico Loader](https://github.com/LNH-team/pico-loader), version 3, with [its header file](https://github.com/LNH-team/pico-loader/blob/develop/include/picoLoader7.h). **A launcher which can start Pico Loader needs only other file names:**

| Pico Loader | Wood Loader |
|---|---|
| `/_pico/picoLoader9.bin` | `/__rpg/woodloader9.bin` |
| `/_pico/picoLoader7.bin` | `/__rpg/woodloader7.bin` |

It can also have both: Pico Loader and Wood Loader as two entries in its settings.

**Until your launcher supports Wood Loader**, copy the two files into `_pico` with the names of Pico Loader, and leave the ones in `__rpg` where they are:

| Copy | to |
|---|---|
| `__rpg/woodloader9.bin` | `_pico/picoLoader9.bin` |
| `__rpg/woodloader7.bin` | `_pico/picoLoader7.bin` |

Do it again for each new version of Wood Loader, and keep a copy of the files of Pico Loader. All launchers which use Pico Loader then get Wood Loader. To go back, put the files of Pico Loader there again.

DSpico: the card itself starts with these two files in `_pico`, and this is not tested with the ones of Wood Loader. Wait there until your launcher supports it.

If your launcher has nothing yet, this is what it has to do:

1. Arm9: set VRAM A, C and D to LCDC. Copy `woodloader9.bin` to 0x06800000 and `woodloader7.bin` to 0x06840000. The first one is not bigger than 128 KB.
2. Fill the header at 0x06840000:

| Offset | Size | |
|---|---|---|
| 0 | 4 | start address for arm7, only to read |
| 4 | 4 | driver of the card. Not used, Wood Loader has its own |
| 8 | 2 | drive. Not used |
| 10 | 2 | version of the interface: 3, only to read |
| 12 | 256 | game |
| 268 | 256 | save file, empty: see [saves](#saves). Its folder must be there |
| 524 | 4 | length of the arguments |
| 528 | 256 | arguments, for homebrew |
| 784 | 256 | your launcher: the way back after a reset |
| 1040 | 4 | address of the cheats in the main memory, or 0 |

   Names are `fat:/folder/game.nds` or `/folder/game.nds`, and end with 0.

3. Stop interrupts and DMA on both processors, write back the data cache, and set VRAM C and D to arm7 (0x06000000 and 0x06020000).
4. Arm7: jump to the address which is at 0x06000000. Arm9: jump to 0x06800000. The order does not matter, they wait for each other.

**Cheats** are: length of all in bytes, number of cheats, then for each one its length in bytes and its codes (pairs of 32 bits). Give only the ones which are turned on. More than 64 KB is ignored.

With save states on, Wood Loader reads `usrcheat.dat` itself, because the in-game menu needs all cheats of the game. It looks in `/_nds/akmenunext/cheats/` if "akmenunext" is in the name of your launcher, in `/_nds/TWiLightMenu/extras/` if it is `fat:/BOOT.NDS`, else in `/_pico/`. A cheat is on if its item in this file has bit 24. If the file is not there or does not have the game, your cheats are used, but not after "Reset" in the in-game menu.

**Always give the name of your launcher.** Without it the reset can only try the names it knows.

If you want save states in your own settings, write `rts` as in [settings](#settings), and keep the other lines of the file.

## How it works

- `start9.s` and `start7.s` bring the loader of Wood from the video memory to the main memory, give it the names and the cheats and start it. The loader in `woodloader9.bin` is packed.
- `pico.cpp` in `akloader/arm9/source` does what the menu of Wood does before a game starts: flags, save file, cheats.
- The code for the reset can read only a normal .nds file, without a driver for the memory card. `woodReturn.bin` is such a file with the loader of Wood in it (`return9.s`). It gets no names, so it starts the launcher from `woodLauncher.txt`, with the driver of this card. The reset reads it like the boot file of the card, so for the cards which decrypt their boot file (Ace3DS+, Gateway Blue, EX4DS, original R4) it is encrypted with `blocksds/r4denc.py`.
- `woodStates.bin` (folder `states`) is a program for arm9 which the loader reads to 0x2000000 and calls, only if save states are on or SELECT is held. It shows the settings, and makes the file for the states with the same code as the menu of Wood: `statefile.cpp` and `cheatundo.cpp` of `akmenu4`. `states/menu.h` has what they need from the rest of the menu. It has its own part for the memory card, so the loader mounts the card again after it.
- `woodGame.bin`: names of the game, its save and the cheats. "Reset" in the in-game menu goes to `woodReturn.bin` as "Exit" does, and the loader in it starts this game if the in-game menu has asked for it in `rts/settings.bin`.

## Build

`./build_blocksds.sh dstt loader` makes `out-loader-dstt/`. The names of the other cards are at the top of `build_blocksds.sh`.

## License and source

GPL3, see [license.txt](https://github.com/soulpower11/woodrpg/blob/main/license.txt). The source code is in [this repo](https://github.com/soulpower11/woodrpg/tree/main).
