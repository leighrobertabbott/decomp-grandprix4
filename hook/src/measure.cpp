// measure.cpp - M0 probes for the in-game harness (see measure.h). Plain Win32: every
// probe reads memory or asks the OS; none of them writes anything the game can see.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#include "measure.h"

namespace m0 {
volatile unsigned long tick = 0;
unsigned long main_tid = 0;
bool use_toolhelp = false;
}  // namespace m0

namespace {

const uint32_t PAGE = 0x1000;

// GP4.exe as its PE header describes it (sha256 2046f390...4a926b12; no relocations).
const uint32_t kGp4Base = 0x400000, kGp4Size = 0x752000, kGp4Entry = 0x1ddec6, kGp4Stamp = 0x21544c66;

m0::LogFn g_logf = nullptr;
FILE* g_vm = nullptr;
uint32_t g_base = 0;            // main module base (GetModuleHandle(NULL))
char g_exe[MAX_PATH];

#define LOG(...) do { if (g_logf) g_logf(__VA_ARGS__); } while (0)

// ------------------------------------------------------------------ sha256 (FIPS 180-4)
const uint32_t kK[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

inline uint32_t ror(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

void sha256_block(uint32_t h[8], const uint8_t* p) {
    uint32_t w[64];
    for (int i = 0; i < 16; ++i)
        w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; ++i) {
        uint32_t s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], k = h[7];
    for (int i = 0; i < 64; ++i) {
        uint32_t t1 = k + (ror(e, 6) ^ ror(e, 11) ^ ror(e, 25)) + ((e & f) ^ (~e & g)) + kK[i] + w[i];
        uint32_t t2 = (ror(a, 2) ^ ror(a, 13) ^ ror(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        k = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += k;
}

std::string sha256_hex(const uint8_t* p, size_t n) {
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    size_t i = 0;
    for (; i + 64 <= n; i += 64) sha256_block(h, p + i);
    uint8_t tail[128] = {0};
    size_t r = n - i, tl = r + 9 <= 64 ? 64 : 128;
    memcpy(tail, p + i, r);
    tail[r] = 0x80;
    uint64_t bits = (uint64_t)n * 8;
    for (int k = 0; k < 8; ++k) tail[tl - 1 - k] = (uint8_t)(bits >> (8 * k));
    sha256_block(h, tail);
    if (tl == 128) sha256_block(h, tail + 64);
    char out[65];
    for (int k = 0; k < 8; ++k) sprintf_s(out + 8 * k, 9, "%08x", h[k]);
    return std::string(out, 64);
}

// ------------------------------------------------------------------ memory helpers
const DWORD kReadable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ |
                        PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;

std::string prot_name(DWORD p) {
    std::string s;
    switch (p & 0xff) {
    case 0: return "-";
    case PAGE_NOACCESS: s = "NA"; break;
    case PAGE_READONLY: s = "R"; break;
    case PAGE_READWRITE: s = "RW"; break;
    case PAGE_WRITECOPY: s = "WC"; break;
    case PAGE_EXECUTE: s = "X"; break;
    case PAGE_EXECUTE_READ: s = "RX"; break;
    case PAGE_EXECUTE_READWRITE: s = "RWX"; break;
    case PAGE_EXECUTE_WRITECOPY: s = "XWC"; break;
    default: s = "?"; break;
    }
    if (p & PAGE_GUARD) s += "+G";
    if (p & PAGE_NOCACHE) s += "+NC";
    if (p & PAGE_WRITECOMBINE) s += "+WCB";
    return s;
}

enum PageState : uint8_t { P_OK = 0, P_UNREADABLE = 1, P_GUARDED = 2 };

// Copies [addr, addr+n) page by page. Uncommitted / no-access pages are zero-filled and
// marked P_UNREADABLE; PAGE_GUARD pages are NOT read (that would fire and consume the
// guard) and are marked P_GUARDED. `pages` gets one entry per page touched by the range.
void read_mem(uint32_t addr, uint32_t n, uint8_t* out, std::vector<uint8_t>& pages) {
    uint32_t first = addr & ~(PAGE - 1);
    pages.assign(((addr + n + PAGE - 1) & ~(PAGE - 1)) / PAGE - first / PAGE, P_OK);
    uint32_t a = addr, end = addr + n;
    while (a < end) {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery((void*)a, &mbi, sizeof mbi)) {
            memset(out + (a - addr), 0, end - a);
            for (uint32_t p = (a - first) / PAGE; p < pages.size(); ++p) pages[p] = P_UNREADABLE;
            return;
        }
        uint32_t rend = (uint32_t)mbi.BaseAddress + (uint32_t)mbi.RegionSize;
        if (rend > end || rend <= a) rend = end;
        uint8_t st = P_OK;
        if (mbi.State != MEM_COMMIT || !(mbi.Protect & kReadable)) st = P_UNREADABLE;
        else if (mbi.Protect & PAGE_GUARD) st = P_GUARDED;
        if (st == P_OK) memcpy(out + (a - addr), (const void*)a, rend - a);
        else memset(out + (a - addr), 0, rend - a);
        for (uint32_t p = (a - first) / PAGE; p <= (rend - 1 - first) / PAGE; ++p)
            if (pages[p] == P_OK) pages[p] = st;
        a = rend;
    }
}

bool readable(uint32_t addr, uint32_t n) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!VirtualQuery((void*)addr, &mbi, sizeof mbi)) return false;
    return mbi.State == MEM_COMMIT && (mbi.Protect & kReadable) && !(mbi.Protect & PAGE_GUARD) &&
           addr + n <= (uint32_t)mbi.BaseAddress + (uint32_t)mbi.RegionSize;
}

std::string basename_of(const char* path) {
    const char* s = strrchr(path, '\\');
    return s ? s + 1 : path;
}

// "GP4.exe:.text", "KERNELBASE.dll", "private" ... for an address.
std::string where(uint32_t addr) {
    HMODULE hm = nullptr;
    if (addr && GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   (LPCSTR)addr, &hm)) {
        char p[MAX_PATH] = "";
        GetModuleFileNameA(hm, p, MAX_PATH);
        std::string s = basename_of(p);
        uint32_t mb = (uint32_t)hm;
        const IMAGE_NT_HEADERS32* nt = (const IMAGE_NT_HEADERS32*)(mb + ((const IMAGE_DOS_HEADER*)mb)->e_lfanew);
        const IMAGE_SECTION_HEADER* sh = IMAGE_FIRST_SECTION(nt);
        for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i)
            if (addr >= mb + sh[i].VirtualAddress && addr < mb + sh[i].VirtualAddress + sh[i].Misc.VirtualSize)
                return s + ":" + std::string((const char*)sh[i].Name, strnlen((const char*)sh[i].Name, 8));
        return s;
    }
    MEMORY_BASIC_INFORMATION mbi;
    if (!addr || !VirtualQuery((void*)addr, &mbi, sizeof mbi)) return "?";
    return mbi.Type == MEM_PRIVATE ? "private" : mbi.Type == MEM_MAPPED ? "mapped" : mbi.Type == MEM_IMAGE ? "image" : "free";
}

