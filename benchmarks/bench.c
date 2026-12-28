// C reference for the OmogiScript benchmark suite. Same algorithms, same sizes, same checks.
// Build: gcc -O3 -march=native bench.c -o bench_c -lm      (or: clang -O3 -march=native ...)
// Run:   bench_c fib|sieve|nbody|spectral|fannkuch|trees|mandelbrot|matmul|collatz|sort|hash|queens|editdist|crc32 [n]
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <pthread.h>
#include <setjmp.h>

static long long fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }

static long long sieve(long long n) {
    unsigned char* s = (unsigned char*)malloc((size_t)n + 1);
    for (long long k = 0; k <= n; k++) s[k] = 0;
    long long count = 0;
    for (long long i = 2; i <= n; i++) {
        if (s[i] == 0) { count++; for (long long j = i * i; j <= n; j += i) s[j] = 1; }
    }
    free(s);
    return count;
}

#define PI 3.141592653589793
#define SOLAR_MASS (4 * PI * PI)
#define DAYS 365.24
static double x[5], y[5], z[5], vx[5], vy[5], vz[5], m[5];

static void nb_init(void) {
    double X[5] = {0, 4.84143144246472090e+00, 8.34336671824457987e+00, 1.28943695621391310e+01, 1.53796971148509165e+01};
    double Y[5] = {0, -1.16032004402742839e+00, 4.12479856412430479e+00, -1.51111514016986312e+01, -2.59193146099879641e+01};
    double Z[5] = {0, -1.03622044471123109e-01, -4.03523417114321381e-01, -2.23307578892655734e-01, 1.79258772950371181e-01};
    double VX[5] = {0, 1.66007664274403694e-03, -2.76742510726862411e-03, 2.96460137564761618e-03, 2.68067772490389322e-03};
    double VY[5] = {0, 7.69901118419740425e-03, 4.99852801234917238e-03, 2.37847173959480950e-03, 1.62824170038242295e-03};
    double VZ[5] = {0, -6.90460016972063023e-05, 2.30417297573763929e-05, -2.96589568540237556e-05, -9.51592254519715870e-05};
    double M[5] = {1, 9.54791938424326609e-04, 2.85885980666130812e-04, 4.36624404335156298e-05, 5.15138902046611451e-05};
    for (int i = 0; i < 5; i++) {
        x[i] = X[i]; y[i] = Y[i]; z[i] = Z[i];
        vx[i] = VX[i] * DAYS; vy[i] = VY[i] * DAYS; vz[i] = VZ[i] * DAYS;
        m[i] = M[i] * SOLAR_MASS;
    }
    double px = 0, py = 0, pz = 0;
    for (int i = 0; i < 5; i++) { px += vx[i] * m[i]; py += vy[i] * m[i]; pz += vz[i] * m[i]; }
    vx[0] = -px / SOLAR_MASS; vy[0] = -py / SOLAR_MASS; vz[0] = -pz / SOLAR_MASS;
}
static double nb_energy(void) {
    double e = 0;
    for (int i = 0; i < 5; i++) {
        e += 0.5 * m[i] * (vx[i] * vx[i] + vy[i] * vy[i] + vz[i] * vz[i]);
        for (int j = i + 1; j < 5; j++) {
            double dx = x[i] - x[j], dy = y[i] - y[j], dz = z[i] - z[j];
            e -= (m[i] * m[j]) / sqrt(dx * dx + dy * dy + dz * dz);
        }
    }
    return e;
}
static void nb_advance(double dt) {
    for (int i = 0; i < 5; i++) {
        for (int j = i + 1; j < 5; j++) {
            double dx = x[i] - x[j], dy = y[i] - y[j], dz = z[i] - z[j];
            double d2 = dx * dx + dy * dy + dz * dz;
            double mag = dt / (d2 * sqrt(d2));
            vx[i] -= dx * m[j] * mag; vy[i] -= dy * m[j] * mag; vz[i] -= dz * m[j] * mag;
            vx[j] += dx * m[i] * mag; vy[j] += dy * m[i] * mag; vz[j] += dz * m[i] * mag;
        }
    }
    for (int i = 0; i < 5; i++) { x[i] += dt * vx[i]; y[i] += dt * vy[i]; z[i] += dt * vz[i]; }
}

