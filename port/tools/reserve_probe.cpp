// Address-space probe for the GP4 port.
//
// Question: can a recompiled GP4 port own the guest range 0x400000-0xb52000 (GP4.exe's image:
// headers, .text, .rdata, .data, .data1, .rsrc and the two wrapper sections) at the original
// absolute addresses, before ntdll's process heap, the initial stack, the PEB/TEB or any DLL
// lands there? GP4.exe has no relocations, so its data has to live exactly there.
//
// Two candidate mechanisms are tested (see build/research/reserve_probe.md for the verdict):
//   (a) a launcher creates the port exe CREATE_SUSPENDED (port image based well away from the
//       range) and VirtualAllocEx's the exact range in the child before ResumeThread;
//   (b) the port exe itself is linked /BASE:0x400000 /FIXED with sections that reproduce GP4's
//       section map (port/tools/reserve_probe.py writes that COFF object), so the kernel maps
//       the range as part of the image before anything else exists in the process.
//
// One source, two roles, chosen by argv[1]:
//   launch <exe> [--no-reserve] [--attempts N] [--mitigation M] [--timeout MS]
//       Creates <exe> suspended, records what is already mapped (VirtualQueryEx), optionally
//       reserves+commits the guest range RW, resumes, and relays the child's report. Prints
//       one JSON object. With --attempts N it relaunches after a collision (retry policy).
//       M is a comma list of forcereloc, forcereloc_req, bottomup, bottomup_off, nodep.
//       The driver links this role as rp_starter.exe: on this machine Windows applies the
//       ElevateCreateProcess compat layer to any exe whose file name contains "launch", and
//       that layer then passes __COMPAT_LAYER (and AcLayers.dll) on to every child.
//   report
//       Run inside the child: says where its image, stacks, PEB/TEB (32 and 64-bit), heaps and
//       modules are, checks the guest range is one allocation it can use, writes and reads
//       0x400000 and 0xb51ffc, makes the original code range PAGE_NOACCESS and checks that a
//       read and an instruction fetch there fault with the expected address. Prints one JSON
//       object; exit code 0 when every check passed, 2 otherwise.
//
// Build and run: python port/tools/reserve_probe.py (MSVC x86 via gp4re.msvc.msvc_env()).
// Measurement tool only: nothing here loads or executes any part of GP4.exe.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <intrin.h>

static const DWORD GUEST_LO = 0x400000;
static const DWORD GUEST_HI = 0xb52000;          // exclusive; GP4.exe SizeOfImage = 0x752000
static const DWORD GP4_TEXT_LO = 0x401000;       // GP4 .text (code range, must fault in the port)
static const DWORD GP4_TEXT_HI = 0x5f0000;
static const DWORD GP4_STXT_LO = 0xb4b000;       // stxt774 + stxt371 (third-party wrapper, out of scope)

// ---------------------------------------------------------------------------------------------
// Tiny JSON writer (append-only, no allocation beyond one growing buffer).

struct Json {
    char* buf;
    size_t len, cap;
    bool need_comma;
};

static void jraw(Json& j, const char* s, size_t n) {
    if (j.len + n + 1 > j.cap) {
        size_t cap = j.cap ? j.cap * 2 : 65536;
        while (cap < j.len + n + 1) cap *= 2;
        j.buf = (char*)realloc(j.buf, cap);
        j.cap = cap;
    }
    memcpy(j.buf + j.len, s, n);
    j.len += n;
    j.buf[j.len] = 0;
}
static void jputs(Json& j, const char* s) { jraw(j, s, strlen(s)); }
static void jprintf(Json& j, const char* fmt, ...) {
    char tmp[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = _vsnprintf_s(tmp, sizeof tmp, _TRUNCATE, fmt, ap);
    va_end(ap);
    if (n < 0) n = (int)strlen(tmp);
    jraw(j, tmp, (size_t)n);
}
static void jstr(Json& j, const char* s) {
    jputs(j, "\"");
    for (; s && *s; ++s) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') { char e[2] = {'\\', (char)c}; jraw(j, e, 2); }
        else if (c < 0x20) jprintf(j, "\\u%04x", c);
        else jraw(j, (const char*)&c, 1);
    }
    jputs(j, "\"");
}
static void jsep(Json& j) { if (j.need_comma) jputs(j, ","); j.need_comma = true; }
static void jkey(Json& j, const char* k) { jsep(j); jstr(j, k); jputs(j, ":"); j.need_comma = false; }
static void jopen(Json& j, const char* k, char brace) {
    if (k) jkey(j, k); else jsep(j);
    char b[2] = {brace, 0};
    jputs(j, b);
    j.need_comma = false;
}
static void jclose(Json& j, char brace) { char b[2] = {brace, 0}; jputs(j, b); j.need_comma = true; }
static void jhex(Json& j, const char* k, unsigned long long v) { jkey(j, k); jprintf(j, "\"0x%llx\"", v); j.need_comma = true; }
static void jint(Json& j, const char* k, long long v) { jkey(j, k); jprintf(j, "%lld", v); j.need_comma = true; }
static void jbool(Json& j, const char* k, bool v) { jkey(j, k); jputs(j, v ? "true" : "false"); j.need_comma = true; }
static void jkstr(Json& j, const char* k, const char* v) { jkey(j, k); jstr(j, v); j.need_comma = true; }

static void wide_to_utf8(const wchar_t* w, char* out, int cap) {
    if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, out, cap, NULL, NULL)) out[0] = 0;
}

// ---------------------------------------------------------------------------------------------
// ntdll entry points (resolved at run time; no ntdll.lib needed).

