// Zig 0.17 reference. Same algorithms, sizes and results as bench.c. Usage: bench_zig <name> [size]
// Build: zig build-exe -O ReleaseFast -mcpu=native -lc bench.zig
const std = @import("std");

extern "c" fn printf(fmt: [*:0]const u8, ...) c_int;
extern "c" fn malloc(n: usize) ?*anyopaque;
extern "c" fn free(p: ?*anyopaque) void;
extern "c" fn fopen(path: [*:0]const u8, mode: [*:0]const u8) ?*anyopaque;
extern "c" fn fread(p: [*]u8, size: usize, n: usize, f: *anyopaque) usize;
extern "c" fn fwrite(p: [*]const u8, size: usize, n: usize, f: *anyopaque) usize;
extern "c" fn fclose(f: *anyopaque) c_int;
extern "c" fn remove(path: [*:0]const u8) c_int;

const gpa = std.heap.c_allocator;

fn make(comptime T: type, n: usize) []T {
    return gpa.alloc(T, n) catch @panic("out of memory");
}
fn create(comptime T: type) *T {
    return gpa.create(T) catch @panic("out of memory");
}

// ---- core ----

fn fib(n: i64) i64 {
    return if (n < 2) n else fib(n - 1) + fib(n - 2);
}

fn sieve(n: usize) i64 {
    const s = make(u8, n + 1);
    defer gpa.free(s);
    @memset(s, 0);
    var count: i64 = 0;
    var i: usize = 2;
    while (i <= n) : (i += 1) {
        if (s[i] == 0) {
            count += 1;
            var j = i * i;
            while (j <= n) : (j += i) s[j] = 1;
        }
    }
    return count;
}

const pi = 3.141592653589793;
const solar = 4.0 * pi * pi;
const days = 365.24;
const Body = struct { x: f64, y: f64, z: f64, vx: f64, vy: f64, vz: f64, m: f64 };

var bodies = [5]Body{
    .{ .x = 0, .y = 0, .z = 0, .vx = 0, .vy = 0, .vz = 0, .m = 1 },
    .{ .x = 4.84143144246472090e+00, .y = -1.16032004402742839e+00, .z = -1.03622044471123109e-01, .vx = 1.66007664274403694e-03, .vy = 7.69901118419740425e-03, .vz = -6.90460016972063023e-05, .m = 9.54791938424326609e-04 },
    .{ .x = 8.34336671824457987e+00, .y = 4.12479856412430479e+00, .z = -4.03523417114321381e-01, .vx = -2.76742510726862411e-03, .vy = 4.99852801234917238e-03, .vz = 2.30417297573763929e-05, .m = 2.85885980666130812e-04 },
    .{ .x = 1.28943695621391310e+01, .y = -1.51111514016986312e+01, .z = -2.23307578892655734e-01, .vx = 2.96460137564761618e-03, .vy = 2.37847173959480950e-03, .vz = -2.96589568540237556e-05, .m = 4.36624404335156298e-05 },
    .{ .x = 1.53796971148509165e+01, .y = -2.59193146099879641e+01, .z = 1.79258772950371181e-01, .vx = 2.68067772490389322e-03, .vy = 1.62824170038242295e-03, .vz = -9.51592254519715870e-05, .m = 5.15138902046611451e-05 },
};

fn nbInit() void {
    var px: f64 = 0;
    var py: f64 = 0;
    var pz: f64 = 0;
    for (&bodies) |*b| {
        b.vx *= days;
        b.vy *= days;
        b.vz *= days;
        b.m *= solar;
        px += b.vx * b.m;
        py += b.vy * b.m;
        pz += b.vz * b.m;
    }
    bodies[0].vx = -px / solar;
    bodies[0].vy = -py / solar;
    bodies[0].vz = -pz / solar;
}

fn nbEnergy() f64 {
    var e: f64 = 0;
    for (bodies, 0..) |b, i| {
        e += 0.5 * b.m * (b.vx * b.vx + b.vy * b.vy + b.vz * b.vz);
        for (bodies[i + 1 ..]) |o| {
            const dx = b.x - o.x;
            const dy = b.y - o.y;
            const dz = b.z - o.z;
            e -= (b.m * o.m) / @sqrt(dx * dx + dy * dy + dz * dz);
        }
    }
    return e;
}