static double sp_a(int i, int j) { return 1.0 / (double)((i + j) * (i + j + 1) / 2 + i + 1); }
static void sp_mulAv(int n, const double* v, double* av) {
    for (int i = 0; i < n; i++) { double s = 0; for (int j = 0; j < n; j++) s += sp_a(i, j) * v[j]; av[i] = s; }
}
static void sp_mulAtv(int n, const double* v, double* atv) {
    for (int i = 0; i < n; i++) { double s = 0; for (int j = 0; j < n; j++) s += sp_a(j, i) * v[j]; atv[i] = s; }
}
static double spectral(int n) {
    double* u = malloc(n * sizeof(double)); double* v = malloc(n * sizeof(double)); double* t = malloc(n * sizeof(double));
    for (int i = 0; i < n; i++) u[i] = 1.0;
    for (int k = 0; k < 10; k++) {
        sp_mulAv(n, u, t); sp_mulAtv(n, t, v);
        sp_mulAv(n, v, t); sp_mulAtv(n, t, u);
    }
    double vbv = 0, vv = 0;
    for (int i = 0; i < n; i++) { vbv += u[i] * v[i]; vv += v[i] * v[i]; }
    free(u); free(v); free(t);
    return sqrt(vbv / vv);
}

static void fannkuch(int n, long long* checksum, long long* maxflips) {
    int p[32], q[32], s[32], cnt[32];
    int sign = 1; long long sum = 0; int maxf = 0;
    for (int i = 0; i < n; i++) { p[i] = i; q[i] = i; s[i] = i; }
    for (;;) {
        int q0 = p[0];
        if (q0 != 0) {
            for (int i = 1; i < n; i++) q[i] = p[i];
            int flips = 1;
            for (;;) {
                int qq = q[q0];
                if (qq == 0) { sum += sign * flips; if (flips > maxf) maxf = flips; break; }
                q[q0] = q0;
                if (q0 >= 3) { int i = 1, j = q0 - 1, t; do { t = q[i]; q[i] = q[j]; q[j] = t; i++; j--; } while (i < j); }
                q0 = qq; flips++;
            }
        }
        if (sign == 1) { int t = p[1]; p[1] = p[0]; p[0] = t; sign = -1; }
        else {
            int t = p[1]; p[1] = p[2]; p[2] = t; sign = 1;
            for (int i = 2; i < n; i++) {
                int sx = s[i];
                if (sx != 0) { s[i] = sx - 1; break; }
                if (i == n - 1) { *checksum = sum; *maxflips = maxf; return; }
                s[i] = i;
                t = p[0]; for (int j = 0; j <= i; j++) p[j] = p[j + 1]; p[i + 1] = t;
            }
        }
    }
}

typedef struct Node { struct Node* l; struct Node* r; } Node;
static Node* mk(int d) { Node* n = malloc(sizeof(Node)); if (d > 0) { n->l = mk(d - 1); n->r = mk(d - 1); } else { n->l = n->r = 0; } return n; }
static long long chk(Node* n) { return n->l ? 1 + chk(n->l) + chk(n->r) : 1; }
static void fr(Node* n) { if (n->l) { fr(n->l); fr(n->r); } free(n); }
static long long trees(int maxd) {
    long long total = 0;
    for (int d = 4; d <= maxd; d += 4) {
        long long iters = 1LL << (maxd - d + 4);
        for (long long i = 0; i < iters; i++) { Node* t = mk(d); total += chk(t); fr(t); }
    }
    return total;
}


