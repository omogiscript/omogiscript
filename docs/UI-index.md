# UI — declarations

2096 items in 96 modules.

## Block

- `struct AtomRef` — _(no doc comment)_
- `struct LineCtx` — _(no doc comment)_
- `LineCtx.x0: float = 0.0` — _(no doc comment)_
- `LineCtx.lineH: float = 0.0` — _(no doc comment)_
- `LineCtx.count: int = 0` — _(no doc comment)_
- `LineCtx.head: Frag* = nullptr` — _(no doc comment)_
- `LineCtx.afirst: AtomRef* = nullptr` — _(no doc comment)_
- `struct Layout` — _(no doc comment)_
- `Layout.meas: Measure* = nullptr` — _(no doc comment)_
- `Layout.vw: float = 0.0` — _(no doc comment)_
- `Layout.iw: float = 0.0` — _(no doc comment)_
- `Layout.runY: float = 0.0` — _(no doc comment)_
- `Layout.adv(px: float) => float` — _(no doc comment)_
- `Layout.lh(st: Style*) => float` — _(no doc comment)_
- `Layout.resolve(l: Len*, base: float, fb: float) => float` — _(no doc comment)_
- `Layout.attrNum(n: Node*, name: char*, def: float) => float` — _(no doc comment)_
- `Layout.resolveBox(n: Node*, cbw: float) => void` — _(no doc comment)_
- `Layout.inFlow(c: Node*) => bool` — _(no doc comment)_
- `Layout.isBlockLevel(c: Node*) => bool` — _(no doc comment)_
- `Layout.collapse(a: float, b: float) => float` — _(no doc comment)_
- `Layout.newFrag() => Frag*` — _(no doc comment)_
- `Layout.translate(n: Node*, dx: float, dy: float) => void` — _(no doc comment)_
- `Layout.prepText(n: Node*) => void` — _(no doc comment)_
- `Layout.intrinsic(n: Node*) => void` — _(no doc comment)_
- `Layout.textPref(n: Node*) => float` — _(no doc comment)_
- `Layout.textMin(n: Node*) => float` — _(no doc comment)_
- `Layout.prefW(n: Node*) => float` — _(no doc comment)_
- `Layout.outerPref(c: Node*) => float` — _(no doc comment)_
- `Layout.centerButton(n: Node*, spare: float) => void` — _(no doc comment)_
- `Layout.placeBlock(n: Node*, x: float, y: float, cbw: float, shrink0: bool) => void` — _(no doc comment)_
- `Layout.layoutContent(n: Node*) => float` — _(no doc comment)_
- `Layout.blockContent(n: Node*) => float` — _(no doc comment)_
- `Layout.textBox(n: Node*) => float` — _(no doc comment)_
- `Layout.inlineRun(parent: Node*, start: Node*, y: float, single: bool) => Node*` — _(no doc comment)_
- `Layout.linkFrag(lc: LineCtx*, f: Frag*) => void` — _(no doc comment)_
- `Layout.inlineItem(n: Node*, lc: LineCtx*) => void` — _(no doc comment)_
- `Layout.inlineText(n: Node*, lc: LineCtx*) => void` — _(no doc comment)_
- `Layout.inlineAtomic(n: Node*, lc: LineCtx*) => void` — _(no doc comment)_
- `Layout.endLine(lc: LineCtx*, force: bool) => void` — _(no doc comment)_
- `Layout.layoutRoot(root: Node*, w: float, h: float, fillWindow: bool) => void` — _(no doc comment)_

## Block/Abs

- `Layout.layoutAbsKids(cb: Node*, n: Node*) => void` — _(no doc comment)_
- `Layout.placeAbs(c: Node*, cb: Node*, fixed: bool) => void` — _(no doc comment)_

## Block/Flex

- `Layout.flexItem(c: Node*) => bool` — _(no doc comment)_
- `Layout.itemFrom(c: Node*) => Node*` — _(no doc comment)_
- `Layout.alignOf(c: Node*, cst: Style*) => int` — _(no doc comment)_
- `Layout.mainMargins(c: Node*, rowDir: bool) => float` — _(no doc comment)_
- `Layout.clampMain(c: Node*, v: float, rowDir: bool) => float` — _(no doc comment)_
- `Layout.measureH(c: Node*, cw: float, stretch: bool) => float` — _(no doc comment)_
- `Layout.flexBase(c: Node*, rowDir: bool, mainAvail: float, defMain: bool, cw: float, stretch: bool) => void` — _(no doc comment)_
- `Layout.flexLayoutItem(c: Node*, rowDir: bool, cw: float, cst: Style*) => void` — _(no doc comment)_
- `Layout.stretchCross(c: Node*, rowDir: bool, lineCross: float, cw: float) => void` — _(no doc comment)_
- `Layout.autoStart(c: Node*, rowDir: bool) => int` — _(no doc comment)_
- `Layout.autoEnd(c: Node*, rowDir: bool) => int` — _(no doc comment)_
- `Layout.flexContent(n: Node*) => float` — _(no doc comment)_
- `Layout.flexPref(n: Node*) => float` — _(no doc comment)_
- `Layout.minText(n: Node*) => float` — _(no doc comment)_
- `Layout.minPref(n: Node*) => float` — _(no doc comment)_
- `Layout.outerMin(c: Node*) => float` — _(no doc comment)_
- `Layout.flexFloor(c: Node*) => float` — _(no doc comment)_

## Block/Grid

- `Layout.gridLine(v: int, cols: int) => int` — _(no doc comment)_
- `Layout.gridSpan(e: Node*, cols: int) => int` — _(no doc comment)_
- `Layout.gridStart(e: Node*, cols: int) => int` — _(no doc comment)_
- `Layout.gridCols(n: Node*, cw: float) => int` — _(no doc comment)_
- `Layout.gridColPrefs(n: Node*, out: float*) => float` — _(no doc comment)_
- `Layout.gridPref(n: Node*) => float` — _(no doc comment)_
- `Layout.gridTracks(n: Node*, cw: float, tw: float*) => void` — _(no doc comment)_
- `Layout.gridContent(n: Node*) => float` — _(no doc comment)_

## Block/Table

- `Layout.tableCollect(n: Node*) => Node*` — _(no doc comment)_
- `Layout.isCell(c: Node*) => bool` — _(no doc comment)_
- `Layout.tableCols(head: Node*) => int` — _(no doc comment)_
- `Layout.tableColPref(head: Node*, colW: float*, ncols: int) => void` — _(no doc comment)_
- `Layout.tablePref(n: Node*) => float` — _(no doc comment)_
- `Layout.tableContent(n: Node*) => float` — _(no doc comment)_

## C/Constants

- `let API_AUTO: int = 0 - 1` — _(no doc comment)_
- `let API_GL: int = 0` — _(no doc comment)_
- `let API_VULKAN: int = 1` — _(no doc comment)_
- `let API_SOFTWARE: int = 2` — _(no doc comment)_
- `let MAX_IMAGES: int = 64` — _(no doc comment)_
- `let MAX_WINDOWS: int = 8` — _(no doc comment)_
- `let WK_BUTTON: int = 0` — _(no doc comment)_
- `let WK_CHECKBOX: int = 1` — _(no doc comment)_
- `let WK_SLIDER: int = 2` — _(no doc comment)_
- `let WK_LABEL: int = 3` — _(no doc comment)_
- `let WK_TEXTBOX: int = 4` — _(no doc comment)_
- `let MAX_WIDGETS: int = 256` — _(no doc comment)_
- `let TEXTBOX_CAP: int = 128` — _(no doc comment)_
- `let UI_IDLE: u32 = 0x3A3A46FF` — _(no doc comment)_
- `let UI_HOT: u32 = 0x4A4A5CFF` — _(no doc comment)_
- `let UI_ACTIVE: u32 = 0x5B7CFAFF` — _(no doc comment)_
- `let UI_PANEL: u32 = 0x2A2A33FF` — _(no doc comment)_
- `let UI_BORDER: u32 = 0x55556AFF` — _(no doc comment)_
- `let UI_TEXT: u32 = 0xE8E8F0FF` — _(no doc comment)_
- `let UI_DIM: u32 = 0x6A6A7AFF` — _(no doc comment)_
- `let UI_SEL: u32 = 0x3A5BC8FF` — _(no doc comment)_
- `let UI_FOCUS: u32 = 0x8FA8FFFF` — _(no doc comment)_
- `let UI_TIP_BG: u32 = 0x1B1B22F2` — _(no doc comment)_
- `let UI_RADIUS: float = 4.0` — _(no doc comment)_
- `let UI_PAD_X: float = 12.0` — _(no doc comment)_
- `let UI_BTN_H: float = 28.0` — _(no doc comment)_
- `let TIP_DELAY: double = 0.5` — _(no doc comment)_
- `let KEY_FIRST: int = 32` — _(no doc comment)_
- `let KEY_LAST: int = 348` — _(no doc comment)_
- `let KEY_COUNT: int = 349` — _(no doc comment)_
- `let GK_ESC: int = 256` — _(no doc comment)_
- `let GK_RIGHT: int = 262` — _(no doc comment)_
- `let GK_HOME: int = 268` — _(no doc comment)_
- `let GK_LALT: int = 342` — _(no doc comment)_
- `let GK_A: int = 65` — _(no doc comment)_
- `let REPEAT_DELAY: double = 0.4` — _(no doc comment)_
- `let REPEAT_RATE: double = 0.035` — _(no doc comment)_
- `let DBLCLICK_TIME: double = 0.35` — _(no doc comment)_

## C/F

- `let ATLAS_W: int = 256` — _(no doc comment)_
- `let ATLAS_H: int = 256` — _(no doc comment)_
- `let GLYPH_W: int = 8` — _(no doc comment)_
- `let GLYPH_H: int = 16` — _(no doc comment)_
- `let CELL_W: int = 16` — _(no doc comment)_
- `let CELL_H: int = 32` — _(no doc comment)_
- `let WHITE_X: int = 0` — _(no doc comment)_
- `let WHITE_Y: int = 192` — _(no doc comment)_
- `let GLYPH_COUNT: int = 95` — _(no doc comment)_
- `let CHUNK_PX: int = 760` — _(no doc comment)_
- `let NCHUNK: int = 64` — _(no doc comment)_
- `function chunk0() => char*` — _(no doc comment)_
- `function chunk1() => char*` — _(no doc comment)_
- `function chunk2() => char*` — _(no doc comment)_
- `function chunk3() => char*` — _(no doc comment)_
- `function chunk4() => char*` — _(no doc comment)_
- `function chunk5() => char*` — _(no doc comment)_
- `function chunk6() => char*` — _(no doc comment)_
- `function chunk7() => char*` — _(no doc comment)_
- `function chunk8() => char*` — _(no doc comment)_
- `function chunk9() => char*` — _(no doc comment)_
- `function chunk10() => char*` — _(no doc comment)_
- `function chunk11() => char*` — _(no doc comment)_
- `function chunk12() => char*` — _(no doc comment)_
- `function chunk13() => char*` — _(no doc comment)_
- `function chunk14() => char*` — _(no doc comment)_
- `function chunk15() => char*` — _(no doc comment)_
- `function chunk16() => char*` — _(no doc comment)_
- `function chunk17() => char*` — _(no doc comment)_
- `function chunk18() => char*` — _(no doc comment)_
- `function chunk19() => char*` — _(no doc comment)_
- `function chunk20() => char*` — _(no doc comment)_
- `function chunk21() => char*` — _(no doc comment)_
- `function chunk22() => char*` — _(no doc comment)_
- `function chunk23() => char*` — _(no doc comment)_
- `function chunk24() => char*` — _(no doc comment)_
- `function chunk25() => char*` — _(no doc comment)_
- `function chunk26() => char*` — _(no doc comment)_
- `function chunk27() => char*` — _(no doc comment)_
- `function chunk28() => char*` — _(no doc comment)_
- `function chunk29() => char*` — _(no doc comment)_
- `function chunk30() => char*` — _(no doc comment)_
- `function chunk31() => char*` — _(no doc comment)_
- `function chunk32() => char*` — _(no doc comment)_
- `function chunk33() => char*` — _(no doc comment)_
- `function chunk34() => char*` — _(no doc comment)_
- `function chunk35() => char*` — _(no doc comment)_
- `function chunk36() => char*` — _(no doc comment)_
- `function chunk37() => char*` — _(no doc comment)_
- `function chunk38() => char*` — _(no doc comment)_
- `function chunk39() => char*` — _(no doc comment)_
- `function chunk40() => char*` — _(no doc comment)_
- `function chunk41() => char*` — _(no doc comment)_
- `function chunk42() => char*` — _(no doc comment)_
- `function chunk43() => char*` — _(no doc comment)_
- `function chunk44() => char*` — _(no doc comment)_
- `function chunk45() => char*` — _(no doc comment)_
- `function chunk46() => char*` — _(no doc comment)_
- `function chunk47() => char*` — _(no doc comment)_
- `function chunk48() => char*` — _(no doc comment)_
- `function chunk49() => char*` — _(no doc comment)_
- `function chunk50() => char*` — _(no doc comment)_
- `function chunk51() => char*` — _(no doc comment)_
- `function chunk52() => char*` — _(no doc comment)_
- `function chunk53() => char*` — _(no doc comment)_
- `function chunk54() => char*` — _(no doc comment)_
- `function chunk55() => char*` — _(no doc comment)_
- `function chunk56() => char*` — _(no doc comment)_
- `function chunk57() => char*` — _(no doc comment)_
- `function chunk58() => char*` — _(no doc comment)_
- `function chunk59() => char*` — _(no doc comment)_
- `function chunk60() => char*` — _(no doc comment)_
- `function chunk61() => char*` — _(no doc comment)_
- `function chunk62() => char*` — _(no doc comment)_
- `function chunk63() => char*` — _(no doc comment)_
- `function chunk(k: int) => char*` — _(no doc comment)_
- `function nibble(c: char) => int` — _(no doc comment)_
- `function buildAtlas() => u8*` — _(no doc comment)_

## C/L

- `struct ListIter<T>` — _(no doc comment)_
- `ListIter.data: T* = nullptr` — _(no doc comment)_
- `ListIter.len: u64 = 0` — _(no doc comment)_
- `ListIter.pos: u64 = 0` — _(no doc comment)_
- `ListIter.cur: T` — _(no doc comment)_
- `ListIter.advance() => bool` — _(no doc comment)_
- `struct List<T>` — _(no doc comment)_
- `List.data: T* = nullptr` — _(no doc comment)_
- `List.len: u64 = 0` — _(no doc comment)_
- `List.cap: u64 = 0` — _(no doc comment)_
- `List.constructor()` — _(no doc comment)_
- `List.constructor(o: List<T>&)` — _(no doc comment)_
- `List.~destructor()` — _(no doc comment)_
- `List.reserve(n: u64) => bool` — _(no doc comment)_
- `List.free() => void` — _(no doc comment)_
- `List.iter() => ListIter<T>` — _(no doc comment)_
- `List.length() => u64` — _(no doc comment)_
- `List.isEmpty() => bool` — _(no doc comment)_
- `List.clear() => void` — _(no doc comment)_
- `List.push(v: T) => bool` — _(no doc comment)_
- `List.pop(out: T*) => bool` — _(no doc comment)_
- `List.get(i: u64, out: T*) => bool` — _(no doc comment)_
- `List.at(i: u64) => T` — _(no doc comment)_
- `List.set(i: u64, v: T) => bool` — _(no doc comment)_
- `List.ptr(i: u64) => T*` — _(no doc comment)_
- `List.insert(i: u64, v: T) => bool` — _(no doc comment)_
- `List.removeAt(i: u64) => bool` — _(no doc comment)_
- `List.reverse() => void` — _(no doc comment)_
- `List.append(v: T) => bool` — _(no doc comment)_
- `List.prepend(v: T) => bool` — _(no doc comment)_
- `List.remove(v: T) => bool` — _(no doc comment)_
- `List.can += (v: T) => void` — _(no doc comment)_
- `List.can -= (v: T) => void` — _(no doc comment)_
- `List.can + (v: T) => List<T>` — _(no doc comment)_
- `List.can - (v: T) => List<T>` — _(no doc comment)_

## C/L/Core

- `function panic(msg: char*) => void` — _(no doc comment)_
- `function assert(cond: bool, msg: char*) => void` — _(no doc comment)_
- `function unreachable() => void` — _(no doc comment)_
- `function minI64(a: i64, b: i64) => i64` — _(no doc comment)_
- `function maxI64(a: i64, b: i64) => i64` — _(no doc comment)_
- `function clampI64(v: i64, lo: i64, hi: i64) => i64` — _(no doc comment)_
- `function absI64(v: i64) => i64` — _(no doc comment)_
- `function minF64(a: double, b: double) => double` — _(no doc comment)_
- `function maxF64(a: double, b: double) => double` — _(no doc comment)_
- `function clampF64(v: double, lo: double, hi: double) => double` — _(no doc comment)_
- `function swapMem(a: void*, b: void*, n: u64) => void` — _(no doc comment)_

## C/LF

- `struct ListF32` — _(no doc comment)_
- `ListF32.data: float* = nullptr` — _(no doc comment)_
- `ListF32.len: u64 = 0` — _(no doc comment)_
- `ListF32.cap: u64 = 0` — _(no doc comment)_
- `ListF32.reserve(n: u64) => bool` — _(no doc comment)_
- `ListF32.free() => void` — _(no doc comment)_
- `ListF32.length() => u64` — _(no doc comment)_
- `ListF32.isEmpty() => bool` — _(no doc comment)_
- `ListF32.clear() => void` — _(no doc comment)_
- `ListF32.byteSize() => u64` — _(no doc comment)_
- `ListF32.push(v: float) => bool` — _(no doc comment)_
- `ListF32.pushArray(src: float*, n: u64) => bool` — _(no doc comment)_
- `ListF32.pop(out: float*) => bool` — _(no doc comment)_
- `ListF32.get(i: u64, out: float*) => bool` — _(no doc comment)_
- `ListF32.at(i: u64) => float` — _(no doc comment)_
- `ListF32.set(i: u64, v: float) => bool` — _(no doc comment)_
- `ListF32.insert(i: u64, v: float) => bool` — _(no doc comment)_
- `ListF32.removeAt(i: u64) => bool` — _(no doc comment)_
- `ListF32.reverse() => void` — _(no doc comment)_

## C/LU

- `struct ListU32` — _(no doc comment)_
- `ListU32.data: u32* = nullptr` — _(no doc comment)_
- `ListU32.len: u64 = 0` — _(no doc comment)_
- `ListU32.cap: u64 = 0` — _(no doc comment)_
- `ListU32.reserve(n: u64) => bool` — _(no doc comment)_
- `ListU32.free() => void` — _(no doc comment)_
- `ListU32.length() => u64` — _(no doc comment)_
- `ListU32.isEmpty() => bool` — _(no doc comment)_
- `ListU32.clear() => void` — _(no doc comment)_
- `ListU32.byteSize() => u64` — _(no doc comment)_
- `ListU32.push(v: u32) => bool` — _(no doc comment)_
- `ListU32.pushArray(src: u32*, n: u64) => bool` — _(no doc comment)_
- `ListU32.pop(out: u32*) => bool` — _(no doc comment)_
- `ListU32.get(i: u64, out: u32*) => bool` — _(no doc comment)_
- `ListU32.at(i: u64) => u32` — _(no doc comment)_
- `ListU32.set(i: u64, v: u32) => bool` — _(no doc comment)_
- `ListU32.insert(i: u64, v: u32) => bool` — _(no doc comment)_
- `ListU32.removeAt(i: u64) => bool` — _(no doc comment)_
- `ListU32.reverse() => void` — _(no doc comment)_

## C/Math

- `let PI: float = 3.14159265` — _(no doc comment)_
- `function msqrt(x: float) => float` — _(no doc comment)_
- `function mwrap(a: float) => float` — _(no doc comment)_
- `function msin(a: float) => float` — _(no doc comment)_
- `function mcos(a: float) => float` — _(no doc comment)_
- `function mtan(a: float) => float` — _(no doc comment)_
- `function matIdentity(m: float*) => void` — _(no doc comment)_
- `function matMul(out: float*, a: float*, b: float*) => void` — _(no doc comment)_
- `function matTranslate(m: float*, x: float, y: float, z: float) => void` — _(no doc comment)_
- `function matScale(m: float*, x: float, y: float, z: float) => void` — _(no doc comment)_
- `function matRotateY(m: float*, a: float) => void` — _(no doc comment)_
- `function matRotateX(m: float*, a: float) => void` — _(no doc comment)_
- `function matPerspective(m: float*, fovDeg: float, aspect: float, near: float, far: float) => void` — _(no doc comment)_
- `function matLookAt(m: float*, ex: float, ey: float, ez: float, tx: float, ty: float, tz: float) => void` — _(no doc comment)_
- `function chan(c: u32, shift: int) => float` — _(no doc comment)_