// ------------------------------------------------------------------ sections of the exe
struct Sec {
    std::string name;
    uint32_t va;                    // absolute address in this process
    uint32_t n;                     // bytes compared: min(VirtualSize, SizeOfRawData)
    uint32_t vsize;
    bool stxt;
    std::vector<uint8_t> file;
    std::vector<uint8_t> attach;    // stxt only: memory at attach; stands in for pages still guarded later
};
std::vector<Sec> g_secs;
uint32_t g_iat_lo = 0, g_iat_hi = 0;

void load_file() {
    GetModuleFileNameA(nullptr, g_exe, MAX_PATH);
    FILE* f = fopen(g_exe, "rb");
    if (!f) { LOG("integrity: cannot open %s\n", g_exe); return; }
    std::vector<uint8_t> img;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size > 0) {
        img.resize((size_t)size);
        if (fread(img.data(), 1, img.size(), f) != img.size()) img.clear();
    }
    fclose(f);
    if (img.size() < 0x400 || img[0] != 'M' || img[1] != 'Z') { LOG("integrity: %s is not a PE file\n", g_exe); return; }
    uint32_t lfanew = ((const IMAGE_DOS_HEADER*)img.data())->e_lfanew;
    if (lfanew + sizeof(IMAGE_NT_HEADERS32) > img.size()) return;
    const IMAGE_NT_HEADERS32* nt = (const IMAGE_NT_HEADERS32*)(img.data() + lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) return;

    Sec hdr{"headers", g_base, nt->OptionalHeader.SizeOfHeaders, nt->OptionalHeader.SizeOfHeaders, false};
    if (hdr.n > img.size()) hdr.n = (uint32_t)img.size();
    hdr.file.assign(img.begin(), img.begin() + hdr.n);
    g_secs.push_back(hdr);

    const IMAGE_DATA_DIRECTORY& iat = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IAT];
    if (iat.VirtualAddress) { g_iat_lo = g_base + iat.VirtualAddress; g_iat_hi = g_iat_lo + iat.Size; }

    const IMAGE_SECTION_HEADER* sh = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if ((const uint8_t*)(sh + i + 1) > img.data() + img.size()) break;
        std::string name((const char*)sh[i].Name, strnlen((const char*)sh[i].Name, 8));
        DWORD ch = sh[i].Characteristics;
        bool stxt = name.compare(0, 4, "stxt") == 0;
        bool code = (ch & (IMAGE_SCN_CNT_CODE | IMAGE_SCN_MEM_EXECUTE)) != 0;
        bool ro = !(ch & IMAGE_SCN_MEM_WRITE);
        if (!(code || ro || stxt)) continue;     // .data / .data1 change as the game runs
        uint32_t n = sh[i].Misc.VirtualSize < sh[i].SizeOfRawData ? sh[i].Misc.VirtualSize : sh[i].SizeOfRawData;
        uint32_t raw = sh[i].PointerToRawData;
        if (raw >= img.size()) continue;
        if (raw + n > img.size()) n = (uint32_t)img.size() - raw;
        Sec s{name, g_base + sh[i].VirtualAddress, n, sh[i].Misc.VirtualSize, stxt};
        s.file.assign(img.begin() + raw, img.begin() + raw + n);
        g_secs.push_back(s);
    }
    LOG("integrity: file %s (%ld bytes, sha256 %s), %u sections compared, IAT 0x%08x-0x%08x\n", g_exe, size,
        sha256_hex(img.data(), img.size()).c_str(), (unsigned)g_secs.size(), g_iat_lo, g_iat_hi);
}