static long long lcg(long long s) { return (s * 1103515245LL + 12345LL) & 0x7fffffffLL; }
#define MODP 1000000007LL
static long long mandel(int n) {
    long long cnt = 0;
    for (int py = 0; py < n; py++) {
        double ci = 2.0 * py / n - 1.0;
        for (int px = 0; px < n; px++) {
            double cr = 2.0 * px / n - 1.5, zr = 0, zi = 0; int k = 0;
            while (k < 50 && zr * zr + zi * zi <= 4.0) { double t = zr * zr - zi * zi + cr; zi = 2.0 * zr * zi + ci; zr = t; k++; }
            if (k == 50) cnt++;
        }
    }
    return cnt;
}
static double matmul(int n) {
    size_t N = (size_t)n * n;
    double *a = malloc(N * 8), *b = malloc(N * 8), *c = calloc(N, 8);
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { a[(size_t)i * n + j] = ((i * j) % 10) * 0.5; b[(size_t)i * n + j] = ((i + j) % 10) * 0.5; }
    for (int i = 0; i < n; i++) for (int k = 0; k < n; k++) { double aik = a[(size_t)i * n + k]; for (int j = 0; j < n; j++) c[(size_t)i * n + j] += aik * b[(size_t)k * n + j]; }
    double s = 0; for (size_t i = 0; i < N; i++) s += c[i];
    free(a); free(b); free(c); return s;
}
static void collatz(long long lim, long long* bs, long long* bl) {
    long long best = 0, start = 1;
    for (long long s = 1; s < lim; s++) { long long x = s, st = 0; while (x != 1) { x = (x & 1) ? 3 * x + 1 : x / 2; st++; } if (st > best) { best = st; start = s; } }
    *bs = start; *bl = best;
}
static void qs(int* a, int lo, int hi) {
    while (lo < hi) {
        int pivot = a[(lo + hi) / 2], i = lo, j = hi;
        while (i <= j) { while (a[i] < pivot) i++; while (a[j] > pivot) j--; if (i <= j) { int t = a[i]; a[i] = a[j]; a[j] = t; i++; j--; } }
        if (j - lo < hi - i) { qs(a, lo, j); lo = i; } else { qs(a, i, hi); hi = j; }
    }
}
static void sortb(int n, long long* chk, int* ok) {
    int* a = malloc((size_t)n * 4); long long s = 12345;
    for (int i = 0; i < n; i++) { s = lcg(s); a[i] = (int)s; }
    qs(a, 0, n - 1);
    long long c = 0; int sorted = 1;
    for (int i = 0; i < n; i++) { c = (c + (long long)a[i] * (i % 7 + 1)) % MODP; if (i > 0 && a[i - 1] > a[i]) sorted = 0; }
    free(a); *chk = c; *ok = sorted;
}
static void hashb(int n, long long* distinct, long long* hits) {
    long long m = (long long)n * 3 / 4 + 1; size_t cap = 1; while (cap < (size_t)n * 2) cap <<= 1;
    unsigned mask = (unsigned)(cap - 1); int* t = malloc(cap * 4); memset(t, 0xff, cap * 4);
    long long d = 0, h2 = 0;
    for (long long i = 0; i < n; i++) {
        int k = (int)((i * 7919 + 13) % m); unsigned h = (((unsigned)k * 2654435761u) >> 4) & mask;
        while (t[h] != -1 && t[h] != k) h = (h + 1) & mask;
        if (t[h] == -1) { t[h] = k; d++; }
    }
    for (long long i = 0; i < n; i++) {
        int k = (int)((i * 104729 + 5) % (2 * m)); unsigned h = (((unsigned)k * 2654435761u) >> 4) & mask;
        while (t[h] != -1 && t[h] != k) h = (h + 1) & mask;
        if (t[h] == k) h2++;
    }
    free(t); *distinct = d; *hits = h2;
}
static long long queens(int n, int cols, int d1, int d2) {
    int all = (1 << n) - 1; if (cols == all) return 1;
    long long c = 0; int avail = all & ~(cols | d1 | d2);
    while (avail) { int bit = avail & -avail; avail ^= bit; c += queens(n, cols | bit, ((d1 | bit) << 1) & all, (d2 | bit) >> 1); }
    return c;
}
static int editdist(int n) {
    unsigned char *a = malloc(n), *b = malloc(n); long long s = 777;
    for (int i = 0; i < n; i++) { s = lcg(s); a[i] = (unsigned char)('a' + ((s >> 16) & 3)); }
    s = 999;
    for (int i = 0; i < n; i++) { s = lcg(s); b[i] = (unsigned char)('a' + ((s >> 16) & 3)); }
    int *prev = malloc((n + 1) * 4), *cur = malloc((n + 1) * 4);
    for (int j = 0; j <= n; j++) prev[j] = j;
    for (int i = 1; i <= n; i++) {
        cur[0] = i;
        for (int j = 1; j <= n; j++) {
            int cost = a[i - 1] == b[j - 1] ? 0 : 1, v = prev[j - 1] + cost, u = prev[j] + 1, w = cur[j - 1] + 1;
            if (u < v) v = u; if (w < v) v = w; cur[j] = v;
        }
        int* t = prev; prev = cur; cur = t;
    }
    int r = prev[n]; free(a); free(b); free(prev); free(cur); return r;
}
static unsigned crc32b(long long n) {
    unsigned tab[256];
    for (unsigned i = 0; i < 256; i++) { unsigned c = i; for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1; tab[i] = c; }
    unsigned crc = 0xFFFFFFFFu; long long s = 4242;
    for (long long i = 0; i < n; i++) { s = lcg(s); unsigned char byte = (unsigned char)((s >> 16) & 255); crc = tab[(crc ^ byte) & 255] ^ (crc >> 8); }
    return crc ^ 0xFFFFFFFFu;
}