typedef LONG(NTAPI* NtQIP)(HANDLE, ULONG, PVOID, ULONG, PULONG);
typedef LONG(NTAPI* NtQIT)(HANDLE, ULONG, PVOID, ULONG, PULONG);
typedef LONG(NTAPI* NtWow64QIP64)(HANDLE, ULONG, PVOID, ULONG, PULONG);
typedef LONG(NTAPI* RtlGetVer)(OSVERSIONINFOW*);

struct PBI64 {                     // PROCESS_BASIC_INFORMATION as the 64-bit side sees it
    LONG ExitStatus; ULONG pad0;
    unsigned long long PebBaseAddress, AffinityMask;
    LONG BasePriority; ULONG pad1;
    unsigned long long UniqueProcessId, InheritedFromUniqueProcessId;
};
struct TBI32 {                     // THREAD_BASIC_INFORMATION (32-bit layout)
    LONG ExitStatus; DWORD TebBaseAddress; DWORD Pid, Tid; DWORD Affinity; LONG Priority, BasePriority;
};

static FARPROC ntdll(const char* name) { return GetProcAddress(GetModuleHandleA("ntdll.dll"), name); }

// The shim engine: which compat layers this process runs with (__COMPAT_LAYER is how the engine
// passes its layers on to child processes) and whether the shim DLLs are loaded. Recorded by both
// roles so a row can show which runs were shimmed; the shim DLLs load after resume, high up.
static void json_compat(Json& j) {
    char v[512];
    DWORD n = GetEnvironmentVariableA("__COMPAT_LAYER", v, sizeof v);
    wchar_t w[MAX_PATH] = {};
    GetModuleFileNameW(NULL, w, MAX_PATH);
    const wchar_t* b = wcsrchr(w, L'\\');
    char exe[160];
    wide_to_utf8(b ? b + 1 : w, exe, sizeof exe);
    jopen(j, "compat", '{');
    jkstr(j, "exe_name", exe);
    if (n && n < sizeof v) jkstr(j, "compat_layer", v);
    else { jkey(j, "compat_layer"); jputs(j, "null"); j.need_comma = true; }
    jbool(j, "apphelp", GetModuleHandleA("apphelp.dll") != NULL);
    jbool(j, "aclayers", GetModuleHandleA("AcLayers.dll") != NULL);
    jclose(j, '}');
}

// ---------------------------------------------------------------------------------------------
// Address-space map: VirtualQueryEx regions grouped by AllocationBase.

struct Alloc {
    DWORD base, end;        // [base, end) spanned by regions of this allocation (incl. reserved tails)
    DWORD type;             // MEM_IMAGE / MEM_MAPPED / MEM_PRIVATE
    DWORD alloc_protect;
    DWORD committed;        // bytes in MEM_COMMIT regions
    char file[160];         // mapped file name for images / mapped views
    char label[48];         // filled by the caller (peb32, stack32, heap, guest, ...)
};

static int walk_allocs(HANDLE h, Alloc* out, int max) {
    int n = 0;
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    unsigned long long a = 0x10000, top = 0xFFFF0000ull;
    while (a < top) {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQueryEx(h, (LPCVOID)(ULONG_PTR)a, &mbi, sizeof mbi)) break;
        unsigned long long rb = (ULONG_PTR)mbi.BaseAddress, re = rb + mbi.RegionSize;
        if (re <= a) break;
        if (mbi.State != MEM_FREE) {
            DWORD ab = (DWORD)(ULONG_PTR)mbi.AllocationBase;
            if (n > 0 && out[n - 1].base == ab) {
                out[n - 1].end = (DWORD)re;
            } else if (n < max) {
                Alloc& x = out[n++];
                memset(&x, 0, sizeof x);
                x.base = ab; x.end = (DWORD)re; x.type = mbi.Type; x.alloc_protect = mbi.AllocationProtect;
                if (mbi.Type == MEM_IMAGE || mbi.Type == MEM_MAPPED) {
                    wchar_t w[MAX_PATH];
                    if (K32GetMappedFileNameW(h, (LPVOID)(ULONG_PTR)ab, w, MAX_PATH)) {
                        const wchar_t* b = wcsrchr(w, L'\\');
                        wide_to_utf8(b ? b + 1 : w, x.file, sizeof x.file);
                    }
                }
            }
            if (mbi.State == MEM_COMMIT && n > 0) out[n - 1].committed += (DWORD)mbi.RegionSize;
        }
        a = re;
    }
    return n;
}

static Alloc* find_alloc(Alloc* m, int n, unsigned long long addr) {
    for (int i = 0; i < n; ++i)
        if (addr >= m[i].base && addr < m[i].end) return &m[i];
    return NULL;
}
static void add_label(Alloc* m, int n, unsigned long long addr, const char* label) {
    if (!addr || addr >= 0x100000000ull) return;
    Alloc* a = find_alloc(m, n, addr);
    if (!a) return;
    if (a->label[0]) {
        if (strstr(a->label, label)) return;
        strncat_s(a->label, sizeof a->label, "+", _TRUNCATE);
    }
    strncat_s(a->label, sizeof a->label, label, _TRUNCATE);
}