std::string hex_bytes(const uint8_t* p, uint32_t n) {
    std::string s;
    char b[3];
    for (uint32_t i = 0; i < n; ++i) { sprintf_s(b, "%02x", p[i]); s += b; }
    return s;
}

// ------------------------------------------------------------------ stxt guard
struct GuardPage {
    uint32_t page;
    char sec[9];
    uint32_t touches, rearms;
    bool exec;
    uint8_t first;                  // first access: 0 none, 1 read, 2 write, 3 exec
    uint32_t first_eip, first_addr;
    unsigned long first_tick;
};
std::vector<GuardPage> g_gpages;
CRITICAL_SECTION g_guard_lock;
bool g_guard_on = false;
LONG g_guard_lines = 0;
const LONG kMaxGuardLines = 512;
const uint32_t kMaxRearms = 64;     // per page; a hot data page stops being watched after this
// Pages waiting to be re-guarded after the single step of the thread that touched them.
// A plain table under g_guard_lock rather than thread-local storage: a guard can fire on
// any thread, including ones created before this DLL was loaded.
struct Rearm { DWORD tid; int n; uint32_t page[4]; };
Rearm g_rearm[16];

Rearm* rearm_slot(DWORD tid, bool create) {
    for (Rearm& r : g_rearm)
        if (r.n && r.tid == tid) return &r;
    if (create)
        for (Rearm& r : g_rearm)
            if (!r.n) { r.tid = tid; return &r; }
    return nullptr;
}

