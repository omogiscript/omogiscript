# docs/examples/bench/langs/bench.py
# Python reference for the OmogiScript benchmark suite. Same algorithms, sizes and checks as bench.c.
# Run: python bench.py fib|sieve|nbody|spectral|fannkuch|trees|mandelbrot|matmul|collatz|sort|hash|queens|editdist|crc32 [n]
# NOTE: CPython is 50-100x slower than C; the full sizes take many minutes (nbody: hours). Pass a smaller n to try it.
import sys
from math import sqrt

sys.setrecursionlimit(10000)

def fib(n): return n if n < 2 else fib(n - 1) + fib(n - 2)

def sieve(n):
    s = bytearray(n + 1)
    count = 0
    for i in range(2, n + 1):
        if s[i] == 0:
            count += 1
            for j in range(i * i, n + 1, i): s[j] = 1
    return count

PI = 3.141592653589793
SOLAR_MASS = 4 * PI * PI
DAYS = 365.24
X = [0, 4.84143144246472090e+00, 8.34336671824457987e+00, 1.28943695621391310e+01, 1.53796971148509165e+01]
Y = [0, -1.16032004402742839e+00, 4.12479856412430479e+00, -1.51111514016986312e+01, -2.59193146099879641e+01]
Z = [0, -1.03622044471123109e-01, -4.03523417114321381e-01, -2.23307578892655734e-01, 1.79258772950371181e-01]
VX = [0, 1.66007664274403694e-03, -2.76742510726862411e-03, 2.96460137564761618e-03, 2.68067772490389322e-03]
VY = [0, 7.69901118419740425e-03, 4.99852801234917238e-03, 2.37847173959480950e-03, 1.62824170038242295e-03]
VZ = [0, -6.90460016972063023e-05, 2.30417297573763929e-05, -2.96589568540237556e-05, -9.51592254519715870e-05]
M = [1, 9.54791938424326609e-04, 2.85885980666130812e-04, 4.36624404335156298e-05, 5.15138902046611451e-05]
x, y, z = X[:], Y[:], Z[:]
vx = [v * DAYS for v in VX]; vy = [v * DAYS for v in VY]; vz = [v * DAYS for v in VZ]
m = [v * SOLAR_MASS for v in M]

def nb_init():
    px = sum(vx[i] * m[i] for i in range(5)); py = sum(vy[i] * m[i] for i in range(5)); pz = sum(vz[i] * m[i] for i in range(5))
    vx[0] = -px / SOLAR_MASS; vy[0] = -py / SOLAR_MASS; vz[0] = -pz / SOLAR_MASS

def nb_energy():
    e = 0.0
    for i in range(5):
        e += 0.5 * m[i] * (vx[i] * vx[i] + vy[i] * vy[i] + vz[i] * vz[i])
        for j in range(i + 1, 5):
            dx = x[i] - x[j]; dy = y[i] - y[j]; dz = z[i] - z[j]
            e -= (m[i] * m[j]) / sqrt(dx * dx + dy * dy + dz * dz)
    return e

def nb_advance(dt):
    for i in range(5):
        for j in range(i + 1, 5):
            dx = x[i] - x[j]; dy = y[i] - y[j]; dz = z[i] - z[j]
            d2 = dx * dx + dy * dy + dz * dz
            mag = dt / (d2 * sqrt(d2))
            vx[i] -= dx * m[j] * mag; vy[i] -= dy * m[j] * mag; vz[i] -= dz * m[j] * mag
            vx[j] += dx * m[i] * mag; vy[j] += dy * m[i] * mag; vz[j] += dz * m[i] * mag
    for i in range(5):
        x[i] += dt * vx[i]; y[i] += dt * vy[i]; z[i] += dt * vz[i]