// Label the blocks the PEBs point at (process parameters, API set map, shared read-only memory,
// code page tables, activation contexts) so a collision report says what was in the way.
// Offsets are the Windows 10/11 PEB layouts (32-bit and 64-bit).
static void label_peb_fields(HANDLE h, DWORD peb32, unsigned long long peb64, Alloc* m, int n) {
    static const struct { DWORD off32, off64; const char* name; } F[] = {
        {0x10, 0x20, "params"}, {0x38, 0x68, "apiset"}, {0x4C, 0x88, "ro_shared"},
        {0x58, 0xA0, "ansi_cp"}, {0x1F8, 0x2F8, "actctx"}, {0x200, 0x308, "sys_actctx"},
    };
    char lab[32];
    SIZE_T got = 0;
    for (int i = 0; i < (int)(sizeof F / sizeof F[0]); ++i) {
        DWORD v32 = 0;
        unsigned long long v64 = 0;
        if (peb32 && ReadProcessMemory(h, (LPCVOID)(ULONG_PTR)(peb32 + F[i].off32), &v32, 4, &got) && v32) {
            _snprintf_s(lab, sizeof lab, _TRUNCATE, "%s32", F[i].name);
            add_label(m, n, v32, lab);
        }
        if (peb64 && peb64 < 0xFFFFFFFFull &&
            ReadProcessMemory(h, (LPCVOID)(ULONG_PTR)(peb64 + F[i].off64), &v64, 8, &got) && v64) {
            _snprintf_s(lab, sizeof lab, _TRUNCATE, "%s64", F[i].name);
            add_label(m, n, v64, lab);
        }
    }
}

static const char* type_name(DWORD t) {
    return t == MEM_IMAGE ? "image" : t == MEM_MAPPED ? "mapped" : t == MEM_PRIVATE ? "private" : "?";
}

static void json_allocs(Json& j, const char* key, Alloc* m, int n) {
    jopen(j, key, '[');
    for (int i = 0; i < n; ++i) {
        jopen(j, NULL, '{');
        jhex(j, "base", m[i].base);
        jhex(j, "end", m[i].end);
        jkstr(j, "type", type_name(m[i].type));
        jhex(j, "committed", m[i].committed);
        jhex(j, "alloc_protect", m[i].alloc_protect);
        if (m[i].file[0]) jkstr(j, "file", m[i].file);
        if (m[i].label[0]) jkstr(j, "label", m[i].label);
        jclose(j, '}');
    }
    jclose(j, ']');
}

static void json_guest_overlaps(Json& j, const char* key, Alloc* m, int n) {
    jopen(j, key, '[');
    for (int i = 0; i < n; ++i) {
        if (m[i].end <= GUEST_LO || m[i].base >= GUEST_HI) continue;
        jopen(j, NULL, '{');
        jhex(j, "base", m[i].base);
        jhex(j, "end", m[i].end);
        jkstr(j, "type", type_name(m[i].type));
        if (m[i].file[0]) jkstr(j, "file", m[i].file);
        if (m[i].label[0]) jkstr(j, "label", m[i].label);
        jclose(j, '}');
    }
    jclose(j, ']');
}

static void json_os(Json& j) {
    jopen(j, "os", '{');
    OSVERSIONINFOW v = {sizeof v};
    RtlGetVer rgv = (RtlGetVer)ntdll("RtlGetVersion");
    if (rgv && rgv(&v) == 0) {
        jint(j, "major", v.dwMajorVersion);
        jint(j, "minor", v.dwMinorVersion);
        jint(j, "build", v.dwBuildNumber);
    }
    DWORD ubr = 0, cb = sizeof ubr;
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", L"UBR",
                     RRF_RT_REG_DWORD, NULL, &ubr, &cb) == ERROR_SUCCESS)
        jint(j, "ubr", ubr);
    wchar_t dv[64]; DWORD dcb = sizeof dv;
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", L"DisplayVersion",
                     RRF_RT_REG_SZ, NULL, dv, &dcb) == ERROR_SUCCESS) {
        char s[64]; wide_to_utf8(dv, s, sizeof s); jkstr(j, "display_version", s);
    }
    USHORT pm = 0, nm = 0;
    typedef BOOL(WINAPI * IsWow2)(HANDLE, USHORT*, USHORT*);
    IsWow2 iw2 = (IsWow2)GetProcAddress(GetModuleHandleA("kernel32.dll"), "IsWow64Process2");
    if (iw2 && iw2(GetCurrentProcess(), &pm, &nm)) {
        jhex(j, "process_machine", pm);   // 0x14c when running under WoW64
        jhex(j, "native_machine", nm);    // 0x8664 on x64, 0xaa64 on ARM64
    }
    jclose(j, '}');
}

// ---------------------------------------------------------------------------------------------
// report: run inside the child (option a) or as the image-spanning exe (option b).

static DWORD own_size_of_image(HMODULE m) {
    IMAGE_DOS_HEADER* d = (IMAGE_DOS_HEADER*)m;
    IMAGE_NT_HEADERS32* nt = (IMAGE_NT_HEADERS32*)((char*)m + d->e_lfanew);
    return nt->OptionalHeader.SizeOfImage;
}

// Fault probes. Kept out of functions with C++ objects so __try is legal.
struct FaultResult { bool faulted; DWORD code, kind, addr, eip; };