GuardPage* guard_page(uint32_t a) {
    for (GuardPage& g : g_gpages)
        if (a - g.page < PAGE) return &g;
    return nullptr;
}

void set_guard(uint32_t page) {
    MEMORY_BASIC_INFORMATION mbi;
    DWORD old;
    if (VirtualQuery((void*)page, &mbi, sizeof mbi) && mbi.State == MEM_COMMIT && !(mbi.Protect & PAGE_GUARD) &&
        mbi.Protect != PAGE_NOACCESS)
        VirtualProtect((void*)page, 1, mbi.Protect | PAGE_GUARD, &old);
}

const char* kAccess[] = {"none", "read", "write", "exec"};

// The system clears PAGE_GUARD before raising STATUS_GUARD_PAGE_VIOLATION, so continuing
// re-runs the instruction unguarded. Read/write touches are re-armed after one
// single-step (TF), so a later execution of the same page is still seen.
LONG CALLBACK on_guard(EXCEPTION_POINTERS* e) {
    DWORD code = e->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_SINGLE_STEP) {
        EnterCriticalSection(&g_guard_lock);
        Rearm* r = rearm_slot(GetCurrentThreadId(), false);
        if (!r) { LeaveCriticalSection(&g_guard_lock); return EXCEPTION_CONTINUE_SEARCH; }
        for (int i = 0; i < r->n; ++i) set_guard(r->page[i]);
        r->n = 0;
        LeaveCriticalSection(&g_guard_lock);
        e->ContextRecord->EFlags &= ~0x100u;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (code != STATUS_GUARD_PAGE_VIOLATION || e->ExceptionRecord->NumberParameters < 2)
        return EXCEPTION_CONTINUE_SEARCH;
    uint32_t addr = (uint32_t)e->ExceptionRecord->ExceptionInformation[1];
    uint32_t eip = e->ContextRecord->Eip;
    EnterCriticalSection(&g_guard_lock);
    GuardPage* g = guard_page(addr);
    if (!g) { LeaveCriticalSection(&g_guard_lock); return EXCEPTION_CONTINUE_SEARCH; }
    ULONG_PTR kind = e->ExceptionRecord->ExceptionInformation[0];
    bool exec = kind == 8 || guard_page(eip) != nullptr;   // fetch, or code running inside stxt
    uint8_t acc = exec ? 3 : kind == 1 ? 2 : 1;
    ++g->touches;
    if (exec) g->exec = true;
    if (!g->first) { g->first = acc; g->first_eip = eip; g->first_addr = addr; g->first_tick = m0::tick; }
    if (g_guard_lines < kMaxGuardLines) {
        ++g_guard_lines;
        LOG("stxt-touch sec=%s page=0x%08x addr=0x%08x eip=0x%08x eip_in=%s access=%s tid=%lu tick=%lu\n", g->sec,
            g->page, addr, eip, where(eip).c_str(), kAccess[acc], GetCurrentThreadId(), m0::tick);
    }
    Rearm* r = !g->exec && g->rearms < kMaxRearms ? rearm_slot(GetCurrentThreadId(), true) : nullptr;
    if (r && r->n < 4) {
        ++g->rearms;
        r->page[r->n++] = g->page;
        e->ContextRecord->EFlags |= 0x100u;
    }
    LeaveCriticalSection(&g_guard_lock);
    return EXCEPTION_CONTINUE_EXECUTION;
}

}  // namespace

