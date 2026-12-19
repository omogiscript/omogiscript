// docs/examples/bench/langs/bench.js
// JavaScript (Node) reference for the OmogiScript benchmark suite. Same algorithms, sizes and checks as bench.c.
// Run: node bench.js fib|sieve|nbody|spectral|fannkuch|trees|mandelbrot|matmul|collatz|sort|hash|queens|editdist|crc32 [n]
"use strict";

function fib(n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }

function sieve(n) {
    const s = new Uint8Array(n + 1);
    let count = 0;
    for (let i = 2; i <= n; i++) {
        if (s[i] === 0) { count++; for (let j = i * i; j <= n; j += i) s[j] = 1; }
    }
    return count;
}

const PI = 3.141592653589793, SOLAR_MASS = 4 * PI * PI, DAYS = 365.24;
const x = new Float64Array(5), y = new Float64Array(5), z = new Float64Array(5);
const vx = new Float64Array(5), vy = new Float64Array(5), vz = new Float64Array(5), m = new Float64Array(5);

function nbInit() {
    const X = [0, 4.84143144246472090e+00, 8.34336671824457987e+00, 1.28943695621391310e+01, 1.53796971148509165e+01];
    const Y = [0, -1.16032004402742839e+00, 4.12479856412430479e+00, -1.51111514016986312e+01, -2.59193146099879641e+01];
    const Z = [0, -1.03622044471123109e-01, -4.03523417114321381e-01, -2.23307578892655734e-01, 1.79258772950371181e-01];
    const VX = [0, 1.66007664274403694e-03, -2.76742510726862411e-03, 2.96460137564761618e-03, 2.68067772490389322e-03];
    const VY = [0, 7.69901118419740425e-03, 4.99852801234917238e-03, 2.37847173959480950e-03, 1.62824170038242295e-03];
    const VZ = [0, -6.90460016972063023e-05, 2.30417297573763929e-05, -2.96589568540237556e-05, -9.51592254519715870e-05];
    const M = [1, 9.54791938424326609e-04, 2.85885980666130812e-04, 4.36624404335156298e-05, 5.15138902046611451e-05];
    for (let i = 0; i < 5; i++) {
        x[i] = X[i]; y[i] = Y[i]; z[i] = Z[i];
        vx[i] = VX[i] * DAYS; vy[i] = VY[i] * DAYS; vz[i] = VZ[i] * DAYS;
        m[i] = M[i] * SOLAR_MASS;
    }
    let px = 0, py = 0, pz = 0;
    for (let i = 0; i < 5; i++) { px += vx[i] * m[i]; py += vy[i] * m[i]; pz += vz[i] * m[i]; }
    vx[0] = -px / SOLAR_MASS; vy[0] = -py / SOLAR_MASS; vz[0] = -pz / SOLAR_MASS;
}
function nbEnergy() {
    let e = 0;
    for (let i = 0; i < 5; i++) {
        e += 0.5 * m[i] * (vx[i] * vx[i] + vy[i] * vy[i] + vz[i] * vz[i]);
        for (let j = i + 1; j < 5; j++) {
            const dx = x[i] - x[j], dy = y[i] - y[j], dz = z[i] - z[j];
            e -= (m[i] * m[j]) / Math.sqrt(dx * dx + dy * dy + dz * dz);
        }
    }
    return e;
}
function nbAdvance(dt) {
    for (let i = 0; i < 5; i++) {
        for (let j = i + 1; j < 5; j++) {
            const dx = x[i] - x[j], dy = y[i] - y[j], dz = z[i] - z[j];
            const d2 = dx * dx + dy * dy + dz * dz;
            const mag = dt / (d2 * Math.sqrt(d2));
            vx[i] -= dx * m[j] * mag; vy[i] -= dy * m[j] * mag; vz[i] -= dz * m[j] * mag;
            vx[j] += dx * m[i] * mag; vy[j] += dy * m[i] * mag; vz[j] += dz * m[i] * mag;
        }
    }
    for (let i = 0; i < 5; i++) { x[i] += dt * vx[i]; y[i] += dt * vy[i]; z[i] += dt * vz[i]; }
}

function spA(i, j) { return 1.0 / ((((i + j) * (i + j + 1)) >> 1) + i + 1); }
function spMulAv(n, v, av) {
    for (let i = 0; i < n; i++) { let s = 0; for (let j = 0; j < n; j++) s += spA(i, j) * v[j]; av[i] = s; }
}
function spMulAtv(n, v, atv) {
    for (let i = 0; i < n; i++) { let s = 0; for (let j = 0; j < n; j++) s += spA(j, i) * v[j]; atv[i] = s; }
}
function spectral(n) {
    const u = new Float64Array(n).fill(1.0), v = new Float64Array(n), t = new Float64Array(n);
    for (let k = 0; k < 10; k++) {
        spMulAv(n, u, t); spMulAtv(n, t, v);
        spMulAv(n, v, t); spMulAtv(n, t, u);
    }
    let vbv = 0, vv = 0;
    for (let i = 0; i < n; i++) { vbv += u[i] * v[i]; vv += v[i] * v[i]; }
    return Math.sqrt(vbv / vv);
}

