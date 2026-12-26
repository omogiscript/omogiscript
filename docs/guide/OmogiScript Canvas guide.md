# OmogiScript Canvas guide

For people and AI assistants writing code with `standard/1/Canvas`. Written from the library source on 24 December 2026. The examples have not been compiled.

## Rules for AI assistants

1. Use only the calls listed here, or check the source first.
2. Pens draw in framebuffer pixels. Window position and size calls use screen units. Do not mix them.
3. Create widgets once, before the loop. Never create them every frame.
4. For app screens (forms, lists, panels) use `Ui`. Use Canvas for custom drawing, games and 3D.

## Language points that affect this code

The language itself is covered in `OMOGISCRIPT_SYNTAX_GUIDE.md`. These matter most here:

- There is no `->`. Use `p.field` on pointers too.
- There is no hoisting. Declare types, then functions, then the code that calls them.
- Import with `module X = import "...";` or `include "..."`.
- A backtick template used inline sits in a rotating 512-byte buffer. Store it with `let` first if something keeps the pointer.

## Start a window

The import path below is assumed from how `Ui` uses the module; check it against your project.

```
module C = import "standard/1/Canvas.oms";

let app: C.Canvas;
if (app.init()) {
    let win = app.createWindow("Demo", 800, 600);
    if (win != nullptr) {
        let pen = win.context2d();
        while (app.frame()) {
            pen.fillRoundRect(20.0, 20.0, 160.0, 80.0, 8.0, 0x3563D9FF);
            pen.text(32.0, 52.0, "Hello", 0xFFFFFFFF);
            app.present();
        }
    }
    app.quit();
}
```

`frame()` polls events, reads input, updates widgets and clears each window. It returns false when no window is left open. `present()` draws the widgets and shows the frame. Draw between the two.

On Android the window is drawn at half the screen resolution and sizes change on rotation, so lay out from the current size each frame.

A closed window is destroyed inside `frame()`, so check `win.isOpen` before using it if you have more than one.

## Canvas (the app)

| Call | Notes |
| --- | --- |
| `init()`, `quit()` | Start and shut down |
| `createWindow(title, w, h)` | OpenGL, falling back to Vulkan. `nullptr` on failure. Up to 8 |
| `createWindowEx(title, w, h, api)` | `API_AUTO`, `API_GL`, `API_VULKAN`, `API_SOFTWARE` |
| `frame()`, `present()`, `time()` | Per frame; seconds as `double` |
| `iconPath`, `shaderDir`, `validation` | Set before creating windows |

## Window

| Need | Calls |
| --- | --- |
| Pens | `context2d()`, `context3d()` |
| Drawing size (pixels) | `width()`, `height()` |
| Window size and position (screen units) | `screenW()`, `screenH()`, `posX()`, `posY()`, `setSize`, `setPos` |
| State | `minimize()`, `maximize()`, `restore()`, `isMaximized()`, `close()`, `active` (false while minimised) |
| Frame | `setTitle`, `setDecorated(false)`, `keepFrame` (true = do not clear each frame) |
| Clipboard | `setClipboard(s)`, `clipboardText()` |

## Input

Valid after `app.frame()`.

| Need | Calls |
| --- | --- |
| Mouse position (pixels) | `win.mx`, `win.my` |
| Mouse position (screen units) | `win.cursorScreen(&x, &y)` |
| Left button | `mouseDown()`, `mousePressed()`, `mouseReleased()`, `doubleClicked()` |
| Right button | `rightDown()`, `rightPressed()` |
| Wheel (notches) | `wheelY()` (positive = up), `wheelX()` |
| Keys (GLFW codes, 32 to 348) | `keyDown(k)`, `keyPressed(k)`, `keyRepeat(k)` |
| Modifiers | `shiftDown()`, `ctrlDown()`, `altDown()` |
| Typed text (ASCII) | `typedText()` |
| Cursor shape | `setCursor(kind)`: 0 arrow, 1 I-beam, 2 hand, 3 ↔, 4 ↕, 5 crosshair, 6 ↖↘, 7 ↗↙ |

Shapes 6 and 7 need the updated `Window.oms`. When the pointer is outside the window and no button is held, `mx` and `my` are -10000.

## Drawing with Pen2D