// ------------------------------------------------------------------ public
std::string m0::exe_file_sha256() {
    char exe[MAX_PATH] = "";
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    FILE* f = fopen(exe, "rb");
    if (!f) return "";
    std::vector<uint8_t> img;
    uint8_t buf[1 << 16];
    for (size_t n; (n = fread(buf, 1, sizeof buf, f)) > 0;) img.insert(img.end(), buf, buf + n);
    fclose(f);
    return sha256_hex(img.data(), img.size());
}

bool m0::host_is_gp4() {
    uint32_t mb = (uint32_t)GetModuleHandleA(nullptr);
    const IMAGE_NT_HEADERS32* nt = (const IMAGE_NT_HEADERS32*)(mb + ((const IMAGE_DOS_HEADER*)mb)->e_lfanew);
    return mb == kGp4Base && nt->OptionalHeader.ImageBase == kGp4Base && nt->OptionalHeader.SizeOfImage == kGp4Size &&
           nt->OptionalHeader.AddressOfEntryPoint == kGp4Entry && nt->FileHeader.TimeDateStamp == kGp4Stamp;
}

void m0::init(const char* dir, LogFn log) {
    g_logf = log;
    g_base = (uint32_t)GetModuleHandleA(nullptr);
    g_vm = fopen((std::string(dir) + "\\gp4hook_vm.log").c_str(), "w");
    load_file();
}

void m0::shutdown() {
    if (g_guard_on) {
        // called from DLL_PROCESS_DETACH: a thread that died in on_guard may own the lock
        bool locked = TryEnterCriticalSection(&g_guard_lock) != 0;
        for (const GuardPage& g : g_gpages)
            LOG("stxt-summary sec=%s page=0x%08x touches=%u exec=%d first=%s first_eip=0x%08x first_addr=0x%08x "
                "first_tick=%lu rearms=%u\n", g.sec, g.page, g.touches, g.exec ? 1 : 0, kAccess[g.first], g.first_eip,
                g.first_addr, g.first_tick, g.rearms);
        if (locked) LeaveCriticalSection(&g_guard_lock);
    }
    if (g_vm) { fclose(g_vm); g_vm = nullptr; }
    g_logf = nullptr;
}

