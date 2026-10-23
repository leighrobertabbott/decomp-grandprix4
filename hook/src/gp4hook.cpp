// gp4hook - in-game verification harness (tier T2), loaded as dinput8.dll from a
// COPY of the game (runtime/GP4, prepared by `gp4re runtime install`). The original
// install in Grand-Prix-4/ is never touched. It is a measurement tool: with every
// [hooks] entry at 0 the game runs its own code everywhere.
//
// What it does, driven by gp4hook.ini (written by gp4re):
//   [hooks]      0x00401d80=1     -> run the reconstruction instead of the original
//                                    (jmp patch; "regs" functions go through an adapter)
//   [coverage]   enabled=1        -> one-shot INT3 on every game function start; logs the
//                                    first hit of each to coverage.log, plus automatic
//                                    "--- event dinput|first-tick ---" phase lines.
//   [marks]      key=0x78         -> virtual key (default F9) that writes a phase marker
//                                    ("--- mark N ---" in coverage.log, `mark` column in
//                                    telemetry.csv) so boot/menu/session/race can be told
//                                    apart (gp4re runtime coverage-import, tools/m0_report.py)
//   [telemetry]  callsite=0x...   -> redirects one `call rel32` (e.g. the sim tick in the
//                                    main loop) through a stub that calls the original and
//                                    then samples one row into telemetry.csv:
//                                    tick (row number = calls through the site, from 1),
//                                    ms, qpc_us, tid, fpucw, fpusw, mxcsr, mark, [watch]...
//   [snapshot]   enabled=1 ...    -> entry-state snapshots of the telemetry call's target
//                                    (snapshot.h), for the oracle's replay of real states
//   [snapshot_sites] 0x...=first=1 max=4 heap=4 wait=1  -> the same at more `call rel32` sites
//   [watch]      name=f32@0x6a1234 or name=f64@[0x6a1234]+0x2c  (pointer deref then offset)
//                types: i8 u8 i16 u16 i32 u32 x8 x16 x32 (hex) f32 f64
//   [measure]    integrity=1 vmmap=1 threads=1 (default on) stxt_guard=0|1 toolhelp=0|1
//                -> M0 probes (measure.cpp): in-memory .text/.rdata/.rsrc/stxt* vs the exe
//                   on disk at attach, at the first DirectInput8Create and at tick 1;
//                   VirtualQuery map at attach and tick 1000 (gp4hook_vm.log); thread list
//                   at attach and ticks 1, 100, 1000; PAGE_GUARD trap on the stxt* sections.
//                test_host=1 lets the probes, coverage and telemetry run in a process that
//                is not GP4.exe (hook/test harness only; [hooks] never apply there).
//
// Everything is installed from DllMain(PROCESS_ATTACH): GP4.exe imports dinput8.dll
// statically, so that is before GP4's entry point and coverage includes the boot path.
//
// Patterned on re3/gta-reversed incremental replacement: the game keeps running
// on original code everywhere a reconstruction is not enabled.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xmmintrin.h>
#include <vector>
#include <string>
#include <unordered_map>

#include <gp4/gp4.h>
#include "adapter.h"
#include "measure.h"
#include "snapshot.h"

extern "C" const gp4::ImplRecord gp4_impl_begin;
extern "C" const gp4::ImplRecord gp4_impl_end;

