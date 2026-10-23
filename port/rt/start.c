/* port/rt/start.c - the port's process entry (docs/LIFT_DESIGN.md section 13, "Address space";
 * build/research/reserve_probe.md, option (b)).
 *
 * gp4port.exe is linked /BASE:0x400000 /FIXED with build/lift/gen/gp4_guest_layout.obj FIRST
 * on the link line (gp4re/lift/gdata.py writes it and gp4_link.rsp). The kernel maps that
 * image when it creates the process, so GP4's whole range 0x400000-0xb52000 belongs to us from
 * the first instant: GP4's .rdata/.data/.data1/.rsrc bytes at their original addresses, zeros
 * where GP4's code and the wrapper sections were, and this file's code from 0xb52000 up.
 *
 * Link: /ENTRY:gp4l_start /NODEFAULTLIB kernel32.lib. There is no MSVC CRT: nothing of ours
 * runs before gp4l_start, and the guest brings its own (lifted) VC6 CRT, entered at
 * GP4L_GUEST_ENTRY exactly as the loader entered GP4.exe.
 *
 * Start-up, in order (steps marked "later" belong to other runtime files):
 *   1. GetModuleHandle(NULL) must be 0x400000 (always true with /FIXED; cheap to check).
 *   2. Each guest section symbol from the layout object is at its GP4 address, and this code
 *      is above the guest range: the object really was linked first.
 *   3. GP4's code range and the wrapper range become PAGE_NOACCESS (I1). link.exe maps them
 *      R at best, so this is required, and it happens before any guest code exists to run.
 *   4. later (port/plat/iat.c): bind the IAT slots in .g_rdat by name/ordinal.
 *   5. .g_rdat becomes PAGE_READONLY, as GP4's .rdata is after the loader has bound it.
 *   6. later (veh.c, thread.c): first-registered VEH, the main thread's Cpu, then E_<entry>.
 * This skeleton stops after step 5 and exits 0.
 *
 * Build with GP4L_SELFTEST defined to add a self-test after start-up: it prints one JSON
 * object to stdout (memory map of the range, a CRC-32 of each guest data section compared
 * with gdata.py's CRC of GP4.exe's bytes, hex dumps of the VA:LEN arguments, and the result of
 * read/write/execute probes into the NOACCESS ranges) and exits. gp4re/lift/gdata.py --check
 * and tests/test_lift_gdata.py drive it.
 *
 * Compiled C only: no float, no x87 (I3). The two probe helpers below are the only asm and
 * exist in the self-test build only.
 */
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <stdint.h>

#include "gp4_layout.h"     /* generated: build/lift/gen/ */

/* Exit codes for a start-up that cannot reach guest code (the guest's own exit codes
 * come from the guest). 0xE0 marks an application error; 0x47 is 'G'. */
#define GP4L_EXIT_BASE      0xE0470001u   /* not loaded at GP4L_IMAGE_BASE */
#define GP4L_EXIT_LAYOUT    0xE0470002u   /* the layout object is not where GP4's sections were */
#define GP4L_EXIT_PROTECT   0xE0470003u   /* VirtualProtect of a guest range failed */

/* Section starts, defined by gp4_guest_layout.obj (value 0 in each section). */
#define X(sym, name, lo, hi, bytes, lprot, rprot, crc) extern unsigned char sym[];
GP4L_GUEST_SECTIONS(X)
#undef X

static void put_raw(DWORD which, const char* s, DWORD n)
{
    HANDLE h = GetStdHandle(which);
    DWORD done;
    if (h && h != INVALID_HANDLE_VALUE)
        WriteFile(h, s, n, &done, NULL);
}

static DWORD c_strlen(const char* s)
{
    DWORD n = 0;
    while (s[n])
        n++;
    return n;
}

static __declspec(noreturn) void die(UINT code, const char* why)
{
    OutputDebugStringA(why);
    put_raw(STD_ERROR_HANDLE, why, c_strlen(why));
    ExitProcess(code);
}

/* The layout object is linked first iff every guest symbol sits at GP4's address for it. */
static int layout_ok(void)
{
    int ok = 1;
#define X(sym, name, lo, hi, bytes, lprot, rprot, crc) ok &= (uint32_t)(uintptr_t)sym == (lo);
    GP4L_GUEST_SECTIONS(X)
#undef X
    return ok;
}