void m0::integrity(const char* label, const std::vector<Patch>& ours) {
    if (g_secs.empty()) { LOG("integrity %s skipped: no file image\n", label); return; }
    const char* worst = "MATCH";
    std::string summary;
    for (Sec& s : g_secs) {
        std::vector<uint8_t> mem(s.n), pages;
        read_mem(s.va, s.n, mem.data(), pages);
        uint32_t first_page = s.va & ~(PAGE - 1), from_attach = 0;
        // Guarded stxt pages: one nobody has touched since attach still holds the attach
        // copy; one that was touched (and re-armed) is read with its guard lifted for the
        // copy, so our own read is not logged as a touch.
        for (uint32_t p = 0; p < pages.size(); ++p) {
            if (pages[p] != P_GUARDED) continue;
            uint32_t page = first_page + p * PAGE, lo = page, hi = page + PAGE;
            if (lo < s.va) lo = s.va;
            if (hi > s.va + s.n) hi = s.va + s.n;
            GuardPage* g = g_guard_on ? guard_page(page) : nullptr;
            if (!g) { pages[p] = P_UNREADABLE; continue; }
            EnterCriticalSection(&g_guard_lock);
            if (g->touches == 0 && s.attach.size() == s.n) {
                memcpy(mem.data() + (lo - s.va), s.attach.data() + (lo - s.va), hi - lo);
                ++from_attach;
            } else {
                MEMORY_BASIC_INFORMATION mbi;
                DWORD old;
                VirtualQuery((void*)page, &mbi, sizeof mbi);
                VirtualProtect((void*)page, 1, mbi.Protect & ~PAGE_GUARD, &old);
                memcpy(mem.data() + (lo - s.va), (const void*)lo, hi - lo);
                VirtualProtect((void*)page, 1, mbi.Protect, &old);
            }
            LeaveCriticalSection(&g_guard_lock);
            pages[p] = P_OK;
        }
        // `clean` = memory with the hook's own patches and the loader's IAT put back.
        std::vector<uint8_t> clean(mem), why(s.n, 0);       // why: 1 = our patch, 2 = IAT
        for (const Patch& p : ours)
            for (uint32_t k = 0; k < p.len && k < sizeof p.orig; ++k) {
                uint32_t a = p.addr + k;
                if (a - s.va < s.n) { clean[a - s.va] = p.orig[k]; why[a - s.va] = 1; }
            }
        for (uint32_t a = g_iat_lo; a < g_iat_hi; ++a)
            if (a - s.va < s.n) { clean[a - s.va] = s.file[a - s.va]; if (!why[a - s.va]) why[a - s.va] = 2; }
        uint32_t diff = 0, n_ours = 0, n_iat = 0, foreign = 0, unread = 0, runs = 0, shown = 0;
        uint32_t run_lo = 0, run_hi = 0;
        bool in_run = false;
        auto flush_run = [&]() {
            if (!in_run) return;
            ++runs;
            if (shown < 16) {
                ++shown;
                uint32_t len = run_hi - run_lo, k = len < 16 ? len : 16;
                LOG("integrity-diff %s sec=%s at=0x%08x len=%u mem=%s file=%s\n", label, s.name.c_str(), s.va + run_lo,
                    len, hex_bytes(mem.data() + run_lo, k).c_str(), hex_bytes(s.file.data() + run_lo, k).c_str());
            }
            in_run = false;
        };
        for (uint32_t i = 0; i < s.n; ++i) {
            if (pages[((s.va + i) & ~(PAGE - 1)) / PAGE - first_page / PAGE] == P_UNREADABLE) { ++unread; continue; }
            if (mem[i] != s.file[i]) {
                ++diff;
                if (why[i] == 1) ++n_ours;
                else if (why[i] == 2) ++n_iat;
            }
            if (clean[i] != s.file[i]) {
                ++foreign;
                if (in_run && i - run_hi > 8) flush_run();
                if (!in_run) { in_run = true; run_lo = i; }
                run_hi = i + 1;
            }
        }
        flush_run();
        const char* verdict = unread ? "UNREADABLE" : foreign ? "DIFF" : "MATCH";
        if (strcmp(verdict, "MATCH") != 0 && strcmp(worst, "DIFF") != 0) worst = verdict;
        LOG("integrity %s sec=%s va=0x%08x size=0x%x file=%s mem=%s clean=%s diff=%u ours=%u iat=%u foreign=%u "
            "runs=%u unreadable=%u attach_pages=%u verdict=%s\n", label, s.name.c_str(), s.va, s.n,
            sha256_hex(s.file.data(), s.n).c_str(), sha256_hex(mem.data(), s.n).c_str(),
            sha256_hex(clean.data(), s.n).c_str(), diff, n_ours, n_iat, foreign, runs, unread, from_attach, verdict);
        summary += " " + s.name + "=" + verdict;
        if (s.stxt && s.attach.empty()) s.attach = mem;
    }
    LOG("integrity %s summary tick=%lu patches=%u%s verdict=%s\n", label, m0::tick, (unsigned)ours.size(),
        summary.c_str(), worst);
}