## C/OGL

- `let COLOR_BUFFER_BIT: u32 = 0x4000` — _(no doc comment)_
- `let DEPTH_BUFFER_BIT: u32 = 0x100` — _(no doc comment)_
- `let POINTS: u32 = 0` — _(no doc comment)_
- `let LINES: u32 = 1` — _(no doc comment)_
- `let LINE_STRIP: u32 = 3` — _(no doc comment)_
- `let TRIANGLES: u32 = 4` — _(no doc comment)_
- `let TRIANGLE_STRIP: u32 = 5` — _(no doc comment)_
- `let TRIANGLE_FAN: u32 = 6` — _(no doc comment)_
- `let DEPTH_TEST: u32 = 0xB71` — _(no doc comment)_
- `let CULL_FACE: u32 = 0xB44` — _(no doc comment)_
- `let BLEND: u32 = 0xBE2` — _(no doc comment)_
- `let SCISSOR_TEST: u32 = 0xC11` — _(no doc comment)_
- `let SRC_ALPHA: u32 = 0x302` — _(no doc comment)_
- `let ONE_MINUS_SRC_ALPHA: u32 = 0x303` — _(no doc comment)_
- `let LESS: u32 = 0x201` — _(no doc comment)_
- `let LEQUAL: u32 = 0x203` — _(no doc comment)_
- `let BACK: u32 = 0x405` — _(no doc comment)_
- `let CCW: u32 = 0x901` — _(no doc comment)_
- `let TEXTURE_2D: u32 = 0xDE1` — _(no doc comment)_
- `let TEXTURE0: u32 = 0x84C0` — _(no doc comment)_
- `let TEXTURE_MAG_FILTER: u32 = 0x2800` — _(no doc comment)_
- `let TEXTURE_MIN_FILTER: u32 = 0x2801` — _(no doc comment)_
- `let TEXTURE_WRAP_S: u32 = 0x2802` — _(no doc comment)_
- `let TEXTURE_WRAP_T: u32 = 0x2803` — _(no doc comment)_
- `let NEAREST: int = 0x2600` — _(no doc comment)_
- `let LINEAR: int = 0x2601` — _(no doc comment)_
- `let LINEAR_MIPMAP_LINEAR: int = 0x2703` — _(no doc comment)_
- `let REPEAT: int = 0x2901` — _(no doc comment)_
- `let CLAMP_TO_EDGE: int = 0x812F` — _(no doc comment)_
- `let RGBA: u32 = 0x1908` — _(no doc comment)_
- `let RGB: u32 = 0x1907` — _(no doc comment)_
- `let RGBA8: int = 0x8058` — _(no doc comment)_
- `let UNSIGNED_BYTE: u32 = 0x1401` — _(no doc comment)_
- `let UNSIGNED_SHORT: u32 = 0x1403` — _(no doc comment)_
- `let UNSIGNED_INT: u32 = 0x1405` — _(no doc comment)_
- `let FLOAT: u32 = 0x1406` — _(no doc comment)_
- `let ARRAY_BUFFER: u32 = 0x8892` — _(no doc comment)_
- `let ELEMENT_ARRAY_BUFFER: u32 = 0x8893` — _(no doc comment)_
- `let STATIC_DRAW: u32 = 0x88E4` — _(no doc comment)_
- `let DYNAMIC_DRAW: u32 = 0x88E8` — _(no doc comment)_
- `let VERTEX_SHADER: u32 = 0x8B31` — _(no doc comment)_
- `let FRAGMENT_SHADER: u32 = 0x8B30` — _(no doc comment)_
- `let COMPILE_STATUS: u32 = 0x8B81` — _(no doc comment)_
- `let LINK_STATUS: u32 = 0x8B82` — _(no doc comment)_
- `let FRAMEBUFFER: u32 = 0x8D40` — _(no doc comment)_
- `let COLOR_ATTACHMENT0: u32 = 0x8CE0` — _(no doc comment)_
- `let FRAMEBUFFER_COMPLETE: u32 = 0x8CD5` — _(no doc comment)_
- `let VERSION: u32 = 0x1F02` — _(no doc comment)_
- `let RENDERER: u32 = 0x1F01` — _(no doc comment)_
- `let glCreateShader: fn(u32) => u32 = nullptr` — _(no doc comment)_
- `let glShaderSource: fn(u32, int, char**, int*) => void = nullptr` — _(no doc comment)_
- `let glCompileShader: fn(u32) => void = nullptr` — _(no doc comment)_
- `let glGetShaderiv: fn(u32, u32, int*) => void = nullptr` — _(no doc comment)_
- `let glGetShaderInfoLog: fn(u32, int, int*, char*) => void = nullptr` — _(no doc comment)_
- `let glCreateProgram: fn() => u32 = nullptr` — _(no doc comment)_
- `let glAttachShader: fn(u32, u32) => void = nullptr` — _(no doc comment)_
- `let glLinkProgram: fn(u32) => void = nullptr` — _(no doc comment)_
- `let glGetProgramiv: fn(u32, u32, int*) => void = nullptr` — _(no doc comment)_
- `let glGetProgramInfoLog: fn(u32, int, int*, char*) => void = nullptr` — _(no doc comment)_
- `let glUseProgram: fn(u32) => void = nullptr` — _(no doc comment)_
- `let glDeleteShader: fn(u32) => void = nullptr` — _(no doc comment)_
- `let glDeleteProgram: fn(u32) => void = nullptr` — _(no doc comment)_
- `let glGenBuffers: fn(int, u32*) => void = nullptr` — _(no doc comment)_
- `let glDeleteBuffers: fn(int, u32*) => void = nullptr` — _(no doc comment)_
- `let glBindBuffer: fn(u32, u32) => void = nullptr` — _(no doc comment)_
- `let glBufferData: fn(u32, i64, void*, u32) => void = nullptr` — _(no doc comment)_
- `let glBufferSubData: fn(u32, i64, i64, void*) => void = nullptr` — _(no doc comment)_
- `let glGenVertexArrays: fn(int, u32*) => void = nullptr` — _(no doc comment)_
- `let glDeleteVertexArrays: fn(int, u32*) => void = nullptr` — _(no doc comment)_
- `let glBindVertexArray: fn(u32) => void = nullptr` — _(no doc comment)_
- `let glVertexAttribPointer: fn(u32, int, u32, u8, int, void*) => void = nullptr` — _(no doc comment)_
- `let glEnableVertexAttribArray: fn(u32) => void = nullptr` — _(no doc comment)_
- `let glGetUniformLocation: fn(u32, char*) => int = nullptr` — _(no doc comment)_
- `let glUniform1f: fn(int, float) => void = nullptr` — _(no doc comment)_
- `let glUniform2f: fn(int, float, float) => void = nullptr` — _(no doc comment)_
- `let glUniform3f: fn(int, float, float, float) => void = nullptr` — _(no doc comment)_
- `let glUniform4f: fn(int, float, float, float, float) => void = nullptr` — _(no doc comment)_
- `let glUniform1i: fn(int, int) => void = nullptr` — _(no doc comment)_
- `let glUniformMatrix4fv: fn(int, int, u8, float*) => void = nullptr` — _(no doc comment)_
- `let glActiveTexture: fn(u32) => void = nullptr` — _(no doc comment)_
- `let glGenerateMipmap: fn(u32) => void = nullptr` — _(no doc comment)_
- `let glGenFramebuffers: fn(int, u32*) => void = nullptr` — _(no doc comment)_
- `let glDeleteFramebuffers: fn(int, u32*) => void = nullptr` — _(no doc comment)_
- `let glBindFramebuffer: fn(u32, u32) => void = nullptr` — _(no doc comment)_
- `let glFramebufferTexture2D: fn(u32, u32, u32, u32, int) => void = nullptr` — _(no doc comment)_
- `let glCheckFramebufferStatus: fn(u32) => u32 = nullptr` — _(no doc comment)_
- `let lastLog: char* = nullptr` — _(no doc comment)_
- `let loaded: bool = false` — _(no doc comment)_
- `function load() => void` — _(no doc comment)_
- `function isLoaded() => bool` — _(no doc comment)_
- `function lastError() => char*` — _(no doc comment)_
- `function glVersion() => char*` — _(no doc comment)_
- `function clear(r: float, g: float, b: float, a: float) => void` — _(no doc comment)_
- `function viewport(w: int, h: int) => void` — _(no doc comment)_
- `function enableBlend() => void` — _(no doc comment)_
- `function enableDepth() => void` — _(no doc comment)_
- `function enableCull() => void` — _(no doc comment)_
- `let esState: int = 0` — _(no doc comment)_
- `function isES() => bool` — _(no doc comment)_
- `function esSource(src: char*) => char*` — _(no doc comment)_
- `function compile(kind: u32, src: char*) => u32` — _(no doc comment)_
- `function program(vs: char*, fs: char*) => u32` — _(no doc comment)_
- `struct Program` — _(no doc comment)_
- `Program.id: u32 = 0` — _(no doc comment)_
- `Program.build(vs: char*, fs: char*) => bool` — _(no doc comment)_
- `Program.use() => void` — _(no doc comment)_
- `Program.loc(name: char*) => int` — _(no doc comment)_
- `Program.set1f(name: char*, v: float) => void` — _(no doc comment)_
- `Program.set2f(name: char*, a: float, b: float) => void` — _(no doc comment)_
- `Program.set3f(name: char*, a: float, b: float, c: float) => void` — _(no doc comment)_
- `Program.set4f(name: char*, a: float, b: float, c: float, d: float) => void` — _(no doc comment)_
- `Program.set1i(name: char*, v: int) => void` — _(no doc comment)_
- `Program.setMat4(name: char*, m: float*) => void` — _(no doc comment)_
- `Program.free() => void` — _(no doc comment)_
- `struct Mesh` — _(no doc comment)_
- `Mesh.vao: u32 = 0` — _(no doc comment)_
- `Mesh.count: int = 0` — _(no doc comment)_
- `Mesh.indexed: bool = false` — _(no doc comment)_
- `Mesh.indexKind: u32 = 0` — _(no doc comment)_
- `Mesh.uploadLayout(verts: float*, floatCount: int, layout: int*, attrCount: int) => void` — _(no doc comment)_
- `Mesh.upload(verts: float*, floatCount: int, floatsPerVertex: int) => void` — _(no doc comment)_
- `Mesh.setIndices(idx: u32*, indexCount: int) => void` — _(no doc comment)_
- `Mesh.draw() => void` — _(no doc comment)_
- `Mesh.free() => void` — _(no doc comment)_
- `struct Texture` — _(no doc comment)_
- `Texture.id: u32 = 0` — _(no doc comment)_
- `Texture.fromRGBA(px: u8*, w: int, h: int, mipmaps: bool) => void` — _(no doc comment)_
- `Texture.bind(unit: int) => void` — _(no doc comment)_
- `Texture.free() => void` — _(no doc comment)_
- `function textureRGBA(px: u8*, w: int, h: int) => u32` — _(no doc comment)_
- `struct Framebuffer` — _(no doc comment)_
- `Framebuffer.fbo: u32 = 0` — _(no doc comment)_
- `Framebuffer.create(w: int, h: int) => bool` — _(no doc comment)_
- `Framebuffer.bind() => void` — _(no doc comment)_
- `Framebuffer.unbind(winW: int, winH: int) => void` — _(no doc comment)_
- `Framebuffer.free() => void` — _(no doc comment)_

## C/Pen2D

- `struct Pen2D` — _(no doc comment)_
- `Pen2D.h: void* = nullptr` — _(no doc comment)_
- `Pen2D.verts: LF.ListF32` — _(no doc comment)_
- `Pen2D.idx: LU.ListU32` — _(no doc comment)_
- `Pen2D.cmds: L.List<DrawCmd>` — _(no doc comment)_
- `Pen2D.prog: OGL.Program` — _(no doc comment)_
- `Pen2D.vao: u32 = 0` — _(no doc comment)_
- `Pen2D.atlas: u32 = 0` — _(no doc comment)_
- `Pen2D.vcount: u32 = 0` — _(no doc comment)_
- `Pen2D.w: int = 0` — _(no doc comment)_
- `Pen2D.clipStack: int* = nullptr` — _(no doc comment)_
- `Pen2D.clipDepth: int = 0` — _(no doc comment)_
- `Pen2D.clearR: float = 0.1` — _(no doc comment)_
- `Pen2D.ready: bool = false` — _(no doc comment)_
- `Pen2D.backend: int = 0` — _(no doc comment)_
- `Pen2D.imgUsed: u8* = nullptr` — _(no doc comment)_
- `Pen2D.swBuf: u8* = nullptr` — _(no doc comment)_
- `Pen2D.vk: VK.Vulkan* = nullptr` — _(no doc comment)_
- `Pen2D.vkPipe: VK.Pipeline` — _(no doc comment)_
- `Pen2D.vkShaders: VK.Pipeline* = nullptr` — _(no doc comment)_
- `Pen2D.vkTex: VK.Texture* = nullptr` — _(no doc comment)_
- `Pen2D.vkVb: VK.Buffer* = nullptr` — _(no doc comment)_
- `Pen2D.vkPc: float* = nullptr` — _(no doc comment)_
- `Pen2D.shaderDir: char* = nullptr` — _(no doc comment)_
- `Pen2D.inp: PenInput` — _(no doc comment)_
- `Pen2D.widgets: Widget** = nullptr` — _(no doc comment)_
- `Pen2D.wcount: int = 0` — _(no doc comment)_
- `Pen2D.activeW: Widget* = nullptr` — _(no doc comment)_
- `Pen2D.focusW: Widget* = nullptr` — _(no doc comment)_
- `Pen2D.kbFocus: bool = false` — _(no doc comment)_
- `Pen2D.clip: char* = nullptr` — _(no doc comment)_
- `Pen2D.noDrag: bool = false` — _(no doc comment)_
- `Pen2D.wantsMouse: bool = false` — _(no doc comment)_
- `Pen2D.fitBuf: char* = nullptr` — _(no doc comment)_
- `Pen2D.tipW: Widget* = nullptr` — _(no doc comment)_
- `Pen2D.lyX: float = 0.0` — _(no doc comment)_
- `Pen2D.lyCx: float = 0.0` — _(no doc comment)_
- `Pen2D.lyVert: bool = true` — _(no doc comment)_

## C/Pen2D/Batch

- `Pen2D.ensure(tex: u32, prog: u32, rw: float, rh: float) => void` — _(no doc comment)_
- `Pen2D.vert(x: float, y: float, u: float, v: float, c: u32) => void` — _(no doc comment)_
- `Pen2D.tri(a: u32, b: u32, c: u32, base: u32) => void` — _(no doc comment)_
- `Pen2D.grow(k: u32) => void` — _(no doc comment)_
- `Pen2D.quad(x: float, y: float, w: float, hh: float, u0: float, v0: float, u1: float, v1: float, c: u32, tex: u32, prog: u32) => void` — _(no doc comment)_
- `Pen2D.whiteU() => float` — _(no doc comment)_
- `Pen2D.whiteV() => float` — _(no doc comment)_

## C/Pen2D/Clip

- `Pen2D.curClipX() => int` — _(no doc comment)_
- `Pen2D.curClipY() => int` — _(no doc comment)_
- `Pen2D.curClipW() => int` — _(no doc comment)_
- `Pen2D.curClipH() => int` — _(no doc comment)_
- `Pen2D.pushClip(x: int, y: int, cw: int, chh: int) => void` — _(no doc comment)_
- `Pen2D.popClip() => void` — _(no doc comment)_

## C/Pen2D/Frame

- `Pen2D.free() => void` — _(no doc comment)_
- `Pen2D.begin(w: int, hh: int) => void` — _(no doc comment)_
- `Pen2D.width() => int` — _(no doc comment)_
- `Pen2D.height() => int` — _(no doc comment)_
- `Pen2D.clear(r: float, g: float, b: float, a: float) => void` — _(no doc comment)_

## C/Pen2D/GL

- `Pen2D.flushGL() => void` — _(no doc comment)_

## C/Pen2D/Images

- `Pen2D.findSlot() => int` — _(no doc comment)_
- `Pen2D.createImageSvg(data: u8*, len: int, scale: float, rgb: u32, outW: float*, outH: float*) => u32` — _(no doc comment)_
- `Pen2D.createImageSvgFx(data: u8*, len: int, scale: float, rgb: u32, outW: float*, outH: float*, invert: bool) => u32` — _(no doc comment)_
- `Pen2D.createImage(px: u8*, w: int, hh: int) => u32` — _(no doc comment)_
- `Pen2D.freeImage(id: u32) => void` — _(no doc comment)_

## C/Pen2D/Init

- `Pen2D.init(handle: void*) => bool` — _(no doc comment)_
- `Pen2D.initTables() => void` — _(no doc comment)_
- `Pen2D.initSoftware(w: int, hh: int) => bool` — _(no doc comment)_
- `Pen2D.swResize(w: int, hh: int) => void` — _(no doc comment)_
- `Pen2D.pixels() => u8*` — _(no doc comment)_
- `Pen2D.pixelWidth() => int` — _(no doc comment)_
- `Pen2D.pixelHeight() => int` — _(no doc comment)_
- `Pen2D.canvasModule(target: VK.Vulkan*, vertex: bool) => u64` — _(no doc comment)_
- `Pen2D.initVulkan(target: VK.Vulkan*, dir: char*) => bool` — _(no doc comment)_

## C/Pen2D/Layout

- `Pen2D.layoutBegin(x: float, y: float, w: float, gap: float, vertical: bool) => void` — _(no doc comment)_
- `Pen2D.layoutFill(on: bool) => void` — _(no doc comment)_
- `Pen2D.layoutRowHeight(h: float) => void` — _(no doc comment)_
- `Pen2D.layoutNextRow() => void` — _(no doc comment)_
- `Pen2D.layoutSpace(px: float) => void` — _(no doc comment)_
- `Pen2D.layoutAdd(wd: Widget*) => void` — _(no doc comment)_
- `Pen2D.layoutEnd() => float` — _(no doc comment)_
- `Pen2D.anchor(wd: Widget*, ax: int, ay: int, mx: float, my: float) => void` — _(no doc comment)_
- `Pen2D.stretch(wd: Widget*, left: float, top: float, right: float, bottom: float) => void` — _(no doc comment)_

## C/Pen2D/Shaders

- `Pen2D.createShader(fragBody: char*) => u32` — _(no doc comment)_
- `Pen2D.freeShader(p: u32) => void` — _(no doc comment)_
- `Pen2D.createShaderSpv(fragSpvPath: char*) => u32` — _(no doc comment)_
- `Pen2D.createShaderBoth(glFragBody: char*, vkFragSpvPath: char*) => u32` — _(no doc comment)_

## C/Pen2D/Shapes

- `Pen2D.fillRect(x: float, y: float, w: float, hh: float, c: u32) => void` — _(no doc comment)_
- `Pen2D.fillGradient(x: float, y: float, w: float, hh: float, c0: u32, c1: u32, vertical: bool) => void` — _(no doc comment)_
- `Pen2D.rect(x: float, y: float, w: float, hh: float, t: float, c: u32) => void` — _(no doc comment)_
- `Pen2D.fillTriangle(x1: float, y1: float, x2: float, y2: float, x3: float, y3: float, c: u32) => void` — _(no doc comment)_
- `Pen2D.line(x1: float, y1: float, x2: float, y2: float, t: float, c: u32) => void` — _(no doc comment)_
- `Pen2D.circle(cx: float, cy: float, r: float, c: u32) => void` — _(no doc comment)_
- `Pen2D.image(tex: u32, x: float, y: float, w: float, hh: float) => void` — _(no doc comment)_
- `Pen2D.imageTinted(tex: u32, x: float, y: float, w: float, hh: float, c: u32) => void` — _(no doc comment)_
- `Pen2D.imageFlipped(tex: u32, x: float, y: float, w: float, hh: float) => void` — _(no doc comment)_
- `Pen2D.shaderRect(p: u32, x: float, y: float, w: float, hh: float) => void` — _(no doc comment)_
- `Pen2D.roundSegs(r: float) => int` — _(no doc comment)_
- `Pen2D.cornerFan(cx: float, cy: float, r: float, a0: float, c: u32) => void` — _(no doc comment)_
- `Pen2D.cornerRing(cx: float, cy: float, ro: float, ri: float, a0: float, c: u32) => void` — _(no doc comment)_
- `Pen2D.fillRoundRect(x: float, y: float, w: float, hh: float, r0: float, c: u32) => void` — _(no doc comment)_
- `Pen2D.fillRoundRect4(x: float, y: float, w: float, hh: float, tl0: float, tr0: float, br0: float, bl0: float, c: u32) => void` — _(no doc comment)_
- `Pen2D.strokeRoundRect(x: float, y: float, w: float, hh: float, r0: float, t: float, c: u32) => void` — _(no doc comment)_

