// docs/examples/bench/langs/bench.rs
// Rust reference for the OmogiScript benchmark suite. Same algorithms, sizes and checks as bench.c.
// Idiomatic safe Rust (bounds checks on). Build: rustc -C opt-level=3 -C target-cpu=native -o bench_rs.exe bench.rs
// Run: bench_rs fib|sieve|nbody|spectral|fannkuch|trees|mandelbrot|matmul|collatz|sort|hash|queens|editdist|crc32 [n]
use std::alloc::{alloc, dealloc, Layout};
use std::collections::HashMap;
use std::env;
use std::fmt::Write as _;
use std::fs::File;
use std::io::{Read, Write as _};
use std::sync::Mutex;

fn fib(n: i32) -> i64 { if n < 2 { n as i64 } else { fib(n - 1) + fib(n - 2) } }

fn sieve(n: usize) -> i64 {
    let mut s = vec![0u8; n + 1];
    let mut count = 0i64;
    let mut i = 2usize;
    while i <= n {
        if s[i] == 0 {
            count += 1;
            let mut j = i * i;
            while j <= n { s[j] = 1; j += i; }
        }
        i += 1;
    }
    count
}

const PI: f64 = 3.141592653589793;
const SOLAR_MASS: f64 = 4.0 * PI * PI;
const DAYS: f64 = 365.24;

struct Bodies { x: [f64; 5], y: [f64; 5], z: [f64; 5], vx: [f64; 5], vy: [f64; 5], vz: [f64; 5], m: [f64; 5] }

fn nb_init() -> Bodies {
    let xs = [0.0, 4.84143144246472090e+00, 8.34336671824457987e+00, 1.28943695621391310e+01, 1.53796971148509165e+01];
    let ys = [0.0, -1.16032004402742839e+00, 4.12479856412430479e+00, -1.51111514016986312e+01, -2.59193146099879641e+01];
    let zs = [0.0, -1.03622044471123109e-01, -4.03523417114321381e-01, -2.23307578892655734e-01, 1.79258772950371181e-01];
    let vxs = [0.0, 1.66007664274403694e-03, -2.76742510726862411e-03, 2.96460137564761618e-03, 2.68067772490389322e-03];
    let vys = [0.0, 7.69901118419740425e-03, 4.99852801234917238e-03, 2.37847173959480950e-03, 1.62824170038242295e-03];
    let vzs = [0.0, -6.90460016972063023e-05, 2.30417297573763929e-05, -2.96589568540237556e-05, -9.51592254519715870e-05];
    let ms = [1.0, 9.54791938424326609e-04, 2.85885980666130812e-04, 4.36624404335156298e-05, 5.15138902046611451e-05];
    let mut b = Bodies { x: xs, y: ys, z: zs, vx: [0.0; 5], vy: [0.0; 5], vz: [0.0; 5], m: [0.0; 5] };
    for i in 0..5 {
        b.vx[i] = vxs[i] * DAYS; b.vy[i] = vys[i] * DAYS; b.vz[i] = vzs[i] * DAYS;
        b.m[i] = ms[i] * SOLAR_MASS;
    }
    let (mut px, mut py, mut pz) = (0.0f64, 0.0f64, 0.0f64);
    for i in 0..5 { px += b.vx[i] * b.m[i]; py += b.vy[i] * b.m[i]; pz += b.vz[i] * b.m[i]; }
    b.vx[0] = -px / SOLAR_MASS; b.vy[0] = -py / SOLAR_MASS; b.vz[0] = -pz / SOLAR_MASS;
    b
}

fn nb_energy(b: &Bodies) -> f64 {
    let mut e = 0.0f64;
    for i in 0..5 {
        e += 0.5 * b.m[i] * (b.vx[i] * b.vx[i] + b.vy[i] * b.vy[i] + b.vz[i] * b.vz[i]);
        for j in (i + 1)..5 {
            let dx = b.x[i] - b.x[j]; let dy = b.y[i] - b.y[j]; let dz = b.z[i] - b.z[j];
            e -= (b.m[i] * b.m[j]) / (dx * dx + dy * dy + dz * dz).sqrt();
        }
    }
    e
}

