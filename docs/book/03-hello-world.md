# Hello world

Save this as `hello.oms`:

```omogiscript
module Console = import "standard/1/Console.oms";

function main() => int {
    Console.println("Hello, OmogiScript");
    return 0;
}
```

Run it:

```
oms hello.oms
```

```text
Hello, OmogiScript
```

* `module Console = import ...;` loads part of the standard library under the name `Console`.
* `main` is where your program starts. The `int` it returns is the exit code.

## Run again on every save

```
oms --watch hello.oms
```

Press `Ctrl+C` to stop.

## Build an executable

```
oms --make -o hello hello.oms
```

On Windows use `-o hello.exe`. Options go **before** the file name; anything after it is passed to your program. Native builds need a C toolchain (`gcc` on Linux).

## Try it

Make the program print two lines, then build it and run the executable.

Next: [values and types](04-values-and-types.md).
