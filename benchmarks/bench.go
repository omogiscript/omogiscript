// docs/examples/bench/langs/bench.go
// Go reference for the OmogiScript benchmark suite. Same algorithms, sizes and checks as bench.c.
// Build: go build -o bench_go.exe bench.go        Run: bench_go fib|sieve|nbody|spectral|fannkuch|trees|mandelbrot|matmul|collatz|sort|hash|queens|editdist|crc32 [n]
package main

import (
	"bufio"
	"bytes"
	"io"
	"strings"
	"sync"
	"fmt"
	"math"
	"os"
	"strconv"
)

func fib(n int) int64 {
	if n < 2 {
		return int64(n)
	}
	return fib(n-1) + fib(n-2)
}

func sieve(n int) int64 {
	s := make([]byte, n+1)
	var count int64
	for i := 2; i <= n; i++ {
		if s[i] == 0 {
			count++
			for j := i * i; j <= n; j += i {
				s[j] = 1
			}
		}
	}
	return count
}

const (
	PI        = 3.141592653589793
	SolarMass = 4 * PI * PI
	Days      = 365.24
)

var x, y, z, vx, vy, vz, m [5]float64

func nbInit() {
	X := [5]float64{0, 4.84143144246472090e+00, 8.34336671824457987e+00, 1.28943695621391310e+01, 1.53796971148509165e+01}
	Y := [5]float64{0, -1.16032004402742839e+00, 4.12479856412430479e+00, -1.51111514016986312e+01, -2.59193146099879641e+01}
	Z := [5]float64{0, -1.03622044471123109e-01, -4.03523417114321381e-01, -2.23307578892655734e-01, 1.79258772950371181e-01}
	VX := [5]float64{0, 1.66007664274403694e-03, -2.76742510726862411e-03, 2.96460137564761618e-03, 2.68067772490389322e-03}
	VY := [5]float64{0, 7.69901118419740425e-03, 4.99852801234917238e-03, 2.37847173959480950e-03, 1.62824170038242295e-03}
	VZ := [5]float64{0, -6.90460016972063023e-05, 2.30417297573763929e-05, -2.96589568540237556e-05, -9.51592254519715870e-05}
	M := [5]float64{1, 9.54791938424326609e-04, 2.85885980666130812e-04, 4.36624404335156298e-05, 5.15138902046611451e-05}
	for i := 0; i < 5; i++ {
		x[i], y[i], z[i] = X[i], Y[i], Z[i]
		vx[i], vy[i], vz[i] = VX[i]*Days, VY[i]*Days, VZ[i]*Days
		m[i] = M[i] * SolarMass
	}
	var px, py, pz float64
	for i := 0; i < 5; i++ {
		px += vx[i] * m[i]
		py += vy[i] * m[i]
		pz += vz[i] * m[i]
	}
	vx[0], vy[0], vz[0] = -px/SolarMass, -py/SolarMass, -pz/SolarMass
}

func nbEnergy() float64 {
	e := 0.0
	for i := 0; i < 5; i++ {
		e += 0.5 * m[i] * (vx[i]*vx[i] + vy[i]*vy[i] + vz[i]*vz[i])
		for j := i + 1; j < 5; j++ {
			dx, dy, dz := x[i]-x[j], y[i]-y[j], z[i]-z[j]
			e -= (m[i] * m[j]) / math.Sqrt(dx*dx+dy*dy+dz*dz)
		}
	}
	return e
}

func nbAdvance(dt float64) {
	for i := 0; i < 5; i++ {
		for j := i + 1; j < 5; j++ {
			dx, dy, dz := x[i]-x[j], y[i]-y[j], z[i]-z[j]
			d2 := dx*dx + dy*dy + dz*dz
			mag := dt / (d2 * math.Sqrt(d2))
			vx[i] -= dx * m[j] * mag
			vy[i] -= dy * m[j] * mag
			vz[i] -= dz * m[j] * mag
			vx[j] += dx * m[i] * mag
			vy[j] += dy * m[i] * mag
			vz[j] += dz * m[i] * mag
		}
	}
	for i := 0; i < 5; i++ {
		x[i] += dt * vx[i]
		y[i] += dt * vy[i]
		z[i] += dt * vz[i]
	}
}

func spA(i, j int) float64 { return 1.0 / float64((i+j)*(i+j+1)/2+i+1) }

func spMulAv(n int, v, av []float64) {
	for i := 0; i < n; i++ {
		s := 0.0
		for j := 0; j < n; j++ {
			s += spA(i, j) * v[j]
		}
		av[i] = s
	}
}

