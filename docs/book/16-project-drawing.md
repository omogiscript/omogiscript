# Project: bouncing balls

Animation with the 2D pen. Save it as `balls.oms` and run `oms balls.oms`.

![Three coloured balls](images/balls.png)

```omogiscript
module C = import "standard/1/Canvas.oms";

struct Ball {
    x: float = 0.0;
    y: float = 0.0;
    dx: float = 0.0;
    dy: float = 0.0;
    colour: u32 = 0;

    move(w: float, h: float) {
        this.x += this.dx;
        this.y += this.dy;
        if (this.x < 20.0 || this.x > w - 20.0) { this.dx = -this.dx; }
        if (this.y < 20.0 || this.y > h - 20.0) { this.dy = -this.dy; }
    }
}

function main() => int {
    let app: C.Canvas;
    if (!app.init()) { return 1; }
    let win = app.createWindow("Bouncing balls", 640, 480);
    if (win == nullptr) { app.quit(); return 1; }
    let pen = win.context2d();

    let balls: Ball[3];
    balls[0] = Ball { x: 100.0, y: 100.0, dx: 3.0, dy: 2.0, colour: 0xEF4444FF };
    balls[1] = Ball { x: 300.0, y: 200.0, dx: -2.0, dy: 3.0, colour: 0x22C55EFF };
    balls[2] = Ball { x: 500.0, y: 300.0, dx: 2.0, dy: -3.0, colour: 0x3B82F6FF };

    while (app.frame()) {
        for (i in 0..<3) {
            balls[i].move(win.width() as float, win.height() as float);
            pen.circle(balls[i].x, balls[i].y, 20.0, balls[i].colour);
        }
        app.present();
    }
    app.quit();
    return 0;
}
```

## How it works

Each pass of the `while` loop is one frame: move every ball, draw it, then `present()`. A ball that reaches an edge reverses its direction.

## Try it

Add a fourth ball. Remember to change the array size and the loop.

Next: [a GUI app](17-project-gui-app.md).