fn nb_advance(b: &mut Bodies, dt: f64) {
    for i in 0..5 {
        for j in (i + 1)..5 {
            let dx = b.x[i] - b.x[j]; let dy = b.y[i] - b.y[j]; let dz = b.z[i] - b.z[j];
            let d2 = dx * dx + dy * dy + dz * dz;
            let mag = dt / (d2 * d2.sqrt());
            b.vx[i] -= dx * b.m[j] * mag; b.vy[i] -= dy * b.m[j] * mag; b.vz[i] -= dz * b.m[j] * mag;
            b.vx[j] += dx * b.m[i] * mag; b.vy[j] += dy * b.m[i] * mag; b.vz[j] += dz * b.m[i] * mag;
        }
    }
    for i in 0..5 { b.x[i] += dt * b.vx[i]; b.y[i] += dt * b.vy[i]; b.z[i] += dt * b.vz[i]; }
}

fn sp_a(i: usize, j: usize) -> f64 { 1.0 / (((i + j) * (i + j + 1) / 2 + i + 1) as f64) }
fn sp_mul_av(n: usize, v: &[f64], av: &mut [f64]) {
    for i in 0..n { let mut s = 0.0; for j in 0..n { s += sp_a(i, j) * v[j]; } av[i] = s; }
}
fn sp_mul_atv(n: usize, v: &[f64], atv: &mut [f64]) {
    for i in 0..n { let mut s = 0.0; for j in 0..n { s += sp_a(j, i) * v[j]; } atv[i] = s; }
}
fn spectral(n: usize) -> f64 {
    let mut u = vec![1.0f64; n]; let mut v = vec![0.0f64; n]; let mut t = vec![0.0f64; n];
    for _ in 0..10 {
        sp_mul_av(n, &u, &mut t); sp_mul_atv(n, &t, &mut v);
        sp_mul_av(n, &v, &mut t); sp_mul_atv(n, &t, &mut u);
    }
    let (mut vbv, mut vv) = (0.0f64, 0.0f64);
    for i in 0..n { vbv += u[i] * v[i]; vv += v[i] * v[i]; }
    (vbv / vv).sqrt()
}

fn fannkuch(n: usize) -> (i64, i64) {
    let mut p = [0usize; 32]; let mut q = [0usize; 32]; let mut s = [0usize; 32];
    let mut sign: i64 = 1; let mut sum: i64 = 0; let mut maxf: i64 = 0;
    for i in 0..n { p[i] = i; q[i] = i; s[i] = i; }
    loop {
        let mut q0 = p[0];
        if q0 != 0 {
            for i in 1..n { q[i] = p[i]; }
            let mut flips: i64 = 1;
            loop {
                let qq = q[q0];
                if qq == 0 { sum += sign * flips; if flips > maxf { maxf = flips; } break; }
                q[q0] = q0;
                if q0 >= 3 {
                    let mut i = 1usize; let mut j = q0 - 1;
                    loop { q.swap(i, j); i += 1; j -= 1; if !(i < j) { break; } }
                }
                q0 = qq; flips += 1;
            }
        }
        if sign == 1 { p.swap(0, 1); sign = -1; }
        else {
            p.swap(1, 2); sign = 1;
            let mut i = 2usize;
            while i < n {
                let sx = s[i];
                if sx != 0 { s[i] = sx - 1; break; }
                if i == n - 1 { return (sum, maxf); }
                s[i] = i;
                let t = p[0];
                for j in 0..=i { p[j] = p[j + 1]; }
                p[i + 1] = t;
                i += 1;
            }
        }
    }
}

struct Node { l: Option<Box<Node>>, r: Option<Box<Node>> }
fn mk(d: i32) -> Box<Node> {
    if d > 0 { Box::new(Node { l: Some(mk(d - 1)), r: Some(mk(d - 1)) }) } else { Box::new(Node { l: None, r: None }) }
}
fn chk(n: &Node) -> i64 {
    match (&n.l, &n.r) { (Some(l), Some(r)) => 1 + chk(l) + chk(r), _ => 1 }
}
fn trees(maxd: i32) -> i64 {
    let mut total = 0i64;
    let mut d = 4;
    while d <= maxd {
        let iters = 1i64 << (maxd - d + 4);
        for _ in 0..iters { let t = mk(d); total += chk(&t); }
        d += 4;
    }
    total
}