func spMulAtv(n int, v, atv []float64) {
	for i := 0; i < n; i++ {
		s := 0.0
		for j := 0; j < n; j++ {
			s += spA(j, i) * v[j]
		}
		atv[i] = s
	}
}

func spectral(n int) float64 {
	u, v, t := make([]float64, n), make([]float64, n), make([]float64, n)
	for i := range u {
		u[i] = 1.0
	}
	for k := 0; k < 10; k++ {
		spMulAv(n, u, t)
		spMulAtv(n, t, v)
		spMulAv(n, v, t)
		spMulAtv(n, t, u)
	}
	vbv, vv := 0.0, 0.0
	for i := 0; i < n; i++ {
		vbv += u[i] * v[i]
		vv += v[i] * v[i]
	}
	return math.Sqrt(vbv / vv)
}

func fannkuch(n int) (int64, int) {
	var p, q, s [32]int
	sign := 1
	var sum int64
	maxf := 0
	for i := 0; i < n; i++ {
		p[i], q[i], s[i] = i, i, i
	}
	for {
		q0 := p[0]
		if q0 != 0 {
			for i := 1; i < n; i++ {
				q[i] = p[i]
			}
			flips := 1
			for {
				qq := q[q0]
				if qq == 0 {
					sum += int64(sign * flips)
					if flips > maxf {
						maxf = flips
					}
					break
				}
				q[q0] = q0
				if q0 >= 3 {
					i, j := 1, q0-1
					for {
						q[i], q[j] = q[j], q[i]
						i++
						j--
						if !(i < j) {
							break
						}
					}
				}
				q0 = qq
				flips++
			}
		}
		if sign == 1 {
			p[1], p[0] = p[0], p[1]
			sign = -1
		} else {
			p[1], p[2] = p[2], p[1]
			sign = 1
			for i := 2; i < n; i++ {
				sx := s[i]
				if sx != 0 {
					s[i] = sx - 1
					break
				}
				if i == n-1 {
					return sum, maxf
				}
				s[i] = i
				t := p[0]
				for j := 0; j <= i; j++ {
					p[j] = p[j+1]
				}
				p[i+1] = t
			}
		}
	}
}

type Node struct{ l, r *Node }

func mk(d int) *Node {
	if d > 0 {
		return &Node{mk(d - 1), mk(d - 1)}
	}
	return &Node{}
}

func chk(n *Node) int64 {
	if n.l != nil {
		return 1 + chk(n.l) + chk(n.r)
	}
	return 1
}

func trees(maxd int) int64 {
	var total int64
	for d := 4; d <= maxd; d += 4 {
		iters := int64(1) << uint(maxd-d+4)
		for i := int64(0); i < iters; i++ {
			total += chk(mk(d))
		}
	}
	return total
}


func lcg(s int64) int64 { return (s*1103515245 + 12345) & 0x7fffffff }

const modP = 1000000007

func mandel(n int) int64 {
	var cnt int64
	for py := 0; py < n; py++ {
		ci := 2.0*float64(py)/float64(n) - 1.0
		for px := 0; px < n; px++ {
			cr := 2.0*float64(px)/float64(n) - 1.5
			zr, zi, k := 0.0, 0.0, 0
			for k < 50 && zr*zr+zi*zi <= 4.0 {
				t := zr*zr - zi*zi + cr
				zi = 2.0*zr*zi + ci
				zr = t
				k++
			}
			if k == 50 {
				cnt++
			}
		}
	}
	return cnt
}

func matmul(n int) float64 {
	N := n * n
	a, b, c := make([]float64, N), make([]float64, N), make([]float64, N)
	for i := 0; i < n; i++ {
		for j := 0; j < n; j++ {
			a[i*n+j] = float64((i*j)%10) * 0.5
			b[i*n+j] = float64((i+j)%10) * 0.5
		}
	}
	for i := 0; i < n; i++ {
		for k := 0; k < n; k++ {
			aik := a[i*n+k]
			for j := 0; j < n; j++ {
				c[i*n+j] += aik * b[k*n+j]
			}
		}
	}
	s := 0.0
	for _, v := range c {
		s += v
	}
	return s
}

func collatz(lim int64) (int64, int64) {
	var best, start int64 = 0, 1
	for s := int64(1); s < lim; s++ {
		x, st := s, int64(0)
		for x != 1 {
			if x&1 == 1 {
				x = 3*x + 1
			} else {
				x /= 2
			}
			st++
		}
		if st > best {
			best, start = st, s
		}
	}
	return start, best
}

