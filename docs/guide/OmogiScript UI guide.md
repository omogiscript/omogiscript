# OmogiScript UI guide

For people and AI assistants writing screens with `standard/1/Ui`. Written from the library source on 22 December 2026 and updated on 24 December 2026; the examples have not been compiled.

## A counter

```
module C = import "standard/1/Canvas.oms";
module UI = import "standard/1/Ui.oms";

let app: C.Canvas;
app.init();
let win = app.createWindow("Counter", 320, 200);
let ui: UI.Ui;
ui.init(win);
ui.addCss(".page { display: flex; flex-direction: column; gap: 8px; padding: 16px; }");

let page: UI.Node* = ui.root().box();
page.setAttr("class", "page");
let shown: UI.Node* = page.label("Count: 0");
let more: UI.Node* = page.button("Add one");
let count: int = 0;

while (app.frame()) {
    ui.frame();
    if (more.pressed) {
        count = count + 1;
        shown.setText(`Count: ${count}`);
    }
    app.present();
}
ui.destroy();
app.quit();
```

`flex-direction` only works together with `display: flex`.

## A full app screen: copy this first

[`examples/programs/ui_app/app.oms`](../../examples/programs/ui_app/app.oms) has a title bar with menus, a sidebar, a toolbar, a card grid, an empty state and a phone layout. **AI assistants: start from it and change it. Do not start from a blank file.**

Mistakes that make a screen look broken or dated:

| Mistake | Do this instead |
| --- | --- |
| A row of text buttons in the title bar | Menus (`UiMenuBar`), with the profile just before the window buttons |
| Controls in a row sit at different heights | `align-items: center` on the row, and a `gap` |
| `setStyle` on a `row()` | It wipes the flex layout. Use `box()` with a class |
| Fixed height with `overflow: hidden` around text | Let text set the height |
| Fixed wide layout | Check 360 px and switch a class below 640 px |
| Gradients, heavy borders, pill shapes everywhere | Flat panels, one accent colour, the tokens below |

## Rules for AI assistants

1. It is a CSS **subset**. Use only what this guide lists, and check the source before using anything else.
2. The built-in theme already styles elements. Write only layout and what differs, with `ui.addCss`. No theme file is needed. Put looks in CSS, not in `node.width`, `node.gap` or `node.padding`. Those fields override CSS.
3. Use one `button` with class `primary` per screen. Also built in: `.ghost`, `.danger`, `.card`, `.muted`, and padding on `main`. `box-sizing` is already `border-box`.
4. Lay out with flex, `gap` and `flex-grow`. Do not calculate positions or widths by hand.
5. Reuse theme classes before adding new ones.

## Language points that affect this code

The language itself is covered in `OMOGISCRIPT_SYNTAX_GUIDE.md`. These matter most here:

- There is no `->`. Use `p.field` on pointers too.
- There is no hoisting. Declare types, then functions, then the code that calls them.
- Import with `module X = import "...";` or `include "..."`.
- A backtick template used inline sits in a rotating 512-byte buffer. Store it with `let` first if something keeps the pointer.

## Built-in theme

Change it with variables: `:root { --accent: #E0603A; --radius: 3px; }`. Others: `--danger`, `--control`, `--control-hover`, `--line`, `--panel`, `--field`, `--muted`. Flex containers have no default gap, so set `gap` on each one. Text boxes and sliders are still Canvas widgets and ignore CSS colours.

## Start a screen

```
module UI = import "standard/1/Ui.oms";
module Th = import "app/theme.oms";

ui.init(win);
ui.setTheme(0xE8ECF8FF, 0x0E1016FF);      // text, background
bar.init(&ui, win, ui.root(), "cerqts");  // first, so it stays on top
Th.apply(&ui);                            // after the bar, to override its styles

let page = ui.root().box();
page.setAttr("class", "page");
let ok = page.button("OK");
ok.setAttr("class", "btn accent");

// every frame
ui.frame();
bar.update();
if (ok.pressed) { /* act */ }
```

## Building the tree

Every method returns the new node.

| Need | Methods |
| --- | --- |
| Containers | `box()`, `row()`, `column()`, `panel()`, `tagged("ul")` |
| Text | `label(s)`, `paragraph(s)`, `heading(level, s)`, `link(s, href)` |
| Controls | `button(s)`, `input()`, `password()`, `checkbox(s)`, `radio(group, s)`, `range(lo, hi)`, `select("A\|B\|C")` |
| Other | `image(id, w, h)`, `progress(v)`, `meter(lo, hi, v)`, `details(s)`, `dialog()`, `separator()`, `spacer(grow)` |
| Change | `setAttr`, `setText`, `setValue`, `getValue`, `setChecked`, `setDisabled`, `remove`, `destroy` |

