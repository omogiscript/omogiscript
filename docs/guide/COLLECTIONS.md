# List, Map and String on one page

```
module L = import "standard/1/List.oms";
module M = import "standard/1/Map.oms";
module Str = import "standard/1/String.oms";
```

Lengths and indexes are `u64`. An `int` index works as it is; a negative one is out of range.

## List<T>

```
let xs: L.List<int>;
xs.push(10);
xs.push(30);
xs.insert(1, 20);              // 10 20 30
let first: int = xs.at(0);     // panics when out of range
let out: int;
if (xs.get(9, &out)) { }       // false when out of range, no panic
xs[0] = 5;                     // panics when out of range
```

| Want | Call |
| --- | --- |
| Number of items | `xs.len` (field) or `xs.length()` |
| Is it empty | `xs.isEmpty()` |
| Add at the end / start | `push(v)` or `append(v)` / `prepend(v)` |
| Add in the middle | `insert(i, v)` |
| Read | `at(i)`, `xs[i]`, `get(i, &out)` |
| Change | `set(i, v)`, `xs[i] = v` |
| Pointer to an item | `ptr(i)` (`nullptr` when out of range) |
| Remove | `pop(&out)`, `removeAt(i)`, `remove(v)` (first equal), `clear()` |
| Other | `reverse()`, `reserve(n)`, `iter()`, `free()` |

`ptr(i)` stops being valid after the next `push`, `insert` or `free`.

**Items that own memory** (such as `Str.String`): `push(v)` copies the bytes only, so two owners would free the same
text. Use `emplace()`, which returns a pointer to a new zeroed slot that you fill in place:

```
let names: L.List<Str.String>;
let slot: Str.String* = names.emplace();
slot.set("ada");
```

## Map<K, V> and StrMap<V>

For text keys use `StrMap<V>`. Call `init()` first.

```
let ages: M.StrMap<int>;
ages.init();
defer ages.free();
ages.put("ada", 36);
ages.put("ada", 37);                     // replaces
let age: int;
if (ages.get("ada", &age)) { }           // false when the key is missing
```

| Want | Call |
| --- | --- |
| Add or replace | `put(k, v)` |
| Read | `get(k, &out)`, `ptr(k)` (`nullptr` when missing) |
| Is it there | `has(k)` |
| Remove | `remove(k)`, `clear()` |
| Number of entries | `length()` |

A `StrMap` keeps the `char*` you pass and does not copy the text. The text must outlive the map.

For other key types use `Map<K, V>` and give it a hash and an equality function:
`m.init(M.hashU64, M.eqU64)` (also `hashI64` / `eqI64`).

## Str.String

```
let s: Str.String;
s.set("  Hello  ");
s.trim();
s.append(", world");
let n: i64 = s.indexOf("world");     // -1 when absent
```

| Want | Call |
| --- | --- |
| Length | `s.len` or `length()` |
| Text for C functions | `cstr()` |
| Set / add | `set(t)`, `append(t)`, `appendChar(c)`, `appendInt(v)`, `appendDouble(v, decimals)`, `appendBool(v)` |
| Compare | `s == "text"`, `equalsIgnoreCase(t)`, `startsWith(t)`, `endsWith(t)` |
| Search | `indexOf(t)`, `contains(t)` |
| Cut and change | `substr(start, count)`, `trim()`, `toUpper()`, `toLower()`, `replace(find, with)`, `truncate(n)`, `clear()` |
| Check | `isEmpty()`, `isBlank()`, `isInt()`, `isNumber()` |
| To a number | `toInt(fallback)`, `toLong(fallback)`, `toDouble(fallback)`, `tryInt()` (returns `int?`), `parseInt(&out)` |
