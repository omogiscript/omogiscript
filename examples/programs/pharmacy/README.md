# Pharmacy Manager

A pharmacy stock and sales site written in OmogiScript, served by OmogiScript's own `HttpServer.oms`, stored in SQLite.

## Run

From the repository root:

    os examples/programs/pharmacy/server/main.oms --watch

Open `http://localhost:8090` in any browser (change `PORT` in `server/config.oms`).
First run creates `data/pharmacy.db` with sample drugs and three accounts:

| Username | Password | Role |
|---|---|---|
| admin | admin123 | everything, including Users |
| pharmacist | pharm123 | drugs, stock, suppliers, reports, sales |
| cashier | cashier123 | New sale and Sales only |

Change these from **Users** (admin) or **Account** (click your name, top right).

## Public pages

No login: `/` (medicine search, prices, availability) and `/register`. Self-registered accounts get the
`customer` role, which can only log in, log out, view the public page change its password, add to a cart and place orders.
Staff handle orders at `/orders`. Orders take no payment and do not move stock; ring them up under New sale.

## Pages

Dashboard (counts, needs-attention list, top sellers), Drugs (search, category filter, stock status), Receive stock,
Stock movements, New sale and receipts, Sales, Suppliers, Reports (low stock with CSV, expiring, sales summary),
Users, Account (change password).

## OmogiBrowser compatibility

The site is written for the OmogiScript browser ([omsbrowser](https://github.com/omogiscript/omsbrowser)) as well as normal browsers:

- Plain server-rendered HTML and forms; no JavaScript is needed. POST forms, redirects (303) and the session cookie are
  all handled by the browser's loader.
- `static/app.css` only uses properties in the engine's supported list
  (`standard/1/Ui/Css/Properties/Property.oms`). Check after editing the CSS:

      python3 examples/programs/pharmacy/tools/check_css.py

- Not available in that engine, so not used: `border-collapse`, `text-transform`, `letter-spacing`, `::before`/`::after`,
  `:nth-child`, `:not()`, `position: sticky`, multi-line `<textarea>`, date pickers (dates are typed as `YYYY-MM-DD`).
- The browser draws one bitmap font and decodes UTF-8 poorly, so page text is kept to ASCII.
- Submit buttons are not sent with a form, so every action is its own form with hidden fields (as the existing pages do).

## Images

All pictures are optional: a missing file is simply not shown. Put them in `static/` exactly as named
(OmogiBrowser decodes PNG, JPG, GIF, BMP and WebP; use PNG/JPG).

| File | Size to save at | Shown where |
|---|---|---|
| `static/img/logo.png` | 64 x 64 (square) | top bar, next to the name |
| `static/img/login-banner.jpg` | 616 x 164 | login card |
| `static/img/cat/default.jpg` | 96 x 96 (square) | any drug whose category has no picture |
| `static/img/cat/analgesic.jpg` | 96 x 96 | Drugs list and drug page |
| `static/img/cat/antibiotic.jpg` | 96 x 96 | same |
| `static/img/cat/antidiabetic.jpg` | 96 x 96 | same |
| `static/img/cat/cardiovascular.jpg` | 96 x 96 | same |
| `static/img/cat/gastrointestinal.jpg` | 96 x 96 | same |
| `static/img/cat/antihistamine.jpg` | 96 x 96 | same |
| `static/img/cat/respiratory.jpg` | 96 x 96 | same |
| `static/img/cat/rehydration.jpg` | 96 x 96 | same |
| `static/img/cat/supplement.jpg` | 96 x 96 | same |
| `static/img/cat/antimalarial.jpg` | 96 x 96 | same |

A category picture is named after the category in lowercase letters and digits only
("Cold & Flu" -> `coldflu.jpg`), so a new category can get its own picture the same way.
Keep the exact pixel sizes (the browser has no `object-fit`, so it stretches to the box).
Resize/crop with ImageMagick: `magick in.jpg -resize 96x96^ -gravity center -extent 96x96 out.jpg`.