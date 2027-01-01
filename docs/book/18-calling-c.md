# Calling C libraries

## The C runtime

Declare a function with `extern` and call it like any other.

```omogiscript
module Console = import "standard/1/Console.oms";

extern "C" fn printf(fmt: char*, ...) => int;
extern "C" fn atoi(s: char*) => int;

function main() => int {
    printf("%d squared is %d\n", 7, 7 * 7);
    Console.println(atoi("42") + 1);
    return 0;
}
```

```text
7 squared is 49
43
```

`extern "C"` means the C runtime on whichever system you are on. A hand-written declaration must match the C function exactly: a wrong one crashes when it runs.

## Other libraries

When a library has a header, point at the header and the library. The declarations are read for you, so there is nothing to type. On Windows:

```
extern "windows.h", "user32.dll" { }
```

Library files are `.dll` on Windows, `.so` on Linux and `.dylib` on macOS.

## Try it

Declare `abs` from the C runtime and call it with a negative number.

Next: [other targets](19-other-targets.md).
