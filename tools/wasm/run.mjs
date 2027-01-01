// Runs a .wasm program built by `oms --target wasm` under Node 20+:  node tools/wasm/run.mjs app.wasm [args...]
// The current folder is the program's "." for file access.
import { readFile } from 'node:fs/promises';
import { WASI } from 'node:wasi';

const [file, ...args] = process.argv.slice(2);
if (!file) { console.error('usage: node run.mjs program.wasm [args...]'); process.exit(2); }
const wasi = new WASI({ version: 'preview1', args: [file, ...args], env: process.env, preopens: { '.': '.' }, returnOnExit: true });
const module = await WebAssembly.compile(await readFile(file));
const instance = await WebAssembly.instantiate(module, wasi.getImportObject());
process.exitCode = wasi.start(instance);