namespace {

char g_dir[MAX_PATH];
FILE* g_log = nullptr;
bool g_gp4 = false;          // the host process is GP4.exe (PE header check)
bool g_active = false;       // patches allowed: GP4, or [measure] test_host=1
bool g_opt_integrity = true, g_opt_threads = true, g_opt_vmmap = true;   // [measure], read at attach
LARGE_INTEGER g_qpf, g_qpc0;

void logf(const char* fmt, ...) {
    if (!g_log) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fflush(g_log);
}

std::string ini_path() { return std::string(g_dir) + "\\gp4hook.ini"; }

std::vector<std::pair<std::string, std::string>> ini_section(const char* sec) {
    std::vector<std::pair<std::string, std::string>> out;
    std::vector<char> buf(1 << 20);
    DWORD n = GetPrivateProfileSectionA(sec, buf.data(), (DWORD)buf.size(), ini_path().c_str());
    for (const char* p = buf.data(); p < buf.data() + n && *p; p += strlen(p) + 1) {
        std::string line(p);
        size_t eq = line.find('=');
        if (eq == std::string::npos || line[0] == ';') continue;
        std::string v = line.substr(eq + 1);
        size_t sc = v.find(';');
        if (sc != std::string::npos) v = v.substr(0, sc);
        while (!v.empty() && (v.back() == ' ' || v.back() == '\t')) v.pop_back();
        out.emplace_back(line.substr(0, eq), v);
    }
    return out;
}

// Integer option; accepts decimal or 0x-hex and ignores a trailing "; comment".
uint32_t ini_u32(const char* sec, const char* key, uint32_t def) {
    char buf[64];
    GetPrivateProfileStringA(sec, key, "", buf, sizeof buf, ini_path().c_str());
    char* end;
    unsigned long v = strtoul(buf, &end, 0);
    return end == buf ? def : (uint32_t)v;
}

long long qpc_us() {
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    return g_qpf.QuadPart ? (q.QuadPart - g_qpc0.QuadPart) * 1000000 / g_qpf.QuadPart : 0;
}

bool write_code(uint32_t addr, const void* bytes, size_t n) {
    DWORD old;
    if (!VirtualProtect((void*)addr, n, PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy((void*)addr, bytes, n);
    VirtualProtect((void*)addr, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void*)addr, n);
    return true;
}

// Permanent patches (hooks, the telemetry call site), remembered with their original
// bytes so the integrity check can tell our own changes from anyone else's.
std::vector<m0::Patch> g_patches;

void patch_code(uint32_t addr, const uint8_t* bytes, uint32_t n) {
    m0::Patch p = {addr, n};
    memcpy(p.orig, (const void*)addr, n < sizeof p.orig ? n : sizeof p.orig);
    g_patches.push_back(p);
    write_code(addr, bytes, n);
}

void write_jmp(uint32_t from, uint32_t to) {
    uint8_t b[5] = {0xE9};
    int32_t rel = (int32_t)(to - (from + 5));
    memcpy(b + 1, &rel, 4);
    patch_code(from, b, 5);
}

// regs adapter lives in adapter.cpp (shared with tests/native)

void install_hooks() {
    std::unordered_map<uint32_t, const gp4::ImplRecord*> reg;
    for (const gp4::ImplRecord* r = &gp4_impl_begin; r < &gp4_impl_end; ++r)
        if (r->addr && r->impl) reg[r->addr] = r;
    int n = 0, off = 0;
    for (auto& kv : ini_section("hooks")) {
        uint32_t addr = strtoul(kv.first.c_str(), nullptr, 16);
        if (atoi(kv.second.c_str()) != 1) { ++off; continue; }
        auto it = reg.find(addr);
        if (it == reg.end()) { logf("hook %08x: no reconstruction compiled in\n", addr); continue; }
        const gp4::ImplRecord* r = it->second;
        uint32_t target = strncmp(r->spec, "regs", 4) == 0 ? make_regs_thunk(*r) : (uint32_t)r->impl;
        write_jmp(addr, target);
        ++n;
        logf("hook %08x -> %s [%s]\n", addr, r->name, r->spec);
    }
    logf("%d hooks installed, %d listed off (%u reconstructions compiled in)\n", n, off, (unsigned)reg.size());
}

// ------------------------------------------------------------------ coverage
std::unordered_map<uint32_t, uint8_t> g_bp;     // addr -> original byte
CRITICAL_SECTION g_cov_lock;
FILE* g_cov = nullptr;
volatile LONG g_mark = 0;

LONG CALLBACK on_exception(EXCEPTION_POINTERS* e) {
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_BREAKPOINT) return EXCEPTION_CONTINUE_SEARCH;
    uint32_t at = (uint32_t)e->ExceptionRecord->ExceptionAddress;
    EnterCriticalSection(&g_cov_lock);
    auto it = g_bp.find(at);
    if (it == g_bp.end()) { LeaveCriticalSection(&g_cov_lock); return EXCEPTION_CONTINUE_SEARCH; }
    write_code(at, &it->second, 1);
    g_bp.erase(it);
    if (g_cov) fprintf(g_cov, "0x%08x %lu\n", at, GetTickCount());
    LeaveCriticalSection(&g_cov_lock);
    e->ContextRecord->Eip = at;
    return EXCEPTION_CONTINUE_EXECUTION;
}

void install_coverage() {
    if (GetPrivateProfileIntA("coverage", "enabled", 0, ini_path().c_str()) != 1) return;
    std::string list = std::string(g_dir) + "\\coverage_funcs.txt";
    FILE* f = fopen(list.c_str(), "r");
    if (!f) { logf("coverage: %s missing\n", list.c_str()); return; }
    g_cov = fopen((std::string(g_dir) + "\\coverage.log").c_str(), "a");
    if (!g_cov) { fclose(f); logf("coverage: cannot open coverage.log\n"); return; }
    fprintf(g_cov, "--- session start %lu ---\n", GetTickCount());
    AddVectoredExceptionHandler(1, on_exception);
    char line[64];
    uint8_t cc = 0xCC;
    while (fgets(line, sizeof line, f)) {
        uint32_t a = strtoul(line, nullptr, 16);
        if (!a) continue;
        g_bp[a] = *(uint8_t*)a;
        write_code(a, &cc, 1);
    }
    fclose(f);
    logf("coverage: %u breakpoints armed\n", (unsigned)g_bp.size());
}

// Automatic phase boundary in coverage.log ("--- event NAME ... ---"), independent of
// the mark key: coverage-import ignores these lines, tools/m0_report.py splits on them.
void cov_event(const char* what, unsigned long tick) {
    if (!g_cov) return;
    EnterCriticalSection(&g_cov_lock);
    if (g_cov) { fprintf(g_cov, "--- event %s tick=%lu ms=%lu ---\n", what, tick, GetTickCount()); fflush(g_cov); }
    LeaveCriticalSection(&g_cov_lock);
}

// Our patches as the integrity check needs them: the permanent ones plus every
// breakpoint still armed. A breakpoint that fires meanwhile only restores the byte
// we would put back anyway, so the list may safely be a superset.
std::vector<m0::Patch> our_patches() {
    std::vector<m0::Patch> out(g_patches);
    if (g_cov) {
        EnterCriticalSection(&g_cov_lock);
        out.reserve(out.size() + g_bp.size());
        for (auto& kv : g_bp) {
            m0::Patch p = {kv.first, 1, {kv.second}};
            out.push_back(p);
        }
        LeaveCriticalSection(&g_cov_lock);
    }
    return out;
}

// ------------------------------------------------------------------ phase marks
FILE* g_tel = nullptr;
volatile unsigned long g_tick = 0;

// Polls the mark key's *current* state (high bit) with edge detection rather than the
// "pressed since last call" low bit, which is shared with the game's own
// GetAsyncKeyState callers and would be consumed by us.
DWORD WINAPI marker_thread(void* key_arg) {
    int key = (int)(uintptr_t)key_arg;
    bool was_down = false;
    for (unsigned n = 0;; ++n) {
        bool down = (GetAsyncKeyState(key) & 0x8000) != 0;
        if (down && !was_down) {
            LONG m = InterlockedIncrement(&g_mark);
            if (g_cov) {
                EnterCriticalSection(&g_cov_lock);
                if (g_cov) { fprintf(g_cov, "--- mark %ld ---\n", m); fflush(g_cov); }
                LeaveCriticalSection(&g_cov_lock);
            }
            logf("mark n=%ld tick=%lu ms=%lu qpc_us=%lld\n", m, g_tick, GetTickCount(), qpc_us());
        }
        was_down = down;
        Sleep(20);
        if (n % 3 == 0 && g_cov) { EnterCriticalSection(&g_cov_lock); if (g_cov) fflush(g_cov); LeaveCriticalSection(&g_cov_lock); }
        if (n % 50 == 0 && g_tel) fflush(g_tel);
    }
}

// ------------------------------------------------------------------ telemetry
struct Watch { std::string name, type; uint32_t addr; bool deref; uint32_t off; };
std::vector<Watch> g_watch;
uint32_t g_tick_target = 0;

bool known_type(const std::string& t) {
    static const char* types[] = {"i8", "u8", "i16", "u16", "i32", "u32", "x8", "x16", "x32", "f32", "f64"};
    for (const char* k : types)
        if (t == k) return true;
    return false;
}

void sample() {
    if (!g_tel) return;
    unsigned long tick = ++g_tick;
    m0::tick = tick;
    uint16_t cw, sw;
    __asm fnstcw cw
    __asm fnstsw sw
    unsigned mx = _mm_getcsr();
    fprintf(g_tel, "%lu,%lu,%lld,%lu,0x%04x,0x%04x,0x%08x,%ld", tick, GetTickCount(), qpc_us(), GetCurrentThreadId(),
            cw, sw, mx, g_mark);
    for (auto& w : g_watch) {
        uint32_t a = w.addr;
        if (w.deref) { a = *(uint32_t*)a; if (!a) { fprintf(g_tel, ","); continue; } a += w.off; }
        const std::string& t = w.type;
        if (t == "f32") fprintf(g_tel, ",%.9g", *(float*)a);
        else if (t == "f64") fprintf(g_tel, ",%.17g", *(double*)a);
        else if (t == "u8") fprintf(g_tel, ",%u", *(uint8_t*)a);
        else if (t == "i8") fprintf(g_tel, ",%d", *(int8_t*)a);
        else if (t == "u16") fprintf(g_tel, ",%u", *(uint16_t*)a);
        else if (t == "i16") fprintf(g_tel, ",%d", *(int16_t*)a);
        else if (t == "u32") fprintf(g_tel, ",%u", *(uint32_t*)a);
        else if (t == "x8") fprintf(g_tel, ",0x%02x", *(uint8_t*)a);
        else if (t == "x16") fprintf(g_tel, ",0x%04x", *(uint16_t*)a);
        else if (t == "x32") fprintf(g_tel, ",0x%08x", *(uint32_t*)a);
        else fprintf(g_tel, ",%d", *(int32_t*)a);
    }
    fprintf(g_tel, "\n");
    if ((tick & 63) == 0) fflush(g_tel);
    // M0 checkpoints, run on the sim thread between two ticks
    if (tick == 1) {
        cov_event("first-tick", tick);
        if (g_opt_integrity) m0::integrity("tick1", our_patches());
        if (g_opt_threads) m0::threads("tick1");
    } else if (tick == 100) {
        if (g_opt_threads) m0::threads("tick100");
    } else if (tick == 1000) {
        if (g_opt_threads) m0::threads("tick1000");
        if (g_opt_vmmap) m0::vmmap("tick1000");
    }
}

uint32_t g_saved_ret = 0;   // single level: the patched call site must not be re-entered

// Replaces the patched `call rel32`. Takes the caller's return address off the
// stack so the original sees an identical frame (correct for cdecl and stdcall
// targets), calls it, samples with all registers/flags preserved, then returns
// to the caller. A float returned in st0 survives: sample() leaves the x87
// stack balanced. cld: sample() is C code (the ABI wants DF=0); popfd restores it.
volatile uint8_t g_snap_on = 0;

// [snapshot]: the step's entry state (snapshot.h), taken on the sim thread before the step runs.
void __cdecl snapshot_hook(const uint32_t* frame) {
    snap::before_step(frame, g_tick_target, g_saved_ret, g_tick + 1);
}

__declspec(naked) void tick_stub() {
    __asm {
        pop g_saved_ret
        pushad                      // the step's entry registers and flags, untouched until popfd
        pushfd
        cld
        cmp g_snap_on, 0
        je no_snapshot
        mov eax, esp
        push eax
        call snapshot_hook
        add esp, 4
    no_snapshot:
        popfd
        popad
        call g_tick_target
        pushad
        pushfd
        cld
        call sample
        popfd
        popad
        push g_saved_ret
        ret
    }
}

void install_telemetry() {
    char buf[64];
    GetPrivateProfileStringA("telemetry", "callsite", "", buf, sizeof buf, ini_path().c_str());
    uint32_t site = strtoul(buf, nullptr, 16);
    if (!site) return;
    if (*(uint8_t*)site != 0xE8) { logf("telemetry: %08x is not a call rel32\n", site); return; }
    g_tick_target = site + 5 + *(int32_t*)(site + 1);
    for (auto& kv : ini_section("watch")) {
        Watch w{kv.first};
        const std::string& v = kv.second;           // type@addr | type@[addr]+off
        size_t at = v.find('@');
        if (at == std::string::npos) { logf("watch %s: no '@' in '%s', skipped\n", w.name.c_str(), v.c_str()); continue; }
        w.type = v.substr(0, at);
        if (!known_type(w.type)) { logf("watch %s: unknown type '%s', skipped\n", w.name.c_str(), w.type.c_str()); continue; }
        std::string rest = v.substr(at + 1);
        w.deref = !rest.empty() && rest[0] == '[';
        w.addr = strtoul(rest.c_str() + (w.deref ? 1 : 0), nullptr, 16);
        size_t plus = rest.find("]+");
        w.off = plus == std::string::npos ? 0 : strtoul(rest.c_str() + plus + 2, nullptr, 16);
        g_watch.push_back(w);
        logf("watch %s = %s @ %s0x%08x%s+0x%x\n", w.name.c_str(), w.type.c_str(), w.deref ? "[" : "", w.addr,
             w.deref ? "]" : "", w.off);
    }
    g_tel = fopen((std::string(g_dir) + "\\telemetry.csv").c_str(), "w");
    if (!g_tel) { logf("telemetry: cannot open telemetry.csv\n"); return; }
    fprintf(g_tel, "tick,ms,qpc_us,tid,fpucw,fpusw,mxcsr,mark");
    for (auto& w : g_watch) fprintf(g_tel, ",%s", w.name.c_str());
    fprintf(g_tel, "\n");
    fflush(g_tel);
    uint8_t b[5] = {0xE8};
    int32_t rel = (int32_t)((uint32_t)&tick_stub - (site + 5));
    memcpy(b + 1, &rel, 4);
    patch_code(site, b, 5);
    logf("telemetry: call site %08x -> stub (original target %08x), %u watches\n", site, g_tick_target,
         (unsigned)g_watch.size());
}

// ------------------------------------------------------------------ snapshot sites
// [snapshot_sites]  0x<site> = first=<n> every=<k> max=<m> heap=<h> wait=0|1
// Extra `call rel32` sites whose target's entry state is snapshotted (snap::before_call), for
// moments the step snapshots never see: session start, the track build, the tick above the
// step. Hits are counted per site from 1; a hit is taken when hit <= n or k divides it, at most m
// per site; the first h taken carry the heap regions, and wait=1 lets those wait for the writer
// instead of dropping the heap. Each site's call goes to a thunk `push <index>; jmp site_stub`;
// site_stub keeps the callers' return addresses on a per-thread stack, so the target runs with
// the caller's exact registers, flags, x87 state and esp, and nested hooked calls return right.
struct Site {
    uint32_t site, target;
    unsigned first, every, max, heap;
    bool wait;
    unsigned hits, taken;
};
std::vector<Site> g_sites;
const unsigned kSiteDepth = 1024;
__declspec(thread) uint32_t t_site_ret[kSiteDepth];
__declspec(thread) unsigned t_site_depth = 0;

// frame: [0] eflags, [1..8] edi esi ebp esp ebx edx ecx eax (pushad's esp = &frame[9]), [9] the
// site index the thunk pushed, [10] the caller's return address. [9] becomes the target, which
// site_stub calls through.
void __cdecl site_enter(uint32_t* frame) {
    Site& s = g_sites[frame[9]];
    uint32_t ret = frame[10];
    if (t_site_depth >= kSiteDepth) {               // cannot return correctly any more: stop loudly
        logf("snapshot site %08x: nesting deeper than %u, exiting\n", s.site, kSiteDepth);
        ExitProcess(3);
    }
    t_site_ret[t_site_depth++] = ret;
    frame[9] = s.target;
    ++s.hits;
    if (g_snap_on && s.taken < s.max && (s.hits <= s.first || (s.every && s.hits % s.every == 0))) {
        uint32_t regs[9];
        for (int k = 0; k < 9; ++k) regs[k] = frame[k];
        regs[4] += 8;                                // the caller's esp before its call
        bool heap = s.taken < s.heap;
        ++s.taken;
        snap::before_call(regs, s.target, ret, heap, s.wait);
    }
}

// After the target returned: the caller's return address into the stub's return slot.
void __cdecl site_leave(uint32_t* slot) { *slot = t_site_ret[--t_site_depth]; }

// lea, not add/sub, outside the pushfd..popfd brackets: the flags in and out are the target's.
__declspec(naked) void site_stub() {
    __asm {
        pushad
        pushfd
        cld
        mov eax, esp
        push eax
        call site_enter
        add esp, 4
        popfd
        popad
        lea esp, [esp + 8]          // drop the target slot and the caller's return address
        call dword ptr [esp - 8]    // the target (read before the call pushes its return address)
        lea esp, [esp - 4]          // a slot for the caller's return address
        pushad
        pushfd
        cld
        lea eax, [esp + 36]
        push eax
        call site_leave
        add esp, 4
        popfd
        popad
        ret
    }
}

unsigned site_opt(const std::string& v, const char* key, unsigned def) {
    std::string k = std::string(key) + "=";
    for (size_t at = v.find(k); at != std::string::npos; at = v.find(k, at + 1))
        if (at == 0 || v[at - 1] == ' ' || v[at - 1] == ',' || v[at - 1] == '\t')
            return (unsigned)strtoul(v.c_str() + at + k.size(), nullptr, 0);
    return def;
}

void install_snapshot_sites() {
    auto rows = ini_section("snapshot_sites");
    if (rows.empty()) return;
    const uint32_t kThunk = 16;
    uint8_t* thunks = (uint8_t*)VirtualAlloc(nullptr, rows.size() * kThunk, MEM_COMMIT | MEM_RESERVE,
                                             PAGE_EXECUTE_READWRITE);
    if (!thunks) { logf("snapshot sites: no memory for the thunks\n"); return; }
    g_sites.reserve(rows.size());                   // never reallocated after the patches below
    for (auto& kv : rows) {
        uint32_t site = strtoul(kv.first.c_str(), nullptr, 16);
        if (!site || *(uint8_t*)site != 0xE8) { logf("snapshot site %08x: not a call rel32, skipped\n", site); continue; }
        Site s{};
        s.site = site;
        s.target = site + 5 + *(int32_t*)(site + 1);
        s.first = site_opt(kv.second, "first", 1);
        s.every = site_opt(kv.second, "every", 0);
        s.max = site_opt(kv.second, "max", 4);
        s.heap = site_opt(kv.second, "heap", s.max);
        s.wait = site_opt(kv.second, "wait", 0) == 1;
        uint32_t index = (uint32_t)g_sites.size();
        uint8_t* t = thunks + index * kThunk;
        t[0] = 0x68;                                 // push imm32
        memcpy(t + 1, &index, 4);
        t[5] = 0xE9;                                 // jmp rel32
        int32_t rel = (int32_t)((uint32_t)&site_stub - ((uint32_t)(uintptr_t)t + 10));
        memcpy(t + 6, &rel, 4);
        g_sites.push_back(s);
        uint8_t b[5] = {0xE8};
        rel = (int32_t)((uint32_t)(uintptr_t)t - (site + 5));
        memcpy(b + 1, &rel, 4);
        patch_code(site, b, 5);
        logf("snapshot site %08x -> %08x first=%u every=%u max=%u heap=%u wait=%d\n", site, s.target, s.first,
             s.every, s.max, s.heap, s.wait ? 1 : 0);
    }
    FlushInstructionCache(GetCurrentProcess(), thunks, rows.size() * kThunk);
}

// ------------------------------------------------------------------ attach / detach
void attach() {
    m0::main_tid = GetCurrentThreadId();
    QueryPerformanceFrequency(&g_qpf);
    QueryPerformanceCounter(&g_qpc0);
    g_log = fopen((std::string(g_dir) + "\\gp4hook.log").c_str(), "w");
    char exe[MAX_PATH] = "";
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    uint16_t cw;
    __asm fnstcw cw
    logf("gp4hook attach pid=%lu tid=%lu ms=%lu exe=%s dir=%s x87cw=0x%04x mxcsr=0x%08x\n", GetCurrentProcessId(),
         GetCurrentThreadId(), GetTickCount(), exe, g_dir, cw, _mm_getcsr());
    g_gp4 = m0::host_is_gp4();
    bool test_host = ini_u32("measure", "test_host", 0) == 1;
    g_active = g_gp4 || test_host;
    logf("host gp4=%d test_host=%d -> %s\n", g_gp4 ? 1 : 0, test_host ? 1 : 0,
         g_active ? "probes and patches enabled" : "measurement only, nothing patched");

    g_opt_integrity = ini_u32("measure", "integrity", 1) == 1;
    g_opt_threads = ini_u32("measure", "threads", 1) == 1;
    g_opt_vmmap = ini_u32("measure", "vmmap", 1) == 1;
    m0::use_toolhelp = ini_u32("measure", "toolhelp", 0) == 1;
    m0::init(g_dir, logf);
    if (g_opt_vmmap) m0::vmmap("attach");
    if (g_opt_threads) m0::threads("attach");
    if (g_opt_integrity) m0::integrity("attach", g_patches);
    if (!g_active) return;
    if (ini_u32("measure", "stxt_guard", 0) == 1) m0::arm_stxt_guard();
    InitializeCriticalSection(&g_cov_lock);
    if (g_gp4) install_hooks();                // reconstructions target GP4 addresses only
    install_coverage();
    install_telemetry();
    if (g_tel && snap::install(g_dir, ini_path().c_str(), logf)) {
        g_snap_on = 1;
        install_snapshot_sites();
    }
    if (g_cov || g_tel) {
        uint32_t key = ini_u32("marks", "key", VK_F9);
        CreateThread(nullptr, 0, marker_thread, (void*)(uintptr_t)key, 0, nullptr);
        logf("marks: key 0x%02x\n", key);
    }
    logf("attach done ms=%lu\n", GetTickCount());
}

// At process exit the CRT closes our FILEs right after DllMain returns, but a late
// breakpoint or guard hit could still log: stop logging first. Other threads are
// already gone; one may have died holding the coverage lock, so it is only tried.
void detach() {
    logf("detach ticks=%lu marks=%ld ms=%lu\n", g_tick, g_mark, GetTickCount());
    g_snap_on = 0;
    for (const Site& s : g_sites) logf("snapshot-site %08x -> %08x hits=%u taken=%u\n", s.site, s.target, s.hits, s.taken);
    snap::shutdown();
    m0::shutdown();
    if (g_cov) {
        bool locked = TryEnterCriticalSection(&g_cov_lock) != 0;
        FILE* f = g_cov;
        g_cov = nullptr;
        fflush(f);
        if (locked) LeaveCriticalSection(&g_cov_lock);
    }
    if (g_tel) { FILE* f = g_tel; g_tel = nullptr; fflush(f); }
    if (g_log) { FILE* f = g_log; g_log = nullptr; fflush(f); }
}

// ------------------------------------------------------------------ proxy
typedef HRESULT(WINAPI* DI8Create)(HINSTANCE, DWORD, const GUID&, void**, void*);
DI8Create g_real = nullptr;
bool g_di_seen = false;

}  // namespace