void m0::vmmap(const char* label) {
    if (!g_vm) return;
    typedef DWORD(WINAPI * GetMappedFileNameFn)(HANDLE, LPVOID, LPSTR, DWORD);
    static GetMappedFileNameFn mapped_name =
        (GetMappedFileNameFn)GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32GetMappedFileNameA");
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    fprintf(g_vm, "--- vmmap %s tick=%lu ms=%lu min=0x%08x max=0x%08x ---\n", label, m0::tick, GetTickCount(),
            (uint32_t)si.lpMinimumApplicationAddress, (uint32_t)si.lpMaximumApplicationAddress);
    HANDLE heaps[64];
    DWORD nh = GetProcessHeaps(64, heaps);
    fprintf(g_vm, "heaps %s n=%lu process=0x%08x", label, nh, (uint32_t)GetProcessHeap());
    for (DWORD i = 0; i < nh && i < 64; ++i) fprintf(g_vm, " 0x%08x", (uint32_t)heaps[i]);
    fprintf(g_vm, "\n");
    NT_TIB* tib = (NT_TIB*)NtCurrentTeb();
    fprintf(g_vm, "stack %s tid=%lu base=0x%08x limit=0x%08x\n", label, GetCurrentThreadId(), (uint32_t)tib->StackBase,
            (uint32_t)tib->StackLimit);
    uint32_t a = 0, top = (uint32_t)si.lpMaximumApplicationAddress, regions = 0, last_alloc = 0xFFFFFFFF;
    char name[MAX_PATH] = "";
    for (;;) {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery((void*)a, &mbi, sizeof mbi)) break;
        uint32_t base = (uint32_t)mbi.BaseAddress, size = (uint32_t)mbi.RegionSize;
        uint32_t alloc = mbi.State == MEM_FREE ? 0 : (uint32_t)mbi.AllocationBase;
        if (alloc != last_alloc) {
            name[0] = 0;
            if (mbi.Type == MEM_IMAGE && !GetModuleFileNameA((HMODULE)alloc, name, MAX_PATH)) name[0] = 0;
            if (!name[0] && (mbi.Type == MEM_IMAGE || mbi.Type == MEM_MAPPED) && mapped_name)
                if (!mapped_name(GetCurrentProcess(), (void*)base, name, MAX_PATH)) name[0] = 0;
            last_alloc = alloc;
        }
        fprintf(g_vm, "vm %s base=0x%08x size=0x%08x alloc=0x%08x state=%s type=%s protect=%s aprotect=%s name=%s\n",
                label, base, size, alloc,
                mbi.State == MEM_COMMIT ? "COMMIT" : mbi.State == MEM_RESERVE ? "RESERVE" : "FREE",
                mbi.Type == MEM_IMAGE ? "IMAGE" : mbi.Type == MEM_MAPPED ? "MAPPED" : mbi.Type == MEM_PRIVATE ? "PRIVATE" : "-",
                prot_name(mbi.Protect).c_str(), prot_name(mbi.AllocationProtect).c_str(), name);
        ++regions;
        if (base + size <= a || base + size >= top) break;
        a = base + size;
    }
    fprintf(g_vm, "--- end vmmap %s regions=%u ---\n", label, regions);
    fflush(g_vm);
    LOG("vmmap %s tick=%lu regions=%u (gp4hook_vm.log)\n", label, m0::tick, regions);
}

namespace {

// Thread ids of this process. NtGetNextThread walks only our own threads; a Toolhelp32
// snapshot walks every thread on the machine (Thread32Next maps the snapshot on each
// call), which stalls the sim thread far longer. Toolhelp32 is the fallback, or forced
// with [measure] toolhelp=1.
std::vector<DWORD> own_thread_ids(const char*& source) {
    typedef LONG(WINAPI * NtGetNextThreadFn)(HANDLE, HANDLE, ACCESS_MASK, ULONG, ULONG, PHANDLE);
    static NtGetNextThreadFn next_thread =
        (NtGetNextThreadFn)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtGetNextThread");
    std::vector<DWORD> ids;
    if (next_thread && !m0::use_toolhelp) {
        HANDLE cur = nullptr, nxt;
        while (next_thread(GetCurrentProcess(), cur, THREAD_QUERY_LIMITED_INFORMATION, 0, 0, &nxt) == 0) {
            if (cur) CloseHandle(cur);
            cur = nxt;
            ids.push_back(GetThreadId(cur));
        }
        if (cur) CloseHandle(cur);
        source = "NtGetNextThread";
        if (!ids.empty()) return ids;
    }
    source = "toolhelp32";
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return ids;
    DWORD pid = GetCurrentProcessId();
    THREADENTRY32 te;
    te.dwSize = sizeof te;
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te))
        if (te.th32OwnerProcessID == pid) ids.push_back(te.th32ThreadID);
    CloseHandle(snap);
    return ids;
}

}  // namespace

