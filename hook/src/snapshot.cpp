// snapshot.cpp - real-state snapshots at the sim step (see snapshot.h).
//
// The sim thread only copies: registers, FNSAVE, the stack window, the image pages that differ
// from the base and, on heap steps, every private read-write region. The copies go into one
// VirtualAlloc'd block per snapshot (so a later heap walk can tell them apart from the game's
// memory and leave them out); the writer thread compresses them (capz::zlib, hook/src/capture.h)
// and writes the file in the shared capture format.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xmmintrin.h>
#include <algorithm>
#include <deque>
#include <string>
#include <vector>
#include "capture.h"
#include "measure.h"
#include "snapshot.h"

namespace {

const uint32_t PAGE = 0x1000;
const uint32_t STEP_COUNTER = 0x63b830;   // GP4's step counter, recorded in each header
const uint32_t HEAP_CHUNK = 0x8000;       // capz::zlib compresses at most 32 KB per stream
const uint32_t HEAP_REGION_MAX = 64u << 20;

snap::LogFn g_log = nullptr;
bool g_on = false;
std::string g_dir;                        // <hook dir>\captures\<session>
uint32_t g_lo = 0, g_hi = 0;              // writable image: first writable section .. image end
std::vector<uint8_t> g_readable;          // per image page: readable without a fault or a guard hit
uint8_t* g_base = nullptr;                // the writable image at the first snapshot
unsigned g_first = 200, g_every = 0, g_max = 2000, g_heap_every = 0;
std::vector<unsigned long> g_heap_ticks;
unsigned g_taken = 0, g_dropped = 0, g_heap_taken = 0, g_heap_skipped = 0, g_region_faults = 0;
volatile LONG g_written = 0;
std::vector<uint32_t> g_funcs;            // every function snapshotted so far (session.json)
unsigned long g_base_tick = 0;

struct Chunk {
    uint32_t va, len;
    const uint8_t* raw;
};
enum Kind { kRaw, kBase, kCap };
struct Job {
    Kind kind = kRaw;
    std::string path;
    std::vector<uint8_t> head;            // kRaw: the file; kCap: header .. stack window
    std::vector<Chunk> pages, heap;       // raw copies inside `block`
    uint8_t* block = nullptr;
    size_t block_size = 0;
};

CRITICAL_SECTION g_lock;
HANDLE g_wake = nullptr;
std::deque<Job> g_jobs;
size_t g_queued = 0;                      // bytes of raw copies waiting for the writer
const size_t kQueueLimit = 384u << 20;
std::vector<uintptr_t> g_ours;            // allocation bases of our own blocks (under g_lock)

#define LOG(...) do { if (g_log) g_log(__VA_ARGS__); } while (0)

void put32(std::vector<uint8_t>& v, uint32_t x) { v.insert(v.end(), (uint8_t*)&x, (uint8_t*)&x + 4); }
void put64(std::vector<uint8_t>& v, uint64_t x) { v.insert(v.end(), (uint8_t*)&x, (uint8_t*)&x + 8); }

uint8_t* alloc_block(size_t n) {
    uint8_t* p = (uint8_t*)VirtualAlloc(nullptr, n ? n : 1, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (p) {
        EnterCriticalSection(&g_lock);
        g_ours.push_back((uintptr_t)p);
        LeaveCriticalSection(&g_lock);
    }
    return p;
}

// Released under g_lock: a heap walk that holds the lock never lists one of our blocks as the
// game's and then finds it gone while copying.
void free_block(uint8_t* p) {
    if (!p) return;
    EnterCriticalSection(&g_lock);
    g_ours.erase(std::remove(g_ours.begin(), g_ours.end(), (uintptr_t)p), g_ours.end());
    VirtualFree(p, 0, MEM_RELEASE);
    LeaveCriticalSection(&g_lock);
}

// A game region can still be released by another game thread between the walk and the copy.
bool safe_copy(void* dst, const void* src, size_t n) {
    __try {
        memcpy(dst, src, n);
        return true;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER
                                                                  : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
}

bool is_ours(uintptr_t allocation_base) {
    EnterCriticalSection(&g_lock);
    bool hit = std::find(g_ours.begin(), g_ours.end(), allocation_base) != g_ours.end();
    LeaveCriticalSection(&g_lock);
    return hit;
}

// {u32 va, [u32 raw_len,] u32 comp_len, zlib}
void put_zlib(std::vector<uint8_t>& out, const Chunk& c, bool with_raw_len) {
    put32(out, c.va);
    if (with_raw_len) put32(out, c.len);
    size_t at = out.size();
    put32(out, 0);
    size_t cap = capz::stored_size(c.len);
    out.resize(out.size() + cap);
    size_t n = capz::zlib(c.raw, c.len, &out[at + 4], cap);
    out.resize(at + 4 + n);
    uint32_t n32 = (uint32_t)n;
    memcpy(&out[at], &n32, 4);
}

void write_job(Job& j) {
    std::vector<uint8_t> file;
    if (j.kind == kRaw) {
        file.swap(j.head);
    } else if (j.kind == kBase) {
        for (const Chunk& c : j.pages) put_zlib(file, c, true);
    } else {
        file.swap(j.head);
        put32(file, (uint32_t)j.pages.size());
        for (const Chunk& c : j.pages) put_zlib(file, c, false);
        put32(file, (uint32_t)j.heap.size());
        for (const Chunk& c : j.heap) put_zlib(file, c, false);
    }
    FILE* f = fopen(j.path.c_str(), "wb");
    if (f) {
        fwrite(file.data(), 1, file.size(), f);
        fclose(f);
        InterlockedIncrement(&g_written);
    } else {
        LOG("snapshot: cannot write %s\n", j.path.c_str());
    }
    free_block(j.block);
    j.block = nullptr;
}

bool enqueue(Job&& j) {
    EnterCriticalSection(&g_lock);
    if (g_queued + j.block_size > kQueueLimit) {
        ++g_dropped;
        LeaveCriticalSection(&g_lock);
        free_block(j.block);
        return false;
    }
    g_queued += j.block_size;
    g_jobs.push_back(std::move(j));
    LeaveCriticalSection(&g_lock);
    SetEvent(g_wake);
    return true;
}

bool pop_job(Job& j) {
    EnterCriticalSection(&g_lock);
    bool have = !g_jobs.empty();
    if (have) {
        j = std::move(g_jobs.front());
        g_jobs.pop_front();
        g_queued -= j.block_size;
    }
    LeaveCriticalSection(&g_lock);
    return have;
}

DWORD WINAPI writer_thread(void*) {
    for (;;) {
        WaitForSingleObject(g_wake, 500);
        Job j;
        while (pop_job(j)) write_job(j);
    }
}

// First writable section of the main module .. the end of the image ([0x601000, 0xb52000) for
// GP4.exe): everything GP4 can write at a fixed address.
bool image_range(uint32_t& lo, uint32_t& hi) {
    const uint8_t* base = (const uint8_t*)GetModuleHandleA(nullptr);
    const IMAGE_NT_HEADERS32* nt = (const IMAGE_NT_HEADERS32*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew);
    const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++s)
        if (s->Characteristics & IMAGE_SCN_MEM_WRITE) {
            lo = (uint32_t)(uintptr_t)base + s->VirtualAddress;
            hi = (uint32_t)(uintptr_t)base + nt->OptionalHeader.SizeOfImage;
            return true;
        }
    return false;
}

bool readable(const MEMORY_BASIC_INFORMATION& mb) {
    DWORD p = mb.Protect & 0xff;
    return mb.State == MEM_COMMIT && !(mb.Protect & PAGE_GUARD) && p != PAGE_NOACCESS && p != 0;
}

// Readable now and not a guard page (the stxt guard of [measure] would report our read).
void map_readable() {
    uint32_t n = (g_hi - g_lo) / PAGE;
    g_readable.assign(n, 0);
    for (uint32_t k = 0; k < n; ++k) {
        MEMORY_BASIC_INFORMATION mb;
        if (VirtualQuery((const void*)(uintptr_t)(g_lo + k * PAGE), &mb, sizeof mb)) g_readable[k] = readable(mb) ? 1 : 0;
    }
}

// Rewritten whenever a new function is snapshotted, so the list is complete at any time.
void write_session(unsigned long tick) {
    std::string funcs;
    for (uint32_t f : g_funcs) {
        char one[16];
        snprintf(one, sizeof one, "%s\"0x%08x\"", funcs.empty() ? "" : ", ", f);
        funcs += one;
    }
    char head[256], tail[512];
    SYSTEMTIME t;
    GetLocalTime(&t);
    snprintf(head, sizeof head, "{\n \"exe_sha256\": \"%s\",\n \"created\": \"%04u-%02u-%02uT%02u:%02u:%02u\",\n"
             " \"functions\": [", m0::exe_file_sha256().c_str(), t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute,
             t.wSecond);
    snprintf(tail, sizeof tail,
             "],\n \"base\": \"base.bin\",\n \"range\": [\"0x%08x\", \"0x%08x\"],\n \"stack_max\": 4096,\n"
             " \"notes\": \"gp4hook snapshots at the sim step entry (telemetry call site) and at the "
             "[snapshot_sites] calls; base taken at step %lu (0: at a site call); heap regions (private "
             "read-write, <= 64 MB each) on heap snapshots\"\n}\n", g_lo, g_hi, tick);
    std::string text = std::string(head) + funcs + tail;    // any number of functions
    Job j;
    j.kind = kRaw;
    j.path = g_dir + "\\session.json";
    j.head.assign(text.begin(), text.end());
    enqueue(std::move(j));
}

void take_base(unsigned long tick) {
    uint32_t n = (g_hi - g_lo) / PAGE;
    g_base = alloc_block((size_t)n * PAGE);
    Job j;
    j.kind = kBase;
    j.path = g_dir + "\\base.bin";
    j.block_size = (size_t)n * PAGE;
    j.block = alloc_block(j.block_size);
    if (!g_base || !j.block) {
        LOG("snapshot: out of memory for the base\n");
        g_on = false;
        return;
    }
    for (uint32_t k = 0; k < n; ++k) {
        uint32_t va = g_lo + k * PAGE;
        uint8_t* dst = j.block + (size_t)k * PAGE;
        if (g_readable[k]) memcpy(dst, (const void*)(uintptr_t)va, PAGE);
        else memset(dst, 0, PAGE);
        memcpy(g_base + (size_t)k * PAGE, dst, PAGE);
        j.pages.push_back(Chunk{va, PAGE, dst});
    }
    write_session(tick);
    enqueue(std::move(j));
}

void note_func(uint32_t func) {
    if (std::find(g_funcs.begin(), g_funcs.end(), func) != g_funcs.end()) return;
    g_funcs.push_back(func);
    if (g_base) write_session(g_base_tick);
}

bool queue_has_room(size_t bytes) {
    EnterCriticalSection(&g_lock);
    bool room = g_queued + bytes <= kQueueLimit;
    LeaveCriticalSection(&g_lock);
    return room;
}

bool heap_step(unsigned long tick) {
    if (std::find(g_heap_ticks.begin(), g_heap_ticks.end(), tick) != g_heap_ticks.end()) return true;
    return g_heap_every && tick % g_heap_every == 0;
}

struct Region {
    uint32_t va, size;
};

// The game's private read-write memory (heaps, VirtualAlloc'd buffers, stacks), without our
// own blocks, the image and anything write-combined, uncached or larger than 64 MB.
std::vector<Region> heap_regions() {
    std::vector<Region> out;
    for (uintptr_t a = 0x10000; a < 0x7fff0000;) {
        MEMORY_BASIC_INFORMATION mb;
        if (!VirtualQuery((const void*)a, &mb, sizeof mb)) break;
        uintptr_t base = (uintptr_t)mb.BaseAddress, size = mb.RegionSize;
        bool ok = mb.State == MEM_COMMIT && mb.Type == MEM_PRIVATE && (mb.Protect & 0xff) == PAGE_READWRITE &&
                  !(mb.Protect & (PAGE_GUARD | PAGE_NOCACHE | PAGE_WRITECOMBINE)) && size <= HEAP_REGION_MAX &&
                  !(base >= g_lo && base < g_hi) && !is_ours((uintptr_t)mb.AllocationBase);
        if (ok) out.push_back(Region{(uint32_t)base, (uint32_t)size});
        a = base + size;
    }
    return out;
}

void parse_ticks(const char* ini) {
    char buf[512];
    GetPrivateProfileStringA("snapshot", "heap_ticks", "", buf, sizeof buf, ini);
    for (char* p = buf; *p;) {
        char* end;
        unsigned long v = strtoul(p, &end, 0);
        if (end == p) { ++p; continue; }
        g_heap_ticks.push_back(v);
        p = end;
    }
}

// One snapshot of the state right before `func` runs (snap::before_step describes `frame`).
void take(const uint32_t* frame, uint32_t func, uint32_t ret, unsigned long tick, bool heap, bool wait) {
    // x87 first, before any C code could touch the FPU: FNSAVE re-initialises it, FRSTOR puts
    // the entry state back exactly.
    uint8_t fpu[108];
    __asm {
        lea eax, fpu
        fnsave [eax]
        frstor [eax]
    }
    uint32_t mxcsr = _mm_getcsr();
    LARGE_INTEGER qpc;
    QueryPerformanceCounter(&qpc);
    if (!g_base) {
        g_funcs.push_back(func);
        g_base_tick = tick;
        map_readable();
        take_base(tick);
        if (!g_on) return;
    } else {
        note_func(func);
    }
    // the callee's view: esp points at the return address the original call pushed
    const uint32_t eflags = frame[0], edi = frame[1], esi = frame[2], ebp = frame[3], caller_esp = frame[4],
                   ebx = frame[5], edx = frame[6], ecx = frame[7], eax = frame[8];
    const uint32_t esp = caller_esp - 4;
    const uint32_t top = (uint32_t)(uintptr_t)((NT_TIB*)NtCurrentTeb())->StackBase;
    uint32_t n = top > esp ? top - esp : 0;
    if (n > 4096) n = 4096;
    uint32_t step = 0;
    if (STEP_COUNTER >= g_lo && STEP_COUNTER + 4 <= g_hi && g_readable[(STEP_COUNTER - g_lo) / PAGE])
        step = *(const uint32_t*)(uintptr_t)STEP_COUNTER;

    Job j;
    j.kind = kCap;
    char name[64];
    snprintf(name, sizeof name, "\\%08x_%06u.cap", func, g_taken);
    j.path = g_dir + name;
    std::vector<uint8_t>& h = j.head;
    h.reserve(256 + n);
    h.insert(h.end(), {'G', 'P', '4', 'C'});
    put32(h, 1);                                     // version
    put32(h, func);
    put32(h, g_taken);                               // seq
    put32(h, GetCurrentThreadId());
    put32(h, step);
    put64(h, (uint64_t)qpc.QuadPart);
    for (uint32_t r : {eax, ecx, edx, ebx, esp, ebp, esi, edi, eflags}) put32(h, r);
    h.insert(h.end(), fpu, fpu + sizeof fpu);
    put32(h, mxcsr);
    put32(h, n);
    size_t at = h.size();
    h.insert(h.end(), (const uint8_t*)(uintptr_t)esp, (const uint8_t*)(uintptr_t)esp + n);
    if (n >= 4) memcpy(&h[at], &ret, 4);             // the original return address, not our stub's

    // which image pages differ from the base, and the heap regions on heap steps
    std::vector<uint32_t> diff;
    for (uint32_t k = 0, total = (g_hi - g_lo) / PAGE; k < total; ++k) {
        if (!g_readable[k]) continue;
        uint32_t va = g_lo + k * PAGE;
        if (memcmp((const void*)(uintptr_t)va, g_base + (size_t)k * PAGE, PAGE) != 0) diff.push_back(va);
    }
    bool with_heap = false;
    if (heap) {
        size_t heap_bytes = 0;
        for (const Region& r : heap_regions()) heap_bytes += r.size;
        size_t want = heap_bytes + diff.size() * PAGE;
        bool room = queue_has_room(want);
        for (unsigned k = 0; !room && wait && k < 1200; ++k) {   // one-shot moment: wait for the writer
            SetEvent(g_wake);
            Sleep(50);
            room = queue_has_room(want);
        }
        if (room) with_heap = true;
        else ++g_heap_skipped;                       // the writer is behind: keep the step, drop the heap
    }
    // The walk and the copy under g_lock (our blocks are released under it, see free_block); the
    // walk is repeated here because the wait above lets the writer free blocks.
    EnterCriticalSection(&g_lock);
    std::vector<Region> regions;
    size_t heap_bytes = 0;
    if (with_heap) {
        regions = heap_regions();
        for (const Region& r : regions) heap_bytes += r.size;
    }
    j.block_size = diff.size() * PAGE + heap_bytes;
    j.block = alloc_block(j.block_size);
    if (!j.block) {
        LeaveCriticalSection(&g_lock);
        ++g_dropped;
        return;
    }
    uint8_t* p = j.block;
    for (uint32_t va : diff) {
        memcpy(p, (const void*)(uintptr_t)va, PAGE);
        j.pages.push_back(Chunk{va, PAGE, p});
        p += PAGE;
    }
    for (const Region& r : regions) {
        if (safe_copy(p, (const void*)(uintptr_t)r.va, r.size)) {
            for (uint32_t off = 0; off < r.size; off += HEAP_CHUNK) {
                uint32_t len = r.size - off < HEAP_CHUNK ? r.size - off : HEAP_CHUNK;
                j.heap.push_back(Chunk{r.va + off, len, p + off});
            }
        } else {
            ++g_region_faults;                       // released meanwhile: left out of this snapshot
        }
        p += r.size;
    }
    LeaveCriticalSection(&g_lock);
    // The walk under the lock can find more than was checked: a waiting snapshot waits for room
    // here too, so enqueue does not drop it.
    for (unsigned k = 0; wait && !queue_has_room(j.block_size) && k < 1200; ++k) {
        SetEvent(g_wake);
        Sleep(50);
    }
    if (!j.heap.empty() && !queue_has_room(j.block_size)) {
        // still no room (a non-waiting snapshot, or the writer is stuck): keep the step, drop the
        // heap - the image pages move to a block of their own and the big one is released
        size_t image = j.pages.size() * PAGE;
        uint8_t* small = alloc_block(image);
        if (small) {
            for (size_t k = 0; k < j.pages.size(); ++k) {
                memcpy(small + k * PAGE, j.pages[k].raw, PAGE);
                j.pages[k].raw = small + k * PAGE;
            }
            free_block(j.block);
            j.block = small;
            j.block_size = image;
            j.heap.clear();
            with_heap = false;
            ++g_heap_skipped;
        }
    }
    if (with_heap) ++g_heap_taken;
    ++g_taken;
    enqueue(std::move(j));
}

}  // namespace

namespace snap {

bool install(const char* dir, const char* ini, LogFn log) {
    g_log = log;
    if (GetPrivateProfileIntA("snapshot", "enabled", 0, ini) != 1) return false;
    char session[64];
    GetPrivateProfileStringA("snapshot", "session", "s1", session, sizeof session, ini);
    g_first = GetPrivateProfileIntA("snapshot", "first", 200, ini);
    g_every = GetPrivateProfileIntA("snapshot", "every", 0, ini);
    g_max = GetPrivateProfileIntA("snapshot", "max", 2000, ini);
    g_heap_every = GetPrivateProfileIntA("snapshot", "heap_every", 0, ini);
    parse_ticks(ini);
    if (!image_range(g_lo, g_hi)) {
        LOG("snapshot: no writable section in the main module\n");
        return false;
    }
    std::string root = std::string(dir) + "\\captures";
    CreateDirectoryA(root.c_str(), nullptr);
    // A session directory from an earlier run is never mixed into: its .cap files belong to another
    // base.bin. Use <session>_2, _3, ... instead.
    g_dir = root + "\\" + session;
    for (int k = 2; GetFileAttributesA((g_dir + "\\session.json").c_str()) != INVALID_FILE_ATTRIBUTES && k < 1000; ++k) {
        char alt[96];
        snprintf(alt, sizeof alt, "%s_%d", session, k);
        g_dir = root + "\\" + alt;
    }
    CreateDirectoryA(g_dir.c_str(), nullptr);
    InitializeCriticalSection(&g_lock);
    g_wake = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    CreateThread(nullptr, 0, writer_thread, nullptr, 0, nullptr);
    g_on = true;
    LOG("snapshot: session %s range 0x%08x-0x%08x (%u pages) first=%u every=%u max=%u heap_ticks=%u heap_every=%u\n",
        g_dir.substr(g_dir.find_last_of('\\') + 1).c_str(), g_lo, g_hi, (g_hi - g_lo) / PAGE, g_first, g_every, g_max,
        (unsigned)g_heap_ticks.size(), g_heap_every);
    return true;
}

void before_step(const uint32_t* frame, uint32_t func, uint32_t ret, unsigned long tick) {
    if (!g_on || g_taken >= g_max) return;
    bool heap = heap_step(tick);
    if (!(heap || tick <= g_first || (g_every && tick % g_every == 0))) return;
    take(frame, func, ret, tick, heap, false);
}

void before_call(const uint32_t* frame, uint32_t func, uint32_t ret, bool heap, bool wait) {
    if (!g_on || g_taken >= g_max) return;
    take(frame, func, ret, 0, heap, wait);
}

void shutdown() {
    if (!g_on) return;
    g_on = false;
    // At process exit the writer thread is gone: finish the queue here. It may have died
    // holding the lock, so only try it.
    if (TryEnterCriticalSection(&g_lock)) {
        std::deque<Job> left;
        left.swap(g_jobs);
        g_queued = 0;
        LeaveCriticalSection(&g_lock);
        for (Job& j : left) write_job(j);
    }
    LOG("snapshot-summary taken=%u written=%ld dropped=%u heap=%u heap_skipped=%u region_faults=%u dir=%s\n", g_taken,
        g_written, g_dropped, g_heap_taken, g_heap_skipped, g_region_faults, g_dir.c_str());
}

}  // namespace snap