The origin is the top left and y grows downward. Colours are `u32` in `0xRRGGBBAA` form.

| Kind | Calls |
| --- | --- |
| Rectangles | `fillRect(x,y,w,h,c)`, `rect(x,y,w,h,thickness,c)`, `fillGradient(x,y,w,h,c0,c1,vertical)` |
| Rounded | `fillRoundRect(x,y,w,h,r,c)`, `fillRoundRect4(x,y,w,h,tl,tr,br,bl,c)`, `strokeRoundRect(x,y,w,h,r,thickness,c)` |
| Other | `line(x1,y1,x2,y2,thickness,c)`, `circle(cx,cy,r,c)`, `fillTriangle(x1,y1,x2,y2,x3,y3,c)` |
| Images | `image(id,x,y,w,h)`, `imageTinted(id,x,y,w,h,c)`, `imageFlipped(id,x,y,w,h)` |
| Load images | `createImage(rgba,w,h)`, `createImageSvg(data,len,scale,rgb,&w,&h)`, `freeImage(id)` |
| Clipping | `pushClip(x,y,w,h)` with `int` values, `popClip()`; up to 16 deep |

### Text

| Call | Notes |
| --- | --- |
| `text(x,y,s,c)`, `textScaled(x,y,s,c,scale)` | 8 x 16 bitmap font; `\n` starts a new line |
| `textWidth(s,scale)`, `textHeight(scale)` | Measure |
| `textFit(x,y,maxW,s,c,scale)` | Cuts with `...` |
| `textWrapped(x,y,maxW,s,c,scale)`, `wrapHeight(maxW,s,scale)` | Word wrap; return the height |
| `textProp(x,y,s,len,c,px,bold)`, `textWidthProp(s,from,len,px,bold)` | Proportional font; check `propReady()` |

Only ASCII has glyphs. Other characters are replaced with look-alikes where possible. A string returned by `ellipsize` is only valid until the next `ellipsize` or `textWrapped` call.

## Transforms, image parts and image updates

```
pen.save();
pen.translate(200.0, 150.0);
pen.rotate(0.5);                 // radians, clockwise
pen.scale(2.0, 2.0);
pen.fillRect(0.0 - 20.0, 0.0 - 10.0, 40.0, 20.0, 0xFF5500FF);
pen.restore();
```

- The transform applies to shapes, text, images and clips. It resets every frame. Widgets ignore it.
- A clip stays an upright rectangle: under rotation it is the box around the turned one.
- Reset or restore before `ui.frame()`, or `Ui` is drawn transformed. Mouse positions are not transformed for you.
- `turnSince` still works, and turns anticlockwise.
- `imageRect(id, sx,sy,sw,sh, x,y,w,h)` draws part of an image, with the source in pixels. `imageUV` takes 0..1 coordinates. Neighbouring sprites may bleed at the edges when scaled, so pad sheets by a pixel.
- `updateImage(id, rgba, w, h)` replaces all pixels. The size must match. It returns false on failure.

## Curves and paths

```
pen.beginPath();
pen.moveTo(40.0, 200.0);
pen.bezierCurveTo(80.0, 80.0, 180.0, 80.0, 220.0, 200.0);
pen.closePath();
pen.fill(0x3563D9FF);
pen.stroke(3.0, 0xFFFFFFFF);
```

- Path calls: `beginPath`, `moveTo`, `lineTo`, `quadraticCurveTo`, `bezierCurveTo`, `pathArc`, `pathEllipse`, `closePath`, `fill(c)`, `stroke(thickness,c)`.
- One-shot calls: `arc(cx,cy,r,a0,a1,t,c)`, `fillArc(cx,cy,r,a0,a1,c)`, `ring(cx,cy,ro,ri,c)`, `ringArc(cx,cy,ro,ri,a0,a1,c)`, `ellipse(cx,cy,rx,ry,c)`, `strokeEllipse(cx,cy,rx,ry,t,c)`, `quadCurve(...)`, `bezier(...)`. They all replace the current path.
- Angles are radians, clockwise from the right.
- `fill(c)` uses the non-zero rule and `fillEvenOdd(c)` the even-odd rule. Both handle self-crossing outlines. For a hole, use even-odd or wind the inner outline the other way.
- Set `pen.lineCap` (`C.CAP_BUTT`, `C.CAP_ROUND`, `C.CAP_SQUARE`), `pen.lineJoin` (`C.JOIN_MITER`, `C.JOIN_ROUND`, `C.JOIN_BEVEL`) and `pen.miterLimit` (default 10). They reset every frame and are not saved by `save()`.
- Points are transformed as they are added. Stroke width follows the transform in effect at `stroke()`; uneven scaling gives an even width.
- Path edges are anti-aliased. `circle`, `line` and the rounded rectangles are not.
- Cost grows with the square of the point count, so keep single paths to a few hundred points.

