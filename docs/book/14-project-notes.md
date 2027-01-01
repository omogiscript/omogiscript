# Project: a notes tool

A command-line program that saves notes to a file. Save it as `notes.oms`.

```omogiscript
module Console = import "standard/1/Console.oms";
module IO = import "standard/1/IO.oms";
module Str = import "standard/1/String.oms";

const FILE: char* = "notes.txt";

function add(text: char*) {
    let line: Str.String;
    defer line.free();
    line.set(text);
    line.append("\n");
    if (!IO.appendFile(FILE, line.cstr())) { Console.println("could not save"); }
}

function list() {
    let all: Str.String;
    defer all.free();
    if (IO.readFile(FILE, &all)) { Console.print(all.cstr()); }
    else { Console.println("no notes yet"); }
}

function main(argc: int, argv: char**) => int {
    let cmd: Str.String;
    defer cmd.free();
    if (argc > 1) { cmd.set(argv[1]); }

    if (cmd == "add" && argc > 2) { add(argv[2]); }
    else if (cmd == "list") { list(); }
    else {
        Console.println("usage: notes add <text> | notes list");
        return 1;
    }
    return 0;
}
```

## Run it

```
oms notes.oms add "buy milk"
oms notes.oms add tea
oms notes.oms list
```

```text
buy milk
tea
```

## How it works

* `argv` holds what you typed after the file name. `argv[0]` is the script itself.
* `IO.appendFile` adds to the end of the file and `IO.readFile` reads all of it.

## Try it

Add a `clear` command that uses `IO.deleteFile`.

Next: [a web server](15-project-web-server.md).
