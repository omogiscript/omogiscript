# Your first window

A lit, spinning cube that you can turn with the mouse, using only the standard library.

![A blue cube spinning](images/first_cube.gif)

Save this as `cube.oms` and run `oms cube.oms`:

```omogiscript
// A lit, spinning cube. Drag with the mouse to turn it yourself.
module C = import "standard/1/Canvas.oms";
module OGL = import "standard/1/OpenGL.oms";

function main() => int {
    let app: C.Canvas;
    if (!app.init()) { return 1; }

    let win = app.createWindow("My first cube", 800, 600);
    if (win == nullptr) { app.quit(); return 1; }

    let scene = win.context3d();
    let pen = win.context2d();

    let cube: OGL.Mesh;
    scene.createCube(&cube);
    scene.light(0.5, 0.7, 0.9);

    let turnY: float[16];
    let tiltX: float[16];
    let model: float[16];

    let yaw: float = 0.6;
    let pitch: float = 0.5;
    let lastX: float = 0.0;
    let lastY: float = 0.0;

    while (app.frame()) {
        if (win.mouseDown()) {
            if (!win.mousePressed()) {
                yaw += (win.mx - lastX) * 0.01;
                pitch += (win.my - lastY) * 0.01;
            }
            lastX = win.mx;
            lastY = win.my;
        } else {
            yaw += 0.01;
        }

        C.matRotateY(&turnY[0], yaw);
        C.matRotateX(&tiltX[0], pitch);
        C.matMul(&model[0], &tiltX[0], &turnY[0]);

        scene.clear(0.07, 0.08, 0.12, 1.0);
        scene.camera(0.0, 0.0, 3.2, 0.0, 0.0, 0.0, 50.0);
        scene.draw(&cube, &model[0], 0x3B82F6FF);

        pen.text(20.0, 32.0, "Drag to turn the cube", 0xFFFFFFFF);
        app.present();
    }

    app.quit();
    return 0;
}
```

Don't worry if some of it is new. The chapters that follow cover the language.

## How it works

* `C.Canvas` opens the window. `app.frame()` reads input and returns `false` once the window is closed.
* `context3d()` gives you the 3D pen and `context2d()` the 2D one. The text is drawn on top of the cube.
* The two matrices turn the cube left and right (`yaw`), then tip it up and down (`pitch`).
* `app.present()` shows the finished frame.

## Change it

* Give the cube another colour. Colours are `0xRRGGBBAA`.
* Make it spin faster.
* Move the camera back from `3.2` to `6.0`.

## Where it runs

3D drawing needs an OpenGL window: desktop OpenGL on Windows and Linux, OpenGL ES on Android. To run it on a phone, see [section 2 of the syntax guide](https://github.com/omogiscript/omogiscript/blob/main/docs/guide/OMOGISCRIPT_SYNTAX_GUIDE.md).

Next: [values and types](04-values-and-types.md).