fn lcg(s: i64) -> i64 { (s * 1103515245 + 12345) & 0x7fffffff }
const MODP: i64 = 1000000007;
fn mandel(n: usize) -> i64 {
    let mut cnt = 0i64;
    for py in 0..n {
        let ci = 2.0 * py as f64 / n as f64 - 1.0;
        for px in 0..n {
            let cr = 2.0 * px as f64 / n as f64 - 1.5;
            let (mut zr, mut zi, mut k) = (0.0f64, 0.0f64, 0);
            while k < 50 && zr * zr + zi * zi <= 4.0 { let t = zr * zr - zi * zi + cr; zi = 2.0 * zr * zi + ci; zr = t; k += 1; }
            if k == 50 { cnt += 1; }
        }
    }
    cnt
}
fn matmul(n: usize) -> f64 {
    let mut a = vec![0.0f64; n * n]; let mut b = vec![0.0f64; n * n]; let mut c = vec![0.0f64; n * n];
    for i in 0..n { for j in 0..n { a[i * n + j] = ((i * j) % 10) as f64 * 0.5; b[i * n + j] = ((i + j) % 10) as f64 * 0.5; } }
    for i in 0..n { for k in 0..n { let aik = a[i * n + k]; for j in 0..n { c[i * n + j] += aik * b[k * n + j]; } } }
    let mut s = 0.0f64; for v in &c { s += *v; }
    s
}
fn collatz(lim: i64) -> (i64, i64) {
    let (mut best, mut start) = (0i64, 1i64);
    for s in 1..lim {
        let (mut x, mut st) = (s, 0i64);
        while x != 1 { x = if x & 1 == 1 { 3 * x + 1 } else { x / 2 }; st += 1; }
        if st > best { best = st; start = s; }
    }
    (start, best)
}
fn qs(a: &mut [i32], mut lo: i64, mut hi: i64) {
    while lo < hi {
        let pivot = a[((lo + hi) / 2) as usize];
        let (mut i, mut j) = (lo, hi);
        while i <= j {
            while a[i as usize] < pivot { i += 1; }
            while a[j as usize] > pivot { j -= 1; }
            if i <= j { a.swap(i as usize, j as usize); i += 1; j -= 1; }
        }
        if j - lo < hi - i { qs(a, lo, j); lo = i; } else { qs(a, i, hi); hi = j; }
    }
}
fn sortb(n: usize) -> (i64, i32) {
    let mut a = vec![0i32; n]; let mut s = 12345i64;
    for i in 0..n { s = lcg(s); a[i] = s as i32; }
    qs(&mut a, 0, n as i64 - 1);
    let mut c = 0i64; let mut ok = 1;
    for i in 0..n { c = (c + a[i] as i64 * (i as i64 % 7 + 1)) % MODP; if i > 0 && a[i - 1] > a[i] { ok = 0; } }
    (c, ok)
}
fn hashb(n: usize) -> (i64, i64) {
    let m = n as i64 * 3 / 4 + 1; let mut cap = 1usize; while cap < n * 2 { cap <<= 1; }
    let mask = cap - 1; let mut t = vec![-1i32; cap]; let (mut d, mut hits) = (0i64, 0i64);
    for i in 0..n as i64 {
        let k = ((i * 7919 + 13) % m) as i32; let mut h = (((k as u32).wrapping_mul(2654435761)) >> 4) as usize & mask;
        while t[h] != -1 && t[h] != k { h = (h + 1) & mask; }
        if t[h] == -1 { t[h] = k; d += 1; }
    }
    for i in 0..n as i64 {
        let k = ((i * 104729 + 5) % (2 * m)) as i32; let mut h = (((k as u32).wrapping_mul(2654435761)) >> 4) as usize & mask;
        while t[h] != -1 && t[h] != k { h = (h + 1) & mask; }
        if t[h] == k { hits += 1; }
    }
    (d, hits)
}
fn queens(n: i32, cols: i32, d1: i32, d2: i32) -> i64 {
    let all = (1i32 << n) - 1; if cols == all { return 1; }
    let mut c = 0i64; let mut avail = all & !(cols | d1 | d2);
    while avail != 0 { let bit = avail & -avail; avail ^= bit; c += queens(n, cols | bit, ((d1 | bit) << 1) & all, (d2 | bit) >> 1); }
    c
}
fn editdist(n: usize) -> i32 {
    let mut a = vec![0u8; n]; let mut b = vec![0u8; n]; let mut s = 777i64;
    for i in 0..n { s = lcg(s); a[i] = 97 + ((s >> 16) & 3) as u8; }
    s = 999;
    for i in 0..n { s = lcg(s); b[i] = 97 + ((s >> 16) & 3) as u8; }
    let mut prev: Vec<i32> = (0..=n as i32).collect(); let mut cur = vec![0i32; n + 1];
    for i in 1..=n {
        cur[0] = i as i32;
        for j in 1..=n {
            let mut v = prev[j - 1] + if a[i - 1] == b[j - 1] { 0 } else { 1 };
            let u = prev[j] + 1; let w = cur[j - 1] + 1;
            if u < v { v = u; } if w < v { v = w; } cur[j] = v;
        }
        std::mem::swap(&mut prev, &mut cur);
    }
    prev[n]
}
fn crc32b(n: i64) -> u32 {
    let mut tab = [0u32; 256];
    for i in 0..256u32 { let mut c = i; for _ in 0..8 { c = if c & 1 == 1 { 0xEDB88320u32 ^ (c >> 1) } else { c >> 1 }; } tab[i as usize] = c; }
    let mut crc = 0xFFFFFFFFu32; let mut s = 4242i64;
    for _ in 0..n { s = lcg(s); let byte = ((s >> 16) & 255) as u32; crc = tab[((crc ^ byte) & 255) as usize] ^ (crc >> 8); }
    crc ^ 0xFFFFFFFF
}