static int fault_filter(EXCEPTION_POINTERS* ep, FaultResult* r) {
    r->faulted = true;
    r->code = ep->ExceptionRecord->ExceptionCode;
    r->eip = (DWORD)(ULONG_PTR)ep->ExceptionRecord->ExceptionAddress;
    if (r->code == EXCEPTION_ACCESS_VIOLATION && ep->ExceptionRecord->NumberParameters >= 2) {
        r->kind = (DWORD)ep->ExceptionRecord->ExceptionInformation[0];   // 0 read, 1 write, 8 execute
        r->addr = (DWORD)ep->ExceptionRecord->ExceptionInformation[1];
    }
    return EXCEPTION_EXECUTE_HANDLER;
}
static FaultResult probe_read(DWORD addr) {
    FaultResult r = {};
    __try { volatile DWORD v = *(volatile DWORD*)(ULONG_PTR)addr; (void)v; }
    __except (fault_filter(GetExceptionInformation(), &r)) {}
    return r;
}
static FaultResult probe_exec(DWORD addr) {
    FaultResult r = {};
    typedef void (*Fn)();
    __try { ((Fn)(ULONG_PTR)addr)(); }
    __except (fault_filter(GetExceptionInformation(), &r)) {}
    return r;
}
static FaultResult probe_write(DWORD addr, DWORD value, DWORD* readback) {
    FaultResult r = {};
    __try { *(volatile DWORD*)(ULONG_PTR)addr = value; *readback = *(volatile DWORD*)(ULONG_PTR)addr; }
    __except (fault_filter(GetExceptionInformation(), &r)) {}
    return r;
}

static void json_fault(Json& j, const char* key, const FaultResult& r) {
    jopen(j, key, '{');
    jbool(j, "faulted", r.faulted);
    if (r.faulted) { jhex(j, "code", r.code); jint(j, "kind", r.kind); jhex(j, "addr", r.addr); jhex(j, "eip", r.eip); }
    jclose(j, '}');
}

// Write/read one dword in the guest range; for image pages (option b) the page may be read-only or
// no-access, so lift it to RW for the test and put the protection back afterwards.
static bool rw_check(Json& j, const char* key, DWORD addr, bool restore_value) {
    MEMORY_BASIC_INFORMATION mbi = {};
    VirtualQuery((LPCVOID)(ULONG_PTR)addr, &mbi, sizeof mbi);
    DWORD old = 0;
    bool lifted = false;
    if (mbi.State == MEM_COMMIT && mbi.Protect != PAGE_READWRITE && mbi.Protect != PAGE_WRITECOPY &&
        mbi.Protect != PAGE_EXECUTE_READWRITE && mbi.Protect != PAGE_EXECUTE_WRITECOPY)
        lifted = VirtualProtect((LPVOID)(ULONG_PTR)(addr & ~0xfffu), 0x1000, PAGE_READWRITE, &old) != 0;
    // Read the old value first (faults if the page is still not accessible).
    DWORD saved = 0, rb = 0;
    FaultResult rr = probe_read(addr);
    if (!rr.faulted) saved = *(volatile DWORD*)(ULONG_PTR)addr;
    const DWORD pattern = 0xC0DE0000u ^ addr;
    FaultResult rw = probe_write(addr, pattern, &rb);
    bool ok = !rr.faulted && !rw.faulted && rb == pattern;
    if (restore_value && !rw.faulted) *(volatile DWORD*)(ULONG_PTR)addr = saved;
    DWORD dummy = 0;
    if (lifted) VirtualProtect((LPVOID)(ULONG_PTR)(addr & ~0xfffu), 0x1000, old, &dummy);
    jopen(j, key, '{');
    jhex(j, "addr", addr);
    jhex(j, "protect_before", mbi.Protect);
    jbool(j, "lifted_to_rw", lifted);
    jbool(j, "ok", ok);
    if (rr.faulted) json_fault(j, "read_fault", rr);
    if (rw.faulted) json_fault(j, "write_fault", rw);
    jclose(j, '}');
    return ok;
}