**Inline style trap.** `row()`, `column()` and `panel()` set `display: flex` as inline style, which beats your class rules. A class cannot hide them or change their direction. `style()` adds inline CSS and `setStyle()` replaces all of it, so `setStyle("")` turns a row back into a plain block. For anything you restyle or hide, use `box()` with a class that sets `display: flex`.

## Events

After `ui.frame()`, read the flags `pressed`, `clicked`, `changed` and `submitted`. They last one frame; `clicked` also bubbles to parents. You can instead loop on `ui.poll(&ev)` or attach `node.on(EV_CLICK, fn, user)`. Call `ui.wantsMouse()` before your canvas uses the mouse.

## Title bar

`bar.init` removes the OS frame. Call `bar.update()` after `ui.frame()` every frame. It gives window dragging, double-click to maximize and edge resizing.

- `bar.content` is the row for your own tools. Mark clickable nodes that are not controls with `data-nodrag`.
- Smallest size: set `bar.minW` and `bar.minH` (default 400 x 300).
- Unsaved work: set `bar.guardClose = true`. The close button then only sets `bar.closeAsked`. Clear it, ask the user, and call `win.close()` if they agree.
- Phones and tablets: `bar.setMobile(true)` hides the caption buttons and turns off moving and resizing.
- Use `bar.height()` rather than a fixed number in layout maths.

## Splitters

A draggable divider between two panes. Needs `include "standard/1/Ui/Controls/Splitter.oms";` in `Ui.oms`.

```
let row = ui.root().row();
row.style("flex-grow: 1; min-height: 0px;");
let side = row.box();
side.width = 220.0;
let split: UI.Splitter;
split.init(&ui, row, side, false, false);   // parent, sized pane, stacked?, pane after divider?
let content = row.box();
content.grow = 1.0;
content.style("min-width: 0px;");

// every frame, after ui.frame()
split.update();
```

For a right or bottom panel, create the other pane, call `init`, create the panel, and pass `true` last. Stacked panes need a column parent. `minSize` and `minRest` default to 120.

## Popup menus

```
let items: char*[2];                 // must stay alive while the menu is open
items[0] = "Rename"; items[1] = "Delete";

// after ui.frame()
if (win.rightPressed()) ui.openMenu(win.mx, win.my, &items[0], 2);
let row: int = ui.menuPicked();      // -1 when nothing was picked
```

Up to 16 rows. `ui.setContextMenu(false)` turns off the built-in Copy / Select all menu. Your `openMenu` call replaces it for that press.

### Submenus and a menu bar

```
let recent: UI.UiMenu; recent.add("Game one", 10);
let file: UI.UiMenu;   file.add("Add game", 1); file.addSub("Recent", &recent);
let view: UI.UiMenu;   view.add("Sort", 2);

let bar: UI.UiMenuBar;
bar.init(&ui, ui.root());
bar.add("File", &file); bar.add("View", &view);

// every frame, after ui.frame()
bar.update();
let id: int = ui.menuPicked();       // the item's id, -1 when nothing was picked
```

`ui.openMenuTree(x, y, &file)` opens the same menu as a popup. Submenus open on hover, up to 3 levels deep.

## Terminal UI

The same node tree can draw to a terminal. Start with `ui.initTui(80, 24)`, call `ui.frame()`, then print `ui.tuiText()`. Keyboard and mouse input are not wired up for the terminal yet.

## Text area, color input and images

- `textarea` is multi-line with soft wrap. `rows` and `cols` set its size. It supports selection, copy, cut, paste, undo and redo, as do text inputs. The wheel scrolls it when the app passes wheel input to `ui.wheel`.
- `<input type="color">` holds `#rrggbb` in `getValue()`. It raises `EV_INPUT` while picking and `EV_CHANGE` when the picker closes.
- `<img src="file.png">` loads PNG, JPG, BMP, TGA, GIF and SVG from disk. Web addresses are not fetched. Set `ui.ev.loadImages = false` if you load images yourself.

## The root element

`flex-direction` needs `display: flex`, as in a browser. For a simple vertical screen, use `let col = ui.root().column();` and add to `col`.

## CSS that works

**Selectors:** tag, `.class`, `#id`, `*`, attributes, comma lists, descendant, `>`, `+`, `~`. Pseudo-classes: `:hover`, `:focus`, `:active`, `:checked`, `:disabled`, `:enabled`, `:not()`, `:nth-child()`, `:first-child`, `:last-child`, `:only-child`, `:empty`, `:first-of-type`, `:last-of-type`, `:link`, `:root`.

**Order:** tag defaults, then rules by specificity and source order, then inline style, then `!important`, then node fields set in code.