// ---- library, thread and allocation tests (same names, sizes and results as bench.cpp) ----
const M: i64 = 1_000_000_007;
fn mix(a: i64, v: i64) -> i64 { (a * 31 + v) % M }

fn strbuild(n: i64) -> i64 {
    let mut a = 0;
    for r in 0..n {
        let mut s = String::new();
        for i in 0..1000 { s.push_str("item "); write!(s, "{}", i + r).unwrap(); s.push(';'); }
        a = mix(a, s.len() as i64);
    }
    a
}
fn strsearch(n: i64) -> i64 {
    let mut s = "abcdefgh ".repeat(1000);
    s.push_str("needle");
    let mut a = 0;
    for r in 0..n {
        // the string is ASCII and stays ASCII
        unsafe { s.as_bytes_mut()[(r % 8000) as usize] = b'a' + (r % 7) as u8; }
        a = mix(a, s.find("needle").map_or(-1, |p| p as i64));
    }
    a
}
fn list(n: i64) -> i64 {
    let mut a = 0;
    for r in 0..10 {
        let mut v: Vec<i64> = Vec::new();
        for i in 0..n { v.push(i ^ r); }
        for i in 0..n as usize { a = mix(a, v[i]); }
    }
    a
}
fn map(n: i64) -> i64 {
    let mut m: HashMap<i64, i64> = HashMap::new();
    for i in 0..n { m.insert(i * 7, i); }
    let mut a = 0;
    for i in 0..n * 4 { if let Some(&v) = m.get(&i) { a = mix(a, v); } }
    a
}
trait Shape { fn area(&self, x: i64) -> i64; }
struct Sq;
struct Tri;
impl Shape for Sq { fn area(&self, x: i64) -> i64 { x + 1 } }
impl Shape for Tri { fn area(&self, x: i64) -> i64 { x ^ 5 } }
fn virt(n: i64) -> i64 {
    let s: [Box<dyn Shape>; 2] = [Box::new(Sq), Box::new(Tri)];
    let mut a = 0;
    for i in 0..n { a = mix(a, s[(a & 1) as usize].area(i)); }
    a
}
static mut DEAD: i64 = 0;
struct Obj { v: i64 }
// single-threaded use only
impl Drop for Obj { fn drop(&mut self) { unsafe { DEAD += self.v & 3; } } }
fn dtor(n: i64) -> i64 {
    let mut ring: [Option<Box<Obj>>; 64] = std::array::from_fn(|_| None);
    for i in 0..n {
        let k = (i & 63) as usize;
        ring[k] = None;
        ring[k] = Some(Box::new(Obj { v: i }));
    }
    drop(ring);
    unsafe { DEAD }
}
fn add1(x: i64) -> i64 { x + 1 }
fn xor5(x: i64) -> i64 { x ^ 5 }
fn fnptr(n: i64) -> i64 {
    let f: [fn(i64) -> i64; 2] = [add1, xor5];
    let mut a = 0;
    for i in 0..n { a = mix(a, f[(a & 1) as usize](i)); }
    a
}
fn closure(n: i64) -> i64 {
    let k = n & 1023;
    let f = |x: i64| x + k;
    let mut a = 0;
    for i in 0..n { a = mix(a, f(i)); }
    a
}
// Rust has no exceptions: errors are returned as Result
fn checked(x: i64) -> Result<i64, i32> { if x < 0 { Err(1) } else { Ok(x + 1) } }
fn trynothrow(n: i64) -> i64 {
    let mut a = 0;
    for i in 0..n { a = match checked(i) { Ok(v) => mix(a, v), Err(_) => 0 }; }
    a
}
fn thrower(i: i64) -> Result<i64, i32> { if i & 1 == 0 { Err((i & 255) as i32) } else { Ok(i) } }
fn throws(n: i64) -> i64 {
    let mut a = 0;
    for i in 0..n { a = match thrower(i) { Ok(v) => mix(a, v), Err(e) => mix(a, e as i64) }; }
    a
}
fn print(n: i64) -> i64 {
    // buffered, as C's printf is when redirected
    let mut out = std::io::BufWriter::new(std::io::stdout().lock());
    for i in 0..n { writeln!(out, "{}", i).unwrap(); }
    n
}
fn file_round(buf: &mut [u8]) -> std::io::Result<usize> {
    File::create("bench_more.tmp")?.write_all(buf)?;
    let mut f = File::open("bench_more.tmp")?;
    let mut got = 0;
    while got < buf.len() {
        let k = f.read(&mut buf[got..])?;
        if k == 0 { break; }
        got += k;
    }
    Ok(got)
}
fn fileio(n: i64) -> i64 {
    let mut buf = vec![0u8; 65536];
    for i in 0..65536 { buf[i] = (i * 7) as u8; }
    let mut a = 0;
    for r in 0..n {
        buf[0] = r as u8;
        match file_round(&mut buf) { Ok(got) => a = mix(a, got as i64 + buf[0] as i64), Err(_) => return -1 }
    }
    let _ = std::fs::remove_file("bench_more.tmp");
    a
}