fn nbAdvance(dt: f64) void {
    for (&bodies, 0..) |*b, i| {
        for (bodies[i + 1 ..]) |*o| {
            const dx = b.x - o.x;
            const dy = b.y - o.y;
            const dz = b.z - o.z;
            const d2 = dx * dx + dy * dy + dz * dz;
            const mag = dt / (d2 * @sqrt(d2));
            b.vx -= dx * o.m * mag;
            b.vy -= dy * o.m * mag;
            b.vz -= dz * o.m * mag;
            o.vx += dx * b.m * mag;
            o.vy += dy * b.m * mag;
            o.vz += dz * b.m * mag;
        }
    }
    for (&bodies) |*b| {
        b.x += dt * b.vx;
        b.y += dt * b.vy;
        b.z += dt * b.vz;
    }
}

fn spA(i: usize, j: usize) f64 {
    return 1.0 / @as(f64, @floatFromInt((i + j) * (i + j + 1) / 2 + i + 1));
}
fn mulAv(v: []const f64, av: []f64) void {
    for (av, 0..) |*out, i| {
        var s: f64 = 0;
        for (v, 0..) |x, j| s += spA(i, j) * x;
        out.* = s;
    }
}
fn mulAtv(v: []const f64, atv: []f64) void {
    for (atv, 0..) |*out, i| {
        var s: f64 = 0;
        for (v, 0..) |x, j| s += spA(j, i) * x;
        out.* = s;
    }
}
fn spectral(n: usize) f64 {
    const u = make(f64, n);
    const v = make(f64, n);
    const t = make(f64, n);
    defer {
        gpa.free(u);
        gpa.free(v);
        gpa.free(t);
    }
    @memset(u, 1.0);
    for (0..10) |_| {
        mulAv(u, t);
        mulAtv(t, v);
        mulAv(v, t);
        mulAtv(t, u);
    }
    var vbv: f64 = 0;
    var vv: f64 = 0;
    for (u, v) |a, b| {
        vbv += a * b;
        vv += b * b;
    }
    return @sqrt(vbv / vv);
}

fn fannkuch(n: usize) [2]i64 {
    var p: [32]usize = undefined;
    var q: [32]usize = undefined;
    var s: [32]usize = undefined;
    var sign: i64 = 1;
    var sum: i64 = 0;
    var maxf: i64 = 0;
    for (0..n) |i| {
        p[i] = i;
        q[i] = i;
        s[i] = i;
    }
    while (true) {
        var q0 = p[0];
        if (q0 != 0) {
            for (1..n) |i| q[i] = p[i];
            var flips: i64 = 1;
            while (true) {
                const qq = q[q0];
                if (qq == 0) {
                    sum += sign * flips;
                    maxf = @max(maxf, flips);
                    break;
                }
                q[q0] = q0;
                if (q0 >= 3) {
                    var i: usize = 1;
                    var j = q0 - 1;
                    while (true) {
                        std.mem.swap(usize, &q[i], &q[j]);
                        i += 1;
                        j -= 1;
                        if (i >= j) break;
                    }
                }
                q0 = qq;
                flips += 1;
            }
        }
        if (sign == 1) {
            std.mem.swap(usize, &p[0], &p[1]);
            sign = -1;
        } else {
            std.mem.swap(usize, &p[1], &p[2]);
            sign = 1;
            var i: usize = 2;
            while (i < n) : (i += 1) {
                const sx = s[i];
                if (sx != 0) {
                    s[i] = sx - 1;
                    break;
                }
                if (i == n - 1) return .{ sum, maxf };
                s[i] = i;
                const t = p[0];
                for (0..i + 1) |j| p[j] = p[j + 1];
                p[i + 1] = t;
            }
        }
    }
}