## Gradients, shadows, blending and screenshots

```
pen.shadowRect(20.0, 26.0, 200.0, 100.0, 10.0, 24.0, 0x00000080);   // shadow first
pen.fillRoundRect(20.0, 20.0, 200.0, 100.0, 10.0, 0x1E2430FF);      // then the box
pen.save();
pen.blendMode = C.BLEND_ADD;
pen.radialGradient(300.0, 100.0, 0.0, 80.0, 0x3563D9FF, 0x3563D900);
pen.restore();
```

- `pen.globalAlpha` (0 to 1) fades each thing drawn. Overlapping shapes still show through each other; it does not fade a group as one layer.
- `pen.blendMode`: `C.BLEND_NORMAL`, `BLEND_ADD`, `BLEND_MULTIPLY`, `BLEND_SCREEN`. Custom shaders always blend normally. Multiply and screen are exact for solid shapes; images with partly transparent pixels can look off.
- Both are saved by `save()` and reset every frame.
- Screenshot: allocate `w * h * 4` bytes, call `pen.capture(x, y, w, h, buf)`, and after `app.present()` check `pen.captureDone`. To write a file, put the buffer, width and height into an `IMG.Image` and call `save("shot.png")`; do not call its `free()` on your own buffer.

## Layers and recording

```
pen.beginLayer(0.5);             // everything until endLayer fades as one picture
pen.fillRect(20.0, 20.0, 80.0, 60.0, 0xFF0000FF);
pen.fillRect(60.0, 50.0, 80.0, 60.0, 0xFF0000FF);
pen.endLayer();
```

- A layer is composited with the `blendMode` set at `beginLayer`. Up to 4 nest. Each covers the whole window, so use a few, not hundreds.
- Images and text drawn in multiply or screen go through a layer automatically.
- `pen.captureAsync(x, y, w, h, buf)` does not wait for the GPU. Call it every frame to record; `pen.asyncReady` is true after a `present()` that filled the buffer, one or two frames late. Keep the buffer alive until then.
- `pen.captureFailed` is set when a Vulkan surface does not allow reading back.
- Vulkan blends in linear light, so translucent colours look a little lighter there than on OpenGL.
- CSS `box-shadow` with a blur uses `shadowRect`.

## Your own fonts

```
let body: int = pen.loadFont("fonts/Inter-Regular.otf");     // once; 0 = failed
let cjk: int = pen.loadFont("fonts/NotoSansCJK-Regular.ttc");
pen.addFallbackFont(cjk);
pen.setUiFont(body, 0);                                      // Ui uses it too

pen.textAlign = C.ALIGN_CENTER;
pen.drawText(body, 320.0, 40.0, title, 24.0, 0xFFFFFFFF);
pen.textAlign = C.ALIGN_LEFT;
let used: float = pen.wrapText(body, 16.0, 60.0, 300.0, para, 16.0, 0xFFFFFFFF, true);
```

- TTF, OTF and TTC (first face). Load bold and italic as separate fonts.
- Sizes are em sizes in framebuffer pixels. Multiply by your display scale.
- `measureText`, `fontAscent`, `fontDescent`, `fontLineHeight` measure. `wrapText(..., false)` returns the height without drawing.
- `pen.textBaseline`: `C.BASE_ALPHABETIC` (default), `BASE_TOP`, `BASE_MIDDLE`, `BASE_BOTTOM`.
- Right-to-left and complex scripts (Arabic, Hebrew, Indic, Thai) are shaped and reordered when HarfBuzz is found: the system package on Linux, `dependencies/harfbuzz/bin/harfbuzz.dll` on Windows, a bundled `libharfbuzz.so` on Android. Without it they draw unshaped.
- Shaping applies to `drawText`, `wrapText` and UI-font text, not to `text` or `textScaled`. Editing those scripts puts the caret in the wrong place. Bidi embeddings and isolates are ignored.
- No colour emoji.
- `pen.useSystemFonts()` loads the operating system's fonts (with CJK and symbol fallbacks) as the UI font, so you need no font files. It returns false if none is found.
- With a UI font set, widgets and text boxes use it. `text` and `textScaled` keep their fixed-width cells and take only characters the bitmap font lacks from it.
- Non-ASCII string literals need a compiler newer than the 26 December nightly `cae37fe`.