// ---- library, thread and allocation tests (throw and trynothrow use setjmp/longjmp) ----
typedef long long i64;
#define MODV 1000000007LL
static i64 mix(i64 a, i64 v) { return (a * 31 + v) % MODV; }

typedef struct { char* p; size_t n, cap; } Str;
static void sadd(Str* s, const char* t, size_t k) {
    if (s->n + k + 1 > s->cap) { s->cap = (s->n + k + 1) * 2; s->p = (char*)realloc(s->p, s->cap); }
    memcpy(s->p + s->n, t, k); s->n += k; s->p[s->n] = 0;
}
static i64 strbuild(i64 n) {
    i64 a = 0;
    for (i64 r = 0; r < n; r++) {
        Str s = {0, 0, 0};
        for (i64 i = 0; i < 1000; i++) {
            char num[32]; int k = snprintf(num, sizeof num, "%lld", i + r);
            sadd(&s, "item ", 5); sadd(&s, num, (size_t)k); sadd(&s, ";", 1);
        }
        a = mix(a, (i64)s.n); free(s.p);
    }
    return a;
}
static i64 strsearch(i64 n) {
    Str s = {0, 0, 0};
    for (int i = 0; i < 1000; i++) sadd(&s, "abcdefgh ", 9);
    sadd(&s, "needle", 6);
    i64 a = 0;
    for (i64 r = 0; r < n; r++) {
        s.p[r % 8000] = (char)('a' + r % 7);
        const char* f = strstr(s.p, "needle");
        a = mix(a, f ? (i64)(f - s.p) : -1);
    }
    free(s.p); return a;
}
static i64 list_test(i64 n) {
    i64 a = 0;
    for (int r = 0; r < 10; r++) {
        i64* v = 0; size_t len = 0, cap = 0;
        for (i64 i = 0; i < n; i++) {
            if (len == cap) { cap = cap ? cap * 2 : 8; v = (i64*)realloc(v, cap * sizeof *v); }
            v[len++] = i ^ r;
        }
        for (i64 i = 0; i < n; i++) a = mix(a, v[i]);
        free(v);
    }
    return a;
}
// open addressing: C has no standard map
static i64 map_test(i64 n) {
    size_t cap = 16; while (cap < (size_t)n * 2) cap *= 2;
    i64* key = (i64*)malloc(cap * sizeof *key); i64* val = (i64*)malloc(cap * sizeof *val);
    for (size_t i = 0; i < cap; i++) key[i] = -1;
    for (i64 i = 0; i < n * 5; i++) {
        i64 k = i < n ? i * 7 : i - n;
        size_t h = (size_t)(((unsigned long long)k * 11400714819323198485ULL) >> 32) & (cap - 1);
        while (key[h] != -1 && key[h] != k) h = (h + 1) & (cap - 1);
        static i64 a = 0;
        if (i == 0) a = 0;
        if (i < n) { key[h] = k; val[h] = i; }
        else if (key[h] == k) a = mix(a, val[h]);
        if (i == n * 5 - 1) { free(key); free(val); return a; }
    }
    free(key); free(val); return 0;
}
typedef struct Shape { i64 (*area)(struct Shape*, i64); } Shape;
static i64 sq(Shape* s, i64 x) { (void)s; return x + 1; }
static i64 tri(Shape* s, i64 x) { (void)s; return x ^ 5; }
static i64 virtual_test(i64 n) {
    Shape* s[2] = { (Shape*)malloc(sizeof(Shape)), (Shape*)malloc(sizeof(Shape)) };
    s[0]->area = sq; s[1]->area = tri;
    i64 a = 0;
    for (i64 i = 0; i < n; i++) { Shape* p = s[a & 1]; a = mix(a, p->area(p, i)); }
    free(s[0]); free(s[1]); return a;
}
typedef struct { i64 v; } Obj;
static i64 g_dead = 0;
static void obj_free(Obj* p) { if (p) { g_dead += p->v & 3; free(p); } }
static i64 dtor_test(i64 n) {
    Obj* ring[64] = {0};
    for (i64 i = 0; i < n; i++) { obj_free(ring[i & 63]); ring[i & 63] = (Obj*)malloc(sizeof(Obj)); ring[i & 63]->v = i; }
    for (int i = 0; i < 64; i++) obj_free(ring[i]);
    return g_dead;
}
static i64 add1(i64 x) { return x + 1; }
static i64 xor5(i64 x) { return x ^ 5; }
static i64 fnptr_test(i64 n) {
    i64 (*f[2])(i64) = { add1, xor5 };
    i64 a = 0;
    for (i64 i = 0; i < n; i++) a = mix(a, f[a & 1](i));
    return a;
}
// closure written as a context struct plus a function
typedef struct { i64 k; } Ctx;
static i64 add_k(const Ctx* c, i64 x) { return x + c->k; }
static i64 closure_test(i64 n) {
    Ctx c = { n & 1023 }; i64 a = 0;
    for (i64 i = 0; i < n; i++) a = mix(a, add_k(&c, i));
    return a;
}
// C has no exceptions: try/throw is written with setjmp/longjmp
static jmp_buf jb;
static int thrown;
static i64 checked(i64 x) { if (x < 0) { thrown = 1; longjmp(jb, 1); } return x + 1; }
static i64 trynothrow_test(i64 n) {
    i64 a = 0;
    for (i64 i = 0; i < n; i++) { if (!setjmp(jb)) a = mix(a, checked(i)); else a = 0; }
    return a;
}
static i64 thrower(i64 i) { if ((i & 1) == 0) { thrown = (int)(i & 255); longjmp(jb, 1); } return i; }
static i64 throw_test(i64 n) {
    i64 a = 0;
    for (i64 i = 0; i < n; i++) { if (!setjmp(jb)) a = mix(a, thrower(i)); else a = mix(a, thrown); }
    return a;
}
static i64 print_test(i64 n) { for (i64 i = 0; i < n; i++) printf("%lld\n", i); return n; }
static i64 fileio_test(i64 n) {
    static unsigned char buf[65536];
    for (int i = 0; i < 65536; i++) buf[i] = (unsigned char)(i * 7);
    i64 a = 0;
    for (i64 r = 0; r < n; r++) {
        buf[0] = (unsigned char)r;
        FILE* f = fopen("bench_more.tmp", "wb"); if (!f) return -1;
        fwrite(buf, 1, 65536, f); fclose(f);
        f = fopen("bench_more.tmp", "rb"); if (!f) return -1;
        size_t got = fread(buf, 1, 65536, f); fclose(f);
        a = mix(a, (i64)got + buf[0]);
    }
    remove("bench_more.tmp"); return a;
}

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static i64 total = 0;
static void bump(i64 k) { pthread_mutex_lock(&mu); total += k; pthread_mutex_unlock(&mu); }
static void* one(void* p) { (void)p; bump(1); return 0; }
static void* locker(void* p) { (void)p; for (int i = 0; i < 2000000; i++) bump(1); return 0; }
static void* allocator(void* p) {
    (void)p;
    Obj* ring[64] = {0}; i64 sum = 0;
    for (i64 i = 0; i < 3000000; i++) { free(ring[i & 63]); ring[i & 63] = (Obj*)malloc(sizeof(Obj)); ring[i & 63]->v = i; sum += ring[i & 63]->v & 1; }
    for (int i = 0; i < 64; i++) free(ring[i]);
    bump(sum); return 0;
}
static i64 part[64];
static int nthreads = 1;
static void* work(void* p) {
    i64 id = (i64)(size_t)p, a = 0, end = 400000000LL * (id + 1) / nthreads;
    for (i64 i = 400000000LL * id / nthreads; i < end; i++) a += (i * 31 + (i >> 3)) % 1000003;
    part[id] = a; return 0;
}
static i64 alloc_test(void) {
    static unsigned char* live[4096];
    i64 s = 1, a = 0;
    for (i64 i = 0; i < 5000000; i++) {
        s = (s * 1103515245 + 12345) & 0x7fffffff;
        i64 slot = (s >> 8) & 4095, size = 16 + ((s >> 3) & 4080);
        if (live[slot]) { a += live[slot][0]; free(live[slot]); }
        live[slot] = (unsigned char*)malloc((size_t)size);
        live[slot][0] = (unsigned char)i; live[slot][size - 1] = 1;
    }
    for (int i = 0; i < 4096; i++) free(live[i]);
    return a;
}