static int cmd_report() {
    Json j = {};
    bool all_ok = true;
    jopen(j, NULL, '{');
    jkstr(j, "role", "report");

    HMODULE self = GetModuleHandleW(NULL);
    DWORD img_base = (DWORD)(ULONG_PTR)self, img_size = own_size_of_image(self);
    IMAGE_NT_HEADERS32* nt = (IMAGE_NT_HEADERS32*)((char*)self + ((IMAGE_DOS_HEADER*)self)->e_lfanew);
    bool image_layout = img_base == GUEST_LO;   // option (b): this exe IS the guest range
    jkstr(j, "layout", image_layout ? "image" : "reserved");
    json_compat(j);
    jopen(j, "image", '{');
    jhex(j, "base", img_base);
    jhex(j, "size", img_size);
    jhex(j, "preferred_base", nt->OptionalHeader.ImageBase);
    jbool(j, "relocated", img_base != nt->OptionalHeader.ImageBase);
    jbool(j, "large_address_aware", (nt->FileHeader.Characteristics & IMAGE_FILE_LARGE_ADDRESS_AWARE) != 0);
    jbool(j, "relocs_stripped", (nt->FileHeader.Characteristics & IMAGE_FILE_RELOCS_STRIPPED) != 0);
    jhex(j, "dll_characteristics", nt->OptionalHeader.DllCharacteristics);
    jopen(j, "sections", '[');
    IMAGE_SECTION_HEADER* sh = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        char name[9] = {};
        memcpy(name, sh[i].Name, 8);
        jopen(j, NULL, '{');
        jkstr(j, "name", name);
        jhex(j, "va", img_base + sh[i].VirtualAddress);
        jhex(j, "vsize", sh[i].Misc.VirtualSize);
        jhex(j, "raw", sh[i].SizeOfRawData);
        jhex(j, "flags", sh[i].Characteristics);
        jclose(j, '}');
    }
    jclose(j, ']');
    jclose(j, '}');

    SYSTEM_INFO si;
    GetSystemInfo(&si);
    jhex(j, "max_app_address", (ULONG_PTR)si.lpMaximumApplicationAddress);

    // 32-bit thread/process blocks via fs:.
    DWORD teb32 = (DWORD)__readfsdword(0x18);
    DWORD peb32 = (DWORD)__readfsdword(0x30);
    DWORD stack_base = (DWORD)__readfsdword(0x04), stack_limit = (DWORD)__readfsdword(0x08);
    DWORD stack_dealloc = *(DWORD*)(ULONG_PTR)(teb32 + 0xE0C);
    jopen(j, "where", '{');
    jhex(j, "teb32", teb32);
    jhex(j, "peb32", peb32);
    jhex(j, "stack32_base", stack_base);
    jhex(j, "stack32_limit", stack_limit);
    jhex(j, "stack32_alloc", stack_dealloc);
    // Under WoW64 the 64-bit TEB sits 0x2000 below the 32-bit one; check its Self field first.
    unsigned long long teb64 = 0, peb64 = 0, s64_base = 0, s64_limit = 0, s64_alloc = 0;
    BOOL wow = FALSE;
    IsWow64Process(GetCurrentProcess(), &wow);
    if (wow) {
        DWORD cand = teb32 - 0x2000;
        MEMORY_BASIC_INFORMATION mbi;
        if (VirtualQuery((LPCVOID)(ULONG_PTR)cand, &mbi, sizeof mbi) && mbi.State == MEM_COMMIT &&
            *(unsigned long long*)(ULONG_PTR)(cand + 0x30) == cand) {
            teb64 = cand;
            peb64 = *(unsigned long long*)(ULONG_PTR)(cand + 0x60);
            s64_base = *(unsigned long long*)(ULONG_PTR)(cand + 0x08);
            s64_limit = *(unsigned long long*)(ULONG_PTR)(cand + 0x10);
            s64_alloc = *(unsigned long long*)(ULONG_PTR)(cand + 0x1478);
        }
    }
    jbool(j, "wow64", wow != FALSE);
    if (teb64) {
        jhex(j, "teb64", teb64);
        jhex(j, "peb64", peb64);
        jhex(j, "stack64_base", s64_base);
        jhex(j, "stack64_limit", s64_limit);
        jhex(j, "stack64_alloc", s64_alloc);
    }
    HANDLE ph = GetProcessHeap();
    jhex(j, "process_heap", (ULONG_PTR)ph);
    HANDLE heaps[64];
    DWORD nh = GetProcessHeaps(64, heaps);
    jopen(j, "heaps", '[');
    for (DWORD i = 0; i < nh && i < 64; ++i) { jsep(j); jprintf(j, "\"0x%x\"", (DWORD)(ULONG_PTR)heaps[i]); }
    jclose(j, ']');
    jclose(j, '}');

    // Modules (32-bit; the 64-bit ntdll/wow64 DLLs live above 4 GB and are not visible here).
    HMODULE mods[256];
    DWORD need = 0;
    K32EnumProcessModules(GetCurrentProcess(), mods, sizeof mods, &need);
    int nm = (int)(need / sizeof(HMODULE));
    if (nm > 256) nm = 256;
    jopen(j, "modules", '[');
    for (int i = 0; i < nm; ++i) {
        MODULEINFO mi = {};
        K32GetModuleInformation(GetCurrentProcess(), mods[i], &mi, sizeof mi);
        wchar_t w[MAX_PATH] = {};
        GetModuleFileNameW(mods[i], w, MAX_PATH);
        const wchar_t* b = wcsrchr(w, L'\\');
        char name[160];
        wide_to_utf8(b ? b + 1 : w, name, sizeof name);
        jopen(j, NULL, '{');
        jkstr(j, "name", name);
        jhex(j, "base", (ULONG_PTR)mi.lpBaseOfDll);
        jhex(j, "size", mi.SizeOfImage);
        jclose(j, '}');
    }
    jclose(j, ']');

    // Process mitigation policy as applied to this process.
    PROCESS_MITIGATION_ASLR_POLICY aslr = {};
    if (GetProcessMitigationPolicy(GetCurrentProcess(), ProcessASLRPolicy, &aslr, sizeof aslr)) {
        jopen(j, "aslr_policy", '{');
        jbool(j, "bottom_up", aslr.EnableBottomUpRandomization != 0);
        jbool(j, "force_relocate", aslr.EnableForceRelocateImages != 0);
        jbool(j, "high_entropy", aslr.EnableHighEntropy != 0);
        jbool(j, "disallow_stripped", aslr.DisallowStrippedImages != 0);
        jclose(j, '}');
    }
    DWORD dep_flags = 0; BOOL dep_perm = FALSE;
    if (GetProcessDEPPolicy(GetCurrentProcess(), &dep_flags, &dep_perm)) { jhex(j, "dep_flags", dep_flags); jbool(j, "dep_permanent", dep_perm != FALSE); }

    // The guest range: one allocation covering exactly [GUEST_LO, GUEST_HI)?
    jopen(j, "guest", '{');
    jopen(j, "regions", '[');
    DWORD a = GUEST_LO, alloc0 = 0;
    bool one_alloc = true, all_commit = true;
    while (a < GUEST_HI) {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery((LPCVOID)(ULONG_PTR)a, &mbi, sizeof mbi)) { one_alloc = false; break; }
        DWORD rb = (DWORD)(ULONG_PTR)mbi.BaseAddress, re = rb + (DWORD)mbi.RegionSize;
        if (a == GUEST_LO) alloc0 = (DWORD)(ULONG_PTR)mbi.AllocationBase;
        if ((DWORD)(ULONG_PTR)mbi.AllocationBase != alloc0 || mbi.State == MEM_FREE) one_alloc = false;
        if (mbi.State != MEM_COMMIT) all_commit = false;
        jopen(j, NULL, '{');
        jhex(j, "base", rb);
        jhex(j, "size", mbi.RegionSize);
        jhex(j, "alloc", (ULONG_PTR)mbi.AllocationBase);
        jhex(j, "state", mbi.State);
        jhex(j, "protect", mbi.Protect);
        jkstr(j, "type", type_name(mbi.Type));
        jclose(j, '}');
        a = re;
    }
    jclose(j, ']');
    bool owned = one_alloc && all_commit && alloc0 == GUEST_LO;
    jbool(j, "owned", owned);
    all_ok &= owned;

    // Writes at both ends of the range. In the image layout 0x400000 is our own PE header page,
    // which the loader and SEH validation still read, so the value is restored afterwards.
    if (owned) {
        all_ok &= rw_check(j, "rw_lo", GUEST_LO, true);
        all_ok &= rw_check(j, "rw_hi", GUEST_HI - 4, false);
        all_ok &= rw_check(j, "rw_data_lo", 0x601000, false);
        all_ok &= rw_check(j, "rw_data_hi", 0xb48ffc, false);
        // The port keeps GP4's code range (and the wrapper sections) PAGE_NOACCESS so that any
        // fetch of an original code address faults with that address.
        DWORD old = 0;
        bool p1 = VirtualProtect((LPVOID)(ULONG_PTR)GP4_TEXT_LO, GP4_TEXT_HI - GP4_TEXT_LO, PAGE_NOACCESS, &old) != 0;
        bool p2 = VirtualProtect((LPVOID)(ULONG_PTR)GP4_STXT_LO, GUEST_HI - GP4_STXT_LO, PAGE_NOACCESS, &old) != 0;
        jbool(j, "code_range_noaccess", p1 && p2);
        FaultResult fr = probe_read(GP4_TEXT_LO + 0x10);
        FaultResult fx = probe_exec(0x40f943);              // Sim_Tick's original address
        FaultResult fs = probe_exec(GP4_STXT_LO);
        json_fault(j, "read_code_range", fr);
        json_fault(j, "exec_code_range", fx);
        json_fault(j, "exec_stxt_range", fs);
        bool faults_ok = fr.faulted && fr.code == EXCEPTION_ACCESS_VIOLATION && fr.addr == GP4_TEXT_LO + 0x10 &&
                         fx.faulted && fx.code == EXCEPTION_ACCESS_VIOLATION && fx.eip == 0x40f943 &&
                         fs.faulted && fs.eip == GP4_STXT_LO;
        jbool(j, "faults_ok", faults_ok);
        all_ok &= p1 && p2 && faults_ok;
    }
    jclose(j, '}');

    // Whole address-space map below 4 GB, labelled.
    static Alloc map[1024];
    int n = walk_allocs(GetCurrentProcess(), map, 1024);
    add_label(map, n, img_base, "exe");
    add_label(map, n, teb32, "teb32");
    add_label(map, n, peb32, "peb32");
    add_label(map, n, stack_limit, "stack32");
    add_label(map, n, teb64, "teb64");
    add_label(map, n, peb64, "peb64");
    add_label(map, n, s64_limit, "stack64");
    for (DWORD i = 0; i < nh && i < 64; ++i) add_label(map, n, (ULONG_PTR)heaps[i], heaps[i] == ph ? "process_heap" : "heap");
    add_label(map, n, 0x7ffe0000, "shared_user_data");
    label_peb_fields(GetCurrentProcess(), peb32, peb64, map, n);
    if (!image_layout) add_label(map, n, GUEST_LO, "guest");
    json_allocs(j, "allocs", map, n);
    json_os(j);
    jbool(j, "all_ok", all_ok);
    jclose(j, '}');
    fwrite(j.buf, 1, j.len, stdout);
    fputs("\n", stdout);
    fflush(stdout);
    return all_ok ? 0 : 2;
}

