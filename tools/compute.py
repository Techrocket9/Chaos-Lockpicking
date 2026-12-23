#!/usr/bin/env python3
"""What this computer can compute with, and running a portable lock model (tools/lock.h) on it. Python only, no packages.

Graphics cards of any maker are driven through OpenCL, which comes with their driver (NVIDIA, AMD, Intel, Apple), so
no toolkit and no compiler is needed for them. The processor needs a C compiler: $CC, clang, gcc, or `pip install
ziglang`, which is one on every system. Used by tools/lock_search.py and tools/hardware.py.
"""
import ctypes as C, ctypes.util, os, platform, re, shutil, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
P = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def model_source(path):
    """The model with its #include "..." files put in place (drivers differ in how they look for them)."""
    done = set()
    def take(p):
        p = os.path.abspath(p)
        if p in done: return ''
        done.add(p); out = []
        for line in open(p, encoding='utf-8'):
            m = re.match(r'\s*#\s*include\s*"([^"]+)"', line)
            if not m: out.append(line); continue
            for d in (os.path.dirname(p), os.path.join(P, 'tools')):
                if os.path.exists(os.path.join(d, m[1])): out.append(take(os.path.join(d, m[1]))); break
            else: sys.exit(f'{p}: cannot find {m[1]}')
        return ''.join(out)
    return take(path)

# ---- graphics cards: OpenCL through ctypes ----
_KERNELS = '''
__kernel void k_size(__global uint *o) { o[0] = (uint)sizeof(Lock); o[1] = LOCK_WORDS; o[2] = LOCK_UPDATES; o[3] = LOCK_WIN; o[4] = LOCK_NEAR; }
__kernel void k_start(__global Lock *st, __global uint *in, ulong first, int given) {
    size_t i = get_global_id(0); uint w[LOCK_WORDS]; Lock s;
    if (given) for (int j = 0; j < LOCK_WORDS; j++) w[j] = in[i * LOCK_WORDS + j];
    else { lock_input(first + (ulong)i, w); for (int j = 0; j < LOCK_WORDS; j++) in[i * LOCK_WORDS + j] = w[j]; }
    lock_start(&s, w); st[i] = s;
}
__kernel void k_run(__global Lock *st, __global const uint *in, int n) {
    size_t i = get_global_id(0); uint w[LOCK_WORDS]; Lock s = st[i];
    for (int j = 0; j < LOCK_WORDS; j++) w[j] = in[i * LOCK_WORDS + j];
    lock_run(&s, w, n); st[i] = s;
}
__kernel void k_score(__global const Lock *st, __global uint *o) { size_t i = get_global_id(0); Lock s = st[i]; o[i] = lock_score(&s); }
'''
_cl = None
def _opencl():
    global _cl
    if _cl is not None: return _cl
    names = {'Darwin': ['/System/Library/Frameworks/OpenCL.framework/OpenCL'], 'Windows': ['OpenCL.dll']}.get(platform.system(), ['libOpenCL.so.1', 'libOpenCL.so'])
    for n in names + [ctypes.util.find_library('OpenCL') or '']:
        try:
            if n: _cl = C.CDLL(n); break
        except OSError: pass
    else: _cl = False
    if _cl:
        V, U, S, L = C.c_void_p, C.c_uint, C.c_size_t, C.c_ulonglong
        for f, r, a in (('clGetPlatformIDs', C.c_int, [U, V, V]), ('clGetDeviceIDs', C.c_int, [V, L, U, V, V]), ('clGetDeviceInfo', C.c_int, [V, U, S, V, V]),
                        ('clCreateContext', V, [V, U, V, V, V, V]), ('clCreateCommandQueue', V, [V, V, L, V]), ('clCreateProgramWithSource', V, [V, U, V, V, V]),
                        ('clBuildProgram', C.c_int, [V, U, V, C.c_char_p, V, V]), ('clGetProgramBuildInfo', C.c_int, [V, V, U, S, V, V]),
                        ('clCreateKernel', V, [V, C.c_char_p, V]), ('clSetKernelArg', C.c_int, [V, U, S, V]), ('clCreateBuffer', V, [V, L, S, V, V]),
                        ('clReleaseMemObject', C.c_int, [V]), ('clEnqueueNDRangeKernel', C.c_int, [V, V, U, V, V, V, U, V, V]), ('clFinish', C.c_int, [V]),
                        ('clEnqueueReadBuffer', C.c_int, [V, V, U, S, S, V, U, V, V]), ('clEnqueueWriteBuffer', C.c_int, [V, V, U, S, S, V, U, V, V])):
            g = getattr(_cl, f); g.restype = r; g.argtypes = a
    return _cl
