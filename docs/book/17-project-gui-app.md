# Project: a to-do app

A window with a text box, a button and a list. Save it as `todo.oms` and run `oms todo.oms`.

![The to-do app with one item](images/todo.png)

```omogiscript
module C = import "standard/1/Canvas.oms";
module UI = import "standard/1/Ui.oms";

function main() => int {
    let app: C.Canvas;
    if (!app.init()) { return 1; }
    let win = app.createWindow("To do", 420, 480);
    if (win == nullptr) { app.quit(); return 1; }

    let ui: UI.Ui;
    ui.init(win);
    ui.addCss(".page { display: flex; flex-direction: column; gap: 8px; padding: 16px; }");

    let page: UI.Node* = ui.root().box();
    page.setAttr("class", "page");
    page.heading(2, "To do");
    let entry: UI.Node* = page.input();
    let add: UI.Node* = page.button("Add");
    let items: UI.Node* = page.box();

    while (app.frame()) {
        ui.frame();
        if (add.pressed || entry.submitted) {
            items.label(entry.getValue());
            entry.setValue("");
        }
        app.present();
    }

    ui.destroy();
    app.quit();
    return 0;
}
```

## How it works

* You build the screen once, as a tree of boxes and controls, and style it with a subset of CSS.
* Each frame, `ui.frame()` handles input. `add.pressed` is true in the frame the button is pressed, and `entry.submitted` when you press Enter.

## Try it

Ignore the Add button when the box is empty.

Next chapter: calling C libraries (not written yet).