const Node = struct { l: ?*Node, r: ?*Node };
fn mk(d: i64) *Node {
    const n = create(Node);
    n.* = if (d > 0) .{ .l = mk(d - 1), .r = mk(d - 1) } else .{ .l = null, .r = null };
    return n;
}
fn chk(n: *const Node) i64 {
    return if (n.l) |l| 1 + chk(l) + chk(n.r.?) else 1;
}
fn release(n: *Node) void {
    if (n.l) |l| {
        release(l);
        release(n.r.?);
    }
    gpa.destroy(n);
}
fn trees(maxd: i64) i64 {
    var sum: i64 = 0;
    var d: i64 = 4;
    while (d <= maxd) : (d += 4) {
        const iters = @as(i64, 1) << @intCast(maxd - d + 4);
        var i: i64 = 0;
        while (i < iters) : (i += 1) {
            const t = mk(d);
            sum += chk(t);
            release(t);
        }
    }
    return sum;
}

fn lcg(s: i64) i64 {
    return (s * 1103515245 + 12345) & 0x7fffffff;
}

fn mandel(n: usize) i64 {
    var cnt: i64 = 0;
    const nf: f64 = @floatFromInt(n);
    for (0..n) |py| {
        const ci = 2.0 * @as(f64, @floatFromInt(py)) / nf - 1.0;
        for (0..n) |px| {
            const cr = 2.0 * @as(f64, @floatFromInt(px)) / nf - 1.5;
            var zr: f64 = 0;
            var zi: f64 = 0;
            var k: u32 = 0;
            while (k < 50 and zr * zr + zi * zi <= 4.0) : (k += 1) {
                const t = zr * zr - zi * zi + cr;
                zi = 2.0 * zr * zi + ci;
                zr = t;
            }
            if (k == 50) cnt += 1;
        }
    }
    return cnt;
}

fn matmul(n: usize) f64 {
    const a = make(f64, n * n);
    const b = make(f64, n * n);
    const c = make(f64, n * n);
    defer {
        gpa.free(a);
        gpa.free(b);
        gpa.free(c);
    }
    @memset(c, 0);
    for (0..n) |i| {
        for (0..n) |j| {
            a[i * n + j] = @as(f64, @floatFromInt((i * j) % 10)) * 0.5;
            b[i * n + j] = @as(f64, @floatFromInt((i + j) % 10)) * 0.5;
        }
    }
    for (0..n) |i| {
        for (0..n) |k| {
            const aik = a[i * n + k];
            for (0..n) |j| c[i * n + j] += aik * b[k * n + j];
        }
    }
    var s: f64 = 0;
    for (c) |v| s += v;
    return s;
}

fn collatz(lim: i64) [2]i64 {
    var best: i64 = 0;
    var start: i64 = 1;
    var s: i64 = 1;
    while (s < lim) : (s += 1) {
        var x = s;
        var st: i64 = 0;
        while (x != 1) : (st += 1) x = if (x & 1 == 1) 3 * x + 1 else @divTrunc(x, 2);
        if (st > best) {
            best = st;
            start = s;
        }
    }
    return .{ start, best };
}

fn qs(a: []i32, lo0: i64, hi0: i64) void {
    var lo = lo0;
    var hi = hi0;
    while (lo < hi) {
        const pivot = a[@intCast(@divTrunc(lo + hi, 2))];
        var i = lo;
        var j = hi;
        while (i <= j) {
            while (a[@intCast(i)] < pivot) i += 1;
            while (a[@intCast(j)] > pivot) j -= 1;
            if (i <= j) {
                std.mem.swap(i32, &a[@intCast(i)], &a[@intCast(j)]);
                i += 1;
                j -= 1;
            }
        }
        if (j - lo < hi - i) {
            qs(a, lo, j);
            lo = i;
        } else {
            qs(a, i, hi);
            hi = j;
        }
    }
}
fn sortb(n: usize) [2]i64 {
    const a = make(i32, n);
    defer gpa.free(a);
    var s: i64 = 12345;
    for (a) |*v| {
        s = lcg(s);
        v.* = @intCast(s);
    }
    qs(a, 0, @as(i64, @intCast(n)) - 1);
    var c: i64 = 0;
    var ok: i64 = 1;
    for (a, 0..) |v, i| {
        c = @rem(c + @as(i64, v) * @as(i64, @intCast(i % 7 + 1)), mod);
        if (i > 0 and a[i - 1] > v) ok = 0;
    }
    return .{ c, ok };
}

