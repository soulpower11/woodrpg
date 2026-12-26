Source of `savesize.bin`, the list with the size of the save file of each game. The menu needs it only when it makes a new save.

- `savelist.csv`: unchanged from https://github.com/LNH-team/pico-loader (`data/savelist.csv`, commit b9f923e), zlib license, see `LICENSE.txt`.
- `larger.csv`: 42 games for which the table of Wood 1.62 has a larger size. The larger one is used, a save file that is too small loses data.
- `make_savesize.py`: makes the file.

The list has no rom versions, so everything is stored as version 0. The menu takes that entry if there is none for the version of the game.
To correct a game, change its line in `savelist.csv` or add one to `larger.csv`.
