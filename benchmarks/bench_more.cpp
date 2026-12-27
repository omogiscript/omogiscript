// C++ reference for bench_more.oms: same names, sizes and results. clang++ -std=c++17 -O3 -march=native
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <unordered_map>
typedef long long i64;
static const i64 M = 1000000007LL;
static i64 mix(i64 a, i64 v) { return (a * 31 + v) % M; }

static i64 strbuild(i64 n) {
    i64 a = 0;
    for (i64 r = 0; r < n; r++) {
        std::string s;
        for (i64 i = 0; i < 1000; i++) { s += "item "; s += std::to_string(i + r); s += ';'; }
        a = mix(a, (i64)s.size());
    }
    return a;
}
static i64 strsearch(i64 n) {
    std::string s;
    for (int i = 0; i < 1000; i++) s += "abcdefgh ";
    s += "needle";
    i64 a = 0;
    for (i64 r = 0; r < n; r++) { s[r % 8000] = 'a' + (char)(r % 7); a = mix(a, (i64)s.find("needle")); }
    return a;
}
static i64 list(i64 n) {
    i64 a = 0;
    for (int r = 0; r < 10; r++) {
        std::vector<i64> v;
        for (i64 i = 0; i < n; i++) v.push_back(i ^ r);
        for (i64 i = 0; i < n; i++) a = mix(a, v[i]);
    }
    return a;
}
static i64 map(i64 n) {
    std::unordered_map<i64, i64> m;
    for (i64 i = 0; i < n; i++) m[i * 7] = i;
    i64 a = 0;
    for (i64 i = 0; i < n * 4; i++) { auto it = m.find(i); if (it != m.end()) a = mix(a, it->second); }
    return a;
}
struct Shape { virtual i64 area(i64 x) { return x; } virtual ~Shape() {} };
struct Sq : Shape { i64 area(i64 x) override { return x + 1; } };
struct Tri : Shape { i64 area(i64 x) override { return x ^ 5; } };
static i64 virt(i64 n) {
    Shape* s[2] = { new Sq(), new Tri() };
    i64 a = 0;
    for (i64 i = 0; i < n; i++) a = mix(a, s[a & 1]->area(i));
    delete s[0]; delete s[1];
    return a;
}
static i64 g_dead = 0;
struct Obj { i64 v; Obj(i64 x) : v(x) {} ~Obj() { g_dead += v & 3; } };
static i64 dtor(i64 n) {
    Obj* ring[64] = {};
    for (i64 i = 0; i < n; i++) { delete ring[i & 63]; ring[i & 63] = new Obj(i); }
    for (Obj* p : ring) delete p;
    return g_dead;
}
static i64 add1(i64 x) { return x + 1; }
static i64 xor5(i64 x) { return x ^ 5; }
static i64 fnptr(i64 n) {
    i64 (*f[2])(i64) = { add1, xor5 };
    i64 a = 0;
    for (i64 i = 0; i < n; i++) a = mix(a, f[a & 1](i));
    return a;
}
static i64 closure(i64 n) {
    i64 k = n & 1023, a = 0;
    auto f = [&](i64 x) { return x + k; };
    for (i64 i = 0; i < n; i++) a = mix(a, f(i));
    return a;
}
static i64 checked(i64 x) { if (x < 0) throw 1; return x + 1; }
static i64 trynothrow(i64 n) {
    i64 a = 0;
    for (i64 i = 0; i < n; i++) { try { a = mix(a, checked(i)); } catch (int) { a = 0; } }
    return a;
}
static i64 thrower(i64 i) { if ((i & 1) == 0) throw (int)(i & 255); return i; }
static i64 throws_(i64 n) {
    i64 a = 0;
    for (i64 i = 0; i < n; i++) { try { a = mix(a, thrower(i)); } catch (int e) { a = mix(a, e); } }
    return a;
}
static i64 print(i64 n) { for (i64 i = 0; i < n; i++) printf("%lld\n", i); return n; }
static i64 fileio(i64 n) {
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
    remove("bench_more.tmp");
    return a;
}
struct B { const char* name; i64 n; i64 (*fn)(i64); };
int main(int argc, char** argv) {
    const B all[] = { {"strbuild", 10000, strbuild}, {"strsearch", 1000000, strsearch}, {"list", 2000000, list},
        {"map", 1000000, map}, {"virtual", 200000000, virt}, {"dtor", 20000000, dtor}, {"fnptr", 200000000, fnptr},
        {"closure", 300000000, closure}, {"trynothrow", 200000000, trynothrow}, {"throw", 1000000, throws_},
        {"print", 1000000, print}, {"fileio", 2000, fileio} };
    if (argc > 1 && !strcmp(argv[1], "empty")) return 0;
    for (const B& b : all) if (argc > 1 && !strcmp(argv[1], b.name)) {
        i64 got = b.fn(argc > 2 ? atoll(argv[2]) : b.n);
        printf("RESULT %s %lld\n", b.name, got);
        return 0;
    }
    puts("usage: bench_more <strbuild|strsearch|list|map|virtual|dtor|fnptr|closure|trynothrow|throw|print|fileio|empty> [size]");
    return 1;
}