| Area | Supported |
| --- | --- |
| Box | `width`, `height`, min and max sizes, `margin`, `padding`, `border`, `border-radius`, `box-sizing`, `aspect-ratio`, `overflow` |
| Flex | `flex`, `flex-direction`, `flex-wrap` (rows only), `flex-grow`, `flex-shrink`, `flex-basis`, `gap`, `justify-content`, `align-items`, `align-self`, auto margins |
| Grid | `grid-template-columns` (px, %, fr, auto), `gap`, `grid-column` |
| Position | `relative`, `absolute`, `fixed`, offsets, `z-index` |
| Ellipsis | `text-overflow: ellipsis` with `overflow: hidden; white-space: nowrap` |
| Text | `color`, `font-size`, `font-weight` (normal or bold), `font-style`, `text-align`, `text-decoration`, `line-height`, `white-space`, `font-family` |
| Paint | `background-color`, `linear-gradient`, background images, `box-shadow`, `text-shadow`, `opacity`, `visibility`, `cursor` |
| Values | px, %, em, rem, vw, vh, pt; hex, `rgb()`, `hsl()`, named colors; `var()`, `calc()`, `min()`, `max()`, `clamp()` |

## What does not work

| Do not use | Do this instead |
| --- | --- |
| `:is()`, `:where()`, `:has()`, `:nth-of-type()`, `::before`, `::after` | Add a class or a real node |
| `calc(100% - 48px)` (mixing % and px) | Flex with `flex-grow`, or `calc(100vh - 48px)` |
| Transitions, animations, `transform` | Style each state directly |
| `letter-spacing`, `text-transform` | Type the text as it should look |
| `float` | Flex or grid |
| `position: sticky` | Keep the header outside the scrolling box |
| `filter` blur, `backdrop-filter` | A solid or translucent background |
| Grid rows, named areas | Nested flex boxes |

Also note:

- `@media` queries are re-evaluated when the window is resized.
- A percentage height needs a parent with a definite height.
- A rounded diagonal gradient is not exact: it follows the nearest axis and ignores `border-radius`.
- File and date inputs are placeholders.

## Design rules

cerqts is a tool, so app screens should feel like Godot or Blender: dense, calm and predictable. For a gallery such as Examples, borrow the card layout and breathing room of the Unreal Engine news section and Airbnb.

| Token | Value |
| --- | --- |
| Window background | `#0E1016` |
| Bar / panel | `#161923` / `#12141C` |
| Control / hover | `#1E2230` / `#2B3148` |
| Border | `#2A2F40` |
| Text / muted | `#E8ECF8` / `#9A9AB0` |
| Accent | `#3563D9` |
| Spacing | 4, 8, 12, 16, 24 |
| Control height | 32 |
| Title bar | 48 |
| Radius | 7 controls, 10 dialogs |

- One accent button per screen or dialog, for the main action.
- Group related controls with 8 between them and separate groups with 16 or more. VLC’s playback bar does this well.
- One area grows (the list or canvas). Sidebars and toolbars have fixed sizes and `flex-shrink: 0`.
- In settings and inspectors, keep labels in one fixed-width column and fields in a column that grows, as Blender does.
- Settings dialogs use categories on the left and options on the right, as Godot and Blender do.
- Show hover and selected states on everything clickable. Show a short message when a list is empty.
- Put `min-width: 0` on a growing flex child, and `overflow: auto` with `min-height: 0` on a scrolling one.

## Layout recipes

**Toolbar, list and sidebar**

```
.page  { display: flex; flex-direction: column; height: calc(100vh - 48px); padding: 16px; gap: 12px; }
.tools { display: flex; align-items: center; gap: 8px; }
.main  { display: flex; flex-grow: 1; min-height: 0; gap: 12px; }
.list  { flex-grow: 1; min-width: 0; overflow: auto; }
.side  { display: flex; flex-direction: column; width: 168px; flex-shrink: 0; gap: 8px; }
```

Buttons in `.side` stretch to its width, so give them no width.

**Property row**

```
.prop      { display: flex; align-items: center; gap: 8px; margin-bottom: 4px; }
.prop-name { width: 140px; flex-shrink: 0; text-align: right; color: #9A9AB0; }
.prop-val  { flex-grow: 1; min-width: 0; }
```

**Card grid**

```
.cards { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 16px; }
.card  { padding: 12px; background-color: #161923; border: 1px solid #2A2F40; border-radius: 10px; }
.card:hover { background-color: #1E2230; }
```

**Modal dialog** (a direct child of the root)

```
let d = ui.root().dialog();
d.setAttr("class", "dlg");
ui.addModal(d);      // hidden until shown
ui.showModal(d);     // Esc closes it
ui.closeModal();
```

## Check before you finish

- Resize the window small and large: nothing is clipped or overlapping.
- Check hover, selected, disabled and empty states.
- Try long names.
- If a style does nothing, check the tables above. Invalid and unsupported declarations can be recorded with `ui.setRecordStyles(true)`.