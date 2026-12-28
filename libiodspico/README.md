Card driver for DSpico, for the menu and the loader. `__rpg/dspico_sd.dldi` for homebrew uses the same `include/dspico.h`, see `dldi/dspico_sd`.

**Tested on one real card with very few games: menu, saves, reset, save states.** It was made from the zlib licensed sources of [LNH team](https://github.com/LNH-team) (firmware, `dspico-dldi`,
`pico-loader`) and tested in an emulator with a copy of the command logic of the firmware.

The kernel file is `_picoboot.nds`, a normal `.nds` file. The bootloader of the card starts it. Games run in DS mode.
It can have another name, if `_picoboot.nds` is another menu which starts it: reset finds it by the label in the
last 32 bytes (`akloader/share/kernelfile.h`), first in `_picoboot.nds`, then in `wood.nds`, then in all other files in the root of the memory card.

The bootloader needs `/_pico/picoLoader9.bin` (the one for DSpico) and `/_pico/picoLoader7.bin` of [Pico Loader](https://github.com/LNH-team/pico-loader).
Without them it stops with "Failed to open Pico Loader file" before the kernel starts. The lists in `_pico` are not needed for the kernel.

- `E3` asks for a sector, `E4` is repeated until the answer is not 0, `E5` fetches it. The card then reads the next sector without a command
- `F6E10D98` + flags writes a sector. The card has two buffers, so a long write does not wait for each sector
- **a command while the memory card is busy stops the firmware of the card** (`__breakpoint`), so `E4` comes before each of them
- after the end of a write `E4` never answers "ready" again until something is read. So every write ends with `E3`, and the
  same rule fits everywhere: `E4` until ready, then the command. A game starts its transfers itself and nobody waits after them
- other homebrew can leave the card in this state. `dspStart()` in the menu and `cardDrop` in the reset of homebrew (`include/dspico/bootloader.s`) wait
  for a limited time and then ask for a sector
- the R4 mode of the firmware is not used, it reaches only 4 GB of the memory card