// returns -1 if the name is not one of these tests
static int run_extra(const char* k, int argc, char** argv) {
    static const struct { const char* name; i64 n; i64 (*fn)(i64); } t[] = {
        {"strbuild", 10000, strbuild}, {"strsearch", 1000000, strsearch}, {"list", 2000000, list_test},
        {"map", 1000000, map_test}, {"virtual", 200000000, virtual_test}, {"dtor", 20000000, dtor_test},
        {"fnptr", 200000000, fnptr_test}, {"closure", 300000000, closure_test}, {"trynothrow", 200000000, trynothrow_test}, {"throw", 1000000, throw_test}, {"print", 1000000, print_test}, {"fileio", 2000, fileio_test} };
    for (size_t j = 0; j < sizeof t / sizeof *t; j++) if (!strcmp(k, t[j].name)) {
        i64 got = t[j].fn(argc > 2 ? atoll(argv[2]) : t[j].n);
        printf("RESULT %s %lld\n", k, got); return 0;
    }
    if (!strcmp(k, "empty")) return 0;
    if (!strcmp(k, "spawn")) { for (int i = 0; i < 5000; i++) { pthread_t h; pthread_create(&h, 0, one, 0); pthread_join(h, 0); } }
    else if (!strcmp(k, "mutex") || !strcmp(k, "tnew")) {
        pthread_t h[4];
        for (int i = 0; i < 4; i++) pthread_create(&h[i], 0, k[0] == 'm' ? locker : allocator, 0);
        for (int i = 0; i < 4; i++) pthread_join(h[i], 0);
    }
    else if (!strcmp(k, "alloc")) { printf("RESULT %lld\n", alloc_test()); return 0; }
    else if (!strcmp(k, "par")) {
        nthreads = argc > 2 ? atoi(argv[2]) : 1;
        if (nthreads < 1 || nthreads > 64) return 1;
        pthread_t h[64]; i64 sum = 0;
        for (int i = 0; i < nthreads; i++) pthread_create(&h[i], 0, work, (void*)(size_t)i);
        for (int i = 0; i < nthreads; i++) { pthread_join(h[i], 0); sum += part[i]; }
        printf("RESULT %lld\n", sum); return 0;
    }
    else return -1;
    printf("RESULT %s %lld\n", k, total); return 0;
}

