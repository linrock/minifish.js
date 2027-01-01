// Turns one relocatable WebAssembly object file into a module a browser can run,
// so the build needs clang but no linker. usage: node link.mjs in.o out.wasm
//
// All code and data are already in this one object, which clang lays out from
// address 0 with every reference filled in. What is left is to add the exports,
// drop the linker's own sections, and leave out zeros, which memory starts with.
import { readFileSync, writeFileSync } from "node:fs";

const [input, output] = process.argv.slice(2);
const bytes = readFileSync(input);
let at = 8;

const u8 = () => bytes[at++];
function leb() {
  let value = 0, shift = 0, b;
  do { b = u8(); value += (b & 127) * 2 ** shift; shift += 7; } while (b & 128);
  return value;
}
function signedLeb() {
  let value = 0, shift = 0, b;
  do { b = u8(); value |= (b & 127) << shift; shift += 7; } while (b & 128);
  return shift < 32 && b & 64 ? value | (-1 << shift) : value;
}
const name = () => { const n = leb(); at += n; return bytes.toString("utf8", at - n, at); };
const encode = (n) => { const out = []; do { out.push((n & 127) | (n > 127 ? 128 : 0)); n = Math.floor(n / 128); } while (n); return out; };
const encodeSigned = (n) => { const out = []; for (;;) { const b = n & 127; n >>= 7; if ((n === 0 && !(b & 64)) || (n === -1 && b & 64)) { out.push(b); return out; } out.push(b | 128); } };
const encodeName = (s) => [...encode(Buffer.byteLength(s)), ...Buffer.from(s)];

const sections = new Map();
const exports = [];
while (at < bytes.length) {
  const id = u8(), size = leb(), start = at, end = at + size;
  if (id !== 0) sections.set(id, bytes.subarray(start, end));
  else if (name() === "linking") {
    if (leb() !== 2) throw new Error("unknown linking section version");
    while (at < end) {
      const kind = u8(), stop = leb() + at;
      if (kind === 8) readSymbols();
      at = stop;
    }
  }
  at = end;
}

function readSymbols() {
  for (let n = leb(); n; n--) {
    const kind = u8(), flags = leb();
    const undefinedSymbol = flags & 0x10, explicitName = flags & 0x40, exported = flags & 0x20;
    if (kind === 1) { name(); if (!undefinedSymbol) { leb(); leb(); leb(); } }
    else if (kind === 3) leb();
    else {
      const index = leb();
      const label = !undefinedSymbol || explicitName ? name() : "";
      if (kind === 0 && exported) exports.push([label, index]);
    }
  }
}
if (!exports.length) throw new Error("no exports found");

sections.set(7, Buffer.from([...encode(exports.length), ...exports.flatMap(([label, index]) => [...encodeName(label), 0, ...encode(index)])]));

// Data: split each segment around long runs of zeros.
const segments = [];
at = sections.get(11).byteOffset - bytes.byteOffset;
for (let n = leb(); n; n--) {
  if (leb() !== 0) throw new Error("unexpected kind of data segment");
  if (u8() !== 0x41) throw new Error("unexpected data address");
  const address = signedLeb();
  if (u8() !== 0x0b) throw new Error("unexpected data address");
  const size = leb(), data = bytes.subarray(at, at + size);
  at += size;
  for (let i = 0; i < size;) {
    while (i < size && !data[i]) i++;
    if (i === size) break;
    let end = i, zeros = 0;
    for (let j = i; j < size && zeros < 16; j++) { if (data[j]) { end = j + 1; zeros = 0; } else zeros++; }
    segments.push([address + i, data.subarray(i, end)]);
    i = end;
  }
}
sections.set(11, Buffer.concat([Buffer.from(encode(segments.length)), ...segments.map(([address, data]) =>
  Buffer.concat([Buffer.from([0, 0x41, ...encodeSigned(address), 0x0b, ...encode(data.length)]), data]))]));
if (sections.has(12)) sections.set(12, Buffer.from(encode(segments.length)));

const order = [1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 10, 11];
writeFileSync(output, Buffer.concat([bytes.subarray(0, 8), ...order.filter((id) => sections.has(id)).flatMap((id) => {
  const body = sections.get(id);
  return [Buffer.from([id, ...encode(body.length)]), body];
})]));
