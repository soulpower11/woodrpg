The game loader of Wood R.P.G. for other menus: [Pico Launcher](https://github.com/LNH-team/pico-launcher), [AKMenu-Next](https://github.com/coderkei/akmenu-next) and [TWiLight Menu++](https://github.com/DS-Homebrew/TWiLightMenu). This is not made by the authors of these menus or of Pico Loader, so please do not report problems to them.

**It has the in-game menu of Wood** with save states, cheats, Reset and Exit. Hold SELECT while a game starts and turn it on, then press L + R + SELECT in the game. The first start of each game makes a file of about 30 MB.

Tested on a real card: r4i-sdhc.com with AKMenu-Next, Pico Launcher and TWiLight Menu++. All other cards are tested only in an emulator. The default theme of TWiLight Menu++ stops there when a game starts, with Pico Loader too: use its Wood theme if this happens. Make a backup of your saves.

What works: games, saves, cheats, save states, homebrew, and L + R + A + B + DOWN goes back to the menu.
Not there yet: DSiWare.

## New in 1.2

**Use it together with Wood 1.66 or newer** if you have both on the memory card. The setting for the in-game menu has a new name, `rts`. Your setting is taken over.

- Real Time Save with the in-game menu, and the reset, can be on or off for a single game: hold SELECT while it starts, line "This game". It is the same setting as in the menu of Wood, so it counts in both
- The reset (L + R + A + B + DOWN) can be turned off
- In-game menu: right music after it in games with echo. Zelda - Spirit Tracks does not stop any more after saving a state. Save its states again, old ones can have no sound
- In-game menu: games do not freeze any more after a cheat was changed. The first start of a game with cheats makes its list again, this takes a moment
- In-game menu: it can have the font of the skin
- Kim Possible - Kimmunicator does not stop at a reset, and Luminous Arc 2 not at the first start without a save
- EZ-Flash Parallel, DSpico, R4 SDHC, r4dsl.net, r4-dsl.net, EDGE and CycloDS Evolution: saving a state could write over memory of the in-game menu
- CycloDS Evolution: saving in a game is much faster

## Supported cards

**A file for another card can damage yours**, so look at the name on the card first.

| Card | File | Tested on a real card |
|---|---|---|
| r4i-sdhc.com | `Wood_Loader_1.2_r4i-sdhc.zip` | Yes |
| DSTT | `Wood_Loader_1.2_DSTT.zip` | No |
| SuperCard DSONE SDHC, DSONEi | `Wood_Loader_1.2_DSONE_SDHC.zip` | No |
| Ace3DS+, R4iLS | `Wood_Loader_1.2_Ace3DS.zip` | No |
| Gateway Blue (blue DS card of the Gateway 3DS) | `Wood_Loader_1.2_Gateway_Blue.zip` | No |
| EX4DS | `Wood_Loader_1.2_EX4DS.zip` | No |
| EZ-Flash Parallel | `Wood_Loader_1.2_EZ-Flash_Parallel.zip` | No |
| DSpico | `Wood_Loader_1.2_DSpico.zip` | No |
| EDGE (edge-ds.cn), not iEDGE or EDGEi | `Wood_Loader_1.2_EDGE.zip` | No |
| EDGEi | `Wood_Loader_1.2_EDGEi.zip` | No |
| CycloDS Evolution, not iEvolution | `Wood_Loader_1.2_CycloDS_Evolution.zip` | No |
| Original R4 (the first one, memory cards up to 2 GB) | `Wood_Loader_1.2_R4.zip` | No |
| R4 SDHC (r4sdhc.com, ndslr4.com) | `Wood_Loader_1.2_R4SDHC.zip` | No |
| N5 (dsn5.com) | `Wood_Loader_1.2_N5.zip` | No |
| r4-dsl.net | `Wood_Loader_1.2_r4-dsl.net.zip` | No |
| r4dsl.net | `Wood_Loader_1.2_r4dsl.net.zip` | No |
| Acekard 2 / 2.1 / 2i | `Wood_Loader_1.2_Acekard2.zip` | No |
| r4ids.cn | `Wood_Loader_1.2_r4ids.cn.zip` | No |
| R4iTT and other clones of Acekard 2 | `Wood_Loader_1.2_Acekard2_Clones.zip` | No |
| Amaze3DS | `Wood_Loader_1.2_Amaze3DS.zip` | No |
| R4DSPro (r4dspro.com) | `Wood_Loader_1.2_R4DSPro.zip` | No |

The ones with No are only tested in an emulator. Please report if they work.

- R4i SDHC with V2.10T or V2.20T on the label: use the r4i-sdhc zip, not the R4SDHC one
- r4-dsl.net or r4dsl.net: the label of the card has no website. Use the same one as for Wood: try the r4-dsl.net zip first, and if it does not work the one for r4dsl.net
- DSpico: the card itself starts with these two files in `_pico`, and this is not tested with the ones of Wood Loader. Wait there until your launcher supports it
- Clones of Acekard 2: the [Wood releases](https://github.com/soulpower11/woodrpg/releases) have a list of them. **Never use a file for DSTT or r4i-sdhc.com on these cards or on R4DSPro**, it can break them for good

## Installation

1. Download the zip for your card, see the table.
2. Unpack it into the root of the memory card. Your launcher must be there already.

**If your launcher supports Wood Loader**, choose it in the settings of the launcher. No launcher has this yet.

**If your launcher supports Pico Loader**, you can use Wood Loader in its place now:

1. Keep a copy of `picoLoader9.bin` and `picoLoader7.bin` in `_pico`, if you have them.
2. Copy these two files. Leave the ones in `__rpg` where they are, they are needed there too:

   | Copy | to |
   |---|---|
   | `__rpg/woodloader9.bin` | `_pico/picoLoader9.bin` |
   | `__rpg/woodloader7.bin` | `_pico/picoLoader7.bin` |

3. Choose Pico Loader in the launcher. AKMenu-Next and TWiLight Menu++: set "Game Loader" to Pico-Loader (pico). Pico Launcher has nothing to set.
4. Start a game. "Loading" in yellow with "Wood Loader 1.2" below it means that it works.

Copy the two files again for each new version of Wood Loader. To go back, put the files of Pico Loader there again.

**More is in `README.md` in the zip**: settings, saves, cheats, problems, and how a launcher can use Wood Loader.

## License and source

GPL3, see [license.txt](https://github.com/soulpower11/woodrpg/blob/Wood_Loader-1.2/license.txt). The source code is in [this repo](https://github.com/soulpower11/woodrpg/tree/Wood_Loader-1.2).
