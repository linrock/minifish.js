/*!
 * minifish.js
 * Based on Stockfish and Cfish, by the Stockfish developers and Ronald de Man.
 * License: GPLv3
 * Source code: https://github.com/linrock/minifish.js
 *
 * Keep minifish.wasm in the same folder as this file.
 *
 * A web worker that takes UCI commands as messages and posts back lines of UCI output.
 * It supports these commands: uci, isready, ucinewgame, position and go
 * with depth, movetime or nodes. Other commands, such as setoption, are ignored.
 */
const memory = new WebAssembly.Memory({ initial: 256 })
let printed = ''

const loading = (async () => {
  const stackPointer = new WebAssembly.Global({ value: 'i32', mutable: true }, 0)
  const response = await fetch(new URL('minifish.wasm', self.location.href))
  if (!response.ok) throw new Error(`minifish.wasm: HTTP ${response.status}`)
  const { instance } = await WebAssembly.instantiate(await response.arrayBuffer(), { env: {
    __linear_memory: memory,
    __stack_pointer: stackPointer,
    __indirect_function_table: new WebAssembly.Table({ initial: 64, element: 'anyfunc' }),
    now: () => Date.now(),
    log: Math.log,
    pow: Math.pow,
    print: (at, length) => { printed += new TextDecoder().decode(new Uint8Array(memory.buffer, at, length)) },
  } })
  stackPointer.value = instance.exports.stack_top()
  instance.exports.init()
  return instance.exports
})()

function run(engine, command) {
  const [name, ...args] = command.trim().split(/\s+/)
  if (name === 'uci') {
    postMessage('id name minifish')
    postMessage('uciok')
  } else if (name === 'isready') {
    postMessage('readyok')
  } else if (name === 'ucinewgame') {
    engine.new_game()
  } else if (name === 'position') {
    const text = new Uint8Array(memory.buffer, engine.text_buffer(), 4096)
    text[new TextEncoder().encodeInto(args.join(' '), text.subarray(0, 4095)).written] = 0
    engine.set_position()
  } else if (name === 'go') {
    const limit = key => args.includes(key) ? Number(args[args.indexOf(key) + 1]) : 0
    printed = ''
    engine.search(limit('depth'), limit('movetime'), limit('nodes'))
    printed.trim().split('\n').forEach(line => postMessage(line))
  }
}

onmessage = async ({ data }) => run(await loading, data)
