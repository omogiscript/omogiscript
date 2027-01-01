# Project: a web server with SQLite

A guest book: the server stores names in a database. Save it as `web.oms`.

```omogiscript
module Console = import "standard/1/Console.oms";
module HS = import "standard/1/HttpServer.oms";
module SQ = import "standard/1/Sqlite.oms";
module Str = import "standard/1/String.oms";

let db: SQ.Db;

// GET /add?name=Ada
function add(req: HS.Request*, res: HS.Response*) {
    let name: Str.String;
    defer name.free();
    if (!req.queryParam("name", &name) || name.isEmpty()) {
        res.text("use /add?name=...");
        return;
    }

    let st: SQ.Stmt;
    db.lock();
    if (db.prepare("INSERT INTO guests(name) VALUES (?)", &st)) {
        st.bindText(1, name.cstr());
        st.step();
        st.finalize();
    }
    db.unlock();
    res.text("saved");
}

// GET /
function home(req: HS.Request*, res: HS.Response*) {
    let out: Str.String;
    defer out.free();
    out.set("Guests:\n");

    let st: SQ.Stmt;
    db.lock();
    if (db.prepare("SELECT name FROM guests", &st)) {
        while (st.step() == 100) {          // 100 means "there is a row"
            out.append(st.colText(0));
            out.append("\n");
        }
        st.finalize();
    }
    db.unlock();
    res.text(out.cstr());
}

function main() => int {
    if (!db.open("guests.db")) {
        Console.println("cannot open the database");
        return 1;
    }
    db.exec("CREATE TABLE IF NOT EXISTS guests(name TEXT)");

    let server: HS.HttpServer;
    server.get("/", home);
    server.get("/add", add);

    Console.println("http://localhost:8080");
    if (!server.listen(8080)) { Console.println("port 8080 is busy"); }

    server.free();
    db.close();
    return 0;
}
```

## Run it

```
oms web.oms
```

Open <http://localhost:8080/add?name=Ada>, then <http://localhost:8080/>. Press `Ctrl+C` to stop.

## How it works

* `server.get` connects a path to a function.
* `?` in the SQL is filled in by `bindText`. Never build SQL by joining in what a visitor typed.
* Requests run at the same time, so `db.lock()` lets one use the database at a time.

## Try it

Add a `/clear` page that runs `DELETE FROM guests`.

Next: [drawing](16-project-drawing.md).