func qs(a []int32, lo, hi int) {
	for lo < hi {
		pivot := a[(lo+hi)/2]
		i, j := lo, hi
		for i <= j {
			for a[i] < pivot {
				i++
			}
			for a[j] > pivot {
				j--
			}
			if i <= j {
				a[i], a[j] = a[j], a[i]
				i++
				j--
			}
		}
		if j-lo < hi-i {
			qs(a, lo, j)
			lo = i
		} else {
			qs(a, i, hi)
			hi = j
		}
	}
}

func sortb(n int) (int64, int) {
	a := make([]int32, n)
	s := int64(12345)
	for i := range a {
		s = lcg(s)
		a[i] = int32(s)
	}
	qs(a, 0, n-1)
	var c int64
	ok := 1
	for i := 0; i < n; i++ {
		c = (c + int64(a[i])*int64(i%7+1)) % modP
		if i > 0 && a[i-1] > a[i] {
			ok = 0
		}
	}
	return c, ok
}

func hashb(n int) (int64, int64) {
	m := int64(n)*3/4 + 1
	cap := 1
	for cap < n*2 {
		cap <<= 1
	}
	mask := cap - 1
	t := make([]int32, cap)
	for i := range t {
		t[i] = -1
	}
	var d, hits int64
	for i := int64(0); i < int64(n); i++ {
		k := int32((i*7919 + 13) % m)
		h := int(uint32(k)*2654435761>>4) & mask
		for t[h] != -1 && t[h] != k {
			h = (h + 1) & mask
		}
		if t[h] == -1 {
			t[h] = k
			d++
		}
	}
	for i := int64(0); i < int64(n); i++ {
		k := int32((i*104729 + 5) % (2 * m))
		h := int(uint32(k)*2654435761>>4) & mask
		for t[h] != -1 && t[h] != k {
			h = (h + 1) & mask
		}
		if t[h] == k {
			hits++
		}
	}
	return d, hits
}

func queens(n, cols, d1, d2 int) int64 {
	all := (1 << uint(n)) - 1
	if cols == all {
		return 1
	}
	var c int64
	avail := all &^ (cols | d1 | d2)
	for avail != 0 {
		bit := avail & -avail
		avail ^= bit
		c += queens(n, cols|bit, ((d1|bit)<<1)&all, (d2|bit)>>1)
	}
	return c
}

func editdist(n int) int {
	a, b := make([]byte, n), make([]byte, n)
	s := int64(777)
	for i := range a {
		s = lcg(s)
		a[i] = byte(97 + ((s >> 16) & 3))
	}
	s = 999
	for i := range b {
		s = lcg(s)
		b[i] = byte(97 + ((s >> 16) & 3))
	}
	prev, cur := make([]int32, n+1), make([]int32, n+1)
	for j := 0; j <= n; j++ {
		prev[j] = int32(j)
	}
	for i := 1; i <= n; i++ {
		cur[0] = int32(i)
		for j := 1; j <= n; j++ {
			v := prev[j-1]
			if a[i-1] != b[j-1] {
				v++
			}
			if u := prev[j] + 1; u < v {
				v = u
			}
			if w := cur[j-1] + 1; w < v {
				v = w
			}
			cur[j] = v
		}
		prev, cur = cur, prev
	}
	return int(prev[n])
}

func crc32b(n int64) uint32 {
	var tab [256]uint32
	for i := uint32(0); i < 256; i++ {
		c := i
		for k := 0; k < 8; k++ {
			if c&1 == 1 {
				c = 0xEDB88320 ^ (c >> 1)
			} else {
				c >>= 1
			}
		}
		tab[i] = c
	}
	crc := uint32(0xFFFFFFFF)
	s := int64(4242)
	for i := int64(0); i < n; i++ {
		s = lcg(s)
		crc = tab[(crc^uint32((s>>16)&255))&255] ^ (crc >> 8)
	}
	return crc ^ 0xFFFFFFFF
}

// ---- library, thread and allocation tests (same names, sizes and results as bench.cpp) ----
const modV = 1000000007

func mix(a, v int64) int64 { return (a*31 + v) % modV }

