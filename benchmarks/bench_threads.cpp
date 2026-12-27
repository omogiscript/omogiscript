// C++ reference for bench_threads.oms. clang++ -std=c++17 -O3 -march=native
#include <cstdio>
#include <cstring>
#include <mutex>
#include <thread>
struct Node { long long v; };
static std::mutex mu;
static long long total = 0;
static void one() { std::lock_guard<std::mutex> g(mu); total++; }
static void locker() { for (int i = 0; i < 2000000; i++) one(); }
static void allocator() {
    Node* ring[64] = {};
    long long sum = 0;
    for (long long i = 0; i < 3000000; i++) { delete ring[i & 63]; ring[i & 63] = new Node{i}; sum += ring[i & 63]->v & 1; }
    for (Node* p : ring) delete p;
    std::lock_guard<std::mutex> g(mu); total += sum;
}
static void four(void (*f)()) { std::thread t[4]; for (auto& x : t) x = std::thread(f); for (auto& x : t) x.join(); }
int main(int argc, char** argv) {
    const char* k = argc > 1 ? argv[1] : "";
    if (!strcmp(k, "spawn")) for (int i = 0; i < 5000; i++) { std::thread t(one); t.join(); }
    else if (!strcmp(k, "mutex")) four(locker);
    else if (!strcmp(k, "tnew")) four(allocator);
    else { puts("usage: bench_threads <spawn|mutex|tnew>"); return 1; }
    printf("RESULT %s %lld\n", k, total);
}