fn slotOf(k: i32, mask: usize) usize {
    return ((@as(u32, @bitCast(k)) *% 2654435761) >> 4) & mask;
}
fn hashb(n: usize) [2]i64 {
    const m: i64 = @divTrunc(@as(i64, @intCast(n)) * 3, 4) + 1;
    var cap: usize = 1;
    while (cap < n * 2) cap <<= 1;
    const mask = cap - 1;
    const t = make(i32, cap);
    defer gpa.free(t);
    @memset(t, -1);
    var d: i64 = 0;
    var hits: i64 = 0;
    for (0..n) |iu| {
        const i: i64 = @intCast(iu);
        const k: i32 = @intCast(@rem(i * 7919 + 13, m));
        var h = slotOf(k, mask);
        while (t[h] != -1 and t[h] != k) h = (h + 1) & mask;
        if (t[h] == -1) {
            t[h] = k;
            d += 1;
        }
    }
    for (0..n) |iu| {
        const i: i64 = @intCast(iu);
        const k: i32 = @intCast(@rem(i * 104729 + 5, 2 * m));
        var h = slotOf(k, mask);
        while (t[h] != -1 and t[h] != k) h = (h + 1) & mask;
        if (t[h] == k) hits += 1;
    }
    return .{ d, hits };
}

fn queens(n: u5, cols: i32, d1: i32, d2: i32) i64 {
    const all = (@as(i32, 1) << n) - 1;
    if (cols == all) return 1;
    var c: i64 = 0;
    var avail = all & ~(cols | d1 | d2);
    while (avail != 0) {
        const bit = avail & -avail;
        avail ^= bit;
        c += queens(n, cols | bit, ((d1 | bit) << 1) & all, (d2 | bit) >> 1);
    }
    return c;
}

fn editdist(n: usize) i32 {
    const a = make(u8, n);
    const b = make(u8, n);
    var prev = make(i32, n + 1);
    var cur = make(i32, n + 1);
    defer {
        gpa.free(a);
        gpa.free(b);
        gpa.free(prev);
        gpa.free(cur);
    }
    var s: i64 = 777;
    for (a) |*v| {
        s = lcg(s);
        v.* = @intCast('a' + ((s >> 16) & 3));
    }
    s = 999;
    for (b) |*v| {
        s = lcg(s);
        v.* = @intCast('a' + ((s >> 16) & 3));
    }
    for (prev, 0..) |*v, j| v.* = @intCast(j);
    for (1..n + 1) |i| {
        cur[0] = @intCast(i);
        for (1..n + 1) |j| {
            const sub = prev[j - 1] + @intFromBool(a[i - 1] != b[j - 1]);
            cur[j] = @min(sub, prev[j] + 1, cur[j - 1] + 1);
        }
        std.mem.swap([]i32, &prev, &cur);
    }
    return prev[n];
}