int main(int argc, char** argv) {
    { int r = run_extra(argc > 1 ? argv[1] : "", argc, argv); if (r >= 0) return r; }
    const char* b = argc > 1 ? argv[1] : "";
    long long n = argc > 2 ? atoll(argv[2]) : -1;
    if (!strcmp(b, "fib")) { printf("%lld\n", fib(n < 0 ? 40 : (int)n)); }
    else if (!strcmp(b, "sieve")) { printf("%lld\n", sieve(n < 0 ? 100000000LL : n)); }
    else if (!strcmp(b, "nbody")) { nb_init(); printf("%.9f\n", nb_energy()); long long s = n < 0 ? 50000000LL : n; for (long long i = 0; i < s; i++) nb_advance(0.01); printf("%.9f\n", nb_energy()); }
    else if (!strcmp(b, "spectral")) { printf("%.9f\n", spectral(n < 0 ? 5500 : (int)n)); }
    else if (!strcmp(b, "fannkuch")) { long long c, f; fannkuch(n < 0 ? 11 : (int)n, &c, &f); printf("%lld\nPfannkuchen(%d) = %lld\n", c, n < 0 ? 11 : (int)n, f); }
    else if (!strcmp(b, "trees")) { printf("%lld\n", trees(n < 0 ? 20 : (int)n)); }
    else if (!strcmp(b, "mandelbrot")) { printf("%lld\n", mandel(n < 0 ? 4000 : (int)n)); }
    else if (!strcmp(b, "matmul")) { printf("%.2f\n", matmul(n < 0 ? 1000 : (int)n)); }
    else if (!strcmp(b, "collatz")) { long long s, l; collatz(n < 0 ? 3000000LL : n, &s, &l); printf("%lld\n%lld\n", s, l); }
    else if (!strcmp(b, "sort")) { long long c; int ok; sortb(n < 0 ? 10000000 : (int)n, &c, &ok); printf("%lld\n%d\n", c, ok); }
    else if (!strcmp(b, "hash")) { long long d, h; hashb(n < 0 ? 4000000 : (int)n, &d, &h); printf("%lld\n%lld\n", d, h); }
    else if (!strcmp(b, "queens")) { int q = n < 0 ? 14 : (int)n; printf("%lld\n", queens(q, 0, 0, 0)); }
    else if (!strcmp(b, "editdist")) { printf("%d\n", editdist(n < 0 ? 20000 : (int)n)); }
    else if (!strcmp(b, "crc32")) { printf("%u\n", crc32b(n < 0 ? 100000000LL : n)); }
    else { fprintf(stderr, "usage: bench_c fib|sieve|nbody|spectral|fannkuch|trees|mandelbrot|matmul|collatz|sort|hash|queens|editdist|crc32 [n]\n"); return 1; }
    return 0;
}