## C/Pen2D/Software

- `Pen2D.flushSoftware() => void` — _(no doc comment)_
- `Pen2D.swTri(tex: u32, i0: u32, i1: u32, i2: u32, cx0: int, cy0: int, cx1: int, cy1: int) => void` — _(no doc comment)_

## C/Pen2D/Text

- `Pen2D.text(x: float, y: float, s: char*, c: u32) => void` — _(no doc comment)_
- `Pen2D.u8at(s: char*, i: int) => int` — _(no doc comment)_
- `Pen2D.cpAt(s: char*, i: int, len: int*) => int` — _(no doc comment)_
- `Pen2D.foldText(cp: int) => char*` — _(no doc comment)_
- `Pen2D.foldLen(rep: char*) => int` — _(no doc comment)_
- `Pen2D.textScaled(x: float, y: float, s: char*, c: u32, scale: float) => void` — _(no doc comment)_
- `Pen2D.textWidth(s: char*, scale: float) => float` — _(no doc comment)_
- `Pen2D.textHeight(scale: float) => float` — _(no doc comment)_

## C/Pen2D/TextBox

- `Pen2D.tbRemove(wd: Widget*, a: int, b: int) => void` — _(no doc comment)_
- `Pen2D.tbDeleteSel(wd: Widget*) => bool` — _(no doc comment)_
- `Pen2D.tbInsertChar(wd: Widget*, c: char) => void` — _(no doc comment)_
- `Pen2D.tbWordL(wd: Widget*, from: int) => int` — _(no doc comment)_
- `Pen2D.tbWordR(wd: Widget*, from: int) => int` — _(no doc comment)_
- `Pen2D.tbSelectWordAt(wd: Widget*, idx: int) => void` — _(no doc comment)_
- `Pen2D.tbIndexAt(wd: Widget*) => int` — _(no doc comment)_
- `Pen2D.tbScroll(wd: Widget*) => void` — _(no doc comment)_
- `Pen2D.clipAssign(src: char*, n: int) => void` — _(no doc comment)_
- `Pen2D.clipSet(wd: Widget*) => void` — _(no doc comment)_
- `Pen2D.clipPull() => void` — _(no doc comment)_
- `Pen2D.tbPress(wd: Widget*) => void` — _(no doc comment)_
- `Pen2D.tbUpdate(wd: Widget*, stillDown: bool) => void` — _(no doc comment)_

## C/Pen2D/TextFit

- `Pen2D.cpAdvance(cp: int, scale: float) => float` — _(no doc comment)_
- `Pen2D.spanWidth(s: char*, a: int, b: int, scale: float) => float` — _(no doc comment)_
- `Pen2D.fitReserve(n: int) => char*` — _(no doc comment)_
- `Pen2D.ellipsize(s: char*, maxW: float, scale: float) => char*` — _(no doc comment)_
- `Pen2D.textFit(x: float, y: float, maxW: float, s: char*, c: u32, scale: float) => void` — _(no doc comment)_
- `Pen2D.wrapLine(x: float, y: float, s: char*, a: int, b: int, c: u32, scale: float, draw: bool) => void` — _(no doc comment)_
- `Pen2D.wrapCore(x: float, y: float, maxW: float, s: char*, c: u32, scale: float, draw: bool) => float` — _(no doc comment)_
- `Pen2D.textWrapped(x: float, y: float, maxW: float, s: char*, c: u32, scale: float) => float` — _(no doc comment)_
- `Pen2D.wrapHeight(maxW: float, s: char*, scale: float) => float` — _(no doc comment)_

## C/Pen2D/Vulkan

- `Pen2D.flush() => void` — _(no doc comment)_
- `Pen2D.reset() => void` — _(no doc comment)_
- `Pen2D.freeVulkan() => void` — _(no doc comment)_
- `Pen2D.vkEnsure(slot: u32, vbytes: u64, ibytes: u64) => bool` — _(no doc comment)_
- `Pen2D.flushVulkan() => void` — _(no doc comment)_

## C/Pen2D/Widgets

- `Pen2D.addWidget(kind: int, x: float, y: float, w: float, hh: float) => Widget*` — _(no doc comment)_
- `Pen2D.createButton(text: char*, x: float, y: float, w: float, hh: float) => Widget*` — _(no doc comment)_
- `Pen2D.autoWidth(text: char*) => float` — _(no doc comment)_
- `Pen2D.createButtonAuto(text: char*, x: float, y: float) => Widget*` — _(no doc comment)_
- `Pen2D.fitWidget(wd: Widget*) => void` — _(no doc comment)_
- `Pen2D.setWidgetText(wd: Widget*, s: char*) => void` — _(no doc comment)_
- `Pen2D.createCheckbox(text: char*, x: float, y: float) => Widget*` — _(no doc comment)_
- `Pen2D.createSlider(x: float, y: float, w: float, lo: float, hi: float) => Widget*` — _(no doc comment)_
- `Pen2D.createLabel(text: char*, x: float, y: float) => Widget*` — _(no doc comment)_
- `Pen2D.createTextBox(x: float, y: float, w: float) => Widget*` — _(no doc comment)_
- `Pen2D.destroyWidget(wd: Widget*) => void` — _(no doc comment)_
- `Pen2D.freeWidgets() => void` — _(no doc comment)_
- `Pen2D.widgetHit(wd: Widget*) => bool` — _(no doc comment)_
- `Pen2D.focusable(wd: Widget*) => bool` — _(no doc comment)_
- `Pen2D.setFocus(wd: Widget*) => void` — _(no doc comment)_
- `Pen2D.focusNext(dir: int) => void` — _(no doc comment)_

## C/Pen2D/WidgetUpdate

- `Pen2D.updateWidgets() => void` — _(no doc comment)_
- `Pen2D.drawWidgets() => void` — _(no doc comment)_
- `Pen2D.drawTip(s: char*) => void` — _(no doc comment)_

## C/Pen3D

- `struct Pen3D` — _(no doc comment)_
- `Pen3D.h: void* = nullptr` — _(no doc comment)_
- `Pen3D.prog: OGL.Program` — _(no doc comment)_
- `Pen3D.view: float* = nullptr` — _(no doc comment)_
- `Pen3D.lightX: float = 0.4` — _(no doc comment)_
- `Pen3D.w: int = 0` — _(no doc comment)_
- `Pen3D.ready: bool = false` — _(no doc comment)_
- `Pen3D.init(handle: void*) => bool` — _(no doc comment)_
- `Pen3D.free() => void` — _(no doc comment)_
- `Pen3D.size(w: int, hh: int) => void` — _(no doc comment)_
- `Pen3D.clear(r: float, g: float, b: float, a: float) => void` — _(no doc comment)_
- `Pen3D.camera(ex: float, ey: float, ez: float, tx: float, ty: float, tz: float, fovDeg: float) => void` — _(no doc comment)_
- `Pen3D.light(x: float, y: float, z: float) => void` — _(no doc comment)_
- `Pen3D.createMesh(out: OGL.Mesh*, verts: float*, floatCount: int, idx: u32*, idxCount: int) => void` — _(no doc comment)_
- `Pen3D.createCube(out: OGL.Mesh*) => void` — _(no doc comment)_
- `Pen3D.face(v: float*, f: int, nx: float, ny: float, nz: float, ux: float, uy: float, uz: float, vx: float, vy: float, vz: float) => void` — _(no doc comment)_
- `Pen3D.draw(m: OGL.Mesh*, model: float*, c: u32) => void` — _(no doc comment)_
- `Pen3D.drawTextured(m: OGL.Mesh*, model: float*, c: u32, tex: u32) => void` — _(no doc comment)_

## C/Root

- `struct Canvas` — _(no doc comment)_
- `Canvas.wins: Win** = nullptr` — _(no doc comment)_
- `Canvas.count: int = 0` — _(no doc comment)_
- `Canvas.started: bool = false` — _(no doc comment)_
- `Canvas.vkCore: VK.Vulkan* = nullptr` — _(no doc comment)_
- `Canvas.firstGL: Win* = nullptr` — _(no doc comment)_
- `Canvas.shaderDir: char* = "shaders/"` — _(no doc comment)_
- `Canvas.validation: bool = false` — _(no doc comment)_
- `Canvas.iconPath: char* = nullptr` — _(no doc comment)_
- `Canvas.init() => bool` — _(no doc comment)_
- `Canvas.createWindow(title: char*, w: int, hh: int) => Win*` — _(no doc comment)_
- `Canvas.createWindowEx(title: char*, w: int, hh: int, api: int) => Win*` — _(no doc comment)_
- `Canvas.makeWin(title: char*, w: int, hh: int, api: int) => Win*` — _(no doc comment)_
- `Canvas.frame() => bool` — _(no doc comment)_
- `Canvas.present() => void` — _(no doc comment)_
- `Canvas.time() => double` — _(no doc comment)_
- `Canvas.quit() => void` — _(no doc comment)_

## C/Shaders

- `function vs2d() => char*` — _(no doc comment)_
- `function fs2d() => char*` — _(no doc comment)_
- `function fs2dPrefix() => char*` — _(no doc comment)_
- `function vs3d() => char*` — _(no doc comment)_
- `function fs3d() => char*` — _(no doc comment)_

## C/SoftKb

- `function show() => void` — _(no doc comment)_
- `function hide() => void` — _(no doc comment)_

## C/SPV

- `function vertWords(outBytes: u64*) => u32*` — _(no doc comment)_
- `function fragWords(outBytes: u64*) => u32*` — _(no doc comment)_

## C/Types

- `struct DrawCmd` — _(no doc comment)_
- `DrawCmd.tex: u32` — _(no doc comment)_
- `DrawCmd.clipOn: int` — _(no doc comment)_
- `DrawCmd.first: u32` — _(no doc comment)_
- `DrawCmd.rw: float` — _(no doc comment)_
- `struct PenInput` — _(no doc comment)_
- `PenInput.mx: float = 0.0` — _(no doc comment)_
- `PenInput.down: bool = false` — _(no doc comment)_
- `PenInput.typed: char* = nullptr` — _(no doc comment)_
- `PenInput.backspace: bool = false` — _(no doc comment)_
- `PenInput.enter: bool = false` — _(no doc comment)_
- `PenInput.kDel: bool = false` — _(no doc comment)_
- `PenInput.left: bool = false` — _(no doc comment)_
- `PenInput.kHome: bool = false` — _(no doc comment)_
- `PenInput.tab: bool = false` — _(no doc comment)_
- `PenInput.shift: bool = false` — _(no doc comment)_
- `PenInput.selAll: bool = false` — _(no doc comment)_
- `PenInput.dbl: bool = false` — _(no doc comment)_
- `PenInput.time: double = 0.0` — _(no doc comment)_
- `struct Widget` — _(no doc comment)_
- `Widget.kind: int = 0` — _(no doc comment)_
- `Widget.x: float = 0.0` — _(no doc comment)_
- `Widget.text: char* = nullptr` — _(no doc comment)_
- `Widget.visible: bool = true` — _(no doc comment)_
- `Widget.enabled: bool = true` — _(no doc comment)_
- `Widget.hovered: bool = false` — _(no doc comment)_
- `Widget.down: bool = false` — _(no doc comment)_
- `Widget.pressed: bool = false` — _(no doc comment)_
- `Widget.released: bool = false` — _(no doc comment)_
- `Widget.changed: bool = false` — _(no doc comment)_
- `Widget.submitted: bool = false` — _(no doc comment)_
- `Widget.focused: bool = false` — _(no doc comment)_
- `Widget.checked: bool = false` — _(no doc comment)_
- `Widget.value: float = 0.0` — _(no doc comment)_
- `Widget.len: int = 0` — _(no doc comment)_
- `Widget.owned: bool = false` — _(no doc comment)_
- `Widget.cur: int = 0` — _(no doc comment)_
- `Widget.scrollX: float = 0.0` — _(no doc comment)_
- `Widget.blinkT: double = 0.0` — _(no doc comment)_
- `Widget.hint: char* = nullptr` — _(no doc comment)_
- `Widget.autoW: bool = false` — _(no doc comment)_
- `Widget.tip: char* = nullptr` — _(no doc comment)_
- `Widget.setText(s: char*) => void` — _(no doc comment)_
- `Widget.getText() => char*` — _(no doc comment)_
- `Widget.setTip(s: char*) => void` — _(no doc comment)_
- `Widget.selectAll() => void` — _(no doc comment)_
- `Widget.show() => void` — _(no doc comment)_
- `Widget.hide() => void` — _(no doc comment)_

## C/Util

- `function copyBytes(dst: u8*, src: u8*, n: u64) => void` — _(no doc comment)_
- `function clampi(v: int, lo: int, hi: int) => int` — _(no doc comment)_
- `function imin(a: int, b: int) => int` — _(no doc comment)_
- `function imax(a: int, b: int) => int` — _(no doc comment)_
- `function snap(v: float) => float` — _(no doc comment)_
- `function isWordCh(c: int) => bool` — _(no doc comment)_
- `function catStr(a: char*, b: char*) => char*` — _(no doc comment)_
- `function slen(s: char*) => int` — _(no doc comment)_

## C/VK