function fannkuch(n) {
    const p = new Int32Array(32), q = new Int32Array(32), s = new Int32Array(32);
    let sign = 1, sum = 0, maxf = 0;
    for (let i = 0; i < n; i++) { p[i] = i; q[i] = i; s[i] = i; }
    for (;;) {
        let q0 = p[0];
        if (q0 !== 0) {
            for (let i = 1; i < n; i++) q[i] = p[i];
            let flips = 1;
            for (;;) {
                const qq = q[q0];
                if (qq === 0) { sum += sign * flips; if (flips > maxf) maxf = flips; break; }
                q[q0] = q0;
                if (q0 >= 3) { let i = 1, j = q0 - 1, t; do { t = q[i]; q[i] = q[j]; q[j] = t; i++; j--; } while (i < j); }
                q0 = qq; flips++;
            }
        }
        if (sign === 1) { const t = p[1]; p[1] = p[0]; p[0] = t; sign = -1; }
        else {
            let t = p[1]; p[1] = p[2]; p[2] = t; sign = 1;
            for (let i = 2; i < n; i++) {
                const sx = s[i];
                if (sx !== 0) { s[i] = sx - 1; break; }
                if (i === n - 1) return [sum, maxf];
                s[i] = i;
                t = p[0]; for (let j = 0; j <= i; j++) p[j] = p[j + 1]; p[i + 1] = t;
            }
        }
    }
}

class Node { constructor(l, r) { this.l = l; this.r = r; } }
function mk(d) { return d > 0 ? new Node(mk(d - 1), mk(d - 1)) : new Node(null, null); }
function chk(n) { return n.l !== null ? 1 + chk(n.l) + chk(n.r) : 1; }
function trees(maxd) {
    let total = 0;
    for (let d = 4; d <= maxd; d += 4) {
        const iters = 2 ** (maxd - d + 4);
        for (let i = 0; i < iters; i++) total += chk(mk(d));
    }
    return total;
}


