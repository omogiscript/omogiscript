// Runs a .wasm program built by `oms --target wasm` under Node 20+:  node tools/wasm/run.mjs app.wasm [args...]
// The current folder is the program's "." for file access. Programs with threads get one worker per thread.
import { readFile } from 'node:fs/promises';
import { WASI } from 'node:wasi';
import { Worker, isMainThread, workerData } from 'node:worker_threads';

const [file, ...args] = isMainThread ? process.argv.slice(2) : workerData.argv;
if (!file) { console.error('usage: node run.mjs program.wasm [args...]'); process.exit(2); }
const wasi = new WASI({ version: 'preview1', args: [file, ...args], env: process.env, preopens: { '.': '.' }, returnOnExit: true });
const module = isMainThread ? await WebAssembly.compile(await readFile(file)) : workerData.module;
const imports = wasi.getImportObject();

// A threaded program imports its memory, shared by all instances, and asks the host to start threads.
const threaded = WebAssembly.Module.imports(module).some((i) => i.module === 'env' && i.name === 'memory');
if (threaded) {
    const memory = isMainThread ? new WebAssembly.Memory(memoryLimits(await readFile(file))) : workerData.memory;
    const nextId = isMainThread ? new Int32Array(new SharedArrayBuffer(4)) : workerData.nextId;
    imports.env = { memory };
    imports.wasi = {
        'thread-spawn': (startArg) => {
            const tid = Atomics.add(nextId, 0, 1) + 1;
            const worker = new Worker(new URL(import.meta.url), {
                workerData: { argv: [file, ...args], module, memory, nextId, tid, startArg },
            });
            worker.on('error', (e) => { console.error(e); process.exit(1); });
            worker.unref();
            return tid;
        },
    };
}

// The imported memory's size limits must fit what the module declares: read them from its import section.
function memoryLimits(bytes) {
    let p = 8;
    const uint = () => { let r = 0, s = 0, b; do { b = bytes[p++]; r += (b & 127) * 2 ** s; s += 7; } while (b & 128); return r; };
    const name = () => { const n = uint(); p += n; };
    while (p < bytes.length) {
        const id = bytes[p++], size = uint();
        if (id !== 2) { p += size; continue; }
        for (let n = uint(); n > 0; --n) {
            name(); name();
            const kind = bytes[p++];
            if (kind === 0) uint();
            else if (kind === 2) { p++; const initial = uint(); return { initial, maximum: uint(), shared: true }; }
            else throw new Error('unexpected import before the memory');
        }
    }
    throw new Error('no memory import');
}

const instance = await WebAssembly.instantiate(module, imports);
if (isMainThread) {
    process.exitCode = wasi.start(instance);
} else {
    // wasi.initialize() refuses a threaded command, so bind the memory through a stand-in instance.
    wasi.initialize({ exports: { memory: workerData.memory } });
    instance.exports.wasi_thread_start(workerData.tid, workerData.startArg);
}