- `let VK_SUCCESS: int = 0` — _(no doc comment)_
- `let VK_SUBOPTIMAL_KHR: int = 1000001003` — _(no doc comment)_
- `let VK_ERROR_OUT_OF_DATE_KHR: int = -1000001004` — _(no doc comment)_
- `let MAX_FRAMES: u32 = 2` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_APPLICATION_INFO: u32 = 0` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO: u32 = 1` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO: u32 = 2` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO: u32 = 3` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_SUBMIT_INFO: u32 = 4` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO: u32 = 5` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_FENCE_CREATE_INFO: u32 = 8` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO: u32 = 9` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO: u32 = 12` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO: u32 = 14` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO: u32 = 15` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO: u32 = 16` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO: u32 = 18` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO: u32 = 19` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO: u32 = 20` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO: u32 = 22` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO: u32 = 23` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO: u32 = 24` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO: u32 = 26` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO: u32 = 27` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO: u32 = 28` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO: u32 = 30` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO: u32 = 31` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO: u32 = 32` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO: u32 = 33` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO: u32 = 34` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET: u32 = 35` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO: u32 = 37` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO: u32 = 38` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO: u32 = 39` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO: u32 = 40` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO: u32 = 42` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO: u32 = 43` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER: u32 = 45` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR: u32 = 1000001000` — _(no doc comment)_
- `let VK_STRUCTURE_TYPE_PRESENT_INFO_KHR: u32 = 1000001001` — _(no doc comment)_
- `let VK_FORMAT_R32_SFLOAT: u32 = 100` — _(no doc comment)_
- `let VK_FORMAT_R32G32_SFLOAT: u32 = 103` — _(no doc comment)_
- `let VK_FORMAT_R32G32B32_SFLOAT: u32 = 106` — _(no doc comment)_
- `let VK_FORMAT_R32G32B32A32_SFLOAT: u32 = 109` — _(no doc comment)_
- `let VK_FORMAT_R8G8B8A8_SRGB: u32 = 43` — _(no doc comment)_
- `let VK_FORMAT_B8G8R8A8_SRGB: u32 = 50` — _(no doc comment)_
- `let VK_COLOR_SPACE_SRGB_NONLINEAR_KHR: u32 = 0` — _(no doc comment)_
- `let VK_PRESENT_MODE_MAILBOX_KHR: u32 = 1` — _(no doc comment)_
- `let VK_PRESENT_MODE_FIFO_KHR: u32 = 2` — _(no doc comment)_
- `let VK_QUEUE_GRAPHICS_BIT: u32 = 1` — _(no doc comment)_
- `let VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT: u32 = 16` — _(no doc comment)_
- `let VK_FENCE_CREATE_SIGNALED_BIT: u32 = 1` — _(no doc comment)_
- `let VK_API_VERSION_1_1: u32 = 4198400` — _(no doc comment)_
- `let VK_BUFFER_USAGE_TRANSFER_SRC_BIT: u32 = 1` — _(no doc comment)_
- `let VK_BUFFER_USAGE_TRANSFER_DST_BIT: u32 = 2` — _(no doc comment)_
- `let VK_BUFFER_USAGE_INDEX_BUFFER_BIT: u32 = 64` — _(no doc comment)_
- `let VK_BUFFER_USAGE_VERTEX_BUFFER_BIT: u32 = 128` — _(no doc comment)_
- `let VK_MEMORY_DEVICE_LOCAL: u32 = 1` — _(no doc comment)_
- `let VK_MEMORY_HOST_VISIBLE_COHERENT: u32 = 6` — _(no doc comment)_
- `let VK_STAGE_VERTEX: u32 = 1` — _(no doc comment)_
- `let VK_STAGE_FRAGMENT: u32 = 16` — _(no doc comment)_
- `let VK_INDEX_U16: u32 = 0` — _(no doc comment)_
- `let VK_INDEX_U32: u32 = 1` — _(no doc comment)_
- `let LAYER_VALIDATION: char* = "VK_LAYER_KHRONOS_validation"` — _(no doc comment)_
- `struct VkApplicationInfo` — _(no doc comment)_
- `VkApplicationInfo.sType: u32` — _(no doc comment)_
- `VkApplicationInfo.pEngineName: char*` — _(no doc comment)_
- `struct VkInstanceCreateInfo` — _(no doc comment)_
- `VkInstanceCreateInfo.sType: u32` — _(no doc comment)_
- `VkInstanceCreateInfo.enabledLayerCount: u32` — _(no doc comment)_
- `VkInstanceCreateInfo.enabledExtensionCount: u32` — _(no doc comment)_
- `struct VkDeviceQueueCreateInfo` — _(no doc comment)_
- `VkDeviceQueueCreateInfo.sType: u32` — _(no doc comment)_
- `struct VkDeviceCreateInfo` — _(no doc comment)_
- `VkDeviceCreateInfo.sType: u32` — _(no doc comment)_
- `VkDeviceCreateInfo.enabledLayerCount: u32` — _(no doc comment)_
- `VkDeviceCreateInfo.enabledExtensionCount: u32` — _(no doc comment)_
- `struct VkQueueFamilyProperties` — _(no doc comment)_
- `struct VkExtent2D` — _(no doc comment)_
- `struct VkExtent3D` — _(no doc comment)_
- `struct VkOffset2D` — _(no doc comment)_
- `struct VkOffset3D` — _(no doc comment)_
- `struct VkRect2D` — _(no doc comment)_
- `struct VkViewport` — _(no doc comment)_
- `struct VkClearColor` — _(no doc comment)_
- `struct VkSurfaceCapabilitiesKHR` — _(no doc comment)_
- `VkSurfaceCapabilitiesKHR.minImageCount: u32` — _(no doc comment)_
- `VkSurfaceCapabilitiesKHR.maxImageArrayLayers: u32` — _(no doc comment)_
- `struct VkSurfaceFormatKHR` — _(no doc comment)_
- `struct VkSwapchainCreateInfoKHR` — _(no doc comment)_
- `VkSwapchainCreateInfoKHR.sType: u32` — _(no doc comment)_
- `VkSwapchainCreateInfoKHR.imageExtent: VkExtent2D` — _(no doc comment)_
- `VkSwapchainCreateInfoKHR.queueFamilyIndexCount: u32` — _(no doc comment)_
- `VkSwapchainCreateInfoKHR.presentMode: u32` — _(no doc comment)_
- `struct VkComponentMapping` — _(no doc comment)_
- `struct VkImageSubresourceRange` — _(no doc comment)_
- `struct VkImageSubresourceLayers` — _(no doc comment)_
- `struct VkImageViewCreateInfo` — _(no doc comment)_
- `VkImageViewCreateInfo.sType: u32` — _(no doc comment)_
- `VkImageViewCreateInfo.components: VkComponentMapping` — _(no doc comment)_
- `struct VkSemaphoreCreateInfo` — _(no doc comment)_
- `struct VkFenceCreateInfo` — _(no doc comment)_
- `struct VkCommandPoolCreateInfo` — _(no doc comment)_
- `struct VkCommandBufferAllocateInfo` — _(no doc comment)_
- `struct VkCommandBufferBeginInfo` — _(no doc comment)_
- `struct VkAttachmentDescription` — _(no doc comment)_
- `VkAttachmentDescription.flags: u32` — _(no doc comment)_
- `VkAttachmentDescription.stencilLoadOp: u32` — _(no doc comment)_
- `struct VkAttachmentReference` — _(no doc comment)_
- `struct VkSubpassDescription` — _(no doc comment)_
- `VkSubpassDescription.flags: u32` — _(no doc comment)_
- `VkSubpassDescription.colorAttachmentCount: u32` — _(no doc comment)_
- `VkSubpassDescription.pDepthStencilAttachment: void*` — _(no doc comment)_
- `struct VkSubpassDependency` — _(no doc comment)_
- `VkSubpassDependency.srcSubpass: u32` — _(no doc comment)_
- `VkSubpassDependency.srcAccessMask: u32` — _(no doc comment)_
- `struct VkRenderPassCreateInfo` — _(no doc comment)_
- `VkRenderPassCreateInfo.sType: u32` — _(no doc comment)_
- `VkRenderPassCreateInfo.subpassCount: u32` — _(no doc comment)_
- `struct VkFramebufferCreateInfo` — _(no doc comment)_
- `VkFramebufferCreateInfo.sType: u32` — _(no doc comment)_
- `VkFramebufferCreateInfo.width: u32` — _(no doc comment)_
- `struct VkRenderPassBeginInfo` — _(no doc comment)_
- `VkRenderPassBeginInfo.sType: u32` — _(no doc comment)_
- `VkRenderPassBeginInfo.clearValueCount: u32` — _(no doc comment)_
- `struct VkShaderModuleCreateInfo` — _(no doc comment)_
- `struct VkPipelineShaderStageCreateInfo` — _(no doc comment)_
- `VkPipelineShaderStageCreateInfo.sType: u32` — _(no doc comment)_
- `struct VkVertexInputBindingDescription` — _(no doc comment)_
- `struct VkVertexInputAttributeDescription` — _(no doc comment)_
- `struct VkPipelineVertexInputStateCreateInfo` — _(no doc comment)_
- `VkPipelineVertexInputStateCreateInfo.sType: u32` — _(no doc comment)_
- `VkPipelineVertexInputStateCreateInfo.vertexBindingDescriptionCount: u32` — _(no doc comment)_
- `VkPipelineVertexInputStateCreateInfo.vertexAttributeDescriptionCount: u32` — _(no doc comment)_
- `struct VkPipelineInputAssemblyStateCreateInfo` — _(no doc comment)_
- `struct VkPipelineViewportStateCreateInfo` — _(no doc comment)_
- `VkPipelineViewportStateCreateInfo.sType: u32` — _(no doc comment)_
- `struct VkPipelineRasterizationStateCreateInfo` — _(no doc comment)_
- `VkPipelineRasterizationStateCreateInfo.sType: u32` — _(no doc comment)_
- `VkPipelineRasterizationStateCreateInfo.cullMode: u32` — _(no doc comment)_
- `VkPipelineRasterizationStateCreateInfo.depthBiasSlopeFactor: float` — _(no doc comment)_
- `struct VkPipelineMultisampleStateCreateInfo` — _(no doc comment)_
- `VkPipelineMultisampleStateCreateInfo.sType: u32` — _(no doc comment)_
- `VkPipelineMultisampleStateCreateInfo.pSampleMask: u32*` — _(no doc comment)_
- `struct VkPipelineColorBlendAttachmentState` — _(no doc comment)_
- `VkPipelineColorBlendAttachmentState.blendEnable: u32` — _(no doc comment)_
- `VkPipelineColorBlendAttachmentState.srcAlphaBlendFactor: u32` — _(no doc comment)_
- `struct VkPipelineColorBlendStateCreateInfo` — _(no doc comment)_
- `VkPipelineColorBlendStateCreateInfo.sType: u32` — _(no doc comment)_
- `VkPipelineColorBlendStateCreateInfo.pAttachments: VkPipelineColorBlendAttachmentState*` — _(no doc comment)_
- `struct VkPipelineDynamicStateCreateInfo` — _(no doc comment)_
- `struct VkPushConstantRange` — _(no doc comment)_
- `struct VkPipelineLayoutCreateInfo` — _(no doc comment)_
- `VkPipelineLayoutCreateInfo.sType: u32` — _(no doc comment)_
- `VkPipelineLayoutCreateInfo.pushConstantRangeCount: u32` — _(no doc comment)_
- `struct VkGraphicsPipelineCreateInfo` — _(no doc comment)_
- `VkGraphicsPipelineCreateInfo.sType: u32` — _(no doc comment)_
- `VkGraphicsPipelineCreateInfo.pVertexInputState: void*` — _(no doc comment)_
- `VkGraphicsPipelineCreateInfo.pRasterizationState: void*` — _(no doc comment)_
- `VkGraphicsPipelineCreateInfo.pDynamicState: void*` — _(no doc comment)_
- `struct VkBufferCreateInfo` — _(no doc comment)_
- `VkBufferCreateInfo.sType: u32` — _(no doc comment)_
- `VkBufferCreateInfo.queueFamilyIndexCount: u32` — _(no doc comment)_
- `struct VkMemoryRequirements` — _(no doc comment)_
- `struct VkMemoryAllocateInfo` — _(no doc comment)_
- `struct VkBufferCopy` — _(no doc comment)_
- `struct VkImageCreateInfo` — _(no doc comment)_
- `VkImageCreateInfo.sType: u32` — _(no doc comment)_
- `VkImageCreateInfo.arrayLayers: u32` — _(no doc comment)_
- `VkImageCreateInfo.pQueueFamilyIndices: u32*` — _(no doc comment)_
- `struct VkImageMemoryBarrier` — _(no doc comment)_
- `VkImageMemoryBarrier.sType: u32` — _(no doc comment)_
- `VkImageMemoryBarrier.srcQueueFamilyIndex: u32` — _(no doc comment)_
- `struct VkBufferImageCopy` — _(no doc comment)_
- `VkBufferImageCopy.bufferOffset: u64` — _(no doc comment)_
- `VkBufferImageCopy.imageOffset: VkOffset3D` — _(no doc comment)_
- `struct VkSamplerCreateInfo` — _(no doc comment)_
- `VkSamplerCreateInfo.sType: u32` — _(no doc comment)_
- `VkSamplerCreateInfo.addressModeU: u32` — _(no doc comment)_
- `VkSamplerCreateInfo.maxAnisotropy: float` — _(no doc comment)_
- `VkSamplerCreateInfo.borderColor: u32` — _(no doc comment)_
- `struct VkDescriptorSetLayoutBinding` — _(no doc comment)_
- `VkDescriptorSetLayoutBinding.binding: u32` — _(no doc comment)_
- `struct VkDescriptorSetLayoutCreateInfo` — _(no doc comment)_
- `struct VkDescriptorPoolSize` — _(no doc comment)_
- `struct VkDescriptorPoolCreateInfo` — _(no doc comment)_
- `VkDescriptorPoolCreateInfo.sType: u32` — _(no doc comment)_
- `struct VkDescriptorSetAllocateInfo` — _(no doc comment)_
- `struct VkDescriptorImageInfo` — _(no doc comment)_
- `struct VkWriteDescriptorSet` — _(no doc comment)_
- `VkWriteDescriptorSet.sType: u32` — _(no doc comment)_
- `VkWriteDescriptorSet.descriptorType: u32` — _(no doc comment)_
- `struct VkSubmitInfo` — _(no doc comment)_
- `VkSubmitInfo.sType: u32` — _(no doc comment)_
- `VkSubmitInfo.commandBufferCount: u32` — _(no doc comment)_
- `struct VkPresentInfoKHR` — _(no doc comment)_
- `VkPresentInfoKHR.sType: u32` — _(no doc comment)_
- `VkPresentInfoKHR.pSwapchains: u64*` — _(no doc comment)_
- `function zero(p: void*, n: u64) => void` — _(no doc comment)_
- `function forever() => u64` — _(no doc comment)_
- `function copyBytes(dst: u8*, src: u8*, n: u64) => void` — _(no doc comment)_
- `function readFile(path: char*, outSize: u64*) => u8*` — _(no doc comment)_
- `function layerPresent(name: char*) => bool` — _(no doc comment)_
- `struct Buffer` — _(no doc comment)_
- `struct Texture` — _(no doc comment)_
- `struct Pipeline` — _(no doc comment)_
- `struct Vulkan` — _(no doc comment)_
- `Vulkan.winHandle: void* = nullptr` — _(no doc comment)_
- `Vulkan.instance: void* = nullptr` — _(no doc comment)_
- `Vulkan.surface: u64 = 0` — _(no doc comment)_
- `Vulkan.surfGen: int = 0` — _(no doc comment)_
- `Vulkan.phys: void* = nullptr` — _(no doc comment)_
- `Vulkan.device: void* = nullptr` — _(no doc comment)_
- `Vulkan.queue: void* = nullptr` — _(no doc comment)_
- `Vulkan.queueFamily: u32 = 0` — _(no doc comment)_
- `Vulkan.swapchain: u64 = 0` — _(no doc comment)_
- `Vulkan.format: u32 = 0` — _(no doc comment)_
- `Vulkan.extent: VkExtent2D` — _(no doc comment)_
- `Vulkan.images: L.List<u64>` — _(no doc comment)_
- `Vulkan.views: L.List<u64>` — _(no doc comment)_
- `Vulkan.fbs: L.List<u64>` — _(no doc comment)_
- `Vulkan.renderPass: u64 = 0` — _(no doc comment)_
- `Vulkan.pool: u64 = 0` — _(no doc comment)_
- `Vulkan.cmds: void** = nullptr` — _(no doc comment)_
- `Vulkan.imageAvailable: u64* = nullptr` — _(no doc comment)_
- `Vulkan.inFlight: u64* = nullptr` — _(no doc comment)_
- `Vulkan.renderFinished: u64* = nullptr` — _(no doc comment)_
- `Vulkan.rfCount: u32 = 0` — _(no doc comment)_
- `Vulkan.frame: u32 = 0` — _(no doc comment)_
- `Vulkan.curImage: u32 = 0` — _(no doc comment)_
- `Vulkan.curCmd: void* = nullptr` — _(no doc comment)_
- `Vulkan.inFrame: bool = false` — _(no doc comment)_
- `Vulkan.vsync: bool = true` — _(no doc comment)_
- `Vulkan.validation: bool = false` — _(no doc comment)_
- `Vulkan.clearR: float = 0.05` — _(no doc comment)_
- `Vulkan.memProps: u32* = nullptr` — _(no doc comment)_
- `Vulkan.descPool: u64 = 0` — _(no doc comment)_
- `Vulkan.texLayout: u64 = 0` — _(no doc comment)_
- `Vulkan.sampler: u64 = 0` — _(no doc comment)_
- `Vulkan.owner: bool = true` — _(no doc comment)_
- `Vulkan.initCore(probe: void*, appName: char*, validate: bool) => bool` — _(no doc comment)_
- `Vulkan.attach(core: Vulkan*, win: void*) => bool` — _(no doc comment)_
- `Vulkan.init(win: W.Window*, appName: char*) => bool` — _(no doc comment)_
- `Vulkan.initEx(win: W.Window*, appName: char*, validate: bool) => bool` — _(no doc comment)_
- `Vulkan.initRaw(win: void*, appName: char*, validate: bool) => bool` — _(no doc comment)_
- `Vulkan.pickDevice() => bool` — _(no doc comment)_
- `Vulkan.createDevice(useLayer: bool) => bool` — _(no doc comment)_
- `Vulkan.createSwapchain() => bool` — _(no doc comment)_
- `Vulkan.freeRenderSemaphores() => void` — _(no doc comment)_
- `Vulkan.createRenderPass() => bool` — _(no doc comment)_
- `Vulkan.createFramebuffers() => bool` — _(no doc comment)_
- `Vulkan.destroyFramebuffersAndViews() => void` — _(no doc comment)_
- `Vulkan.rebuildSurface(sg: int) => bool` — _(no doc comment)_
- `Vulkan.recreateSwapchain() => bool` — _(no doc comment)_
- `Vulkan.createSync() => bool` — _(no doc comment)_
- `Vulkan.allocCommandBuffers() => bool` — _(no doc comment)_
- `Vulkan.createDescriptors() => bool` — _(no doc comment)_
- `Vulkan.shaderFromWords(code: u32*, bytes: u64) => u64` — _(no doc comment)_
- `Vulkan.compileGLSL(text: char*, len: u64, kind: int, name: char*) => u64` — _(no doc comment)_
- `Vulkan.compileGLSLStr(text: char*, kind: int, name: char*) => u64` — _(no doc comment)_
- `Vulkan.loadShaderSource(path: char*) => u64` — _(no doc comment)_
- `Vulkan.loadShader(path: char*) => u64` — _(no doc comment)_
- `Vulkan.destroyShader(m: u64) => void` — _(no doc comment)_
- `Vulkan.createPipeline(out: Pipeline*, vs: u64, fs: u64, stride: u32, attrCount: u32, attrFormats: u32*, attrOffsets: u32*, textured: bool, pushBytes: u32) => bool` — _(no doc comment)_
- `Vulkan.destroyPipeline(p: Pipeline*) => void` — _(no doc comment)_
- `Vulkan.findMemoryType(typeBits: u32, want: u32) => u32` — _(no doc comment)_
- `Vulkan.createBuffer(out: Buffer*, size: u64, usage: u32, memFlags: u32) => bool` — _(no doc comment)_
- `Vulkan.destroyBuffer(b: Buffer*) => void` — _(no doc comment)_
- `Vulkan.writeBuffer(b: Buffer*, data: void*, size: u64) => bool` — _(no doc comment)_
- `Vulkan.beginOneTime() => void*` — _(no doc comment)_
- `Vulkan.endOneTime(cb: void*) => void` — _(no doc comment)_
- `Vulkan.createDeviceBuffer(out: Buffer*, data: void*, size: u64, usage: u32) => bool` — _(no doc comment)_
- `Vulkan.createTexture(out: Texture*, px: u8*, w: int, h: int) => bool` — _(no doc comment)_
- `Vulkan.destroyTexture(t: Texture*) => void` — _(no doc comment)_
- `Vulkan.setClear(r: float, g: float, b: float, a: float) => void` — _(no doc comment)_
- `Vulkan.beginFrame() => bool` — _(no doc comment)_
- `Vulkan.endFrame() => bool` — _(no doc comment)_
- `Vulkan.bindPipeline(p: Pipeline*) => void` — _(no doc comment)_
- `Vulkan.bindTexture(p: Pipeline*, t: Texture*) => void` — _(no doc comment)_
- `Vulkan.pushConstants(p: Pipeline*, data: void*, size: u32) => void` — _(no doc comment)_
- `Vulkan.bindVertexBuffer(b: Buffer*) => void` — _(no doc comment)_
- `Vulkan.bindIndexBuffer(b: Buffer*, kind: u32) => void` — _(no doc comment)_
- `Vulkan.draw(vertexCount: u32) => void` — _(no doc comment)_
- `Vulkan.drawIndexed(indexCount: u32) => void` — _(no doc comment)_
- `Vulkan.waitIdle() => void` — _(no doc comment)_
- `Vulkan.free() => void` — _(no doc comment)_

## C/VK/SG

- `function surfaceGen() => int` — _(no doc comment)_

## C/W

- `let GLFW_CLIENT_API: int = 0x22001` — _(no doc comment)_
- `let GLFW_NO_API: int = 0` — _(no doc comment)_
- `let GLFW_OPENGL_API: int = 0x30001` — _(no doc comment)_
- `let GLFW_CONTEXT_VERSION_MAJOR: int = 0x22002` — _(no doc comment)_
- `let GLFW_CONTEXT_VERSION_MINOR: int = 0x22003` — _(no doc comment)_
- `let GLFW_OPENGL_PROFILE: int = 0x22008` — _(no doc comment)_
- `let GLFW_OPENGL_CORE_PROFILE: int = 0x32001` — _(no doc comment)_
- `let GLFW_RESIZABLE: int = 0x20003` — _(no doc comment)_
- `let GLFW_VISIBLE: int = 0x20004` — _(no doc comment)_
- `let GLFW_DECORATED: int = 0x20005` — _(no doc comment)_
- `let GLFW_MAXIMIZED: int = 0x20008` — _(no doc comment)_
- `let KEY_SPACE: int = 32` — _(no doc comment)_
- `let KEY_0: int = 48` — _(no doc comment)_
- `let KEY_A: int = 65` — _(no doc comment)_
- `let KEY_D: int = 68` — _(no doc comment)_
- `let KEY_E: int = 69` — _(no doc comment)_
- `let KEY_Q: int = 81` — _(no doc comment)_
- `let KEY_R: int = 82` — _(no doc comment)_
- `let KEY_S: int = 83` — _(no doc comment)_
- `let KEY_W: int = 87` — _(no doc comment)_
- `let KEY_ESCAPE: int = 256` — _(no doc comment)_
- `let KEY_ENTER: int = 257` — _(no doc comment)_
- `let KEY_TAB: int = 258` — _(no doc comment)_
- `let KEY_BACKSPACE: int = 259` — _(no doc comment)_
- `let KEY_RIGHT: int = 262` — _(no doc comment)_
- `let KEY_LEFT: int = 263` — _(no doc comment)_
- `let KEY_DOWN: int = 264` — _(no doc comment)_
- `let KEY_UP: int = 265` — _(no doc comment)_
- `let KEY_LEFT_SHIFT: int = 340` — _(no doc comment)_
- `let KEY_LEFT_CONTROL: int = 341` — _(no doc comment)_
- `let MOUSE_LEFT: int = 0` — _(no doc comment)_
- `let MOUSE_RIGHT: int = 1` — _(no doc comment)_
- `let MOUSE_MIDDLE: int = 2` — _(no doc comment)_
- `let CURSOR_ARROW: int = 0` — _(no doc comment)_
- `let CURSOR_IBEAM: int = 1` — _(no doc comment)_
- `let CURSOR_HAND: int = 2` — _(no doc comment)_
- `let CURSOR_HRESIZE: int = 3` — _(no doc comment)_
- `let CURSOR_VRESIZE: int = 4` — _(no doc comment)_
- `let CURSOR_CROSSHAIR: int = 5` — _(no doc comment)_
- `function init() => bool` — _(no doc comment)_
- `function terminate() => void` — _(no doc comment)_
- `function pollEvents() => void` — _(no doc comment)_
- `function time() => double` — _(no doc comment)_
- `function setResizable(on: bool) => void` — _(no doc comment)_
- `let g_wheelWin: void* = nullptr` — _(no doc comment)_
- `struct GLFWimage` — _(no doc comment)_
- `struct Window` — _(no doc comment)_
- `Window.h: void* = nullptr` — _(no doc comment)_
- `Window.shareWith: void* = nullptr` — _(no doc comment)_
- `Window.curIbeam: void* = nullptr` — _(no doc comment)_
- `Window.curVResize: void* = nullptr` — _(no doc comment)_
- `Window.wheelAccX: double = 0.0` — _(no doc comment)_
- `Window.wheelAcc: double = 0.0` — _(no doc comment)_
- `Window.open(w: int, h: int, title: char*, opengl: bool) => bool` — _(no doc comment)_
- `Window.openGL(w: int, h: int, title: char*) => bool` — _(no doc comment)_
- `Window.openGLShared(w: int, h: int, title: char*, other: Window*) => bool` — _(no doc comment)_
- `Window.openVulkan(w: int, h: int, title: char*) => bool` — _(no doc comment)_
- `Window.close() => void` — _(no doc comment)_
- `Window.isOpen() => bool` — _(no doc comment)_
- `Window.shouldClose() => bool` — _(no doc comment)_
- `Window.requestClose() => void` — _(no doc comment)_
- `Window.makeCurrent() => void` — _(no doc comment)_
- `Window.swap() => void` — _(no doc comment)_
- `Window.vsync(on: bool) => void` — _(no doc comment)_
- `Window.setTitle(t: char*) => void` — _(no doc comment)_
- `Window.setIcon(px: u8*, w: int, hh: int) => void` — _(no doc comment)_
- `Window.setIconFile(path: char*) => bool` — _(no doc comment)_
- `Window.setSize(w: int, h: int) => void` — _(no doc comment)_
- `Window.size(w: int*, h: int*) => void` — _(no doc comment)_
- `Window.setDecorated(on: bool) => void` — _(no doc comment)_
- `Window.setPos(x: int, y: int) => void` — _(no doc comment)_
- `Window.minimize() => void` — _(no doc comment)_
- `Window.maximize() => void` — _(no doc comment)_
- `Window.restore() => void` — _(no doc comment)_
- `Window.isMaximized() => bool` — _(no doc comment)_
- `Window.framebufferSize(w: int*, h: int*) => void` — _(no doc comment)_
- `Window.isMinimized() => bool` — _(no doc comment)_
- `Window.aspect() => float` — _(no doc comment)_
- `Window.keyDown(key: int) => bool` — _(no doc comment)_
- `Window.mouseDown(button: int) => bool` — _(no doc comment)_
- `Window.cursor(x: double*, y: double*) => void` — _(no doc comment)_
- `Window.procAddress(name: char*) => void*` — _(no doc comment)_
- `Window.setCursor(kind: int) => void` — _(no doc comment)_
- `Window.addWheel(dy: double) => void` — _(no doc comment)_
- `Window.addWheelX(dx: double) => void` — _(no doc comment)_
- `Window.takeWheelX() => double` — _(no doc comment)_
- `Window.takeWheel() => double` — _(no doc comment)_
- `Window.hookWheel() => void` — _(no doc comment)_
- `function onScrollCb(w: void*, dx: double, dy: double) => void` — _(no doc comment)_

## C/W/Console

Printing to the terminal and reading from it.

- `let logOn: bool = true` — _(no doc comment)_
- `let logKeep: bool = false` — _(no doc comment)_
- `let logBuf: u8[40960]` — _(no doc comment)_
- `let logCur: u8[160]` — _(no doc comment)_
- `let logCurLen: int = 0` — _(no doc comment)_
- `let logHead: int = 0` — _(no doc comment)_
- `let logTotal: int = 0` — _(no doc comment)_
- `function setLogging(on: bool) => void` — _(no doc comment)_
- `function isLogging() => bool` — _(no doc comment)_
- `function setCapture(on: bool) => void` — _(no doc comment)_
- `function logCount() => int` — Lines currently kept (at most 256).
- `function logSerial() => int` — Goes up by one for every finished line: a cheap way to ask "did the log change?".
- `function logLine(i: int) => char*` — Kept line i, 0 = the oldest kept line, logCount() - 1 = the newest.
- `function logClear() => void` — _(no doc comment)_
- `function logCapture(s: char*) => void` — _(no doc comment)_
- `function emit(level: int, s: char*) => void` — _(no doc comment)_
- `const MAX_INT: i64 = 2147483647` — _(no doc comment)_
- `const MIN_INT: i64 = -2147483647 - 1` — _(no doc comment)_
- `let colorSet: bool = false` — _(no doc comment)_
- `let useColor: bool = true` — _(no doc comment)_
- `function setColor(on: bool) => void` — Turns the colored tags of info, warn and error on or off.
- `function wantColor() => bool` — _(no doc comment)_
- `function out() => void*` — The C stdout stream, for use with the raw C functions.
- `function err() => void*` — The C stderr stream, for use with the raw C functions.
- `function print(s: char*) => void` — Writes s to stdout without a trailing newline.
- `function println(s: char*) => void` — Writes s to stdout, followed by a newline.
- `function println() => void` — Prints an empty line.
- `function println(v: i64) => void` — Prints an integer followed by a newline.
- `function println(v: f64) => void` — Prints a floating-point number followed by a newline.
- `function println(v: f64, decimals: int) => void` — Prints a floating-point number with exactly decimals digits after the point
- `function println(v: bool) => void` — Prints true or false followed by a newline.
- `function println(v: Str.String*) => void` — Prints a String followed by a newline.
- `function println(v: Str.String) => void` — Prints a String value (such as the result of "Hello " + name) followed by a newline.
- `function println(v: i32) => void` — 32-bit and unsigned integers, so Console.println(someInt) needs no cast.
- `function println(v: u32) => void` — _(no doc comment)_
- `function println(v: u64) => void` — _(no doc comment)_
- `function println(v: f32) => void` — 32-bit float.
- `function println(c: char) => void` — Prints one character followed by a newline. println('A') prints A, not 65.
- `function print(v: i64) => void` — Prints an integer without a trailing newline.
- `function print(v: f64) => void` — Prints a floating-point number without a trailing newline (up to 10 significant digits).
- `function print(v: f64, decimals: int) => void` — Prints a floating-point number with exactly decimals digits after the point
- `function print(v: bool) => void` — Prints true or false without a trailing newline.
- `function print(v: Str.String*) => void` — Prints a String without a trailing newline.
- `function print(v: Str.String) => void` — Prints a String value without a trailing newline.
- `function print(v: i32) => void` — 32-bit and unsigned integers, so Console.print(someInt) needs no cast.
- `function print(v: u32) => void` — _(no doc comment)_
- `function print(v: u64) => void` — _(no doc comment)_
- `function print(v: f32) => void` — 32-bit float.
- `function print(c: char) => void` — Prints one character without a trailing newline. print('A') prints A, not 65.
- `function log(v: i64) => void` — _(no doc comment)_
- `function log(v: f64) => void` — _(no doc comment)_
- `function log(v: bool) => void` — _(no doc comment)_
- `function log(v: Str.String*) => void` — _(no doc comment)_
- `function log(v: Str.String) => void` — Prints a String value (such as "Hello " + name) followed by a newline.
- `function log(s: char*) => void` — Prints a C string followed by a newline.
- `function log(v: i32) => void` — 32-bit and unsigned integers, so Console.log(someInt) and Console.log(someU32) need no cast.
- `function log(v: u32) => void` — _(no doc comment)_
- `function log(v: u64) => void` — _(no doc comment)_
- `function log(v: f32) => void` — 32-bit float.
- `function info(s: char*) => void` — Writes s as an informational line, starting with an [info] tag.
- `function warn(s: char*) => void` — Writes s to **stderr**, starting with a [warn] tag (yellow when color is on).
- `function error(s: char*) => void` — Writes s to **stderr**, starting with an [error] tag (red when color is on).
- `function printString(s: Str.String*) => void` — Like print, but takes a String.
- `function printlnString(s: Str.String*) => void` — Like println, but takes a String.
- `function infoString(s: Str.String*) => void` — Like info, but takes a String.
- `function warnString(s: Str.String*) => void` — Like warn, but takes a String.
- `function errorString(s: Str.String*) => void` — Like error, but takes a String.
- `function flush() => void` — Forces everything written to stdout so far to appear now.
- `function readLine(out: Str.String*) => bool` — Reads one line from stdin into out, without the trailing \n or \r\n.
- `function readLine() => Str.String` — Reads one line (no prompt) and returns it as a new String. At end of file the result is
- `function input(prompt: char*, out: Str.String*) => bool` — Prints prompt, flushes stdout so the prompt is visible before the program waits,
- `function input(prompt: char*) => Str.String` — Prints prompt, reads one line and returns it as a new String
- `function inputString(prompt: Str.String*, out: Str.String*) => bool` — Like input, but the prompt is a String.
- `function readInt(prompt: char*, lo: int, hi: int) => int` — Asks for a whole number between lo and hi (both included) and returns it.
- `function readInt(prompt: char*) => int` — Asks for a whole number that fits in an int and returns it.
- `function readInt() => int` — Like readInt(prompt) with no prompt text.
- `function readLong(prompt: char*) => i64` — Asks for a whole number as a 64-bit i64. Keeps asking until valid; returns 0 at end of input.
- `function readLong() => i64` — Like readLong(prompt) with no prompt text.
- `function readDouble(prompt: char*) => f64` — Asks for a number (3, -2.5, .5, 1e3) and returns it as an f64.
- `function readDouble() => f64` — Like readDouble(prompt) with no prompt text.
- `function readChar(prompt: char*) => char` — Asks for a line and returns its first non-space character (handy for menu keys and
- `function readChar() => char` — Like readChar(prompt) with no prompt text.
- `function readYesNo(prompt: char*) => bool` — Asks a yes/no question. Accepts y, yes, n, no in any letter case and keeps
- `function pause() => void` — Prints Press Enter to continue... and waits for Enter. Useful at the end of a program
- `function clear() => void` — Clears the terminal and moves the cursor to the top-left corner.

## C/W/Console/C

- `function stdin()  => void*` — _(no doc comment)_
- `function stdout() => void*` — _(no doc comment)_
- `function stderr() => void*` — _(no doc comment)_

## C/W/Console/Sink

- `const defaultColor: bool = true` — Colored [info]/[warn]/[error] tags by default.
- `function sinkWrite(level: int, s: char*) => void` — _(no doc comment)_
- `function sinkEnable(on: bool) => void` — Console.setLogging(): the desktop sink has nothing extra to switch (Console already stops sending text).
- `function sinkFlush() => void` — _(no doc comment)_
- `function sinkReadChar() => int` — One byte from stdin, or -1 at end of file.

## C/W/Console/Str

Owned, growable, always NUL-terminated byte string (UTF-8 safe, byte-indexed).

- `const I64_MAX: i64 = 9223372036854775807` — _(no doc comment)_
- `const I64_MIN: i64 = -9223372036854775807 - 1` — _(no doc comment)_
- `const I32_MAX: i64 = 2147483647` — _(no doc comment)_
- `const I32_MIN: i64 = -2147483647 - 1` — _(no doc comment)_
- `function isSpaceChar(c: int) => bool` — true if c is a space, tab, newline or carriage return.
- `function byteOf(c: char) => int` — The byte c as 0..255, so the C toupper/tolower never see a negative value.
- `struct String` — An owned, growable, NUL-terminated byte string. See the ownership rules at the top of this page.
- `String.data: char* = nullptr` — The buffer, or nullptr before the first allocation. Always NUL-terminated once allocated.
- `String.len: u64 = 0` — Length in bytes, not counting the terminator.
- `String.cap: u64 = 0` — Allocated size in bytes, including room for the terminator.
- `String.arena: A.Arena* = nullptr` — The arena this string allocates from, or nullptr for the heap.
- `String.constructor(a: A.Arena*)` — Makes an empty string that allocates from a.
- `String.constructor(src: char*)` — Makes a heap string that starts as a copy of src: let s = Str.String("hello");
- `String.constructor(o: String&)` — Copy constructor: a deep copy into the same arena (or the heap when o is a heap string).
- `String.~destructor()` — Frees the buffer. Arena strings own nothing, so there is nothing to free.
- `String.reserve(n: u64) => bool` — Makes room for n bytes plus the terminator, keeping the existing contents.
- `String.free() => void` — Releases the buffer and resets the string to empty. Call this when you are done with it.
- `String.clear() => void` — Empties the string but keeps the allocated buffer for reuse.
- `String.truncate(n: u64) => void` — Shortens the string to n bytes. Does nothing if it is already n bytes or shorter.
- `String.length() => u64` — Returns the length in bytes.
- `String.isEmpty() => bool` — true if the string has no bytes.
- `String.isBlank() => bool` — true if the string is empty or holds only spaces, tabs and line breaks.
- `String.cstr() => char*` — Returns the contents as a C string. Always valid, even for an empty or unallocated String.
- `String.can == (other: char*) => bool` — s == "text": true if the string equals the C string. (!= follows automatically.)
- `String.can == (other: String) => bool` — a == b for two Strings (also what List<String> uses in remove, - and -=).
- `String.can == (other: String*) => bool` — _(no doc comment)_
- `String.can [] (i: u64) => char` — s[i]: the byte at i, or 0 when i is past the end.
- `String.can []= (i: u64, c: char) => bool` — s[i] = c: replaces the byte at i. Returns false (and changes nothing) when i is past the end.
- `String.can += (src: char*) => void` — s += "text": appends the C string, in place.
- `String.can + (other: char*) => String` — s + "text": a new String holding both; s is unchanged.
- `String.can + (other: String) => String` — s + t: a new String holding both (the right side is passed by value, so no & is needed).
- `String.can + (other: String*) => String` — s + &t: a new String holding both. Operands are passed as pointers.
- `String.concatLeft(prefix: char*) => String` — Backs "text" + s: the compiler turns it into s.concatLeft("text").
- `String.set(src: char*) => bool` — Replaces the contents with the C string src.
- `String.appendN(src: char*, n: u64) => bool` — Appends the first n bytes of src.
- `String.append(src: char*) => bool` — Appends the C string src.
- `String.appendString(other: String*) => bool` — Appends another String.
- `String.appendChar(c: char) => bool` — Appends one byte.
- `String.appendInt(v: i64) => bool` — Appends the decimal text of v.
- `String.appendDouble(v: f64) => bool` — Appends v as text with up to 10 significant digits (3, 0.5, 1234567, never 3.000000).
- `String.appendDouble(v: f64, decimals: int) => bool` — Appends v with exactly decimals digits after the point (0 to 30): appendDouble(2.5, 2) gives 2.50.
- `String.appendBool(v: bool) => bool` — Appends true or false.
- `String.clone(out: String*) => bool` — Copies this string into out, replacing its contents. Use this instead of =.
- `String.copy() => String` — Returns a new, independent copy: let b = a.copy();. Use this instead of =.
- `String.equals(other: String*) => bool` — true if both strings have the same bytes.
- `String.equalsC(s: char*) => bool` — true if the string equals the C string s.
- `String.equalsIgnoreCase(s: char*) => bool` — Like equalsC, but A and a count as the same letter (ASCII).
- `String.startsWith(prefix: char*) => bool` — true if the string begins with prefix.
- `String.endsWith(suffix: char*) => bool` — true if the string ends with suffix.
- `String.indexOf(needle: char*) => i64` — Returns the byte index of the first match of needle, or -1 if there is none.
- `String.contains(needle: char*) => bool` — true if needle occurs anywhere in the string.
- `String.substring(start: u64, count: u64, out: String*) => bool` — Copies the bytes from start to start + count (clamped to the end) into out,
- `String.substr(start: u64, count: u64) => String` — Like substring, but returns the piece as a new String: let first3 = s.substr(0, 3);.
- `String.parseInt(out: i64*) => bool` — Parses the whole string as a base-10 whole number into out[0].
- `String.parseDouble(out: f64*) => bool` — Parses the whole string as a decimal number (3, -2.5, .5, 1e3) into out[0].
- `String.isInt() => bool` — true if the whole string is a whole number that parseInt accepts.
- `String.isNumber() => bool` — true if the whole string is a number that parseDouble accepts.
- `String.toLong() => i64` — The text as an i64, or 0 if it is not a whole number.
- `String.toLong(fallback: i64) => i64` — The text as an i64, or fallback if it is not a whole number.
- `String.toInt() => int` — The text as an int, or 0 if it is not a whole number that fits in an int.
- `String.toInt(fallback: int) => int` — The text as an int, or fallback if it is not a whole number that fits in an int.
- `String.toDouble() => f64` — The text as an f64, or 0 if it is not a number.
- `String.toDouble(fallback: f64) => f64` — The text as an f64, or fallback if it is not a number.
- `String.tryLong() => i64?` — The text as an i64?: null if it is not a whole number.
- `String.tryInt() => int?` — The text as an int?: null if it is not a whole number that fits in an int.
- `String.tryDouble() => f64?` — The text as an f64?: null if it is not a number.
- `String.tryChar() => char?` — The first character that is not whitespace, or null if there is none.
- `String.trim() => void` — Removes leading and trailing whitespace, in place.
- `String.toUpper() => void` — Converts every byte to uppercase, in place (ASCII).
- `String.toLower() => void` — Converts every byte to lowercase, in place (ASCII).
- `String.replace(find: char*, with: char*) => bool` — Replaces every occurrence of find with with, in place.
- `String.can as i64?` — s as i64? is s.tryLong().
- `String.can as i32?` — s as i32? (or s as int?) is s.tryInt().
- `String.can as f64?` — s as f64? is s.tryDouble().
- `String.can as char?` — s as char? is s.tryChar().

## C/W/Console/Str/A

Bump allocator. `alloc(n)` hands out zeroed, 16-byte-aligned memory from a chain of blocks;

- `intrinsic fn call_ptr1(f: void*, obj: void*) => void` — Calls the function pointer f with obj (defined by the compiler; see IRGeneratorCodegen.cpp).
- `struct Arena` — _(no doc comment)_
- `Arena.head: void* = nullptr` — Current block. Its first 8 bytes hold the previous block (or 0); data starts at offset 16.
- `Arena.used: u64 = 0` — Bytes used in the current block, including the 16-byte header.
- `Arena.size: u64 = 0` — Size of the current block in bytes.
- `Arena.dtors: void* = nullptr` — Newest-first list of {object, destructor, next}, each node allocated from this arena.
- `Arena.alloc(n: u64) => void*` — Returns n zeroed bytes (rounded up to 16), or nullptr if memory runs out.
- `Arena.record(obj: void*, fn: void*) => void` — Remembers that obj must be destroyed with fn when the arena is destroyed.
- `Arena.destroy() => void` — Runs the recorded destructors (newest first), then frees every block.

## C/W/IMG

- `fn image_ext_kind(path: char*) => int` — _(no doc comment)_
- `struct Image` — _(no doc comment)_
- `Image.pixels: u8* = nullptr` — _(no doc comment)_
- `Image.width: int = 0` — _(no doc comment)_
- `Image.height: int = 0` — _(no doc comment)_
- `Image.webp: bool = false` — _(no doc comment)_
- `Image.create(w: int, h: int) => bool` — _(no doc comment)_
- `Image.load(path: char*) => bool` — _(no doc comment)_
- `Image.load_memory(buf: u8*, len: int) => bool` — _(no doc comment)_
- `Image.clone(out: Image*) => bool` — _(no doc comment)_
- `Image.save(path: char*) => bool` — _(no doc comment)_
- `Image.save_jpg(path: char*, quality: int) => bool` — _(no doc comment)_
- `Image.valid() => bool` — _(no doc comment)_
- `Image.in_bounds(x: int, y: int) => bool` — _(no doc comment)_
- `Image.get(x: int, y: int) => u32` — _(no doc comment)_
- `Image.set(x: int, y: int, rgba: u32) => void` — _(no doc comment)_
- `Image.fill(rgba: u32) => void` — _(no doc comment)_
- `Image.crop(x: int, y: int, w: int, h: int, out: Image*) => bool` — _(no doc comment)_
- `Image.resize(w: int, h: int, out: Image*) => bool` — _(no doc comment)_
- `Image.flip_h() => void` — _(no doc comment)_
- `Image.flip_v() => void` — _(no doc comment)_
- `Image.grayscale() => void` — _(no doc comment)_
- `Image.blit(src: Image*, dx: int, dy: int) => void` — _(no doc comment)_
- `Image.free() => void` — _(no doc comment)_

## C/Win

- `function keyToChar(k: int, shift: bool) => int` — _(no doc comment)_
- `struct Win` — _(no doc comment)_
- `Win.win: W.Window` — _(no doc comment)_
- `Win.pen: Pen2D` — _(no doc comment)_
- `Win.scene: Pen3D` — _(no doc comment)_
- `Win.api: int = 0` — _(no doc comment)_
- `Win.vk: VK.Vulkan` — _(no doc comment)_
- `Win.blit: Pen2D` — _(no doc comment)_
- `Win.blitTex: OGL.Texture` — _(no doc comment)_
- `Win.blitW: int = 0` — _(no doc comment)_
- `Win.isOpen: bool = false` — _(no doc comment)_
- `Win.active: bool = false` — _(no doc comment)_
- `Win.fbW: int = 0` — _(no doc comment)_
- `Win.mx: float = 0.0` — _(no doc comment)_
- `Win.ldown: bool = false` — _(no doc comment)_
- `Win.rdown: bool = false` — _(no doc comment)_
- `Win.keyNow: u8* = nullptr` — _(no doc comment)_
- `Win.kbShown: bool = false` — _(no doc comment)_
- `Win.typed: char* = nullptr` — _(no doc comment)_
- `Win.keyEv: u8* = nullptr` — _(no doc comment)_
- `Win.keyNext: double* = nullptr` — _(no doc comment)_
- `Win.lastClickT: double = 0.0 - 1.0` — _(no doc comment)_
- `Win.lastClickX: float = 0.0` — _(no doc comment)_
- `Win.curKind: int = 0` — _(no doc comment)_
- `Win.wheelH: float = 0.0` — _(no doc comment)_
- `Win.wheel: float = 0.0` — _(no doc comment)_
- `Win.keepFrame: bool = false` — _(no doc comment)_
- `Win.init(title: char*, w: int, hh: int, apiWanted: int, core: VK.Vulkan*, share: W.Window*, dir: char*, validate: bool) => bool` — _(no doc comment)_
- `Win.initGLWin(title: char*, w: int, hh: int, share: W.Window*, software: bool) => bool` — _(no doc comment)_
- `Win.initVulkanWin(title: char*, w: int, hh: int, core: VK.Vulkan*, dir: char*, validate: bool) => bool` — _(no doc comment)_
- `Win.context2d() => Pen2D*` — _(no doc comment)_
- `Win.context3d() => Pen3D*` — _(no doc comment)_
- `Win.setTitle(t: char*) => void` — _(no doc comment)_
- `Win.close() => void` — _(no doc comment)_
- `Win.setDecorated(on: bool) => void` — _(no doc comment)_
- `Win.setPos(x: int, y: int) => void` — _(no doc comment)_
- `Win.setSize(w: int, h: int) => void` — _(no doc comment)_
- `Win.minimize() => void` — _(no doc comment)_
- `Win.maximize() => void` — _(no doc comment)_
- `Win.restore() => void` — _(no doc comment)_
- `Win.isMaximized() => bool` — _(no doc comment)_
- `Win.cursorScreen(x: int*, y: int*) => void` — _(no doc comment)_
- `Win.setClipboard(t: char*) => void` — _(no doc comment)_
- `Win.clipboardText() => char*` — _(no doc comment)_
- `Win.mouseDown() => bool` — _(no doc comment)_
- `Win.mousePressed() => bool` — _(no doc comment)_
- `Win.mouseReleased() => bool` — _(no doc comment)_
- `Win.rightDown() => bool` — _(no doc comment)_
- `Win.rightPressed() => bool` — _(no doc comment)_
- `Win.keyDown(k: int) => bool` — _(no doc comment)_
- `Win.keyPressed(k: int) => bool` — _(no doc comment)_
- `Win.shiftDown() => bool` — _(no doc comment)_
- `Win.ctrlDown() => bool` — _(no doc comment)_
- `Win.keyRepeat(k: int) => bool` — _(no doc comment)_
- `Win.backspace() => bool` — _(no doc comment)_
- `Win.altDown() => bool` — _(no doc comment)_
- `Win.doubleClicked() => bool` — _(no doc comment)_
- `Win.typedText() => char*` — _(no doc comment)_
- `Win.setCursor(kind: int) => void` — _(no doc comment)_
- `Win.wheelY() => float` — _(no doc comment)_
- `Win.wheelX() => float` — _(no doc comment)_
- `Win.width() => int` — _(no doc comment)_
- `Win.height() => int` — _(no doc comment)_
- `Win.pollInput() => void` — _(no doc comment)_
- `Win.beginFrame() => void` — _(no doc comment)_
- `Win.syncKeyboard() => void` — _(no doc comment)_
- `Win.endFrame() => void` — _(no doc comment)_
- `Win.blitSoftware() => void` — _(no doc comment)_
- `Win.destroy() => void` — _(no doc comment)_
- `Win.posX() => int` — _(no doc comment)_
- `Win.posY() => int` — _(no doc comment)_
- `Win.screenW() => int` — _(no doc comment)_
- `Win.screenH() => int` — _(no doc comment)_

## Constants

- `let UNSET: float = 0.0 - 1.0` — _(no doc comment)_
- `let NK_BOX: int = 0` — _(no doc comment)_
- `let NK_TEXT: int = 1` — _(no doc comment)_
- `let NK_CONTROL: int = 2` — _(no doc comment)_
- `let NK_REPLACED: int = 3` — _(no doc comment)_
- `let NK_HIDDEN: int = 4` — _(no doc comment)_
- `let DP_NONE: int = 0` — _(no doc comment)_
- `let DP_BLOCK: int = 1` — _(no doc comment)_
- `let DP_INLINE: int = 2` — _(no doc comment)_
- `let DP_INLINE_BLOCK: int = 3` — _(no doc comment)_
- `let DP_FLEX: int = 4` — _(no doc comment)_
- `let DP_TABLE: int = 5` — _(no doc comment)_
- `let DP_GRID: int = 6` — _(no doc comment)_
- `let DP_TABLE_ROW: int = 7` — _(no doc comment)_
- `let DP_TABLE_CELL: int = 8` — _(no doc comment)_
- `let DP_TABLE_GROUP: int = 9` — _(no doc comment)_
- `let SP_NONE: int = 0` — _(no doc comment)_
- `let SP_LI: int = 4` — _(no doc comment)_
- `let SP_A: int = 8` — _(no doc comment)_
- `let SP_TEXTAREA: int = 12` — _(no doc comment)_
- `let SP_FORM: int = 16` — _(no doc comment)_
- `let SP_DIALOG: int = 20` — _(no doc comment)_
- `let SP_TABLE: int = 24` — _(no doc comment)_
- `let CK_NONE: int = 0` — _(no doc comment)_
- `let CK_RADIO: int = 4` — _(no doc comment)_
- `let CK_SELECT: int = 8` — _(no doc comment)_
- `let IT_TEXT: int = 0` — _(no doc comment)_
- `let IT_NUMBER: int = 4` — _(no doc comment)_
- `let IT_RADIO: int = 8` — _(no doc comment)_
- `let IT_RESET: int = 12` — _(no doc comment)_
- `let LU_AUTO: int = 0` — _(no doc comment)_
- `let PS_STATIC: int = 0` — _(no doc comment)_
- `let TA_LEFT: int = 0` — _(no doc comment)_
- `let WS_NORMAL: int = 0` — _(no doc comment)_
- `let OV_VISIBLE: int = 0` — _(no doc comment)_
- `let FD_ROW: int = 0` — _(no doc comment)_
- `let AL_STRETCH: int = 0` — _(no doc comment)_
- `let JC_START: int = 0` — _(no doc comment)_
- `let JC_AROUND: int = 4` — _(no doc comment)_
- `let CU_DEFAULT: int = 0` — _(no doc comment)_
- `let LS_DISC: int = 0` — _(no doc comment)_
- `let COMB_DESC: int = 0` — _(no doc comment)_
- `let PSE_HOVER: int = 1` — _(no doc comment)_
- `let PSE_DISABLED: int = 16` — _(no doc comment)_
- `let AOP_EXISTS: int = 0` — _(no doc comment)_
- `let AOP_SUFFIX: int = 4` — _(no doc comment)_
- `let EV_CLICK: int = 1` — _(no doc comment)_
- `let EV_INPUT: int = 5` — _(no doc comment)_
- `let EV_SUBMIT: int = 9` — _(no doc comment)_
- `let EV_QCAP: int = 128` — _(no doc comment)_
- `let CM_FILL: int = 1` — _(no doc comment)_
- `let CM_POPCLIP: int = 5` — _(no doc comment)_
- `let TF_BOLD: int = 1` — _(no doc comment)_
- `let BK_GUI: int = 0` — _(no doc comment)_
- `let DEF_TEXT: u32 = 0xE8E8F0FF` — _(no doc comment)_
- `let DEF_BG: u32 = 0x1E1E26FF` — _(no doc comment)_
- `let DEF_LINK: u32 = 0x7FA6FFFF` — _(no doc comment)_
- `let DEF_RULE: u32 = 0x55556AFF` — _(no doc comment)_
- `let DEF_MARK_BG: u32 = 0xFFE066FF` — _(no doc comment)_
- `let DEF_MARK_FG: u32 = 0x111111FF` — _(no doc comment)_
- `let DEF_DIM: u32 = 0x6A6A7AFF` — _(no doc comment)_
- `let DEF_ACCENT: u32 = 0x5B7CFAFF` — _(no doc comment)_

## Control

- `let CB_CLICK: int = 1` — _(no doc comment)_
- `function ctlCaption(n: Node*) => char*` — _(no doc comment)_
- `let gNativeInput: bool = false` — _(no doc comment)_
- `let NI_CAP: int = 1024` — _(no doc comment)_
- `function uiSetNativeInput(on: bool) => void` — _(no doc comment)_
- `function niIs(n: Node*) => bool` — _(no doc comment)_
- `function niBuffer(n: Node*) => char*` — _(no doc comment)_
- `function niClampCaret(n: Node*) => void` — _(no doc comment)_
- `function niInsert(n: Node*, ch: char) => bool` — _(no doc comment)_
- `function niErase(n: Node*, at: int) => bool` — _(no doc comment)_
- `function niMask(n: Node*, len: int) => char*` — _(no doc comment)_
- `function ctlWidgetKind(n: Node*) => int` — _(no doc comment)_
- `function selIsTag(c: Node*, tag: char*) => bool` — _(no doc comment)_
- `function selOptionCount(n: Node*) => int` — _(no doc comment)_
- `function selOptionAt(n: Node*, idx: int) => Node*` — _(no doc comment)_
- `function selOptionText(o: Node*) => char*` — _(no doc comment)_
- `function selectAttrCount(n: Node*) => int` — _(no doc comment)_
- `function selectAttrLabel(n: Node*, idx: int) => char*` — _(no doc comment)_
- `function selectCount(n: Node*) => int` — _(no doc comment)_
- `function selectLabel(n: Node*, idx: int) => char*` — _(no doc comment)_
- `function selectApplySelected(n: Node*) => void` — _(no doc comment)_
- `function selectSync(n: Node*) => void` — _(no doc comment)_
- `function selectSelectedValue(n: Node*) => char*` — _(no doc comment)_
- `function selectSetSelected(n: Node*, i: int) => void` — _(no doc comment)_
- `function selLabelBase(n: Node*, idx: int) => char*` — _(no doc comment)_
- `function selSpan(n: Node*, idx: int, which: int) => int` — _(no doc comment)_
- `function selOptionDisabled(n: Node*, idx: int) => bool` — _(no doc comment)_
- `function selStep(n: Node*, from: int, dir: int) => int` — _(no doc comment)_
- `function selFindByChar(n: Node*, from: int, ch: int) => int` — _(no doc comment)_
- `function selectCommit(n: Node*, i: int) => bool` — _(no doc comment)_
- `function ctlDropWidget(n: Node*) => void` — _(no doc comment)_
- `function ctlEnsure(n: Node*, pen: C.Pen2D*) => void` — _(no doc comment)_
- `function ctlCollect(n: Node*) => int` — _(no doc comment)_
- `function ctlGeom(n: Node*, ox: float, oy: float, x0: float, y0: float, x1: float, y1: float, hide: bool) => void` — _(no doc comment)_
- `function ctlHideUnder(n: Node*, keep: Node*, px: float, py: float, pw: float, ph: float) => void` — _(no doc comment)_

## Css/Apply

- `function applyDecls(st: Style*, decls: Attr*, ctx: CssCtx*, pass: int) => void` — _(no doc comment)_
- `function applyDeclText(st: Style*, text: char*, ctx: CssCtx*, parentPx: float) => void` — _(no doc comment)_
- `function applyDeclsRec(st: Style*, decls: Attr*, ctx: CssCtx*, pass: int, n: Node*, source: int, selector: char*) => void` — _(no doc comment)_
- `function applyDeclTextRec(st: Style*, text: char*, ctx: CssCtx*, parentPx: float, n: Node*, source: int, selector: char*) => void` — _(no doc comment)_

## Css/AtRules

- `function atRuleEnter(prelude: char*) => bool` — _(no doc comment)_

## Css/Border

- `function applyBorder(st: Style*, side: int, v: char*, ctx: CssCtx*) => void` — _(no doc comment)_
- `function parseRadii(v: char*, ctx: CssCtx*, st: Style*) => int` — _(no doc comment)_
- `function applyPropBorder(st: Style*, name: char*, v: char*, ctx: CssCtx*, isFs: bool) => int` — _(no doc comment)_

## Css/Box

- `function parseRatio(v: char*) => float` — _(no doc comment)_
- `function applyPropBox(st: Style*, name: char*, v: char*, ctx: CssCtx*, isFs: bool) => int` — _(no doc comment)_

## Css/Calc

- `struct CalcV` — _(no doc comment)_
- `function calcSkipWs(lx: Lex*) => void` — _(no doc comment)_
- `function calcExpr(lx: Lex*, minPrec: int, ctx: CssCtx*, o: CalcV*) => void` — _(no doc comment)_
- `function calcLen(tok: char*, ctx: CssCtx*, out: Len*) => bool` — _(no doc comment)_
- `function calcMathPick(which: int, cnt: int, a: CalcV*, b: CalcV*, c: CalcV*, o: CalcV*) => void` — _(no doc comment)_
- `function mathFnAt(v: char*, i: int) => bool` — _(no doc comment)_
- `function startsMathFn(v: char*) => bool` — _(no doc comment)_
- `function hasMathFn(v: char*) => bool` — _(no doc comment)_

## Css/Cascade

- `function cascadeNode(n: Node*, parent: Style*, sheet: Sheet*, ctx: CssCtx*, force: bool) => void` — _(no doc comment)_

## Css/Color

- `struct CRes` — _(no doc comment)_
- `function hexVal(c: int) => int` — _(no doc comment)_
- `function rgbaPack(r: int, g: int, b: int, a: int) => u32` — _(no doc comment)_
- `function scanNamed(name: char*, list: char*, res: CRes*) => void` — _(no doc comment)_
- `function namedColor(name: char*, res: CRes*) => void` — _(no doc comment)_
- `function hue2rgb(p: float, q: float, t0: float) => float` — _(no doc comment)_
- `struct NumList` — _(no doc comment)_
- `NumList.v0: float = 0.0` — _(no doc comment)_
- `NumList.p0: bool = false` — _(no doc comment)_
- `NumList.n: int = 0` — _(no doc comment)_
- `NumList.put(v: float, pct: bool) => void` — _(no doc comment)_
- `function parseColor(v: char*, res: CRes*) => void` — _(no doc comment)_

## Css/Constants

- `let AP_APPLIED: int = 0` — _(no doc comment)_
- `let AP_SKIP: int = 0 - 1` — _(no doc comment)_
- `let AP_NOMATCH: int = 0 - 2` — _(no doc comment)_
- `let SN_APPLIED: int = 0` — _(no doc comment)_
- `let SRC_TAG: int = 0` — _(no doc comment)_
- `let PSE_ONLY: int = 65536` — _(no doc comment)_
- `let PSE_EMPTY: int = 131072` — _(no doc comment)_
- `let PSE_FIRST_T: int = 262144` — _(no doc comment)_
- `let PSE_LAST_T: int = 524288` — _(no doc comment)_
- `let PSE_LINK: int = 1048576` — _(no doc comment)_
- `let PSE_EXT_MASK: int = 2031616` — _(no doc comment)_

## Css/Declarations

- `function freeAttrs(a0: Attr*) => void` — _(no doc comment)_
- `function parseDecls(text: char*) => Attr*` — _(no doc comment)_

## Css/Defaults

- `function applyTagDefaults(st: Style*, row: TagRow*, parentPx: float, ctx: CssCtx*) => void` — _(no doc comment)_

## Css/Display

- `function applyPropDisplay(st: Style*, name: char*, v: char*, ctx: CssCtx*, isFs: bool) => int` — _(no doc comment)_

## Css/Flex

- `function applyPropFlex(st: Style*, name: char*, v: char*, ctx: CssCtx*, isFs: bool) => int` — _(no doc comment)_

## Css/Font

- `struct FsRes` — _(no doc comment)_
- `function parseFontSize(v: char*, ctx: CssCtx*, out: FsRes*) => void` — _(no doc comment)_
- `function applyFontShorthand(st: Style*, v: char*, ctx: CssCtx*, pass: int) => int` — _(no doc comment)_

## Css/Grid

- `function applyPropGrid(st: Style*, name: char*, v: char*, ctx: CssCtx*, isFs: bool) => int` — _(no doc comment)_

## Css/Grid

- `function gridPush(st: Style*, u: int, v: float) => void` — _(no doc comment)_
- `function gridTrack(st: Style*, i: int, out: Len*) => void` — _(no doc comment)_
- `function gridParseTracks(v: char*, ctx: CssCtx*, st: Style*) => bool` — _(no doc comment)_
- `function gridAutoCount(inner: char*, ctx: CssCtx*, st: Style*) => int` — _(no doc comment)_
- `function gridLineApply(tok: char*, st: Style*, isStart: bool) => bool` — _(no doc comment)_
- `function gridParseLine(v: char*, st: Style*) => bool` — _(no doc comment)_

## Css/Important

- `function cascadeImportant(n: Node*, sheet: Sheet*, ctx: CssCtx*, parentPx: float, nn: Node*) => void` — _(no doc comment)_

## Css/Keywords

- `function setDisplay(st: Style*, v: char*) => bool` — _(no doc comment)_
- `function alignKeyword(v: char*, def: int) => int` — _(no doc comment)_
- `function overflowKeyword(v: char*, def: int) => int` — _(no doc comment)_

## Css/Length

- `function copyLen(dst: Len*, src: Len*) => void` — _(no doc comment)_
- `function parseLen(tok: char*, ctx: CssCtx*, out: Len*) => bool` — _(no doc comment)_
- `function parseWidthPx(tok: char*, ctx: CssCtx*, def: float) => float` — _(no doc comment)_
- `function side4(v: char*, ctx: CssCtx*, t: Len*, r: Len*, b: Len*, l: Len*) => bool` — _(no doc comment)_

## Css/Matcher

- `function matchCompound(n: Node*, c: Compound*) => bool` — _(no doc comment)_
- `function matchChain(n: Node*, c: Compound*) => bool` — _(no doc comment)_

## Css/MediaQuery

- `struct MVal` — _(no doc comment)_
- `function mediaNumber(s: char*, out: MVal*) => void` — _(no doc comment)_
- `function mediaCompare(op: int, a: float, b: float) => bool` — _(no doc comment)_
- `function mediaFeature(inner0: char*) => bool` — _(no doc comment)_
- `function mediaQueryOne(q: char*) => bool` — _(no doc comment)_
- `function mediaMatches(cond: char*) => bool` — _(no doc comment)_

## Css/Misc

- `function applyPropMisc(st: Style*, name: char*, v: char*, ctx: CssCtx*, isFs: bool) => int` — _(no doc comment)_

## Css/Notes

- `function freeStyleNotes(s0: StyleNote*) => void` — _(no doc comment)_
- `function noteAdd(n: Node*, prop: char*, value: char*, source: int, status: int, selector: char*) => void` — _(no doc comment)_
- `function displayName(d: int) => char*` — _(no doc comment)_
- `function noteTagDefaults(n: Node*) => void` — _(no doc comment)_
- `function propCovers(later: char*, earlier: char*) => bool` — _(no doc comment)_
- `function noteResolveOverrides(n: Node*) => void` — _(no doc comment)_

## Css/Paint

- `function lightDarkFirst(tok: char*) => char*` — _(no doc comment)_
- `function cssUrlArg(tok: char*) => char*` — _(no doc comment)_
- `function bgPosTok(tok: char*, fallback: float) => float` — _(no doc comment)_
- `function gradSet(st: Style*, i: int, c: u32, p: float) => void` — _(no doc comment)_
- `function gradColor(st: Style*, i: int) => u32` — _(no doc comment)_
- `function gradPos(st: Style*, i: int) => float` — _(no doc comment)_
- `function gradParse(tok: char*, ctx: CssCtx*, st: Style*) => int` — _(no doc comment)_
- `function applyBoxShadow(st: Style*, v: char*, ctx: CssCtx*) => int` — _(no doc comment)_
- `function applyTextShadow(st: Style*, v: char*, ctx: CssCtx*) => int` — _(no doc comment)_
- `function applyPropPaint(st: Style*, name: char*, v: char*, ctx: CssCtx*, isFs: bool) => int` — _(no doc comment)_

## Css/Property

- `function applyProp(st: Style*, name: char*, v: char*, ctx: CssCtx*, pass: int) => int` — _(no doc comment)_
- `function cssSupportedProps() => char*` — _(no doc comment)_
- `function cssIsSupported(name: char*) => bool` — _(no doc comment)_

## Css/Pseudo

- `function pseudoExtBit(pn: char*) => int` — _(no doc comment)_
- `function hasSiblingOfType(n: Node*, prev: bool) => bool` — _(no doc comment)_
- `function matchPseudoExt(n: Node*, bits: int) => bool` — _(no doc comment)_

## Css/Selectors

- `function parseCompound(lx: Lex*, sheet: Sheet*) => Compound*` — _(no doc comment)_
- `function parseSelector(text: char*, sheet: Sheet*) => Compound*` — _(no doc comment)_
- `function specOf(c0: Compound*) => int` — _(no doc comment)_
- `function freeCompound(c0: Compound*) => void` — _(no doc comment)_

## Css/State

- `let gRecordStyles: bool = false` — _(no doc comment)_
- `function cssSetRecord(on: bool) => void` — _(no doc comment)_
- `let gSawImportant: bool = false` — _(no doc comment)_
- `let gSheetHasVars: bool = false` — _(no doc comment)_
- `let gImportantPass: bool = false` — _(no doc comment)_
- `struct VarScope` — _(no doc comment)_
- `struct AttrList` — _(no doc comment)_
- `let gScope: VarScope* = nullptr` — _(no doc comment)_
- `let gCascadeDepth: int = 0` — _(no doc comment)_
- `let gMediaW: float = 1280.0` — _(no doc comment)_
- `let gMediaH: float = 800.0` — _(no doc comment)_
- `let gMediaDark: bool = true` — _(no doc comment)_
- `let gMediaDpr: float = 1.0` — _(no doc comment)_
- `function cssSetMedia(w: float, h: float, dark: bool) => void` — _(no doc comment)_

## Css/Strings

- `function containsStr(h: char*, needle: char*) => bool` — _(no doc comment)_
- `function trimDup(s: char*, from: int, to: int) => char*` — _(no doc comment)_
- `function firstToken(v: char*) => char*` — _(no doc comment)_
- `function readIdent(lx: Lex*) => char*` — _(no doc comment)_
- `function skipBalanced(lx: Lex*) => void` — _(no doc comment)_
- `function skipCssWs(lx: Lex*) => void` — _(no doc comment)_
- `function nthToken(v: char*, idx: int) => char*` — _(no doc comment)_

## Css/StyleSheet

- `function sheetAdd(sheet: Sheet*, sel: Compound*, decls: Attr*) => void` — _(no doc comment)_
- `function sheetAddSel(sheet: Sheet*, sel: Compound*, decls: Attr*, selText: char*) => void` — _(no doc comment)_
- `function sheetClear(sheet: Sheet*) => void` — _(no doc comment)_
- `function scanCssBlock(css: char*, lx: Lex*) => void` — _(no doc comment)_
- `function sheetParse(sheet: Sheet*, css: char*) => void` — _(no doc comment)_
- `struct NestIt` — _(no doc comment)_
- `function cssSkipTrivia(s: char*, i: int) => int` — _(no doc comment)_
- `function cssHasNested(s: char*) => bool` — _(no doc comment)_
- `function nestDecls(s: char*) => char*` — _(no doc comment)_
- `function nestNext(s: char*, it: NestIt*) => void` — _(no doc comment)_
- `function listItem(s: char*, idx: int) => char*` — _(no doc comment)_
- `function nestOne(p: char*, c: char*) => char*` — _(no doc comment)_
- `function nestJoin(parent: char*, child: char*) => char*` — _(no doc comment)_
- `function sheetParseBlock(sheet: Sheet*, css: char*, depth: int) => void` — _(no doc comment)_

## Css/Supports

- `function supportsDecl(inner: char*) => bool` — _(no doc comment)_
- `function supportsMatches(cond: char*) => bool` — _(no doc comment)_

## Css/Text

- `function applyPropText(st: Style*, name: char*, v: char*, ctx: CssCtx*, isFs: bool) => int` — _(no doc comment)_

## Css/Var

- `function isCustomName(nm: char*) => bool` — _(no doc comment)_
- `function declsHaveCustom(a0: Attr*) => bool` — _(no doc comment)_
- `function attrListAdd(l: AttrList*, name: char*, value: char*) => void` — _(no doc comment)_
- `function varAddCustom(decls: Attr*, l: AttrList*) => void` — _(no doc comment)_
- `function varCollect(n: Node*, sheet: Sheet*, l: AttrList*) => void` — _(no doc comment)_
- `function varLookup(name: char*) => char*` — _(no doc comment)_
- `function varSubstDepth(text: char*, depth: int) => char*` — _(no doc comment)_
- `function varPush(n: Node*, sheet: Sheet*) => bool` — _(no doc comment)_
- `function varPop() => void` — _(no doc comment)_
- `function varChain(n: Node*, sheet: Sheet*) => VarScope*` — _(no doc comment)_
- `function varFreeChain(s0: VarScope*) => void` — _(no doc comment)_

## Css/Wide

- `function isCssWide(v: char*) => bool` — _(no doc comment)_
- `function cssIsInheritedProp(name: char*) => bool` — _(no doc comment)_
- `function copyCssProp(d: Style*, s: Style*, name: char*) => bool` — _(no doc comment)_
- `function applyCssWide(st: Style*, name: char*, v: char*, ctx: CssCtx*) => int` — _(no doc comment)_

## Events

- `function hitSkip(p: Node*, c: Node*) => bool` — _(no doc comment)_
- `function isPositioned(c: Node*) => bool` — _(no doc comment)_
- `function hitChildren(n: Node*, x: float, y: float, ox: float, oy: float) => Node*` — _(no doc comment)_
- `function hitNode(n: Node*, x: float, y: float, ox: float, oy: float) => Node*` — _(no doc comment)_
- `function elementOf(n: Node*) => Node*` — _(no doc comment)_
- `function isFocusable(n: Node*) => bool` — _(no doc comment)_
- `function resetFlags(n: Node*) => void` — _(no doc comment)_
- `function scrollOffX(n: Node*) => float` — _(no doc comment)_
- `function scrollOffY(n: Node*) => float` — _(no doc comment)_
- `function hasScrollbar(n: Node*) => bool` — _(no doc comment)_
- `function scrollbarAt(from: Node*, mx: float, my: float) => Node*` — _(no doc comment)_
- `function cursorKindOf(n: Node*) => int` — _(no doc comment)_
- `function hTrackLen(n: Node*) => float` — _(no doc comment)_
- `function hasHBar(n: Node*) => bool` — _(no doc comment)_
- `function hbarAt(from: Node*, mx: float, my: float) => Node*` — _(no doc comment)_
- `function treeHas(n: Node*, target: Node*) => bool` — _(no doc comment)_
- `struct Events` — _(no doc comment)_
- `Events.win: C.Win* = nullptr` — _(no doc comment)_
- `Events.sbH: bool = false` — _(no doc comment)_
- `Events.cursor: int = 0` — _(no doc comment)_
- `Events.sbN: Node* = nullptr` — _(no doc comment)_
- `Events.sbGrab: float = 0.0` — _(no doc comment)_
- `Events.hot: Node* = nullptr` — _(no doc comment)_
- `Events.down: Node* = nullptr` — _(no doc comment)_
- `Events.focus: Node* = nullptr` — _(no doc comment)_
- `Events.q: Event* = nullptr` — _(no doc comment)_
- `Events.dPending: int = 0` — _(no doc comment)_
- `Events.root: Node* = nullptr` — _(no doc comment)_
- `Events.pop: Popup` — _(no doc comment)_
- `Events.sel: Selection` — _(no doc comment)_
- `Events.ctx: CtxMenu` — _(no doc comment)_
- `Events.viewW: float = 0.0` — _(no doc comment)_
- `Events.init(win: C.Win*, pen: C.Pen2D*) => void` — _(no doc comment)_
- `Events.handlerOf(n: Node*, kind: int) => Handler*` — _(no doc comment)_
- `Events.invoke(h: Handler*, n: Node*, ev: Event*) => void` — _(no doc comment)_
- `Events.modsNow() => int` — _(no doc comment)_
- `Events.dispatch() => void` — _(no doc comment)_
- `Events.push(kind: int, node: Node*) => Event*` — _(no doc comment)_
- `Events.poll(out: Event*) => bool` — _(no doc comment)_
- `Events.clearQueue() => void` — _(no doc comment)_
- `Events.setFocus(n: Node*) => void` — _(no doc comment)_
- `Events.niValidate(root: Node*) => void` — _(no doc comment)_
- `Events.niEdited(n: Node*) => void` — _(no doc comment)_
- `Events.niType() => void` — _(no doc comment)_
- `Events.niKey(k: int) => void` — _(no doc comment)_
- `Events.begin(root: Node*) => void` — _(no doc comment)_
- `Events.markClicked(n: Node*) => void` — _(no doc comment)_
- `Events.formOf(n: Node*) => Node*` — _(no doc comment)_
- `Events.radioUncheck(n: Node*, keep: Node*, name: char*) => void` — _(no doc comment)_
- `Events.scan(n: Node*) => void` — _(no doc comment)_
- `Events.clickElement(t: Node*) => void` — _(no doc comment)_
- `Events.labelActivate(l: Node*) => void` — _(no doc comment)_
- `Events.firstControl(n: Node*) => Node*` — _(no doc comment)_
- `Events.update(root: Node*, usesPseudo: bool) => void` — _(no doc comment)_
- `Events.textFocused() => bool` — _(no doc comment)_
- `Events.copySelection(root: Node*) => void` — _(no doc comment)_
- `Events.ctxClose(root: Node*) => void` — _(no doc comment)_
- `Events.ctxRun(root: Node*, row: int) => void` — _(no doc comment)_
- `Events.selKey(root: Node*, k: int) => bool` — _(no doc comment)_
- `Events.selMouse(root: Node*, mx: float, my: float, inside: bool) => void` — _(no doc comment)_
- `Events.kbHeld() => bool` — _(no doc comment)_
- `Events.popOpen(sel: Node*) => void` — _(no doc comment)_
- `Events.popClose() => void` — _(no doc comment)_
- `Events.popToggle(sel: Node*) => void` — _(no doc comment)_
- `Events.popCommit(i: int) => void` — _(no doc comment)_
- `Events.popValidate(root: Node*) => void` — _(no doc comment)_
- `Events.popMouse(mx: float, my: float, target: Node*, inside: bool) => void` — _(no doc comment)_
- `Events.popKey(k: int) => void` — _(no doc comment)_
- `Events.popKeyClosed(k: int) => bool` — _(no doc comment)_
- `Events.grabBar(mx: float, my: float) => void` — _(no doc comment)_
- `Events.dragBar(mx: float, my: float) => void` — _(no doc comment)_
- `Events.wheelX(dx: float) => bool` — _(no doc comment)_
- `Events.wheel(dy: float) => bool` — _(no doc comment)_

## Gui

- `struct GuiBackend` — _(no doc comment)_
- `GuiBackend.pen: C.Pen2D* = nullptr` — _(no doc comment)_
- `GuiBackend.buf: char* = nullptr` — _(no doc comment)_
- `GuiBackend.clipDepth: int = 0` — _(no doc comment)_
- `GuiBackend.init(pen: C.Pen2D*) => void` — _(no doc comment)_
- `GuiBackend.ensure(n: int) => void` — _(no doc comment)_
- `GuiBackend.rect(x: float, y: float, w: float, h: float, color: u32) => void` — _(no doc comment)_
- `GuiBackend.rrect(x: float, y: float, w: float, h: float, r: float, color: u32) => void` — _(no doc comment)_
- `GuiBackend.run(dl: DisplayList*, m: Metrics*) => void` — _(no doc comment)_

## Measure

- `struct Measure` — _(no doc comment)_
- `Measure.pen: C.Pen2D* = nullptr` — _(no doc comment)_
- `Measure.m: Metrics* = nullptr` — _(no doc comment)_
- `Measure.advance(px: float) => float` — _(no doc comment)_
- `Measure.runWidth(n: int, px: float) => float` — _(no doc comment)_
- `Measure.textWidth(s: char*, px: float) => float` — _(no doc comment)_
- `Measure.lineHeight(px: float) => float` — _(no doc comment)_

## Paint

- `struct DisplayList` — _(no doc comment)_
- `DisplayList.cmds: Cmd* = nullptr` — _(no doc comment)_
- `DisplayList.clear() => void` — _(no doc comment)_
- `DisplayList.add(op: int) => Cmd*` — _(no doc comment)_
- `DisplayList.free() => void` — _(no doc comment)_
- `function markerText(buf: char*, style: int, idx: int) => int` — _(no doc comment)_
- `function sbBarW() => float` — _(no doc comment)_
- `function sbMinThumb() => float` — _(no doc comment)_
- `function sbThumbLen(ch: float, sm: float, minLen: float) => float` — _(no doc comment)_
- `function contentRight(n: Node*) => float` — _(no doc comment)_
- `struct Painter` — _(no doc comment)_
- `Painter.dl: DisplayList* = nullptr` — _(no doc comment)_
- `Painter.pop: Popup* = nullptr` — _(no doc comment)_
- `Painter.sel: Selection* = nullptr` — _(no doc comment)_
- `Painter.ctx: CtxMenu* = nullptr` — _(no doc comment)_
- `Painter.fill(x: float, y: float, w: float, h: float, color: u32) => void` — _(no doc comment)_
- `Painter.fillR(x: float, y: float, w: float, h: float, color: u32, radius: float) => void` — _(no doc comment)_
- `Painter.fillR4(x: float, y: float, w: float, h: float, color: u32, tl: float, tr: float, br: float, bl: float) => void` — _(no doc comment)_
- `Painter.text(x: float, y: float, s: char*, from: int, len: int, size: float, color: u32, flags: int) => void` — _(no doc comment)_
- `Painter.gradSeg(horiz: bool, rev: bool, x: float, y: float, w: float, h: float, t0: float, t1: float, ca: u32, cb: u32, op: float) => void` — _(no doc comment)_
- `Painter.paintGradient(st: Style*, x: float, y: float, w: float, h: float, op: float) => void` — _(no doc comment)_
- `Painter.skipChild(p: Node*, c: Node*) => bool` — _(no doc comment)_
- `Painter.paint(root: Node*) => void` — _(no doc comment)_
- `Painter.paintCtx() => void` — _(no doc comment)_
- `Painter.paintPopup() => void` — _(no doc comment)_
- `Painter.paintText(n: Node*, ox: float, oy: float, op: float) => void` — _(no doc comment)_
- `Painter.paintInput(n: Node*, x: float, y: float, op: float) => void` — _(no doc comment)_
- `Painter.paintControl(n: Node*, x: float, y: float, op: float) => void` — _(no doc comment)_
- `Painter.paintBgImage(n: Node*, x: float, y: float, op: float) => void` — _(no doc comment)_
- `Painter.fillBox(st: Style*, x: float, y: float, w: float, h: float, color: u32, rad: float) => void` — _(no doc comment)_
- `Painter.paintNode(n: Node*, ox: float, oy: float, op0: float) => void` — _(no doc comment)_
- `Painter.paintChildren(n: Node*, ox: float, oy: float, op: float) => void` — _(no doc comment)_

## Popup

- `let POP_MAXROWS: int = 10` — _(no doc comment)_
- `struct Popup` — _(no doc comment)_
- `Popup.owner: Node* = nullptr` — _(no doc comment)_
- `Popup.hover: int = 0` — _(no doc comment)_
- `Popup.top: int = 0` — _(no doc comment)_
- `Popup.count: int = 0` — _(no doc comment)_
- `Popup.rows: int = 0` — _(no doc comment)_
- `Popup.x: float = 0.0` — _(no doc comment)_
- `Popup.rowH: float = 0.0` — _(no doc comment)_
- `Popup.ax: float = 0.0` — _(no doc comment)_
- `Popup.lastX: float = 0.0` — _(no doc comment)_
- `Popup.grab: bool = false` — _(no doc comment)_
- `Popup.reset() => void` — _(no doc comment)_
- `Popup.isOpen() => bool` — _(no doc comment)_
- `Popup.open(sel: Node*, viewW: float, viewH: float, mx: float, my: float) => void` — _(no doc comment)_
- `Popup.close() => void` — _(no doc comment)_
- `Popup.contains(mx: float, my: float) => bool` — _(no doc comment)_
- `Popup.rowAt(mx: float, my: float) => int` — _(no doc comment)_
- `Popup.rowY(i: int) => float` — _(no doc comment)_
- `Popup.isVisible(i: int) => bool` — _(no doc comment)_
- `Popup.disabledAt(i: int) => bool` — _(no doc comment)_
- `Popup.reveal(i: int) => void` — _(no doc comment)_
- `Popup.clampTop() => void` — _(no doc comment)_
- `Popup.scroll(dy: float) => void` — _(no doc comment)_
- `Popup.touch() => void` — _(no doc comment)_
- `Popup.setHover(i: int) => void` — _(no doc comment)_
- `Popup.hasThumb() => bool` — _(no doc comment)_
- `Popup.thumbLen() => float` — _(no doc comment)_
- `Popup.thumbPos() => float` — _(no doc comment)_

## Root

- `struct Ui` — _(no doc comment)_
- `Ui.win: C.Win* = nullptr` — _(no doc comment)_
- `Ui.rootNode: Node* = nullptr` — _(no doc comment)_
- `Ui.m: Metrics` — _(no doc comment)_
- `Ui.lay: Layout` — _(no doc comment)_
- `Ui.gui: GuiBackend` — _(no doc comment)_
- `Ui.backend: int = 0` — _(no doc comment)_
- `Ui.vw: float = 0.0` — _(no doc comment)_
- `Ui.fillWindow: bool = true` — _(no doc comment)_
- `Ui.themeFg: u32 = 0` — _(no doc comment)_
- `Ui.ready: bool = false` — _(no doc comment)_
- `Ui.recordStyles: bool = false` — _(no doc comment)_
- `Ui.wire() => void` — _(no doc comment)_
- `Ui.init(win: C.Win*) => bool` — _(no doc comment)_
- `Ui.initTui(cols: int, rows: int) => bool` — _(no doc comment)_
- `Ui.root() => Node*` — _(no doc comment)_
- `Ui.setRecordStyles(on: bool) => void` — _(no doc comment)_
- `Ui.addCss(css: char*) => void` — _(no doc comment)_
- `Ui.clearCss() => void` — _(no doc comment)_
- `Ui.setTheme(fg: u32, bg: u32) => void` — _(no doc comment)_
- `Ui.poll(out: Event*) => bool` — _(no doc comment)_
- `Ui.dispatch() => void` — _(no doc comment)_
- `Ui.wheel(dy: float) => bool` — _(no doc comment)_
- `Ui.wheelX(dx: float) => bool` — _(no doc comment)_
- `Ui.focused() => Node*` — _(no doc comment)_
- `Ui.hovered() => Node*` — _(no doc comment)_
- `Ui.frame() => void` — _(no doc comment)_
- `Ui.tuiText() => char*` — _(no doc comment)_
- `Ui.destroy() => void` — _(no doc comment)_

## Selection

- `let SEL_BIG: int = 1000000000` — _(no doc comment)_
- `let SEL_COLOR: u32 = 0x5B8DEF70` — _(no doc comment)_
- `function isWordCh(c: int) => bool` — _(no doc comment)_
- `struct Selection` — _(no doc comment)_
- `Selection.an: Node* = nullptr` — _(no doc comment)_
- `Selection.fn: Node* = nullptr` — _(no doc comment)_
- `Selection.dragging: bool = false` — _(no doc comment)_
- `Selection.px: float = 0.0` — _(no doc comment)_
- `Selection.pn: Node* = nullptr` — _(no doc comment)_
- `Selection.cur: Node* = nullptr` — _(no doc comment)_
- `Selection.ns: int = 0` — _(no doc comment)_
- `Selection.lo: int = 0` — _(no doc comment)_
- `Selection.out: char* = nullptr` — _(no doc comment)_
- `Selection.reset() => void` — _(no doc comment)_
- `Selection.clear() => void` — _(no doc comment)_
- `Selection.active() => bool` — _(no doc comment)_
- `Selection.walkStart() => void` — _(no doc comment)_
- `Selection.enterNode(n: Node*) => void` — _(no doc comment)_
- `Selection.frag(n: Node*, f: Frag*) => bool` — _(no doc comment)_
- `Selection.pick(root: Node*, mx: float, my: float) => bool` — _(no doc comment)_
- `Selection.wordAt(n: Node*, off: int) => void` — _(no doc comment)_
- `Selection.append(n: Node*, f: Frag*, piece: char*) => void` — _(no doc comment)_
- `function selCollect(n: Node*, s: Selection*) => void` — _(no doc comment)_
- `function selectedText(root: Node*, s: Selection*) => char*` — _(no doc comment)_
- `function firstText(n: Node*) => Node*` — _(no doc comment)_
- `function lastText(n: Node*) => Node*` — _(no doc comment)_
- `function selectAllText(root: Node*, s: Selection*) => void` — _(no doc comment)_
- `let CTX_COUNT: int = 2` — _(no doc comment)_
- `function ctxLabel(i: int) => char*` — _(no doc comment)_
- `struct CtxMenu` — _(no doc comment)_
- `CtxMenu.isOn: bool = false` — _(no doc comment)_
- `CtxMenu.x: float = 0.0` — _(no doc comment)_
- `CtxMenu.rowH: float = 26.0` — _(no doc comment)_
- `CtxMenu.grab: bool = false` — _(no doc comment)_
- `CtxMenu.reset() => void` — _(no doc comment)_
- `CtxMenu.isOpen() => bool` — _(no doc comment)_
- `CtxMenu.show(mx: float, my: float, vw: float, vh: float) => void` — _(no doc comment)_
- `CtxMenu.close() => void` — _(no doc comment)_
- `CtxMenu.contains(mx: float, my: float) => bool` — _(no doc comment)_
- `CtxMenu.rowAt(mx: float, my: float) => int` — _(no doc comment)_

## Tags

- `function tagSet(r: TagRow*, kind: int, disp: int, spec: int, ctl: int) => void` — _(no doc comment)_
- `function tagBlock(r: TagRow*, spec: int) => void` — _(no doc comment)_
- `function tagInline(r: TagRow*, spec: int) => void` — _(no doc comment)_
- `function tagHeading(r: TagRow*, scale: float, margin: float) => void` — _(no doc comment)_
- `function tagLookup(name: char*, r: TagRow*) => bool` — _(no doc comment)_
- `function inputTypeOf(t: char*) => int` — _(no doc comment)_
- `function ctlOfInput(it: int) => int` — _(no doc comment)_

## TitleBar

- `let TB_MARGIN: int = 6` — _(no doc comment)_
- `let TB_MIN_W: int = 400` — _(no doc comment)_
- `let TB_MIN_H: int = 300` — _(no doc comment)_
- `let TB_LEFT: int = 1` — _(no doc comment)_
- `struct TitleBar` — _(no doc comment)_
- `TitleBar.ui: Ui* = nullptr` — _(no doc comment)_
- `TitleBar.node: Node* = nullptr` — _(no doc comment)_
- `TitleBar.minB: Node* = nullptr` — _(no doc comment)_
- `TitleBar.moving: bool = false` — _(no doc comment)_
- `TitleBar.mobile: bool = false` — _(no doc comment)_
- `TitleBar.edges: int = 0` — _(no doc comment)_
- `TitleBar.grabX: int = 0` — _(no doc comment)_
- `TitleBar.startX: int = 0` — _(no doc comment)_
- `TitleBar.startCX: int = 0` — _(no doc comment)_
- `TitleBar.init(ui: Ui*, win: C.Win*, root: Node*, text: char*) => void` — _(no doc comment)_
- `TitleBar.setMobile(on: bool) => void` — _(no doc comment)_
- `TitleBar.height() => int` — _(no doc comment)_
- `TitleBar.toggleMax() => void` — _(no doc comment)_
- `TitleBar.overDragArea() => bool` — _(no doc comment)_
- `TitleBar.edgesAt(cx: int, cy: int) => int` — _(no doc comment)_
- `TitleBar.resize(cx: int, cy: int) => void` — _(no doc comment)_
- `TitleBar.update() => void` — _(no doc comment)_

## Tree

- `struct Node` — _(no doc comment)_
- `Node.kind: int = 0` — _(no doc comment)_
- `Node.tag: char* = nullptr` — _(no doc comment)_
- `Node.row: TagRow` — _(no doc comment)_
- `Node.parent: Node* = nullptr` — _(no doc comment)_
- `Node.next: Node* = nullptr` — _(no doc comment)_
- `Node.text: char* = nullptr` — _(no doc comment)_
- `Node.ownsText: bool = false` — _(no doc comment)_
- `Node.ctext: char* = nullptr` — _(no doc comment)_
- `Node.id: char* = nullptr` — _(no doc comment)_
- `Node.st: Style` — _(no doc comment)_
- `Node.frags: Frag* = nullptr` — _(no doc comment)_
- `Node.styleNotes: StyleNote* = nullptr` — _(no doc comment)_
- `Node.forceW: float = 0.0` — _(no doc comment)_
- `Node.rowNext: Node* = nullptr` — _(no doc comment)_
- `Node.fbase: float = 0.0` — _(no doc comment)_
- `Node.scrollX: float = 0.0` — _(no doc comment)_
- `Node.contentW: float = 0.0` — _(no doc comment)_
- `Node.hover: bool = false` — _(no doc comment)_
- `Node.checked: bool = false` — _(no doc comment)_
- `Node.dirtyStyle: bool = false` — _(no doc comment)_
- `Node.ctl: int = 0` — _(no doc comment)_
- `Node.wd: C.Widget* = nullptr` — _(no doc comment)_
- `Node.value: float = 0.0` — _(no doc comment)_
- `Node.pressed: bool = false` — _(no doc comment)_
- `Node.valueDirty: bool = false` — _(no doc comment)_
- `Node.selIndex: int = 0` — _(no doc comment)_
- `Node.caret: int = 0` — _(no doc comment)_
- `Node.bgImgId: int = 0` — _(no doc comment)_
- `Node.imgId: int = 0` — _(no doc comment)_
- `Node.gap: float = 0.0` — _(no doc comment)_
- `Node.tabIndex: int = 0` — _(no doc comment)_
- `Node.userData: void* = nullptr` — _(no doc comment)_
- `Node.onClick: Handler` — _(no doc comment)_
- `Node.onChange: Handler` — _(no doc comment)_
- `Node.initCommon() => void` — _(no doc comment)_
- `Node.initTag(name: char*) => void` — _(no doc comment)_
- `Node.initText(s: char*) => void` — _(no doc comment)_
- `Node.isElement() => bool` — _(no doc comment)_
- `Node.markPaint() => void` — _(no doc comment)_
- `Node.markLayout() => void` — _(no doc comment)_
- `Node.markStyle() => void` — _(no doc comment)_
- `Node.dirty() => void` — _(no doc comment)_
- `Node.detach() => void` — _(no doc comment)_
- `Node.append(c: Node*) => void` — _(no doc comment)_
- `Node.insertBefore(c: Node*, ref: Node*) => void` — _(no doc comment)_
- `Node.remove() => void` — _(no doc comment)_
- `Node.destroy() => void` — _(no doc comment)_
- `Node.release() => void` — _(no doc comment)_
- `Node.clearFrags() => void` — _(no doc comment)_
- `Node.newChild(name: char*) => Node*` — _(no doc comment)_
- `Node.addText(s: char*) => Node*` — _(no doc comment)_
- `Node.firstEl() => Node*` — _(no doc comment)_
- `Node.nextEl() => Node*` — _(no doc comment)_
- `Node.prevEl() => Node*` — _(no doc comment)_
- `Node.contains(o: Node*) => bool` — _(no doc comment)_
- `Node.findId(want: char*) => Node*` — _(no doc comment)_
- `Node.findTag(want: char*) => Node*` — _(no doc comment)_
- `Node.hasClass(c: char*) => bool` — _(no doc comment)_
- `Node.getAttr(name: char*) => char*` — _(no doc comment)_
- `Node.hasAttr(name: char*) => bool` — _(no doc comment)_
- `Node.setAttr(name: char*, value: char*) => void` — _(no doc comment)_
- `Node.removeAttr(name: char*) => void` — _(no doc comment)_
- `Node.attrChanged(name: char*, value: char*) => void` — _(no doc comment)_
- `Node.setInputType(t: char*) => void` — _(no doc comment)_
- `Node.setText(s: char*) => void` — _(no doc comment)_
- `Node.setValue(s: char*) => void` — _(no doc comment)_
- `Node.getValue() => char*` — _(no doc comment)_
- `Node.setChecked(b: bool) => void` — _(no doc comment)_
- `Node.setRange(lo: float, hi: float, v: float) => void` — _(no doc comment)_
- `Node.setDisabled(b: bool) => void` — _(no doc comment)_
- `Node.style(css: char*) => Node*` — _(no doc comment)_
- `Node.setStyle(css: char*) => void` — _(no doc comment)_
- `Node.optionCount() => int` — _(no doc comment)_
- `Node.optionAt(i: int) => Node*` — _(no doc comment)_
- `Node.selectedValue() => char*` — _(no doc comment)_
- `Node.setSelected(i: int) => void` — _(no doc comment)_
- `Node.scrollMax() => float` — _(no doc comment)_
- `Node.scrollMaxX() => float` — _(no doc comment)_
- `Node.scrollTo(x: float, y: float) => void` — _(no doc comment)_
- `Node.scrollBy(dy: float) => void` — _(no doc comment)_
- `Node.scrollByX(dx: float) => void` — _(no doc comment)_
- `Node.on(kind: int, fn: void*, user: void*) => void` — _(no doc comment)_
- `struct Event` — _(no doc comment)_
- `Event.kind: int = 0` — _(no doc comment)_
- `Event.key: int = 0` — _(no doc comment)_
- `Event.mods: int = 0` — _(no doc comment)_
- `Event.cur: Node* = nullptr` — _(no doc comment)_
- `function createByTag(name: char*) => Node*` — _(no doc comment)_
- `function createText(s: char*) => Node*` — _(no doc comment)_

## Tree/Api

- `Node.tagged(name: char*) => Node*` — _(no doc comment)_
- `Node.panel() => Node*` — _(no doc comment)_
- `Node.row() => Node*` — _(no doc comment)_
- `Node.column() => Node*` — _(no doc comment)_
- `Node.box() => Node*` — _(no doc comment)_
- `Node.spacer(g: float) => Node*` — _(no doc comment)_
- `Node.separator() => Node*` — _(no doc comment)_
- `Node.label(s: char*) => Node*` — _(no doc comment)_
- `Node.heading(level: int, s: char*) => Node*` — _(no doc comment)_
- `Node.paragraph(s: char*) => Node*` — _(no doc comment)_
- `Node.link(s: char*, href: char*) => Node*` — _(no doc comment)_
- `Node.image(id: int, w: float, h: float) => Node*` — _(no doc comment)_
- `Node.button(s: char*) => Node*` — _(no doc comment)_
- `Node.input() => Node*` — _(no doc comment)_
- `Node.password() => Node*` — _(no doc comment)_
- `Node.checkbox(s: char*) => Node*` — _(no doc comment)_
- `Node.radio(group: char*, s: char*) => Node*` — _(no doc comment)_
- `Node.range(lo: float, hi: float) => Node*` — _(no doc comment)_
- `Node.progress(v: float) => Node*` — _(no doc comment)_
- `Node.meter(lo: float, hi: float, v: float) => Node*` — _(no doc comment)_
- `Node.select(options: char*) => Node*` — _(no doc comment)_
- `Node.details(summary: char*) => Node*` — _(no doc comment)_
- `Node.dialog() => Node*` — _(no doc comment)_
- `Node.show() => void` — _(no doc comment)_
- `Node.hide() => void` — _(no doc comment)_

## Tui

- `function tuiBlend(under: u32, over: u32) => u32` — _(no doc comment)_
- `struct TuiBackend` — _(no doc comment)_
- `TuiBackend.cols: int = 0` — _(no doc comment)_
- `TuiBackend.ch: char* = nullptr` — _(no doc comment)_
- `TuiBackend.out: char* = nullptr` — _(no doc comment)_
- `TuiBackend.clipStack: int* = nullptr` — _(no doc comment)_
- `TuiBackend.cx0: int = 0` — _(no doc comment)_
- `TuiBackend.mk: char* = nullptr` — _(no doc comment)_
- `TuiBackend.init(cols: int, rows: int) => void` — _(no doc comment)_
- `TuiBackend.clear(bgColor: u32) => void` — _(no doc comment)_
- `TuiBackend.cell(col: int, row: int, c: int, fgc: u32, attr: int) => void` — _(no doc comment)_
- `TuiBackend.fillCells(x0: int, y0: int, x1: int, y1: int, color: u32) => void` — _(no doc comment)_
- `TuiBackend.run(dl: DisplayList*, m: Metrics*) => void` — _(no doc comment)_
- `TuiBackend.putc(c: int) => void` — _(no doc comment)_
- `TuiBackend.puts(s: char*) => void` — _(no doc comment)_
- `TuiBackend.putInt(v: int) => void` — _(no doc comment)_
- `TuiBackend.sgr(fgc: u32, bgc: u32, attr: int) => void` — _(no doc comment)_
- `TuiBackend.frameText() => char*` — _(no doc comment)_
- `TuiBackend.plainText() => char*` — _(no doc comment)_
- `TuiBackend.destroy() => void` — _(no doc comment)_

## Types

- `struct Metrics` — _(no doc comment)_
- `Metrics.cellW: float = 8.0` — _(no doc comment)_
- `Metrics.unit: float = 1.0` — _(no doc comment)_
- `struct Len` — _(no doc comment)_
- `function lenSet(l: Len*, u: int, v: float) => void` — _(no doc comment)_
- `struct Style` — _(no doc comment)_
- `Style.display: int = 0` — _(no doc comment)_
- `Style.color: u32 = 0` — _(no doc comment)_
- `Style.fontPx: float = 16.0` — _(no doc comment)_
- `Style.bold: bool = false` — _(no doc comment)_
- `Style.textAlign: int = 0` — _(no doc comment)_
- `Style.whiteSpace: int = 0` — _(no doc comment)_
- `Style.width: Len` — _(no doc comment)_
- `Style.mt: Len` — _(no doc comment)_
- `Style.pt: Len` — _(no doc comment)_
- `Style.bt: float = 0.0` — _(no doc comment)_
- `Style.radius: float = 0.0` — _(no doc comment)_
- `Style.fInv: bool = false` — _(no doc comment)_
- `Style.rmix: bool = false` — _(no doc comment)_
- `Style.boxSizing: int = 0` — _(no doc comment)_
- `Style.bgUrl: char* = nullptr` — _(no doc comment)_
- `Style.objFit: int = 0` — _(no doc comment)_
- `Style.bgOver: bool = false` — _(no doc comment)_
- `Style.aspect: float = 0.0` — _(no doc comment)_
- `Style.shOn: bool = false` — _(no doc comment)_
- `Style.shX: float = 0.0` — _(no doc comment)_
- `Style.opacity: float = 1.0` — _(no doc comment)_
- `Style.top: Len` — _(no doc comment)_
- `Style.flexDir: int = 0` — _(no doc comment)_
- `Style.gap: float = 0.0` — _(no doc comment)_
- `Style.gn: int = 0` — _(no doc comment)_
- `Style.gAuto: int = 0` — _(no doc comment)_
- `Style.gcs: int = 0` — _(no doc comment)_
- `Style.g0: Len` — _(no doc comment)_
- `Style.gdN: int = 0` — _(no doc comment)_
- `Style.gdC0: u32 = 0` — _(no doc comment)_
- `Style.tsOn: bool = false` — _(no doc comment)_
- `Style.cursor: int = 0` — _(no doc comment)_
- `Style.reset() => void` — _(no doc comment)_
- `Style.inheritFrom(p: Style*) => void` — _(no doc comment)_
- `struct Box` — _(no doc comment)_
- `Box.x: float = 0.0` — _(no doc comment)_
- `Box.cx: float = 0.0` — _(no doc comment)_
- `Box.ml: float = 0.0` — _(no doc comment)_
- `Box.pl: float = 0.0` — _(no doc comment)_
- `Box.bl: float = 0.0` — _(no doc comment)_
- `Box.autoL: bool = false` — _(no doc comment)_
- `Box.contentH: float = 0.0` — _(no doc comment)_
- `struct Frag` — _(no doc comment)_
- `Frag.x: float = 0.0` — _(no doc comment)_
- `Frag.from: int = 0` — _(no doc comment)_
- `Frag.atom: void* = nullptr` — _(no doc comment)_
- `Frag.next: Frag* = nullptr` — _(no doc comment)_
- `struct Attr` — _(no doc comment)_
- `struct Handler` — _(no doc comment)_
- `struct TagRow` — _(no doc comment)_
- `TagRow.kind: int = 0` — _(no doc comment)_
- `TagRow.scale: float = 1.0` — _(no doc comment)_
- `TagRow.mtEm: float = 0.0` — _(no doc comment)_
- `TagRow.mtPx: float = 0.0` — _(no doc comment)_
- `TagRow.plPx: float = 0.0` — _(no doc comment)_
- `TagRow.bold: bool = false` — _(no doc comment)_
- `TagRow.ws: int = 0` — _(no doc comment)_
- `TagRow.color: u32 = 0` — _(no doc comment)_
- `TagRow.known: bool = true` — _(no doc comment)_
- `struct CssCtx` — _(no doc comment)_
- `CssCtx.unit: float = 1.0` — _(no doc comment)_
- `CssCtx.curPx: float = 16.0` — _(no doc comment)_
- `CssCtx.rootPx: float = 16.0` — _(no doc comment)_
- `CssCtx.vw: float = 0.0` — _(no doc comment)_
- `CssCtx.tui: bool = false` — _(no doc comment)_
- `CssCtx.parent: Style* = nullptr` — _(no doc comment)_
- `struct Compound` — _(no doc comment)_
- `Compound.tag: char* = nullptr` — _(no doc comment)_
- `Compound.cls: char* = nullptr` — _(no doc comment)_
- `Compound.attr: char* = nullptr` — _(no doc comment)_
- `Compound.pseudo: int = 0` — _(no doc comment)_
- `Compound.comb: int = 4` — _(no doc comment)_
- `struct Rule` — _(no doc comment)_
- `Rule.sel: Compound* = nullptr` — _(no doc comment)_
- `Rule.spec: int = 0` — _(no doc comment)_
- `Rule.next: Rule* = nullptr` — _(no doc comment)_
- `Rule.selText: char* = nullptr` — _(no doc comment)_
- `struct StyleNote` — _(no doc comment)_
- `StyleNote.prop: char* = nullptr` — _(no doc comment)_
- `StyleNote.selector: char* = nullptr` — _(no doc comment)_
- `struct Sheet` — _(no doc comment)_
- `Sheet.head: Rule* = nullptr` — _(no doc comment)_
- `Sheet.usesPseudo: bool = false` — _(no doc comment)_
- `struct Cmd` — _(no doc comment)_
- `Cmd.op: int = 0` — _(no doc comment)_
- `Cmd.x: float = 0.0` — _(no doc comment)_
- `Cmd.color: u32 = 0` — _(no doc comment)_
- `Cmd.text: char* = nullptr` — _(no doc comment)_
- `Cmd.size: float = 16.0` — _(no doc comment)_
- `Cmd.bt: float = 0.0` — _(no doc comment)_
- `Cmd.radius: float = 0.0` — _(no doc comment)_
- `Cmd.rtl: float = 0.0` — _(no doc comment)_

## Util

- `function minF(a: float, b: float) => float` — _(no doc comment)_
- `function maxF(a: float, b: float) => float` — _(no doc comment)_
- `function minI(a: int, b: int) => int` — _(no doc comment)_
- `function maxI(a: int, b: int) => int` — _(no doc comment)_
- `function clampF(v: float, lo: float, hi: float) => float` — _(no doc comment)_
- `function lowerC(c: int) => int` — _(no doc comment)_
- `function isSpaceC(c: int) => bool` — _(no doc comment)_
- `function isDigitC(c: int) => bool` — _(no doc comment)_
- `function isNameC(c: int) => bool` — _(no doc comment)_
- `function strLen(s: char*) => int` — _(no doc comment)_
- `function strEq(a: char*, b: char*) => bool` — _(no doc comment)_
- `function strEqI(a: char*, b: char*) => bool` — _(no doc comment)_
- `function eqAtI(s: char*, at: int, p: char*) => bool` — _(no doc comment)_
- `function startsWith(s: char*, p: char*) => bool` — _(no doc comment)_
- `function strDup(s: char*) => char*` — _(no doc comment)_
- `function strLowerDup(s: char*) => char*` — _(no doc comment)_
- `function strSub(s: char*, from: int, n: int) => char*` — _(no doc comment)_
- `function strCat(a: char*, b: char*) => char*` — _(no doc comment)_
- `function strFree(p: char*) => void` — _(no doc comment)_
- `function isBlank(s: char*) => bool` — _(no doc comment)_
- `function inList(name: char*, list: char*) => bool` — _(no doc comment)_
- `function hasToken(list: char*, s: char*, from: int, len: int) => bool` — _(no doc comment)_
- `function hasAllTokens(have: char*, req: char*) => bool` — _(no doc comment)_
- `function fadeColor(c: u32, op: float) => u32` — _(no doc comment)_
- `struct Lex` — _(no doc comment)_
- `Lex.s: char* = nullptr` — _(no doc comment)_
- `Lex.i: int = 0` — _(no doc comment)_
- `Lex.ok: bool = false` — _(no doc comment)_
- `Lex.val: float = 0.0` — _(no doc comment)_
- `Lex.peek() => int` — _(no doc comment)_
- `Lex.skipWs() => void` — _(no doc comment)_
- `Lex.atEnd() => bool` — _(no doc comment)_
- `Lex.number() => float` — _(no doc comment)_
- `Lex.token(buf: char*, cap: int) => bool` — _(no doc comment)_
- `function parseFloatStr(s: char*, def: float) => float` — _(no doc comment)_

