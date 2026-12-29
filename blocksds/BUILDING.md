# Building with BlocksDS

1. Install Wonderful Toolchain in /opt/wonderful (https://wonderful.asie.pl), then

       wf-pacman -Syu wf-tools
       wf-config repo enable blocksds
       wf-pacman -Syu
       wf-pacman -S blocksds-toolchain
       ln -s /opt/wonderful/thirdparty/blocksds /opt/blocksds

2. Install python3.
3. Install `arm-none-eabi-gcc` (tested with 13.2) with newlib for the game loader, make, and `bdftopcf` for the fonts.
   devkitARM is not required, `compat/` replaces the parts of it that the source used.
4. Run `./build_blocksds.sh <card>`. It builds the libraries, loader, menu and folder `__rpg`. The cards are `ace3dsp` (default), `gateway`,
   `r4`, `dstt`, `ttmenu`, `scfw`, `ezp`, `dspico`, `edge`, `cyclods`, `ex4ds`, `ak2`, `r4ids`, `ak2clone`, `amaze3ds`, `edgei`, `r4dspro`, `r4sdhc`, `r4dsl`, `r4-dsl` and `n5`, see the table in [README.md](../README.md). The result is in `out/` for
   `ace3dsp` and in `out-<card>/` for the others. `ttmenu` and `scfw` are `dstt` with another boot file, `gateway` and `ex4ds` are `ace3dsp`
   with another boot file, `r4ids`, `ak2clone`, `amaze3ds` and `edgei` are `ak2` with another boot file, `r4dspro` is `ak2` with another way to write,
   `cyclods` is `edge` with other commands,
   `r4sdhc` is `r4` with the program for the controller of the card in the boot file, `r4-dsl` is `r4sdhc` without encrypted commands. See [r4sdhc/README.md](r4sdhc/README.md), for `r4dsl` and `n5` too.

BLOCKSDS and WONDERFUL_TOOLCHAIN can be set if they are installed somewhere else.

## GitHub
`.github/workflows/build.yml` builds all cards at the same time for each push to `main`, the packages are in "Artifacts" of the run. "Run workflow"
also makes a draft of a release with them, or of a pre-release. The commit can be selected, its text is `.github/release.md`. Without "draft" it only makes the packages.
A new card needs a line in the list `include` there.

## Single parts
- Code that goes into games: `akloader/patches/build_card.sh ace3dsp` (or `r4ds`, `dstt`, `ezp`, `dspico`, `ak2`, `edge`, `cyclods`), save states:
  `akloader/patches/rts/build.sh`. Only needed after a change, the results are in the repository.
  `build.sh` needs the compiler of BlocksDS for the in-game menu, and `arm-none-eabi-gcc` of the system for its loader on most cards.
- Loader: `make -C akloader/arm9 STORAGE=ace3dsp` and `make -C akloader/arm7 STORAGE=ace3dsp`.
- Menu: `make -C blocksds`, it takes the result. `LOADER_DIR=folder` uses other `akloader_arm9.bin` and
  `akloader_arm7.bin`, for example the ones of an official kernel, to compare. They are not in this repository.
- Driver for homebrew, `__rpg/<card>_sd.dldi`: `game.dldi` from `dldi/ace3dsp_sd`, `dldi/dstt_sd` or `dldi/ak2_sd`, open source drivers of DS-Homebrew/DLDI,
  or from `dldi/ezp_sd`, `dldi/dspico_sd`, `dldi/edge_sd`, `dldi/r4ds_sd` (original R4) and `dldi/r4sdhc_sd`, own code.
- `savesize.bin`: from `savesize/savelist.csv`, the list of pico-loader.


**Tested with the official packages** (26 December 2026): BlocksDS 2.1.0, GCC 16.2.0 and picolibc 1.8.13 of Wonderful for
the menu, `arm-none-eabi-gcc` 13.2 of Ubuntu for the game loader. The source needed no changes. The packages were taken from
the official Docker image `skylyrac/blocksds:slim-v2.1.0`, which has them in `/opt/wonderful`; it can be used if
`wonderful.asie.pl` is not reachable. The loader was not built with the compiler of Wonderful.
Tested in DeSmuME and melonDS (menu, save states, cheats, exit to menu), in melonDS with Diamond and Black 2 as well. Not on
hardware.
picolibc of Wonderful has `fast-bufio`. Without it the menu works, but starts several times slower.

## How it differs from the old build
- `arm9/filesystem.c`: Wood used internals of an old libfat; this maps them to FatFs of BlocksDS and connects
  the card driver of `libioace3dsp`. `fat0:/` and `fat:/` are the same card.
- `arm9/reset.s`, `arm7/reset.s`: hand-over to the game loader (caches and protection unit off, BIOS reset).
- `specs/`: the program is linked to 0x02000450, like the original kernel.
- `pack.py`: header of the kernel.
- `cIRQ::idle()`: Wood drew the clock and animations in the vblank interrupt. BlocksDS stops with
  "Using TLS outside of a thread" if memory, files or time are used there, so it is drawn by the main program.