def _ok(rc, what):
    if rc: raise RuntimeError(f'OpenCL: {what} failed ({rc})')
def gpus():
    """Every graphics card OpenCL can drive: a list of dicts."""
    cl = _opencl(); out = []
    if not cl: return out
    n = C.c_uint(0); cl.clGetPlatformIDs(0, None, C.byref(n)); plats = (C.c_void_p * max(1, n.value))(); cl.clGetPlatformIDs(n.value, plats, None)
    for p in list(plats)[:n.value]:
        m = C.c_uint(0)
        if cl.clGetDeviceIDs(p, 4, 0, None, C.byref(m)) or not m.value: continue     # 4: graphics cards
        devs = (C.c_void_p * m.value)(); cl.clGetDeviceIDs(p, 4, m.value, devs, None)
        for d in devs:
            def text(k): b = C.create_string_buffer(4096); cl.clGetDeviceInfo(d, k, 4096, b, None); return b.value.decode(errors='replace').strip()
            def num(k, t): v = t(); cl.clGetDeviceInfo(d, k, C.sizeof(v), C.byref(v), None); return v.value
            fp = num(0x101B, C.c_ulonglong); name = text(0x102B)
            if any(g['name'] == name and g['vendor'] == text(0x102C) and g['units'] == num(0x1002, C.c_uint) and g['platform'] != p for g in out): continue   # (one card, two drivers)
            out.append(dict(name=name, vendor=text(0x102C), units=num(0x1002, C.c_uint), mhz=num(0x100C, C.c_uint), memory=num(0x101F, C.c_ulonglong), max_buffer=num(0x1010, C.c_ulonglong),
                            exact_divide=bool(fp & 128), denormals=bool(fp & 1), fma=bool(fp & 32), shared_memory=bool(num(0x1035, C.c_uint)), platform=p, device=d))
    return out