static int protect(uint32_t lo, uint32_t hi, DWORD prot)
{
    DWORD old;
    return VirtualProtect((void*)(uintptr_t)lo, hi - lo, prot, &old) != 0;
}

#ifdef GP4L_SELFTEST
static UINT gp4l_selftest(void);
#endif

void __cdecl gp4l_start(void)
{
    if ((uint32_t)(uintptr_t)GetModuleHandleA(NULL) != GP4L_IMAGE_BASE)
        die(GP4L_EXIT_BASE, "gp4port: not loaded at 0x400000 (link /BASE:0x400000 /FIXED, no ASLR)\n");
    if (!layout_ok() || (uint32_t)(uintptr_t)&gp4l_start < GP4L_IMAGE_END)
        die(GP4L_EXIT_LAYOUT, "gp4port: gp4_guest_layout.obj must be first on the link line\n");

    /* I1: GP4's code range and the wrapper range are never readable, writable or executable. */
    if (!protect(GP4L_CODE_LO, GP4L_CODE_HI, PAGE_NOACCESS) ||
        !protect(GP4L_STXT_LO, GP4L_STXT_HI, PAGE_NOACCESS))
        die(GP4L_EXIT_PROTECT, "gp4port: cannot make the guest code range PAGE_NOACCESS\n");

    /* later: port/plat/iat.c binds the slots GP4L_IAT_LO..GP4L_IAT_HI here, while .g_rdat
     * is still writable (it is linked RW; the slots hold GP4's unbound file values). */

    if (!protect(GP4L_RDAT_LO, GP4L_RDAT_HI, PAGE_READONLY))
        die(GP4L_EXIT_PROTECT, "gp4port: cannot make .g_rdat PAGE_READONLY\n");

    /* later: install the VEH (first in the chain), create the main thread's Cpu, and enter
     * the guest at E_<GP4L_GUEST_ENTRY> on this thread's real stack. */

#ifdef GP4L_SELFTEST
    ExitProcess(gp4l_selftest());
#else
    ExitProcess(0);
#endif
}

#ifdef GP4L_SELFTEST
/* ------------------------------------------------------------------------------ self-test */

/* GP4's section map from the generated header, with the symbol the layout object defines. */
struct gsec {
    const unsigned char* sym;
    const char* name;
    uint32_t lo, hi;
    int bytes;
    uint32_t crc;
};

static const struct gsec k_secs[] = {
#define X(sym, name, lo, hi, bytes, lprot, rprot, crc) { sym, name, lo, hi, bytes, crc },
    GP4L_GUEST_SECTIONS(X)
#undef X
};
#define NSECS ((int)(sizeof k_secs / sizeof k_secs[0]))

/* Output: one JSON object, built in a static buffer (no CRT). */
static char g_out[1 << 17];
static DWORD g_len;

static void out_s(const char* s)
{
    while (*s && g_len < sizeof g_out - 1)
        g_out[g_len++] = *s++;
}

static void out_hex(uint32_t v, int digits)
{
    static const char hexd[] = "0123456789abcdef";
    int i;
    for (i = digits - 1; i >= 0 && g_len < sizeof g_out - 1; i--)
        g_out[g_len++] = hexd[(v >> (4 * i)) & 15];
}

static void out_x(uint32_t v)            /* "0x...", JSON string */
{
    out_s("\"0x");
    out_hex(v, 8);
    out_s("\"");
}