static TOTAL_SUM: Mutex<i64> = Mutex::new(0);
fn bump(k: i64) { *TOTAL_SUM.lock().unwrap() += k; }
fn locker() { for _ in 0..2_000_000 { bump(1); } }
fn allocator() {
    let mut ring: [Option<Box<i64>>; 64] = std::array::from_fn(|_| None);
    let mut sum = 0;
    for i in 0..3_000_000i64 {
        let k = (i & 63) as usize;
        ring[k] = None;
        // black_box stops the allocation being optimised away
        let b = std::hint::black_box(Box::new(i));
        sum += *b & 1;
        ring[k] = Some(b);
    }
    drop(ring);
    bump(sum);
}
fn four(f: fn()) {
    let t: Vec<_> = (0..4).map(|_| std::thread::spawn(f)).collect();
    for h in t { h.join().unwrap(); }
}
const TOTAL: i64 = 400_000_000;
fn work(id: i64, n: i64) -> i64 {
    let mut a = 0;
    for i in TOTAL * id / n..TOTAL * (id + 1) / n { a += (i * 31 + (i >> 3)) % 1_000_003; }
    a
}
// Uninitialised blocks, as malloc gives them.
fn alloc_test() -> i64 {
    let mut live: Vec<(*mut u8, usize)> = vec![(std::ptr::null_mut(), 0); 4096];
    let (mut s, mut a) = (1i64, 0i64);
    for i in 0..5_000_000i64 {
        s = (s * 1103515245 + 12345) & 0x7fffffff;
        let slot = ((s >> 8) & 4095) as usize;
        let size = (16 + ((s >> 3) & 4080)) as usize;
        unsafe {
            let (p, old) = live[slot];
            if !p.is_null() { a += *p as i64; dealloc(p, Layout::from_size_align_unchecked(old, 16)); }
            let q = alloc(Layout::from_size_align_unchecked(size, 16));
            assert!(!q.is_null());
            q.write(i as u8);
            q.add(size - 1).write(1);
            live[slot] = (q, size);
        }
    }
    for (p, size) in live {
        if !p.is_null() { unsafe { dealloc(p, Layout::from_size_align_unchecked(size, 16)); } }
    }
    a
}