class Gpu:
    def __init__(self, info, source):
        cl = self.cl = _opencl(); self.info = info; self.name = info['name']; dev = self.dev = C.c_void_p(info['device']); rc = C.c_int()
        self.ctx = cl.clCreateContext(None, 1, C.byref(dev), None, None, C.byref(rc)); _ok(rc.value, 'context')
        self.q = cl.clCreateCommandQueue(self.ctx, dev, 0, C.byref(rc)); _ok(rc.value, 'queue')
        src = (source + _KERNELS).encode(); s = C.c_char_p(src); n = C.c_size_t(len(src))
        self.prog = cl.clCreateProgramWithSource(self.ctx, 1, C.byref(s), C.byref(n), C.byref(rc)); _ok(rc.value, 'program')
        opt = '-cl-std=CL1.2' + (' -cl-fp32-correctly-rounded-divide-sqrt' if info['exact_divide'] else '')   # (never -cl-fast-relaxed-math: results must be exact)
        if cl.clBuildProgram(self.prog, 1, C.byref(dev), opt.encode(), None, None):
            b = C.create_string_buffer(1 << 16); cl.clGetProgramBuildInfo(self.prog, dev, 0x1183, len(b), b, None); raise RuntimeError(f'{self.name} does not accept the model:\n' + b.value.decode(errors='replace')[:4000])
        self.k = {f: cl.clCreateKernel(self.prog, f.encode(), None) for f in ('k_size', 'k_start', 'k_run', 'k_score')}
        b = self.buf(20); self.call('k_size', 1, b); self.state, self.words, self.updates, self.win, self.near = self.read(b, 5); cl.clReleaseMemObject(b); self.n = 0; self.step = 64
    def buf(self, size):
        rc = C.c_int(); b = self.cl.clCreateBuffer(self.ctx, 1, size, None, C.byref(rc)); _ok(rc.value, f'a buffer of {size >> 20} MB'); return b
    def call(self, f, n, *args):
        for i, a in enumerate(args):
            v = C.c_void_p(a) if not isinstance(a, C._SimpleCData) else a; _ok(self.cl.clSetKernelArg(self.k[f], i, C.sizeof(v), C.byref(v)), f'{f} argument {i}')
        g = C.c_size_t(n); _ok(self.cl.clEnqueueNDRangeKernel(self.q, self.k[f], 1, None, C.byref(g), None, 0, None, None), f); _ok(self.cl.clFinish(self.q), f)
    def read(self, b, words): o = (C.c_uint32 * words)(); _ok(self.cl.clEnqueueReadBuffer(self.q, b, 1, 0, words * 4, o, 0, None, None), 'read'); return list(o)
    def input(self, i):
        a, b = self.buf(self.state), self.buf(self.words * 4); self.call('k_start', 1, a, b, C.c_ulonglong(i), C.c_int(0)); w = self.read(b, self.words)
        self.cl.clReleaseMemObject(a); self.cl.clReleaseMemObject(b); return w
    def fit(self, share=0.4):   # tries that fit in this share of the card's memory
        return max(64, int(min(self.info['memory'] * share, self.info['max_buffer'], 4 << 30) // self.state) & ~63)
    def batch(self, first, n, inputs=None, rest=0.0):
        """Scores of tries first .. first + n - 1 (or of the given inputs). In short launches, so that the screen stays usable
        and no driver takes the card for hung."""
        if n > self.n:
            for b in ('st', 'inp', 'out'):
                if self.n: self.cl.clReleaseMemObject(getattr(self, b))
            self.st, self.inp, self.out, self.n = self.buf(n * self.state), self.buf(n * self.words * 4), self.buf(n * 4), n; self.step = 64
        if inputs is not None:
            a = (C.c_uint32 * (n * self.words))(*[w for i in inputs for w in i]); _ok(self.cl.clEnqueueWriteBuffer(self.q, self.inp, 1, 0, C.sizeof(a), a, 0, None, None), 'write')
        self.call('k_start', n, self.st, self.inp, C.c_ulonglong(first), C.c_int(inputs is not None)); left = self.updates
        while left > 0:
            k = min(left, self.step); t = time.time(); self.call('k_run', n, self.st, self.inp, C.c_int(k)); d = time.time() - t; left -= k
            if k == self.step: self.step = max(1, min(self.updates, int(k * min(2.0, 0.2 / max(d, 1e-3)))))     # aim at 0.2 s a launch
            if rest: time.sleep(d * rest)
        self.call('k_score', n, self.st, self.out); return self.read(self.out, n)

# ---- the processor ----
_CPU = '''
#ifdef _WIN32
#define API __declspec(dllexport)
#else
#define API __attribute__((visibility("default")))
#endif
API void cpu_sizes(uint32_t *o) { o[0] = (uint32_t)sizeof(Lock); o[1] = LOCK_WORDS; o[2] = LOCK_UPDATES; o[3] = LOCK_WIN; o[4] = LOCK_NEAR; }
API void cpu_input(uint64_t i, uint32_t *in) { lock_input(i, in); }
API void cpu_batch(uint64_t first, int n, const uint32_t *in, int chunk, uint32_t *out) {
    for (int i = 0; i < n; i++) {
        uint32_t w[LOCK_WORDS]; Lock s; int left = LOCK_UPDATES;
        if (in) memcpy(w, in + (size_t)i * LOCK_WORDS, sizeof w); else lock_input(first + (uint64_t)i, w);
        lock_start(&s, w); while (left > 0) { int k = left < chunk ? left : chunk; lock_run(&s, w, k); left -= k; }
        out[i] = lock_score(&s);
    }
}
'''
def compiler():
    for c in ([os.environ['CC']] if os.environ.get('CC') else []) + ['clang', 'gcc', 'cc']:
        if shutil.which(c): return [shutil.which(c)]
    for py in (sys.executable, f'{P}/.venv/bin/python', f'{P}/.venv/Scripts/python.exe'):
        if os.path.exists(py) and subprocess.run([py, '-c', 'import ziglang'], capture_output=True).returncode == 0: return [py, '-m', 'ziglang', 'cc']
def _ask(*c):
    try: return subprocess.run(c, capture_output=True, text=True, timeout=20).stdout.strip()
    except Exception: return ''
def cores():
    """(all threads, fast cores): the fast ones are what a search should count on."""
    n = os.cpu_count() or 1
    if platform.system() == 'Darwin':
        for k in ('hw.perflevel0.physicalcpu', 'hw.physicalcpu'):
            r = _ask('/usr/sbin/sysctl', '-n', k)
            if r.isdigit(): return n, int(r)
    if platform.system() == 'Linux':
        try:
            ids = set(re.findall(r'physical id\s*:\s*(\d+)[\s\S]*?core id\s*:\s*(\d+)', open('/proc/cpuinfo').read()))
            if ids: return n, len(ids)
        except OSError: pass
    return n, max(1, n // 2)
def memory():
    try:
        if platform.system() == 'Darwin': return int(_ask('/usr/sbin/sysctl', '-n', 'hw.memsize'))
        if platform.system() == 'Linux': return int(re.search(r'MemTotal:\s*(\d+)', open('/proc/meminfo').read())[1]) << 10
        class M(C.Structure): _fields_ = [('n', C.c_uint), ('load', C.c_uint)] + [(f'v{i}', C.c_ulonglong) for i in range(7)]
        m = M(); m.n = C.sizeof(M); C.windll.kernel32.GlobalMemoryStatusEx(C.byref(m)); return m.v0
    except Exception: return 0
class Cpu:
    name = 'processor'
    def __init__(self, source, extra=()):
        cc = compiler()
        if not cc: raise RuntimeError('no C compiler: install one, or `pip install ziglang`')
        d = tempfile.mkdtemp(prefix='lock_'); src = f'{d}/model.c'; lib = f'{d}/model' + {'Darwin': '.dylib', 'Windows': '.dll'}.get(platform.system(), '.so')
        open(src, 'w', encoding='utf-8').write(source + _CPU)
        r = subprocess.run(cc + ['-O2', '-ffp-contract=off', '-std=gnu99', '-shared', '-fPIC', '-w', *extra, '-o', lib, src] + ([] if platform.system() == 'Windows' else ['-lm']), capture_output=True, text=True)
        if r.returncode: raise RuntimeError('the compiler does not accept the model:\n' + r.stderr[:4000])
        self.lib = C.CDLL(lib); self.lib.cpu_batch.argtypes = [C.c_ulonglong, C.c_int, C.c_void_p, C.c_int, C.c_void_p]; self.lib.cpu_input.argtypes = [C.c_ulonglong, C.c_void_p]
        o = (C.c_uint32 * 5)(); self.lib.cpu_sizes(o); self.state, self.words, self.updates, self.win, self.near = o
    def input(self, i): o = (C.c_uint32 * self.words)(); self.lib.cpu_input(i, o); return list(o)
    def batch(self, first, n, inputs=None, threads=1, chunk=1 << 30):
        out = (C.c_uint32 * n)(); a = (C.c_uint32 * (n * self.words))(*[w for i in inputs for w in i]) if inputs is not None else None
        step = max(1, min(256, -(-n // threads)))     # (ctypes lets the other threads run during a call)
        def part(k): m = min(step, n - k); self.lib.cpu_batch(first + k, m, C.byref(a, k * self.words * 4) if a else None, chunk, C.byref(out, k * 4))
        if threads == 1: [part(k) for k in range(0, n, step)]
        else:
            with ThreadPoolExecutor(threads) as ex: list(ex.map(part, range(0, n, step)))
        return list(out)
def be_kind():
    """Low priority, so that the computer stays pleasant to use."""
    try:
        if platform.system() == 'Windows': C.windll.kernel32.SetPriorityClass(C.windll.kernel32.GetCurrentProcess(), 0x4000)
        else: os.nice(15)
    except Exception: pass
def rate(fn, seconds=3.0, start=64):
    """Tries a second of fn(first, n), measured on a batch that lasts long enough to mean something."""
    n = start; fn(0, n)
    while True:
        t = time.time(); fn(1000, n); d = time.time() - t
        if d >= seconds / 3 or n >= 1 << 22: return n / d, n
        n = min(1 << 22, int(n * max(2, min(16, seconds / 2 / max(d, 1e-3)))))