function lcg(s) { return (Math.imul(s, 1103515245) + 12345) & 0x7fffffff; }
const MODP = 1000000007;
function mandel(n) {
    let cnt = 0;
    for (let py = 0; py < n; py++) {
        const ci = 2.0 * py / n - 1.0;
        for (let px = 0; px < n; px++) {
            const cr = 2.0 * px / n - 1.5; let zr = 0, zi = 0, k = 0;
            while (k < 50 && zr * zr + zi * zi <= 4.0) { const t = zr * zr - zi * zi + cr; zi = 2.0 * zr * zi + ci; zr = t; k++; }
            if (k === 50) cnt++;
        }
    }
    return cnt;
}
function matmul(n) {
    const N = n * n, a = new Float64Array(N), b = new Float64Array(N), c = new Float64Array(N);
    for (let i = 0; i < n; i++) for (let j = 0; j < n; j++) { a[i * n + j] = ((i * j) % 10) * 0.5; b[i * n + j] = ((i + j) % 10) * 0.5; }
    for (let i = 0; i < n; i++) for (let k = 0; k < n; k++) { const aik = a[i * n + k]; for (let j = 0; j < n; j++) c[i * n + j] += aik * b[k * n + j]; }
    let s = 0; for (let i = 0; i < N; i++) s += c[i];
    return s;
}
function collatz(lim) {
    let best = 0, start = 1;
    for (let s = 1; s < lim; s++) { let x = s, st = 0; while (x !== 1) { x = (x % 2 === 1) ? 3 * x + 1 : x / 2; st++; } if (st > best) { best = st; start = s; } }
    return [start, best];
}
function qs(a, lo, hi) {
    while (lo < hi) {
        const pivot = a[(lo + hi) >> 1]; let i = lo, j = hi;
        while (i <= j) { while (a[i] < pivot) i++; while (a[j] > pivot) j--; if (i <= j) { const t = a[i]; a[i] = a[j]; a[j] = t; i++; j--; } }
        if (j - lo < hi - i) { qs(a, lo, j); lo = i; } else { qs(a, i, hi); hi = j; }
    }
}
function sortb(n) {
    const a = new Int32Array(n); let s = 12345;
    for (let i = 0; i < n; i++) { s = lcg(s); a[i] = s; }
    qs(a, 0, n - 1);
    let c = 0, ok = 1;
    for (let i = 0; i < n; i++) { c = (c + a[i] * (i % 7 + 1)) % MODP; if (i > 0 && a[i - 1] > a[i]) ok = 0; }
    return [c, ok];
}
function hashb(n) {
    const m = Math.floor(n * 3 / 4) + 1; let cap = 1; while (cap < n * 2) cap *= 2;
    const mask = cap - 1, t = new Int32Array(cap).fill(-1); let d = 0, hits = 0;
    for (let i = 0; i < n; i++) {
        const k = (i * 7919 + 13) % m; let h = (Math.imul(k, -1640531535) >>> 4) & mask;
        while (t[h] !== -1 && t[h] !== k) h = (h + 1) & mask;
        if (t[h] === -1) { t[h] = k; d++; }
    }
    for (let i = 0; i < n; i++) {
        const k = (i * 104729 + 5) % (2 * m); let h = (Math.imul(k, -1640531535) >>> 4) & mask;
        while (t[h] !== -1 && t[h] !== k) h = (h + 1) & mask;
        if (t[h] === k) hits++;
    }
    return [d, hits];
}
function queens(n, cols, d1, d2) {
    const all = (1 << n) - 1; if (cols === all) return 1;
    let c = 0, avail = all & ~(cols | d1 | d2);
    while (avail) { const bit = avail & -avail; avail ^= bit; c += queens(n, cols | bit, ((d1 | bit) << 1) & all, (d2 | bit) >> 1); }
    return c;
}
function editdist(n) {
    const a = new Uint8Array(n), b = new Uint8Array(n); let s = 777;
    for (let i = 0; i < n; i++) { s = lcg(s); a[i] = 97 + ((s >> 16) & 3); }
    s = 999;
    for (let i = 0; i < n; i++) { s = lcg(s); b[i] = 97 + ((s >> 16) & 3); }
    let prev = new Int32Array(n + 1), cur = new Int32Array(n + 1);
    for (let j = 0; j <= n; j++) prev[j] = j;
    for (let i = 1; i <= n; i++) {
        cur[0] = i;
        for (let j = 1; j <= n; j++) {
            let v = prev[j - 1] + (a[i - 1] === b[j - 1] ? 0 : 1); const u = prev[j] + 1, w = cur[j - 1] + 1;
            if (u < v) v = u; if (w < v) v = w; cur[j] = v;
        }
        const t = prev; prev = cur; cur = t;
    }
    return prev[n];
}
function crc32b(n) {
    const tab = new Uint32Array(256);
    for (let i = 0; i < 256; i++) { let c = i; for (let k = 0; k < 8; k++) c = (c & 1) ? (0xEDB88320 ^ (c >>> 1)) >>> 0 : c >>> 1; tab[i] = c; }
    let crc = 0xFFFFFFFF, s = 4242;
    for (let i = 0; i < n; i++) { s = lcg(s); crc = (tab[(crc ^ ((s >> 16) & 255)) & 255] ^ (crc >>> 8)) >>> 0; }
    return (crc ^ 0xFFFFFFFF) >>> 0;
}

const b = process.argv[2] || "";
const n = process.argv[3] !== undefined ? Number(process.argv[3]) : -1;
if (b === "fib") console.log(String(fib(n < 0 ? 40 : n)));
else if (b === "sieve") console.log(String(sieve(n < 0 ? 100000000 : n)));
else if (b === "nbody") {
    nbInit(); console.log(nbEnergy().toFixed(9));
    const steps = n < 0 ? 50000000 : n;
    for (let i = 0; i < steps; i++) nbAdvance(0.01);
    console.log(nbEnergy().toFixed(9));
} else if (b === "spectral") console.log(spectral(n < 0 ? 5500 : n).toFixed(9));
else if (b === "fannkuch") { const nn = n < 0 ? 11 : n; const [c, f] = fannkuch(nn); console.log(c + "\nPfannkuchen(" + nn + ") = " + f); }
else if (b === "trees") console.log(String(trees(n < 0 ? 20 : n)));
else if (b === "mandelbrot") console.log(String(mandel(n < 0 ? 4000 : n)));
else if (b === "matmul") console.log(matmul(n < 0 ? 1000 : n).toFixed(2));
else if (b === "collatz") { const r = collatz(n < 0 ? 3000000 : n); console.log(r[0] + "\n" + r[1]); }
else if (b === "sort") { const r = sortb(n < 0 ? 10000000 : n); console.log(r[0] + "\n" + r[1]); }
else if (b === "hash") { const r = hashb(n < 0 ? 4000000 : n); console.log(r[0] + "\n" + r[1]); }
else if (b === "queens") console.log(String(queens(n < 0 ? 14 : n, 0, 0, 0)));
else if (b === "editdist") console.log(String(editdist(n < 0 ? 20000 : n)));
else if (b === "crc32") console.log(String(crc32b(n < 0 ? 100000000 : n)));
else { console.error("usage: node bench.js fib|sieve|nbody|spectral|fannkuch|trees|mandelbrot|matmul|collatz|sort|hash|queens|editdist|crc32 [n]"); process.exit(1); }