def sp_a(i, j): return 1.0 / (((i + j) * (i + j + 1) // 2) + i + 1)
def sp_mul_av(n, v, av):
    for i in range(n):
        s = 0.0
        for j in range(n): s += sp_a(i, j) * v[j]
        av[i] = s
def sp_mul_atv(n, v, atv):
    for i in range(n):
        s = 0.0
        for j in range(n): s += sp_a(j, i) * v[j]
        atv[i] = s
def spectral(n):
    u = [1.0] * n; v = [0.0] * n; t = [0.0] * n
    for _ in range(10):
        sp_mul_av(n, u, t); sp_mul_atv(n, t, v)
        sp_mul_av(n, v, t); sp_mul_atv(n, t, u)
    vbv = sum(u[i] * v[i] for i in range(n)); vv = sum(v[i] * v[i] for i in range(n))
    return sqrt(vbv / vv)

def fannkuch(n):
    p = list(range(32)); q = list(range(32)); s = list(range(32))
    sign = 1; total = 0; maxf = 0
    while True:
        q0 = p[0]
        if q0 != 0:
            for i in range(1, n): q[i] = p[i]
            flips = 1
            while True:
                qq = q[q0]
                if qq == 0:
                    total += sign * flips
                    if flips > maxf: maxf = flips
                    break
                q[q0] = q0
                if q0 >= 3:
                    i = 1; j = q0 - 1
                    while True:
                        q[i], q[j] = q[j], q[i]; i += 1; j -= 1
                        if not i < j: break
                q0 = qq; flips += 1
        if sign == 1:
            p[1], p[0] = p[0], p[1]; sign = -1
        else:
            p[1], p[2] = p[2], p[1]; sign = 1
            i = 2
            while i < n:
                sx = s[i]
                if sx != 0:
                    s[i] = sx - 1; break
                if i == n - 1: return total, maxf
                s[i] = i
                t = p[0]
                for j in range(i + 1): p[j] = p[j + 1]
                p[i + 1] = t
                i += 1

def mk(d): return (mk(d - 1), mk(d - 1)) if d > 0 else None
def chk(t): return 1 if t is None else 1 + chk(t[0]) + chk(t[1])
def trees(maxd):
    total = 0
    for d in range(4, maxd + 1, 4):
        for _ in range(1 << (maxd - d + 4)): total += chk(mk(d))
    return total


def lcg(s): return (s * 1103515245 + 12345) & 0x7fffffff
MODP = 1000000007
def mandel(n):
    cnt = 0
    for py in range(n):
        ci = 2.0 * py / n - 1.0
        for px in range(n):
            cr = 2.0 * px / n - 1.5; zr = 0.0; zi = 0.0; k = 0
            while k < 50 and zr * zr + zi * zi <= 4.0:
                t = zr * zr - zi * zi + cr; zi = 2.0 * zr * zi + ci; zr = t; k += 1
            if k == 50: cnt += 1
    return cnt
def matmul(n):
    a = [((i * j) % 10) * 0.5 for i in range(n) for j in range(n)]
    b = [((i + j) % 10) * 0.5 for i in range(n) for j in range(n)]
    c = [0.0] * (n * n)
    for i in range(n):
        for k in range(n):
            aik = a[i * n + k]
            for j in range(n): c[i * n + j] += aik * b[k * n + j]
    s = 0.0
    for v in c: s += v
    return s
def collatz(lim):
    best = 0; start = 1
    for s in range(1, lim):
        x = s; st = 0
        while x != 1:
            x = 3 * x + 1 if x & 1 else x // 2; st += 1
        if st > best: best = st; start = s
    return start, best
def qs(a, lo, hi):
    while lo < hi:
        pivot = a[(lo + hi) // 2]; i = lo; j = hi
        while i <= j:
            while a[i] < pivot: i += 1
            while a[j] > pivot: j -= 1
            if i <= j: a[i], a[j] = a[j], a[i]; i += 1; j -= 1
        if j - lo < hi - i: qs(a, lo, j); lo = i
        else: qs(a, i, hi); hi = j
def sortb(n):
    a = [0] * n; s = 12345
    for i in range(n): s = lcg(s); a[i] = s
    qs(a, 0, n - 1)
    c = 0; ok = 1
    for i in range(n):
        c = (c + a[i] * (i % 7 + 1)) % MODP
        if i > 0 and a[i - 1] > a[i]: ok = 0
    return c, ok
def hashb(n):
    m = n * 3 // 4 + 1; cap = 1
    while cap < n * 2: cap <<= 1
    mask = cap - 1; t = [-1] * cap; d = 0; hits = 0
    for i in range(n):
        k = (i * 7919 + 13) % m; h = (((k * 2654435761) & 0xFFFFFFFF) >> 4) & mask
        while t[h] != -1 and t[h] != k: h = (h + 1) & mask
        if t[h] == -1: t[h] = k; d += 1
    for i in range(n):
        k = (i * 104729 + 5) % (2 * m); h = (((k * 2654435761) & 0xFFFFFFFF) >> 4) & mask
        while t[h] != -1 and t[h] != k: h = (h + 1) & mask
        if t[h] == k: hits += 1
    return d, hits
def queens(n, cols, d1, d2):
    full = (1 << n) - 1
    if cols == full: return 1
    c = 0; avail = full & ~(cols | d1 | d2)
    while avail:
        bit = avail & -avail; avail ^= bit
        c += queens(n, cols | bit, ((d1 | bit) << 1) & full, (d2 | bit) >> 1)
    return c
def editdist(n):
    a = [0] * n; b = [0] * n; s = 777
    for i in range(n): s = lcg(s); a[i] = 97 + ((s >> 16) & 3)
    s = 999
    for i in range(n): s = lcg(s); b[i] = 97 + ((s >> 16) & 3)
    prev = list(range(n + 1))
    for i in range(1, n + 1):
        cur = [i] + [0] * n
        for j in range(1, n + 1):
            v = prev[j - 1] + (0 if a[i - 1] == b[j - 1] else 1); u = prev[j] + 1; w = cur[j - 1] + 1
            if u < v: v = u
            if w < v: v = w
            cur[j] = v
        prev = cur
    return prev[n]
def crc32b(n):
    tab = []
    for i in range(256):
        c = i
        for _ in range(8): c = (0xEDB88320 ^ (c >> 1)) if c & 1 else c >> 1
        tab.append(c)
    crc = 0xFFFFFFFF; s = 4242
    for _ in range(n):
        s = lcg(s); crc = tab[(crc ^ ((s >> 16) & 255)) & 255] ^ (crc >> 8)
    return crc ^ 0xFFFFFFFF

b = sys.argv[1] if len(sys.argv) > 1 else ""
n = int(sys.argv[2]) if len(sys.argv) > 2 else -1
if b == "fib": print(fib(40 if n < 0 else n))
elif b == "sieve": print(sieve(100000000 if n < 0 else n))
elif b == "nbody":
    nb_init(); print("%.9f" % nb_energy())
    for _ in range(50000000 if n < 0 else n): nb_advance(0.01)
    print("%.9f" % nb_energy())
elif b == "spectral": print("%.9f" % spectral(5500 if n < 0 else n))
elif b == "fannkuch":
    nn = 11 if n < 0 else n; c, f = fannkuch(nn); print("%d\nPfannkuchen(%d) = %d" % (c, nn, f))
elif b == "trees": print(trees(20 if n < 0 else n))
elif b == "mandelbrot": print(mandel(4000 if n < 0 else n))
elif b == "matmul": print("%.2f" % matmul(1000 if n < 0 else n))
elif b == "collatz": r = collatz(3000000 if n < 0 else n); print("%d\n%d" % r)
elif b == "sort": r = sortb(10000000 if n < 0 else n); print("%d\n%d" % r)
elif b == "hash": r = hashb(4000000 if n < 0 else n); print("%d\n%d" % r)
elif b == "queens": print(queens(14 if n < 0 else n, 0, 0, 0))
elif b == "editdist": print(editdist(20000 if n < 0 else n))
elif b == "crc32": print(crc32b(100000000 if n < 0 else n))
else:
    sys.stderr.write("usage: python bench.py fib|sieve|nbody|spectral|fannkuch|trees|mandelbrot|matmul|collatz|sort|hash|queens|editdist|crc32 [n]\n"); sys.exit(1)