# Building with BlocksDS

1. Install Wonderful Toolchain in /opt/wonderful (https://wonderful.asie.pl), then

       wf-pacman -Syu wf-tools
       wf-config repo enable blocksds
       wf-pacman -Syu
       wf-pacman -S blocksds-toolchain
       ln -s /opt/wonderful/thirdparty/blocksds /opt/blocksds

2. Install python3 and `r4denc` (put it in PATH, or pass `R4DENC=/path/r4denc`).
3. `./build_blocksds.sh` builds loader, menu and the folder `__rpg` into `out/`.

BLOCKSDS and WONDERFUL_TOOLCHAIN can be set if they are installed somewhere else.

**Not tested with the official toolchain packages.** The test builds were made with the BlocksDS sources,
GCC 13.2 and picolibc 1.8.12 (`-Dfast-bufio=true`). Newer compilers may want small changes.
Without `fast-bufio` in picolibc the menu works, but starts several times slower.

## How it differs from the old build
- `arm9/filesystem.c`: Wood used internals of an old libfat; this maps them to FatFs of BlocksDS and connects
  the card driver of `libioace3dsp`. `fat0:/` and `fat:/` are the same card.
- `arm9/reset.s`, `arm7/reset.s`: hand-over to the game loader (caches and protection unit off, BIOS reset).
- `specs/`: the program is linked to 0x02000450, like the original kernel.
- `pack.py`: header of the kernel.
- `cIRQ::idle()`: Wood drew the clock and animations in the vblank interrupt. BlocksDS stops with
  "Using TLS outside of a thread" if memory, files or time are used there, so it is drawn by the main program.