func strbuildT(n int64) int64 {
	var a int64
	for r := int64(0); r < n; r++ {
		var s strings.Builder
		var num [20]byte
		for i := int64(0); i < 1000; i++ {
			s.WriteString("item ")
			s.Write(strconv.AppendInt(num[:0], i+r, 10))
			s.WriteByte(';')
		}
		a = mix(a, int64(s.Len()))
	}
	return a
}
func strsearchT(n int64) int64 {
	s := []byte(strings.Repeat("abcdefgh ", 1000) + "needle")
	needle := []byte("needle")
	var a int64
	for r := int64(0); r < n; r++ {
		s[r%8000] = byte('a' + r%7)
		a = mix(a, int64(bytes.Index(s, needle)))
	}
	return a
}
func listT(n int64) int64 {
	var a int64
	for r := int64(0); r < 10; r++ {
		var v []int64
		for i := int64(0); i < n; i++ {
			v = append(v, i^r)
		}
		for i := int64(0); i < n; i++ {
			a = mix(a, v[i])
		}
	}
	return a
}
func mapT(n int64) int64 {
	m := map[int64]int64{}
	for i := int64(0); i < n; i++ {
		m[i*7] = i
	}
	var a int64
	for i := int64(0); i < n*4; i++ {
		if v, ok := m[i]; ok {
			a = mix(a, v)
		}
	}
	return a
}

type shape interface{ area(x int64) int64 }
type sqShape struct{ _ int }
type triShape struct{ _ int }

func (*sqShape) area(x int64) int64  { return x + 1 }
func (*triShape) area(x int64) int64 { return x ^ 5 }

func virtualT(n int64) int64 {
	s := [2]shape{&sqShape{}, &triShape{}}
	var a int64
	for i := int64(0); i < n; i++ {
		a = mix(a, s[a&1].area(i))
	}
	return a
}

var dead int64

type obj struct{ v int64 }

// Go has no destructors: cleanup is called by hand
func (o *obj) close() {
	if o != nil {
		dead += o.v & 3
	}
}

var sink *obj

func dtorT(n int64) int64 {
	var ring [64]*obj
	for i := int64(0); i < n; i++ {
		ring[i&63].close()
		sink = &obj{i} // keeps the object on the heap
		ring[i&63] = sink
	}
	for _, p := range ring {
		p.close()
	}
	return dead
}
func add1(x int64) int64 { return x + 1 }
func xor5(x int64) int64 { return x ^ 5 }
func fnptrT(n int64) int64 {
	f := [2]func(int64) int64{add1, xor5}
	var a int64
	for i := int64(0); i < n; i++ {
		a = mix(a, f[a&1](i))
	}
	return a
}
func closureT(n int64) int64 {
	k := n & 1023
	f := func(x int64) int64 { return x + k }
	var a int64
	for i := int64(0); i < n; i++ {
		a = mix(a, f(i))
	}
	return a
}

// errors are returned, as is usual in Go
type code int

func (c code) Error() string { return "code" }

func checked(x int64) (int64, error) {
	if x < 0 {
		return 0, code(1)
	}
	return x + 1, nil
}
func trynothrowT(n int64) int64 {
	var a int64
	for i := int64(0); i < n; i++ {
		if v, err := checked(i); err == nil {
			a = mix(a, v)
		} else {
			a = 0
		}
	}
	return a
}
func thrower(i int64) (int64, error) {
	if i&1 == 0 {
		return 0, code(i & 255)
	}
	return i, nil
}
func throwT(n int64) int64 {
	var a int64
	for i := int64(0); i < n; i++ {
		if v, err := thrower(i); err == nil {
			a = mix(a, v)
		} else {
			a = mix(a, int64(err.(code)))
		}
	}
	return a
}
func printT(n int64) int64 {
	w := bufio.NewWriter(os.Stdout)
	defer w.Flush()
	for i := int64(0); i < n; i++ {
		fmt.Fprintln(w, i)
	}
	return n
}
func fileioT(n int64) int64 {
	buf := make([]byte, 65536)
	for i := range buf {
		buf[i] = byte(i * 7)
	}
	var a int64
	for r := int64(0); r < n; r++ {
		buf[0] = byte(r)
		if os.WriteFile("bench_more.tmp", buf, 0o644) != nil {
			return -1
		}
		f, err := os.Open("bench_more.tmp")
		if err != nil {
			return -1
		}
		got, _ := io.ReadFull(f, buf)
		f.Close()
		a = mix(a, int64(got)+int64(buf[0]))
	}
	os.Remove("bench_more.tmp")
	return a
}

// threads are goroutines
var mu sync.Mutex
var total int64

func bump(k int64) {
	mu.Lock()
	total += k
	mu.Unlock()
}
func locker() {
	for i := 0; i < 2000000; i++ {
		bump(1)
	}
}
func allocator() {
	var ring [64]*obj
	var sum int64
	for i := int64(0); i < 3000000; i++ {
		ring[i&63] = &obj{i}
		sum += ring[i&63].v & 1
	}
	bump(sum)
}
func parallel(n int, f func(int)) {
	var wg sync.WaitGroup
	for i := 0; i < n; i++ {
		wg.Add(1)
		go func(id int) {
			defer wg.Done()
			f(id)
		}(i)
	}
	wg.Wait()
}
func allocT() int64 {
	var live [4096][]byte
	s, a := int64(1), int64(0)
	for i := int64(0); i < 5000000; i++ {
		s = (s*1103515245 + 12345) & 0x7fffffff
		slot, size := (s>>8)&4095, 16+((s>>3)&4080)
		if live[slot] != nil {
			a += int64(live[slot][0])
		}
		live[slot] = make([]byte, size)
		live[slot][0] = byte(i)
		live[slot][size-1] = 1
	}
	return a
}