static void out_u(uint32_t v)
{
    char tmp[11];
    int n = 0;
    do {
        tmp[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n && g_len < sizeof g_out - 1)
        g_out[g_len++] = tmp[--n];
}

/* zlib's CRC-32 (reflected 0xEDB88320), so gdata.py's zlib.crc32 values compare directly. */
static uint32_t g_crc_tab[256];

static void crc_init(void)
{
    uint32_t i, k, c;
    for (i = 0; i < 256; i++) {
        c = i;
        for (k = 0; k < 8; k++)
            c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        g_crc_tab[i] = c;
    }
}

static uint32_t crc32_range(uint32_t lo, uint32_t hi)
{
    const unsigned char* p = (const unsigned char*)(uintptr_t)lo;
    const unsigned char* e = (const unsigned char*)(uintptr_t)hi;
    uint32_t c = 0xFFFFFFFFu;
    while (p < e)
        c = g_crc_tab[(c ^ *p++) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

/* Fault probes. The VEH below resumes a probe that faulted at its very first instruction by
 * returning to its caller: Eip = [Esp], Esp += 4, eax = 0. That holds for a call into the
 * guest code range (the fetch itself faults, so only the return address is on the stack) and
 * for these two naked helpers, whose first instruction is the access. Their arguments
 * arrive in ecx/edx (__fastcall) and are used by the asm only, hence C4100. */
#pragma warning(push)
#pragma warning(disable : 4100)
__declspec(naked) static uint32_t __fastcall probe_read32(uint32_t va)
{
    __asm {
        mov eax, dword ptr [ecx]
        ret
    }
}

__declspec(naked) static void __fastcall probe_write32(uint32_t va, uint32_t v)
{
    __asm {
        mov dword ptr [ecx], edx
        ret
    }
}
#pragma warning(pop)

typedef void(__cdecl* guest_fn)(void);

static volatile LONG g_faulted;
static DWORD g_code, g_kind, g_info, g_eip;
static uint32_t g_exec_target;

static LONG CALLBACK probe_veh(EXCEPTION_POINTERS* ep)
{
    EXCEPTION_RECORD* er = ep->ExceptionRecord;
    CONTEXT* cx = ep->ContextRecord;
    DWORD at = (DWORD)(uintptr_t)er->ExceptionAddress;
    if (er->ExceptionCode != EXCEPTION_ACCESS_VIOLATION)
        return EXCEPTION_CONTINUE_SEARCH;
    if (at != (DWORD)(uintptr_t)&probe_read32 && at != (DWORD)(uintptr_t)&probe_write32 &&
        !(g_exec_target && at == g_exec_target))
        return EXCEPTION_CONTINUE_SEARCH;           /* not ours: crash as usual */
    g_faulted = 1;
    g_code = er->ExceptionCode;
    g_kind = er->NumberParameters > 0 ? (DWORD)er->ExceptionInformation[0] : 0xFFFFFFFFu;
    g_info = er->NumberParameters > 1 ? (DWORD)er->ExceptionInformation[1] : 0xFFFFFFFFu;
    g_eip = at;
    cx->Eip = *(DWORD*)(uintptr_t)cx->Esp;
    cx->Esp += 4;
    cx->Eax = 0;
    return EXCEPTION_CONTINUE_EXECUTION;
}

enum { OP_READ, OP_WRITE, OP_EXEC };
static const char* const k_opname[] = { "read", "write", "exec" };

struct probe {
    const char* what;
    uint32_t va;
    int op;
    int expect;     /* 1: must fault */
};

/* Every address comes from gp4_layout.h (GP4's map), none is typed in here. */
static const struct probe k_probes[] = {
    { "text.read.lo",   GP4L_CODE_LO + 0x10, OP_READ, 1 },
    { "text.read.hi",   GP4L_CODE_HI - 4, OP_READ, 1 },
    { "text.write",     GP4L_CODE_LO + 0x10, OP_WRITE, 1 },
    { "text.exec",      GP4L_GUEST_ENTRY, OP_EXEC, 1 },
    { "stxt.read",      GP4L_STXT_LO, OP_READ, 1 },
    { "stxt.write",     GP4L_STXT_HI - 4, OP_WRITE, 1 },
    { "stxt.exec",      GP4L_STXT_LO, OP_EXEC, 1 },
    { "rdat.read",      GP4L_RDAT_LO, OP_READ, 0 },
    { "rdat.write",     GP4L_IAT_LO, OP_WRITE, 1 },          /* READONLY after binding */
    { "rsrc.read",      GP4L_RSRC_LO, OP_READ, 0 },
    { "rsrc.write",     GP4L_RSRC_LO, OP_WRITE, 1 },
    { "data.write",     GP4L_DATA_HI - 4, OP_WRITE, 0 },     /* zero tail of .data, restored */
    { "dat1.write",     GP4L_DAT1_HI - 4, OP_WRITE, 0 },
    { "port.read",      GP4L_IMAGE_END, OP_READ, 0 },
};

static int run_probe(const struct probe* p, int* readback_ok)
{
    uint32_t old = 0, back;
    g_faulted = 0;
    g_code = g_kind = g_info = g_eip = 0;
    *readback_ok = 0;
    switch (p->op) {
    case OP_READ:
        probe_read32(p->va);
        break;
    case OP_WRITE:
        if (!p->expect)
            old = probe_read32(p->va);
        probe_write32(p->va, 0xA5C3E10Fu);
        if (!g_faulted) {
            back = probe_read32(p->va);
            *readback_ok = back == 0xA5C3E10Fu;
            probe_write32(p->va, old);
        }
        break;
    case OP_EXEC:
        g_exec_target = p->va;
        ((guest_fn)(uintptr_t)p->va)();
        g_exec_target = 0;
        break;
    }
    return g_faulted != 0;
}

/* Command line: the program name, then VA:LEN tokens (hex VA, LEN in decimal or 0x hex). */
static const char* skip_ws(const char* s)
{
    while (*s == ' ' || *s == '\t')
        s++;
    return s;
}

static const char* parse_num(const char* s, uint32_t* v, int hex)
{
    uint32_t r = 0;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2;
        hex = 1;
    }
    for (;; s++) {
        uint32_t d;
        if (*s >= '0' && *s <= '9')
            d = (uint32_t)(*s - '0');
        else if (hex && *s >= 'a' && *s <= 'f')
            d = (uint32_t)(*s - 'a' + 10);
        else if (hex && *s >= 'A' && *s <= 'F')
            d = (uint32_t)(*s - 'A' + 10);
        else
            break;
        r = r * (hex ? 16u : 10u) + d;
    }
    *v = r;
    return s;
}

static int readable(uint32_t va, uint32_t n)
{
    MEMORY_BASIC_INFORMATION mi;
    uint32_t at = va, end = va + n;
    while (at < end) {
        if (!VirtualQuery((void*)(uintptr_t)at, &mi, sizeof mi) || mi.State != MEM_COMMIT ||
            (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) || mi.Protect == 0)
            return 0;
        at = (uint32_t)(uintptr_t)mi.BaseAddress + (uint32_t)mi.RegionSize;
    }
    return 1;
}

static void dumps(void)
{
    const char* s = GetCommandLineA();
    int first = 1;
    if (*s == '"') {
        for (s++; *s && *s != '"'; s++)
            ;
        if (*s)
            s++;
    } else {
        while (*s && *s != ' ' && *s != '\t')
            s++;
    }
    out_s(",\"dumps\":[");
    for (s = skip_ws(s); *s; s = skip_ws(s)) {
        uint32_t va, n, i;
        s = parse_num(s, &va, 1);
        n = 4;
        if (*s == ':')
            s = parse_num(s + 1, &n, 0);
        while (*s && *s != ' ' && *s != '\t')
            s++;
        if (n > 4096)
            n = 4096;
        out_s(first ? "{\"va\":" : ",{\"va\":");
        first = 0;
        out_x(va);
        out_s(",\"len\":");
        out_u(n);
        out_s(",\"hex\":");
        if (!readable(va, n)) {
            out_s("null}");
            continue;
        }
        out_s("\"");
        for (i = 0; i < n; i++)
            out_hex(((const unsigned char*)(uintptr_t)va)[i], 2);
        out_s("\"}");
    }
    out_s("]");
}

static UINT gp4l_selftest(void)
{
    MEMORY_BASIC_INFORMATION mi;
    uint32_t at;
    DWORD dep = 0;
    BOOL perm = 0;
    int ok = 1, first, i;
    const char* fail = "";
    PVOID veh;

    out_s("{\"base\":");
    out_x((uint32_t)(uintptr_t)GetModuleHandleA(NULL));
    out_s(",\"start\":");
    out_x((uint32_t)(uintptr_t)&gp4l_start);
    out_s(",\"layout_ok\":");
    out_s(layout_ok() ? "true" : "false");
    out_s(",\"symbols\":{");
    for (i = 0; i < NSECS; i++) {
        out_s(i ? ",\"" : "\"");
        out_s(k_secs[i].name);
        out_s("\":");
        out_x((uint32_t)(uintptr_t)k_secs[i].sym);
    }
    out_s("}");

    if (GetProcessDEPPolicy(GetCurrentProcess(), &dep, &perm)) {
        out_s(",\"dep\":{\"flags\":");
        out_x(dep);
        out_s(",\"permanent\":");
        out_u((uint32_t)perm);
        out_s("}");
    }

    /* The memory map of the guest range, after start-up's protections. */
    out_s(",\"regions\":[");
    for (at = GP4L_IMAGE_BASE, first = 1; at < GP4L_IMAGE_END;) {
        if (!VirtualQuery((void*)(uintptr_t)at, &mi, sizeof mi))
            break;
        out_s(first ? "{\"base\":" : ",{\"base\":");
        first = 0;
        out_x((uint32_t)(uintptr_t)mi.BaseAddress);
        out_s(",\"size\":");
        out_x((uint32_t)mi.RegionSize);
        out_s(",\"alloc\":");
        out_x((uint32_t)(uintptr_t)mi.AllocationBase);
        out_s(",\"state\":");
        out_x(mi.State);
        out_s(",\"protect\":");
        out_x(mi.Protect);
        out_s(",\"type\":");
        out_x(mi.Type);
        out_s("}");
        at = (uint32_t)(uintptr_t)mi.BaseAddress + (uint32_t)mi.RegionSize;
        if (at > GP4L_IMAGE_END)
            break;
    }
    out_s("]");

    /* Every byte of each guest data section, against the CRC of GP4.exe's bytes. */
    crc_init();
    out_s(",\"crc\":{");
    for (i = 0, first = 1; i < NSECS; i++) {
        uint32_t c;
        if (!k_secs[i].bytes)
            continue;                       /* zero-filled and NOACCESS: nothing to read */
        c = crc32_range(k_secs[i].lo, k_secs[i].hi);
        out_s(first ? "\"" : ",\"");
        first = 0;
        out_s(k_secs[i].name);
        out_s("\":");
        out_x(c);
        if (c != k_secs[i].crc) {
            ok = 0;
            fail = k_secs[i].name;
        }
    }
    out_s("}");

    dumps();

    /* Probes run last: the write probes restore what they change, but nothing reads after. */
    veh = AddVectoredExceptionHandler(1, probe_veh);
    out_s(",\"probes\":[");
    for (i = 0; i < (int)(sizeof k_probes / sizeof k_probes[0]); i++) {
        const struct probe* p = &k_probes[i];
        int rb, f = run_probe(p, &rb);
        out_s(i ? ",{\"what\":\"" : "{\"what\":\"");
        out_s(p->what);
        out_s("\",\"op\":\"");
        out_s(k_opname[p->op]);
        out_s("\",\"va\":");
        out_x(p->va);
        out_s(",\"expect\":");
        out_u((uint32_t)p->expect);
        out_s(",\"faulted\":");
        out_u((uint32_t)f);
        if (f) {
            out_s(",\"code\":");
            out_x(g_code);
            out_s(",\"kind\":");
            out_u(g_kind);
            out_s(",\"info\":");
            out_x(g_info);
            out_s(",\"eip\":");
            out_x(g_eip);
        } else if (p->op == OP_WRITE) {
            out_s(",\"readback_ok\":");
            out_s(rb ? "true" : "false");
            if (!rb) {
                ok = 0;
                fail = p->what;
            }
        }
        out_s("}");
        if (f != p->expect || (f && g_info != p->va)) {
            ok = 0;
            fail = p->what;
        }
    }
    out_s("]");
    if (veh)
        RemoveVectoredExceptionHandler(veh);

    if (!layout_ok()) {
        ok = 0;
        fail = "layout";
    }
    out_s(",\"ok\":");
    out_s(ok ? "true" : "false");
    out_s(",\"fail\":\"");
    out_s(fail);
    out_s("\"}\n");
    put_raw(STD_OUTPUT_HANDLE, g_out, g_len);
    return 0;
}
#endif
