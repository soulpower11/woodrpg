# Game check

Runs the patcher of the loader (`akloader/arm9/source/patches*.cpp`, compiled to WebAssembly) on games and looks for problems without
starting them: parts of the loader which overlap in memory, save states without a place, card reads which are not found.
It can not see problems which are only there when the game runs.

`sh build.sh` makes `build/check.html`, a page for a browser. It works without a server and uploads nothing.
`node check.js build game.nds...` does the same in a terminal, `RAW=1` shows all addresses,
`CODES="VCDE A4PE"` checks the game with other game codes, for code of the loader which is for one game only.

Needs clang, wasm-ld (lld) and node.
