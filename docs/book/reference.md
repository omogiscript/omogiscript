# Reference

## Commands

| Command | What it does |
|---|---|
| `oms file.oms` | Run |
| `oms --watch file.oms` | Run again on every save |
| `oms --make -o app file.oms` | Build an executable |
| `oms --dry file.oms` | Check for errors only |
| `oms --checks=all file.oms` | Run with safety checks |
| `oms --no-cache file.oms` | Recompile everything |
| `oms pkg <command>` | Manage packages |
| `oms update` | Get the latest build |
| `oms --help` | All options |

## Standard library used in this book

Import with `module Name = import "standard/1/File.oms";`.

| File | For |
|---|---|
| `Console.oms` | Printing |
| `String.oms` | Text you can change |
| `List.oms`, `Map.oms` | Collections |
| `IO.oms` | Files |
| `HttpServer.oms` | Web servers |
| `Sqlite.oms` | Databases |
| `Canvas.oms` | Windows and drawing |
| `Ui.oms` | Apps with buttons and text boxes |

## When something goes wrong

* Run `oms update` and try again.
* Add `--no-cache`.
* Check [known issues](https://github.com/omogiscript/omogiscript/blob/main/docs/KNOWN_ISSUES.md).
* [Open an issue](https://github.com/omogiscript/omogiscript/issues) with a small program that shows the problem.

## More

The [syntax guide](https://github.com/omogiscript/omogiscript/blob/main/docs/guide/OMOGISCRIPT_SYNTAX_GUIDE.md) is the full description of the language.