fn crc32b(n: i64) u32 {
    var tab: [256]u32 = undefined;
    for (&tab, 0..) |*e, i| {
        var c: u32 = @intCast(i);
        for (0..8) |_| c = if (c & 1 == 1) 0xEDB88320 ^ (c >> 1) else c >> 1;
        e.* = c;
    }
    var crc: u32 = 0xFFFFFFFF;
    var s: i64 = 4242;
    var i: i64 = 0;
    while (i < n) : (i += 1) {
        s = lcg(s);
        const byte: u32 = @intCast((s >> 16) & 255);
        crc = tab[(crc ^ byte) & 255] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFF;
}

// ---- library and language features ----

const mod = 1000000007;
fn mix(a: i64, v: i64) i64 {
    return @rem(a * 31 + v, mod);
}

fn strbuild(n: i64) i64 {
    var a: i64 = 0;
    var r: i64 = 0;
    while (r < n) : (r += 1) {
        var s: std.ArrayList(u8) = .empty;
        defer s.deinit(gpa);
        var i: i64 = 0;
        while (i < 1000) : (i += 1) {
            var num: [24]u8 = undefined;
            const text = std.fmt.bufPrint(&num, "{d}", .{i + r}) catch unreachable;
            s.appendSlice(gpa, "item ") catch @panic("oom");
            s.appendSlice(gpa, text) catch @panic("oom");
            s.append(gpa, ';') catch @panic("oom");
        }
        a = mix(a, @intCast(s.items.len));
    }
    return a;
}

fn strsearch(n: i64) i64 {
    const s = make(u8, 9006);
    defer gpa.free(s);
    for (0..1000) |i| @memcpy(s[i * 9 ..][0..9], "abcdefgh ");
    @memcpy(s[9000..], "needle");
    var a: i64 = 0;
    var r: i64 = 0;
    while (r < n) : (r += 1) {
        s[@intCast(@rem(r, 8000))] = @intCast('a' + @rem(r, 7));
        a = mix(a, if (std.mem.find(u8, s, "needle")) |p| @intCast(p) else -1);
    }
    return a;
}

fn list(n: i64) i64 {
    var a: i64 = 0;
    var r: i64 = 0;
    while (r < 10) : (r += 1) {
        var v: std.ArrayList(i64) = .empty;
        defer v.deinit(gpa);
        var i: i64 = 0;
        while (i < n) : (i += 1) v.append(gpa, i ^ r) catch @panic("oom");
        for (v.items) |x| a = mix(a, x);
    }
    return a;
}

fn mapb(n: i64) i64 {
    var m: std.AutoHashMapUnmanaged(i64, i64) = .empty;
    defer m.deinit(gpa);
    var i: i64 = 0;
    while (i < n) : (i += 1) m.put(gpa, i * 7, i) catch @panic("oom");
    var a: i64 = 0;
    i = 0;
    while (i < n * 4) : (i += 1) {
        if (m.get(i)) |v| a = mix(a, v);
    }
    return a;
}

// a virtual call: a table of function pointers
const Shape = struct { area: *const fn (*const Shape, i64) i64 };
fn sqArea(_: *const Shape, x: i64) i64 {
    return x + 1;
}
fn triArea(_: *const Shape, x: i64) i64 {
    return x ^ 5;
}
fn virt(n: i64) i64 {
    const s = [2]*Shape{ create(Shape), create(Shape) };
    defer for (s) |p| gpa.destroy(p);
    s[0].* = .{ .area = sqArea };
    s[1].* = .{ .area = triArea };
    std.mem.doNotOptimizeAway(&s);
    var a: i64 = 0;
    var i: i64 = 0;
    while (i < n) : (i += 1) {
        const p = s[@intCast(a & 1)];
        a = mix(a, p.area(p, i));
    }
    return a;
}

var dead: i64 = 0;
const Obj = struct {
    v: i64,
    fn init(v: i64) *Obj {
        const o = create(Obj);
        o.v = v;
        return o;
    }
    fn deinit(o: *Obj) void {
        dead += o.v & 3;
        gpa.destroy(o);
    }
};
fn dtor(n: i64) i64 {
    var ring: [64]?*Obj = @splat(null);
    var i: i64 = 0;
    while (i < n) : (i += 1) {
        const k: usize = @intCast(i & 63);
        if (ring[k]) |o| o.deinit();
        ring[k] = Obj.init(i);
    }
    for (ring) |p| if (p) |o| o.deinit();
    return dead;
}

fn add1(x: i64) i64 {
    return x + 1;
}
fn xor5(x: i64) i64 {
    return x ^ 5;
}
fn fnptr(n: i64) i64 {
    var f = [2]*const fn (i64) i64{ add1, xor5 };
    std.mem.doNotOptimizeAway(&f);
    var a: i64 = 0;
    var i: i64 = 0;
    while (i < n) : (i += 1) a = mix(a, f[@intCast(a & 1)](i));
    return a;
}

// Zig has no closures: a context struct with a method
const Ctx = struct {
    k: i64,
    fn call(c: *const Ctx, x: i64) i64 {
        return x + c.k;
    }
};
fn closure(n: i64) i64 {
    const c: Ctx = .{ .k = n & 1023 };
    var a: i64 = 0;
    var i: i64 = 0;
    while (i < n) : (i += 1) a = mix(a, c.call(i));
    return a;
}

fn checked(x: i64) error{Negative}!i64 {
    return if (x < 0) error.Negative else x + 1;
}
fn trynothrow(n: i64) i64 {
    var a: i64 = 0;
    var i: i64 = 0;
    while (i < n) : (i += 1) a = if (checked(i)) |v| mix(a, v) else |_| 0;
    return a;
}
// Zig errors carry no value, so the code travels beside the error
var thrown: i64 = 0;
fn thrower(i: i64) error{Thrown}!i64 {
    if (i & 1 == 0) {
        thrown = i & 255;
        return error.Thrown;
    }
    return i;
}
fn throwb(n: i64) i64 {
    var a: i64 = 0;
    var i: i64 = 0;
    while (i < n) : (i += 1) a = if (thrower(i)) |v| mix(a, v) else |_| mix(a, thrown);
    return a;
}

fn print(n: i64) i64 {
    var i: i64 = 0;
    while (i < n) : (i += 1) _ = printf("%lld\n", i);
    return n;
}

var buf: [65536]u8 = undefined;
fn fileio(n: i64) i64 {
    for (&buf, 0..) |*b, i| b.* = @truncate(i * 7);
    var a: i64 = 0;
    var r: i64 = 0;
    while (r < n) : (r += 1) {
        buf[0] = @truncate(@as(u64, @intCast(r)));
        var f = fopen("bench_more.tmp", "wb") orelse return -1;
        _ = fwrite(&buf, 1, buf.len, f);
        _ = fclose(f);
        f = fopen("bench_more.tmp", "rb") orelse return -1;
        const got = fread(&buf, 1, buf.len, f);
        _ = fclose(f);
        a = mix(a, @as(i64, @intCast(got)) + buf[0]);
    }
    _ = remove("bench_more.tmp");
    return a;
}

// ---- threads and allocation ----

var threaded: std.Io.Threaded = .init_single_threaded;
var mu: std.Io.Mutex = .init;
var total: i64 = 0;

fn bump(k: i64) void {
    const io = threaded.io();
    mu.lockUncancelable(io);
    total += k;
    mu.unlock(io);
}
fn one() void {
    bump(1);
}
fn locker() void {
    for (0..2000000) |_| bump(1);
}
fn allocator() void {
    var ring: [64]?*i64 = @splat(null);
    var sum: i64 = 0;
    var i: i64 = 0;
    while (i < 3000000) : (i += 1) {
        const k: usize = @intCast(i & 63);
        if (ring[k]) |p| gpa.destroy(p);
        const p = create(i64);
        p.* = i;
        std.mem.doNotOptimizeAway(p);
        sum += p.* & 1;
        ring[k] = p;
    }
    for (ring) |p| if (p) |q| gpa.destroy(q);
    bump(sum);
}
fn spawn(comptime f: anytype, args: anytype) std.Thread {
    return std.Thread.spawn(.{}, f, args) catch @panic("spawn failed");
}
fn four(comptime f: fn () void) void {
    var t: [4]std.Thread = undefined;
    for (&t) |*h| h.* = spawn(f, .{});
    for (t) |h| h.join();
}

var part: [64]i64 = @splat(0);
fn work(id: i64, n: i64) void {
    var a: i64 = 0;
    var i = @divTrunc(400000000 * id, n);
    const end = @divTrunc(400000000 * (id + 1), n);
    while (i < end) : (i += 1) a += @rem(i * 31 + (i >> 3), 1000003);
    part[@intCast(id)] = a;
}

fn allocTest() i64 {
    var live: [4096]?[*]u8 = @splat(null);
    var s: i64 = 1;
    var a: i64 = 0;
    var i: i64 = 0;
    while (i < 5000000) : (i += 1) {
        s = lcg(s);
        const slot: usize = @intCast((s >> 8) & 4095);
        const len: usize = @intCast(16 + ((s >> 3) & 4080));
        if (live[slot]) |p| {
            a += p[0];
            free(p);
        }
        const p: [*]u8 = @ptrCast(malloc(len) orelse @panic("oom"));
        p[0] = @truncate(@as(u64, @intCast(i)));
        p[len - 1] = 1;
        live[slot] = p;
    }
    for (live) |p| free(p);
    return a;
}

// ---- main ----

const Test = struct { name: []const u8, n: i64, f: *const fn (i64) i64 };
const tests = [_]Test{
    .{ .name = "strbuild", .n = 10000, .f = strbuild },        .{ .name = "strsearch", .n = 1000000, .f = strsearch },
    .{ .name = "list", .n = 2000000, .f = list },              .{ .name = "map", .n = 1000000, .f = mapb },
    .{ .name = "virtual", .n = 200000000, .f = virt },         .{ .name = "dtor", .n = 20000000, .f = dtor },
    .{ .name = "fnptr", .n = 200000000, .f = fnptr },          .{ .name = "closure", .n = 300000000, .f = closure },
    .{ .name = "trynothrow", .n = 200000000, .f = trynothrow }, .{ .name = "throw", .n = 1000000, .f = throwb },
    .{ .name = "print", .n = 1000000, .f = print },            .{ .name = "fileio", .n = 2000, .f = fileio },
};

fn is(a: []const u8, b: []const u8) bool {
    return std.mem.eql(u8, a, b);
}
fn size(n: i64, default: i64) usize {
    return @intCast(if (n < 0) default else n);
}

pub export fn main(argc: c_int, argv: [*]const [*:0]const u8) c_int {
    const k: []const u8 = if (argc > 1) std.mem.span(argv[1]) else "";
    const n: i64 = if (argc > 2) std.fmt.parseInt(i64, std.mem.span(argv[2]), 10) catch -1 else -1;

    for (tests) |t| {
        if (is(k, t.name)) {
            const got = t.f(if (n < 0) t.n else n);
            _ = printf("RESULT %s %lld\n", argv[1], got);
            return 0;
        }
    }
    if (is(k, "empty")) return 0;
    if (is(k, "spawn") or is(k, "mutex") or is(k, "tnew")) {
        if (is(k, "spawn")) {
            for (0..5000) |_| spawn(one, .{}).join();
        } else if (is(k, "mutex")) four(locker) else four(allocator);
        _ = printf("RESULT %s %lld\n", argv[1], total);
    } else if (is(k, "alloc")) {
        _ = printf("RESULT %lld\n", allocTest());
    } else if (is(k, "par")) {
        const count: i64 = if (n < 0) 1 else n;
        if (count < 1 or count > 64) return 1;
        var t: [64]std.Thread = undefined;
        var sum: i64 = 0;
        for (0..@intCast(count)) |i| t[i] = spawn(work, .{ @as(i64, @intCast(i)), count });
        for (0..@intCast(count)) |i| {
            t[i].join();
            sum += part[i];
        }
        _ = printf("RESULT %lld\n", sum);
    } else if (is(k, "fib")) {
        _ = printf("%lld\n", fib(@intCast(size(n, 40))));
    } else if (is(k, "sieve")) {
        _ = printf("%lld\n", sieve(size(n, 100000000)));
    } else if (is(k, "nbody")) {
        nbInit();
        _ = printf("%.9f\n", nbEnergy());
        for (0..size(n, 50000000)) |_| nbAdvance(0.01);
        _ = printf("%.9f\n", nbEnergy());
    } else if (is(k, "spectral")) {
        _ = printf("%.9f\n", spectral(size(n, 5500)));
    } else if (is(k, "fannkuch")) {
        const nn = size(n, 11);
        const r = fannkuch(nn);
        _ = printf("%lld\nPfannkuchen(%d) = %lld\n", r[0], @as(c_int, @intCast(nn)), r[1]);
    } else if (is(k, "trees")) {
        _ = printf("%lld\n", trees(@intCast(size(n, 20))));
    } else if (is(k, "mandelbrot")) {
        _ = printf("%lld\n", mandel(size(n, 4000)));
    } else if (is(k, "matmul")) {
        _ = printf("%.2f\n", matmul(size(n, 1000)));
    } else if (is(k, "collatz")) {
        const r = collatz(@intCast(size(n, 3000000)));
        _ = printf("%lld\n%lld\n", r[0], r[1]);
    } else if (is(k, "sort")) {
        const r = sortb(size(n, 10000000));
        _ = printf("%lld\n%lld\n", r[0], r[1]);
    } else if (is(k, "hash")) {
        const r = hashb(size(n, 4000000));
        _ = printf("%lld\n%lld\n", r[0], r[1]);
    } else if (is(k, "queens")) {
        _ = printf("%lld\n", queens(@intCast(size(n, 14)), 0, 0, 0));
    } else if (is(k, "editdist")) {
        _ = printf("%d\n", editdist(size(n, 20000)));
    } else if (is(k, "crc32")) {
        _ = printf("%u\n", crc32b(@intCast(size(n, 100000000))));
    } else return 1;
    return 0;
}