// true if the name was one of these tests
fn run_extra(k: &str, size: Option<i64>) -> bool {
    let tests: [(&str, i64, fn(i64) -> i64); 12] = [
        ("strbuild", 10000, strbuild), ("strsearch", 1000000, strsearch), ("list", 2000000, list),
        ("map", 1000000, map), ("virtual", 200000000, virt), ("dtor", 20000000, dtor),
        ("fnptr", 200000000, fnptr), ("closure", 300000000, closure), ("trynothrow", 200000000, trynothrow),
        ("throw", 1000000, throws), ("print", 1000000, print), ("fileio", 2000, fileio),
    ];
    if let Some(&(_, n, f)) = tests.iter().find(|t| t.0 == k) {
        let got = f(size.unwrap_or(n));
        println!("RESULT {} {}", k, got);
        return true;
    }
    match k {
        "empty" => return true,
        "spawn" => for _ in 0..5000 { std::thread::spawn(|| bump(1)).join().unwrap(); },
        "mutex" => four(locker),
        "tnew" => four(allocator),
        "alloc" => { println!("RESULT {}", alloc_test()); return true; }
        "par" => {
            let n = size.unwrap_or(1);
            if n < 1 || n > 64 { std::process::exit(1); }
            let t: Vec<_> = (0..n).map(|id| std::thread::spawn(move || work(id, n))).collect();
            let sum: i64 = t.into_iter().map(|h| h.join().unwrap()).sum();
            println!("RESULT {}", sum);
            return true;
        }
        _ => return false,
    }
    println!("RESULT {} {}", k, *TOTAL_SUM.lock().unwrap());
    true
}

fn main() {
    let args: Vec<String> = env::args().collect();
    let b = args.get(1).map(|s| s.as_str()).unwrap_or("");
    let n: i64 = args.get(2).map(|s| s.parse().unwrap_or(-1)).unwrap_or(-1);
    let pick = |d: i64| if n < 0 { d } else { n };
    if run_extra(b, args.get(2).and_then(|s| s.parse().ok())) { return; }
    match b {
        "fib" => println!("{}", fib(pick(40) as i32)),
        "sieve" => println!("{}", sieve(pick(100_000_000) as usize)),
        "nbody" => {
            let mut bodies = nb_init();
            println!("{:.9}", nb_energy(&bodies));
            for _ in 0..pick(50_000_000) { nb_advance(&mut bodies, 0.01); }
            println!("{:.9}", nb_energy(&bodies));
        }
        "spectral" => println!("{:.9}", spectral(pick(5500) as usize)),
        "fannkuch" => { let nn = pick(11); let (c, f) = fannkuch(nn as usize); println!("{}\nPfannkuchen({}) = {}", c, nn, f); }
        "trees" => println!("{}", trees(pick(20) as i32)),
        "mandelbrot" => println!("{}", mandel(pick(4000) as usize)),
        "matmul" => println!("{:.2}", matmul(pick(1000) as usize)),
        "collatz" => { let (s, l) = collatz(pick(3_000_000)); println!("{}\n{}", s, l); }
        "sort" => { let (c, ok) = sortb(pick(10_000_000) as usize); println!("{}\n{}", c, ok); }
        "hash" => { let (d, h) = hashb(pick(4_000_000) as usize); println!("{}\n{}", d, h); }
        "queens" => println!("{}", queens(pick(14) as i32, 0, 0, 0)),
        "editdist" => println!("{}", editdist(pick(20000) as usize)),
        "crc32" => println!("{}", crc32b(pick(100_000_000))),
        _ => { eprintln!("usage: bench_rs fib|sieve|nbody|spectral|fannkuch|trees|mandelbrot|matmul|collatz|sort|hash|queens|editdist|crc32 [n]"); std::process::exit(1); }
    }
}