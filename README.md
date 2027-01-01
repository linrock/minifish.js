# minifish.js

A small, strong chess engine for the browser. It's [minifish](https://github.com/linrock/minifish)
compiled to WebAssembly, and runs in a web worker.

## Use

Serve `minifish.js` and `minifish.wasm` from the same folder, then send the worker UCI commands:

```js
const engine = new Worker('/engines/minifish.js')
engine.onmessage = ({ data }) => console.log(data) // info lines, then "bestmove ..."

engine.postMessage('position startpos moves e2e4')
engine.postMessage('go nodes 100000')
```

It supports `uci`, `isready`, `ucinewgame`, `position` and `go` with `depth`, `movetime` or
`nodes`. Other commands, such as `stop` and `setoption`, are ignored. The output of a search
arrives all at once when it ends.

## Build

`./build.sh` writes `minifish.wasm`. It needs Node and LLVM 19 or later with the WebAssembly
target, such as Homebrew's (`brew install llvm`). Set `LLVM` to use another LLVM's `bin` folder.

- `src/`: the engine in C and its neural network. It differs from minifish in `search.c`, which
  has a node limit and prints `multipv 1` in the info lines, as Stockfish does.
- `wasm/`: what a browser build needs in place of threads and the C library
- `link.mjs`: turns the compiled object file into a WebAssembly module
- `minifish.js`: the web worker

## License

GPL version 3, see `COPYING`. Based on Stockfish and Cfish, by the Stockfish developers and
Ronald de Man.