extern "C" HRESULT WINAPI DirectInput8Create(HINSTANCE h, DWORD v, const GUID& r, void** o, void* u) {
    if (!g_real) {
        char sys[MAX_PATH];
        GetSystemDirectoryA(sys, MAX_PATH);           // SysWOW64 for this 32-bit process
        strcat_s(sys, "\\dinput8.dll");
        HMODULE m = LoadLibraryA(sys);
        g_real = m ? (DI8Create)GetProcAddress(m, "DirectInput8Create") : nullptr;
    }
    if (!g_di_seen) {
        g_di_seen = true;
        uint16_t cw;
        __asm fnstcw cw
        logf("DirectInput8Create first call tid=%lu tick=%lu ms=%lu x87cw=0x%04x mxcsr=0x%08x real=%s\n",
             GetCurrentThreadId(), g_tick, GetTickCount(), cw, _mm_getcsr(), g_real ? "ok" : "MISSING");
        cov_event("dinput", g_tick);
        if (g_active && g_opt_integrity) m0::integrity("dinput", our_patches());
    }
    return g_real ? g_real(h, v, r, o, u) : E_FAIL;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        GetModuleFileNameA(h, g_dir, MAX_PATH);
        char* slash = strrchr(g_dir, '\\');
        if (slash) *slash = 0;
        attach();
    } else if (reason == DLL_PROCESS_DETACH) {
        detach();
    }
    return TRUE;
}