// true if the name was one of these tests
func runExtra(k string, n int64) bool {
	tests := map[string]struct {
		n  int64
		fn func(int64) int64
	}{
		"strbuild": {10000, strbuildT}, "strsearch": {1000000, strsearchT}, "list": {2000000, listT},
		"map": {1000000, mapT}, "virtual": {200000000, virtualT}, "dtor": {20000000, dtorT},
		"fnptr": {200000000, fnptrT}, "closure": {300000000, closureT}, "trynothrow": {200000000, trynothrowT},
		"throw": {1000000, throwT}, "print": {1000000, printT}, "fileio": {2000, fileioT},
	}
	if t, ok := tests[k]; ok {
		if n < 0 {
			n = t.n
		}
		got := t.fn(n)
		fmt.Printf("RESULT %s %d\n", k, got)
		return true
	}
	switch k {
	case "empty":
		return true
	case "spawn":
		for i := 0; i < 5000; i++ {
			parallel(1, func(int) { bump(1) })
		}
	case "mutex":
		parallel(4, func(int) { locker() })
	case "tnew":
		parallel(4, func(int) { allocator() })
	case "alloc":
		fmt.Printf("RESULT %d\n", allocT())
		return true
	case "par":
		if n < 0 {
			n = 1
		}
		if n < 1 || n > 64 {
			os.Exit(1)
		}
		var part [64]int64
		parallel(int(n), func(id int) {
			var a int64
			end := 400000000 * int64(id+1) / n
			for i := 400000000 * int64(id) / n; i < end; i++ {
				a += (i*31 + (i >> 3)) % 1000003
			}
			part[id] = a
		})
		var sum int64
		for _, v := range part {
			sum += v
		}
		fmt.Printf("RESULT %d\n", sum)
		return true
	default:
		return false
	}
	fmt.Printf("RESULT %s %d\n", k, total)
	return true
}

func main() {
	b := ""
	if len(os.Args) > 1 {
		b = os.Args[1]
	}
	n := -1
	if len(os.Args) > 2 {
		n, _ = strconv.Atoi(os.Args[2])
	}
	pick := func(def int) int {
		if n < 0 {
			return def
		}
		return n
	}
	if runExtra(b, int64(n)) {
		return
	}
	switch b {
	case "fib":
		fmt.Println(fib(pick(40)))
	case "sieve":
		fmt.Println(sieve(pick(100000000)))
	case "nbody":
		nbInit()
		fmt.Printf("%.9f\n", nbEnergy())
		for i, s := 0, pick(50000000); i < s; i++ {
			nbAdvance(0.01)
		}
		fmt.Printf("%.9f\n", nbEnergy())
	case "spectral":
		fmt.Printf("%.9f\n", spectral(pick(5500)))
	case "fannkuch":
		nn := pick(11)
		c, f := fannkuch(nn)
		fmt.Printf("%d\nPfannkuchen(%d) = %d\n", c, nn, f)
	case "trees":
		fmt.Println(trees(pick(20)))
	case "mandelbrot":
		fmt.Println(mandel(pick(4000)))
	case "matmul":
		fmt.Printf("%.2f\n", matmul(pick(1000)))
	case "collatz":
		s, l := collatz(int64(pick(3000000)))
		fmt.Printf("%d\n%d\n", s, l)
	case "sort":
		c, ok := sortb(pick(10000000))
		fmt.Printf("%d\n%d\n", c, ok)
	case "hash":
		d, h := hashb(pick(4000000))
		fmt.Printf("%d\n%d\n", d, h)
	case "queens":
		fmt.Println(queens(pick(14), 0, 0, 0))
	case "editdist":
		fmt.Println(editdist(pick(20000)))
	case "crc32":
		fmt.Println(crc32b(int64(pick(100000000))))
	default:
		fmt.Fprintln(os.Stderr, "usage: bench_go fib|sieve|nbody|spectral|fannkuch|trees|mandelbrot|matmul|collatz|sort|hash|queens|editdist|crc32 [n]")
		os.Exit(1)
	}
}