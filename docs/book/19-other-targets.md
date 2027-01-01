# Other targets

## Code for one system

A `target` block is kept only when building for that system.

```omogiscript
module Console = import "standard/1/Console.oms";

function main() => int {
    target "windows" { Console.println("Windows"); }
    else { Console.println("not Windows"); }
    return 0;
}
```

On Linux this prints `not Windows`. Names include `windows`, `linux`, `macos`, `android`, `desktop` and `baremetal`.

## Native programs

Build on the system you are targeting:

```
oms --make -o app file.oms
```

Cross-building a Windows program from Linux does not work yet.

## Android

With a phone connected and the Android tools installed:

```
oms --setup android
oms --target android --run file.oms
```

There is no terminal on the phone. `Console` output appears in `adb logcat -s omogiscript`.

## WebAssembly

Install the SDK once, then build:

```
oms --setup wasm
oms --target wasm --make -o app.wasm file.oms
```

The result is a WASI program, which you run with a WebAssembly runtime such as Wasmtime or Node.js.

Next: [bare metal and UEFI](20-bare-metal.md).