void m0::threads(const char* label) {
    typedef LONG(WINAPI * NtQueryInformationThreadFn)(HANDLE, ULONG, PVOID, ULONG, PULONG);
    struct ThreadBasicInfo {                    // THREAD_BASIC_INFORMATION (x86)
        LONG ExitStatus;
        PVOID TebBaseAddress;
        PVOID UniqueProcess, UniqueThread;
        ULONG_PTR AffinityMask;
        LONG Priority, BasePriority;
    };
    static NtQueryInformationThreadFn query =
        (NtQueryInformationThreadFn)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryInformationThread");
    LARGE_INTEGER f, t0, t1;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t0);
    const char* source = "";
    std::vector<DWORD> ids = own_thread_ids(source);
    QueryPerformanceCounter(&t1);
    DWORD self = GetCurrentThreadId();
    LOG("threads %s tick=%lu count=%u self=%lu main=%lu source=%s list_us=%lld\n", label, m0::tick,
        (unsigned)ids.size(), self, m0::main_tid, source, (t1.QuadPart - t0.QuadPart) * 1000000 / f.QuadPart);
    for (DWORD tid : ids) {
        uint32_t start = 0, stack_base = 0, stack_limit = 0;
        int prio = THREAD_PRIORITY_ERROR_RETURN;
        HANDLE h = OpenThread(THREAD_QUERY_INFORMATION, FALSE, tid);
        if (!h) h = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, tid);
        if (h) prio = GetThreadPriority(h);
        if (h && query) {
            query(h, 9 /* ThreadQuerySetWin32StartAddress */, &start, sizeof start, nullptr);
            ThreadBasicInfo tbi = {};
            uint32_t teb = tid == self ? (uint32_t)NtCurrentTeb() : 0;
            if (!teb && query(h, 0 /* ThreadBasicInformation */, &tbi, sizeof tbi, nullptr) == 0)
                teb = (uint32_t)tbi.TebBaseAddress;
            if (teb && readable(teb, 12)) {      // NT_TIB: ExceptionList, StackBase, StackLimit
                uint32_t b = ((const uint32_t*)teb)[1], l = ((const uint32_t*)teb)[2];
                if (l < b && b - l < 0x10000000) { stack_base = b; stack_limit = l; }
            }
        }
        if (h) CloseHandle(h);
        LOG("thread %s tid=%lu start=0x%08x where=%s prio=%d stack=0x%08x-0x%08x self=%d main=%d\n", label, tid,
            start, where(start).c_str(), prio, stack_limit, stack_base, tid == self ? 1 : 0, tid == m0::main_tid ? 1 : 0);
    }
}

void m0::arm_stxt_guard() {
    if (g_guard_on) return;
    InitializeCriticalSection(&g_guard_lock);
    for (const Sec& s : g_secs) {
        if (!s.stxt) continue;
        uint32_t lo = s.va & ~(PAGE - 1), hi = (s.va + s.vsize + PAGE - 1) & ~(PAGE - 1);
        for (uint32_t p = lo; p < hi; p += PAGE) {
            GuardPage g = {p};
            strncpy_s(g.sec, s.name.c_str(), 8);
            g_gpages.push_back(g);
        }
        LOG("stxt-guard sec=%s pages=%u range=0x%08x-0x%08x\n", s.name.c_str(), (hi - lo) / PAGE, lo, hi);
    }
    if (g_gpages.empty()) { LOG("stxt-guard: no stxt sections\n"); return; }
    g_guard_on = true;
    AddVectoredExceptionHandler(1, on_guard);
    for (const GuardPage& g : g_gpages) set_guard(g.page);
}