## Editing text

Text boxes, `Ui` inputs and `textarea` take any typed Unicode, with mouse and keyboard selection, Ctrl+A/C/X/V, Ctrl+Z, Ctrl+Y or Ctrl+Shift+Z, and Ctrl+arrows by word. Positions are byte offsets into UTF-8. A `Canvas` text box holds 511 bytes. Setting a value from code clears a `Ui` field's undo history.

## Widgets

| Create | Read each frame |
| --- | --- |
| `createButton(text,x,y,w,h)`, `createButtonAuto(text,x,y)` | `pressed` |
| `createCheckbox(text,x,y)` | `checked`, `changed` |
| `createSlider(x,y,w,lo,hi)` | `value`, `changed` |
| `createTextBox(x,y,w)` | `getText()`, `changed`, `submitted` |
| `createLabel(text,x,y)` | |

```
let save = pen.createButtonAuto("Save", 16.0, 16.0);   // before the loop
// inside the loop, after app.frame()
if (save.pressed) { /* save */ }
```

- Up to 256 per pen. A textbox holds 511 bytes of UTF-8.
- Never pass an inline backtick template as a widget caption or tooltip: the widget keeps the pointer.
- Widgets are drawn in `present()`, on top of everything you drew.
- Captions of buttons, checkboxes and labels are not copied, so the string must stay alive. Change them with `pen.setWidgetText`.
- `show()`, `hide()`, `enabled`, `setTip(s)`, `pen.destroyWidget(w)`.
- `pen.wantsMouse` is true over any widget. Check it before handling a click yourself.

### Placing widgets

```
pen.layoutBegin(10.0, 10.0, 200.0, 6.0, true);   // x, y, width, gap, vertical
pen.layoutAdd(openBtn);
pen.layoutAdd(saveBtn);
let bottom: float = pen.layoutEnd();
```

Also `layoutFill`, `layoutRowHeight`, `layoutNextRow`, `layoutSpace`. To follow window resizing, call `anchor(w, ax, ay, mx, my)` (0 left or top, 1 centre, 2 right or bottom) or `stretch(w, left, top, right, bottom)` every frame.

## Pen3D

OpenGL windows only. On Vulkan and software windows every call does nothing.

```
let scene = win.context3d();
let cube: OGL.Mesh;                        // import your OpenGL module as OGL
scene.createCube(&cube);                   // once
let model: float[16];
C.matRotateY(&model[0], app.time() as float);
// every frame
scene.clear(0.05, 0.06, 0.09, 1.0);
scene.camera(2.0, 2.0, 3.0, 0.0, 0.0, 0.0, 60.0);   // eye, target, field of view
scene.draw(&cube, &model[0], 0x3563D9FF);
```

- y is up. Matrices are 16 floats, column-major.
- Also `light(x,y,z)`, `drawTextured(mesh,model,colour,tex)`, `createMesh(out,verts,floatCount,idx,idxCount)` with position (3), normal (3), uv (2).
- Matrix helpers: `matIdentity`, `matTranslate`, `matScale`, `matRotateX`, `matRotateY`, `matMul(out,a,b)`. `out` must not be `a` or `b`.
- 2D drawing is submitted in `present()`, so it appears over the 3D scene.

## Using Canvas with Ui

```
ui.init(win);
while (app.frame()) {
    ui.frame();
    if (!ui.wantsMouse()) { /* your canvas input */ }
    app.present();
}
```

`Ui` draws through the same `Pen2D`, so what you draw after `ui.frame()` goes over it, except its text boxes and sliders, which are Canvas widgets. If the root fills the window with a background, drawing before `ui.frame()` is hidden.