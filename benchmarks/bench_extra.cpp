// C++ reference for bench_extra.oms.  bench_extra <par|alloc> [threads]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
typedef long long i64;
static const i64 TOTAL = 400000000;
static i64 part[64];
static void work(int id, int n) {
    i64 a = 0, end = TOTAL * (id + 1) / n;
    for (i64 i = TOTAL * id / n; i < end; i++) a += (i * 31 + (i >> 3)) % 1000003;
    part[id] = a;
}
// Blocks of 16..4096 bytes with mixed lifetimes, 4096 alive at once.
static i64 alloc() {
    static unsigned char* live[4096];
    i64 s = 1, a = 0;
    for (i64 i = 0; i < 5000000; i++) {
        s = (s * 1103515245 + 12345) & 0x7fffffff;
        i64 slot = (s >> 8) & 4095, size = 16 + ((s >> 3) & 4080);
        if (live[slot]) { a += live[slot][0]; free(live[slot]); }
        live[slot] = (unsigned char*)malloc(size);
        live[slot][0] = (unsigned char)i;
        live[slot][size - 1] = 1;
    }
    for (auto p : live) free(p);
    return a;
}
int main(int argc, char** argv) {
    if (argc > 1 && !strcmp(argv[1], "alloc")) { printf("RESULT %lld\n", alloc()); return 0; }
    if (argc > 1 && !strcmp(argv[1], "par")) {
        int n = argc > 2 ? atoi(argv[2]) : 1;
        if (n < 1 || n > 64) return 1;
        std::thread t[64];
        for (int i = 0; i < n; i++) t[i] = std::thread(work, i, n);
        i64 sum = 0;
        for (int i = 0; i < n; i++) { t[i].join(); sum += part[i]; }
        printf("RESULT %lld\n", sum);
        return 0;
    }
    puts("usage: bench_extra <par|alloc> [threads]");
    return 1;
}