// ---------------------------------------------------------------------------------------------
// launch: option (a) launcher, and the generic runner used for option (b).

struct Reader { HANDLE pipe; Json out; };
static DWORD WINAPI reader_thread(LPVOID p) {
    Reader* r = (Reader*)p;
    char buf[4096];
    DWORD got;
    while (ReadFile(r->pipe, buf, sizeof buf, &got, NULL) && got) jraw(r->out, buf, got);
    return 0;
}

static double ms_since(LARGE_INTEGER t0) {
    LARGE_INTEGER t1, f;
    QueryPerformanceCounter(&t1);
    QueryPerformanceFrequency(&f);
    return (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)f.QuadPart;
}

static int cmd_launch(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "usage: launch <exe> [--no-reserve] [--attempts N] [--mitigation M] [--timeout MS]\n"); return 1; }
    const char* child = argv[2];
    bool reserve = true;
    int attempts = 1;
    DWORD timeout = 30000;
    const char* mitig_name = "none";
    DWORD64 mitig = 0;
    bool pass_mitig = false, dep = true;
    for (int i = 3; i < argc; ++i) {
        if (!strcmp(argv[i], "--no-reserve")) reserve = false;
        else if (!strcmp(argv[i], "--attempts") && i + 1 < argc) attempts = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--timeout") && i + 1 < argc) timeout = (DWORD)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--mitigation") && i + 1 < argc) {
            mitig_name = argv[++i];
            // Per-process creation policies, comma-separated. The ALWAYS_ON ones model a machine
            // where Exploit Protection forces ASLR on every image; bottomup_off is what a launcher
            // can ask for on its own child.
            char names[256];
            strncpy_s(names, sizeof names, mitig_name, _TRUNCATE);
            char* ctx = NULL;
            for (char* t = strtok_s(names, ",", &ctx); t; t = strtok_s(NULL, ",", &ctx)) {
                if (!strcmp(t, "forcereloc")) mitig |= PROCESS_CREATION_MITIGATION_POLICY_FORCE_RELOCATE_IMAGES_ALWAYS_ON;
                else if (!strcmp(t, "forcereloc_req")) mitig |= PROCESS_CREATION_MITIGATION_POLICY_FORCE_RELOCATE_IMAGES_ALWAYS_ON_REQ_RELOCS;
                else if (!strcmp(t, "bottomup")) mitig |= PROCESS_CREATION_MITIGATION_POLICY_BOTTOM_UP_ASLR_ALWAYS_ON;
                else if (!strcmp(t, "bottomup_off")) mitig |= PROCESS_CREATION_MITIGATION_POLICY_BOTTOM_UP_ASLR_ALWAYS_OFF;
                else if (!strcmp(t, "nodep")) dep = false;     // measures the DEP-off fault kind
                else { fprintf(stderr, "unknown mitigation %s\n", t); return 1; }
            }
            pass_mitig = true;
        }
    }
    // The policy mask also carries the DEP bits; without DEP_ENABLE a 32-bit child runs with DEP
    // off, unlike a normal launch of an /NXCOMPAT exe. Keep DEP as the machine default has it,
    // unless "nodep" asks for the mask without it (the attribute is still passed then).
    if (pass_mitig && dep) mitig |= PROCESS_CREATION_MITIGATION_POLICY_DEP_ENABLE;

    NtQIP nt_qip = (NtQIP)ntdll("NtQueryInformationProcess");
    NtQIT nt_qit = (NtQIT)ntdll("NtQueryInformationThread");
    NtWow64QIP64 nt_qip64 = (NtWow64QIP64)ntdll("NtWow64QueryInformationProcess64");

    Json j = {};
    jopen(j, NULL, '{');
    jkstr(j, "role", "launch");
    jkstr(j, "child", child);
    jbool(j, "reserve", reserve);
    jkstr(j, "mitigation", mitig_name);
    if (pass_mitig) jhex(j, "mitigation_mask", mitig);
    json_compat(j);                    // the launcher's own shim state (its children inherit it)
    jopen(j, "attempts", '[');
    bool success = false;
    static Alloc map[1024];

    for (int at = 0; at < attempts && !success; ++at) {
        jopen(j, NULL, '{');
        LARGE_INTEGER t0;
        QueryPerformanceCounter(&t0);

        SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
        HANDLE rd = NULL, wr = NULL;
        CreatePipe(&rd, &wr, &sa, 1 << 20);
        SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);

        STARTUPINFOEXA si = {};
        si.StartupInfo.cb = sizeof si;
        si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        si.StartupInfo.hStdOutput = wr;
        si.StartupInfo.hStdError = wr;
        si.StartupInfo.hStdInput = NULL;
        DWORD flags = CREATE_SUSPENDED | CREATE_NO_WINDOW;
        SIZE_T asz = 0;
        if (pass_mitig) {
            InitializeProcThreadAttributeList(NULL, 1, 0, &asz);
            si.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST)malloc(asz);
            InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &asz);
            UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_MITIGATION_POLICY, &mitig, sizeof mitig, NULL, NULL);
            si.StartupInfo.cb = sizeof(STARTUPINFOEXA);
            flags |= EXTENDED_STARTUPINFO_PRESENT;
        }
        char cmdline[1024];
        _snprintf_s(cmdline, sizeof cmdline, _TRUNCATE, "\"%s\" report", child);
        PROCESS_INFORMATION pi = {};
        BOOL created = CreateProcessA(child, cmdline, NULL, NULL, TRUE, flags, NULL, NULL, &si.StartupInfo, &pi);
        DWORD cerr = created ? 0 : GetLastError();
        CloseHandle(wr);
        if (si.lpAttributeList) { DeleteProcThreadAttributeList(si.lpAttributeList); free(si.lpAttributeList); }
        jbool(j, "created", created != FALSE);
        if (!created) {
            jint(j, "create_error", cerr);
            CloseHandle(rd);
            jclose(j, '}');
            continue;
        }

        // What is mapped before the child's first instruction (and before ntdll's loader init)?
        jopen(j, "pre_resume", '{');
        ULONG_PTR peb32 = 0;
        if (nt_qip) nt_qip(pi.hProcess, 26 /* ProcessWow64Information */, &peb32, sizeof peb32, NULL);
        PBI64 pbi64 = {};
        if (nt_qip64) nt_qip64(pi.hProcess, 0 /* ProcessBasicInformation */, &pbi64, sizeof pbi64, NULL);
        TBI32 tbi = {};
        if (nt_qit) nt_qit(pi.hThread, 0 /* ThreadBasicInformation */, &tbi, sizeof tbi, NULL);
        // Classify the reported TEB: a 32-bit TEB has Self at +0x18, a 64-bit one at +0x30.
        DWORD teb32 = 0;
        unsigned long long teb64 = 0;
        DWORD self32 = 0;
        unsigned long long self64 = 0;
        SIZE_T rdn = 0;
        if (tbi.TebBaseAddress) {
            ReadProcessMemory(pi.hProcess, (LPCVOID)(ULONG_PTR)(tbi.TebBaseAddress + 0x18), &self32, 4, &rdn);
            ReadProcessMemory(pi.hProcess, (LPCVOID)(ULONG_PTR)(tbi.TebBaseAddress + 0x30), &self64, 8, &rdn);
            if (self32 == tbi.TebBaseAddress) teb32 = tbi.TebBaseAddress;
            else if (self64 == tbi.TebBaseAddress) teb64 = tbi.TebBaseAddress;
        }
        if (teb32 && !teb64) {
            ReadProcessMemory(pi.hProcess, (LPCVOID)(ULONG_PTR)(teb32 - 0x2000 + 0x30), &self64, 8, &rdn);
            if (self64 == teb32 - 0x2000) teb64 = teb32 - 0x2000;
        }
        if (teb64 && !teb32) {
            ReadProcessMemory(pi.hProcess, (LPCVOID)(ULONG_PTR)(teb64 + 0x2000 + 0x18), &self32, 4, &rdn);
            if (self32 == teb64 + 0x2000) teb32 = (DWORD)teb64 + 0x2000;
        }
        DWORD s32[2] = {};          // StackBase, StackLimit of the 32-bit stack (0 if not set up yet)
        unsigned long long s64[2] = {};
        if (teb32) ReadProcessMemory(pi.hProcess, (LPCVOID)(ULONG_PTR)(teb32 + 4), s32, 8, &rdn);
        if (teb64) ReadProcessMemory(pi.hProcess, (LPCVOID)(ULONG_PTR)(teb64 + 8), s64, 16, &rdn);
        CONTEXT ctx = {};
        ctx.ContextFlags = CONTEXT_FULL;
        BOOL have_ctx = GetThreadContext(pi.hThread, &ctx);
        jhex(j, "peb32", peb32);
        jhex(j, "peb64", pbi64.PebBaseAddress);
        jhex(j, "teb32", teb32);
        jhex(j, "teb64", teb64);
        jhex(j, "stack32_base", s32[0]);
        jhex(j, "stack32_limit", s32[1]);
        jhex(j, "stack64_base", s64[0]);
        jhex(j, "stack64_limit", s64[1]);
        if (have_ctx) { jhex(j, "eip", ctx.Eip); jhex(j, "esp", ctx.Esp); jhex(j, "eax", ctx.Eax); }
        int n = walk_allocs(pi.hProcess, map, 1024);
        add_label(map, n, peb32, "peb32");
        add_label(map, n, pbi64.PebBaseAddress, "peb64");
        add_label(map, n, teb32, "teb32");
        add_label(map, n, teb64, "teb64");
        add_label(map, n, s32[1] ? s32[1] : 0, "stack32");
        add_label(map, n, s64[1] ? s64[1] : 0, "stack64");
        if (have_ctx) add_label(map, n, ctx.Esp, "esp");
        add_label(map, n, 0x7ffe0000, "shared_user_data");
        label_peb_fields(pi.hProcess, (DWORD)peb32, pbi64.PebBaseAddress, map, n);
        for (int i = 0; i < n; ++i)
            if (map[i].type == MEM_IMAGE && !map[i].label[0]) add_label(map, n, map[i].base, "image");
        json_allocs(j, "allocs", map, n);
        json_guest_overlaps(j, "guest_overlaps", map, n);
        jclose(j, '}');

        bool reserved_ok = true;
        if (reserve) {
            LPVOID p = VirtualAllocEx(pi.hProcess, (LPVOID)(ULONG_PTR)GUEST_LO, GUEST_HI - GUEST_LO,
                                      MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
            DWORD aerr = p ? 0 : GetLastError();
            reserved_ok = p == (LPVOID)(ULONG_PTR)GUEST_LO;
            jopen(j, "reserve_result", '{');
            jbool(j, "ok", reserved_ok);
            jhex(j, "returned", (ULONG_PTR)p);
            jint(j, "error", aerr);
            jclose(j, '}');
        }
        jint(j, "suspended_ms", (long long)ms_since(t0));

        if (!reserved_ok) {
            // Collision: the guest range is not free in this child. Kill it; retry if allowed.
            TerminateProcess(pi.hProcess, 0xDEAD);
            WaitForSingleObject(pi.hProcess, 5000);
            jkstr(j, "outcome", "collision");
        } else {
            Reader r = {rd, {}};
            HANDLE th = CreateThread(NULL, 0, reader_thread, &r, 0, NULL);
            ResumeThread(pi.hThread);
            DWORD w = WaitForSingleObject(pi.hProcess, timeout);
            if (w != WAIT_OBJECT_0) { TerminateProcess(pi.hProcess, 0xDEAD); WaitForSingleObject(pi.hProcess, 5000); }
            WaitForSingleObject(th, 5000);
            CloseHandle(th);
            DWORD code = 0;
            GetExitCodeProcess(pi.hProcess, &code);
            jbool(j, "timed_out", w != WAIT_OBJECT_0);
            jhex(j, "exit_code", code);
            jint(j, "total_ms", (long long)ms_since(t0));
            jkey(j, "child_stdout");
            jstr(j, r.out.buf ? r.out.buf : "");
            j.need_comma = true;
            free(r.out.buf);
            success = w == WAIT_OBJECT_0 && code == 0;
            jkstr(j, "outcome", success ? "ok" : (w != WAIT_OBJECT_0 ? "timeout" : "child_failed"));
        }
        CloseHandle(rd);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        jclose(j, '}');
    }
    jclose(j, ']');
    jbool(j, "success", success);
    json_os(j);
    jclose(j, '}');
    fwrite(j.buf, 1, j.len, stdout);
    fputs("\n", stdout);
    return success ? 0 : 3;
}

int main(int argc, char** argv) {
    if (argc >= 2 && !strcmp(argv[1], "report")) return cmd_report();
    if (argc >= 2 && !strcmp(argv[1], "launch")) return cmd_launch(argc, argv);
    fprintf(stderr, "usage: reserve_probe report | launch <exe> [options]\n");
    return 1;
}
