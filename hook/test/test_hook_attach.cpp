// test_hook_attach.cpp - runs the hook DLL (dinput8.dll) in a dummy process, without
// GP4.exe. Driven by hook/test/run_harness.py, which builds this file into
// build/hook_test/ and checks the logs with tools/m0_report.py.
//
// The harness writes a gp4hook.ini next to the DLL with [measure] test_host=1, so the
// GP4-independent machinery runs against this exe instead of GP4.exe:
//   * integrity: this exe is linked /FIXED without relocations, so its in-memory .text
//     must equal the file (MATCH); the telemetry patch must be classified as ours;
//   * stxt guard: two sections named like GP4's wrapper sections (stxtC code, stxtD
//     data) are read, written and executed and must show up as stxt-touch events;
//   * coverage: one INT3 armed on cov_target must fire once and be logged;
//   * telemetry: `outer_site` starts with a `call rel32` that the hook redirects; 1000
//     calls must give 1000 rows (integrity at tick 1, threads at 1/100/1000, vmmap at 1000);
//   * DirectInput8Create must forward to the system dinput8.dll.
// [hooks] never apply outside GP4.exe, so no reconstruction is patched in here.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <unknwn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>

// ------------------------------------------------------------------ watched state
extern "C" {
volatile int32_t g_counter = 0;
volatile uint16_t g_u16 = 0;
volatile int8_t g_i8 = 0;
volatile float g_f32 = 0.0f;
volatile double g_f64 = 0.0;
struct Rec { uint32_t pad; int32_t value; };
Rec g_rec = {0, 0};
Rec* volatile g_rec_ptr = &g_rec;
}

extern "C" __declspec(noinline) void __cdecl inner_tick() {
    int32_t c = ++g_counter;
    g_u16 = (uint16_t)(c * 3);
    g_i8 = (int8_t)-(c & 0x7f);
    g_f32 = c * 0.5f;
    g_f64 = c / 3.0;
    g_rec.value = c * 7;
}

// The telemetry call site: exactly `call rel32; ret`.
extern "C" __declspec(naked) void outer_site() {
    __asm {
        call inner_tick
        ret
    }
}

extern "C" __declspec(noinline) int __cdecl cov_target(int x) { return x * 3 + 1; }

// ------------------------------------------------------------------ [snapshot_sites]
// `site_call` is `call site_target; ret`, a second hooked site. site_target records what it is
// entered with; drive_site enters it with fixed registers, flags (DF set too), an x87 value and an
// argument, and records what comes back. The run before the hook loads is the reference.
extern "C" {
uint32_t g_seen[11];        // eax ecx edx ebx ebp esi edi eflags esp [esp+4] [esp+8]
double g_seen_st0;
uint32_t g_back[4];         // eax edx eflags esp
double g_back_st[2];
uint32_t g_esp_before;
volatile int32_t g_site_calls = 0;
const double kSiteIn = 2.75;
}

extern "C" __declspec(naked) void site_target() {
    __asm {
        mov g_seen[0], eax
        mov g_seen[4], ecx
        mov g_seen[8], edx
        mov g_seen[12], ebx
        mov g_seen[16], ebp
        mov g_seen[20], esi
        mov g_seen[24], edi
        pushfd
        pop dword ptr g_seen[28]
        mov g_seen[32], esp
        mov eax, [esp + 4]
        mov g_seen[36], eax
        mov eax, [esp + 8]
        mov g_seen[40], eax
        fst qword ptr g_seen_st0
        add g_site_calls, 1
        mov eax, 0x13572468
        mov edx, 0x2468ace0
        fld1
        xor ecx, ecx                // ZF PF, then CF: the flags out
        stc
        ret
    }
}

extern "C" __declspec(naked) void site_call() {
    __asm {
        call site_target
        ret
    }
}

extern "C" __declspec(naked) void __cdecl drive_site() {
    __asm {
        pushad
        push 0xC0FFEE11             // the target sees it at [esp+8]
        fld qword ptr kSiteIn
        mov eax, 0x11111111
        mov ecx, 0x22222222
        mov edx, 0x33333333
        mov ebx, 0x44444444
        mov ebp, 0x55555555
        mov esi, 0x66666666
        mov edi, 0x77777777
        push 0xED7                  // CF PF AF ZF SF DF OF
        popfd
        mov g_esp_before, esp
        call site_call
        mov g_back[0], eax
        mov g_back[4], edx
        pushfd
        pop dword ptr g_back[8]
        mov g_back[12], esp
        cld
        fstp qword ptr g_back_st
        fstp qword ptr g_back_st + 8
        add esp, 4
        popad
        ret
    }
}

// A third site whose target calls through the second: nested hooked calls.
extern "C" __declspec(noinline) void __cdecl nest_target() { drive_site(); }
extern "C" __declspec(naked) void nest_call() {
    __asm {
        call nest_target
        ret
    }
}

// ------------------------------------------------------------------ fake wrapper sections
#pragma code_seg(push, "stxtC")
extern "C" __declspec(noinline) int __cdecl stxt_fn(int x) { return x + 7; }
#pragma code_seg(pop)
#pragma section("stxtD", read, write)
extern "C" __declspec(allocate("stxtD")) volatile int g_stxt_data[4] = {1, 2, 3, 4};

// ------------------------------------------------------------------ a second thread
HANDLE g_stop, g_touch, g_touched;
volatile int g_worker_read = 0;
DWORD WINAPI worker(void*) {
    WaitForSingleObject(g_touch, INFINITE);
    g_worker_read = g_stxt_data[3];         // a guard hit (and its re-arm) on another thread
    SetEvent(g_touched);
    WaitForSingleObject(g_stop, INFINITE);
    return 0;
}

int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); ++fails; } } while (0)

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);    // a crash must not lose what was printed
    if (argc < 2) { printf("usage: test_hook_attach <path to dinput8.dll>\n"); return 2; }
    std::string dll = argv[1], dir = dll.substr(0, dll.find_last_of("\\/"));
    printf("outer_site=%p cov_target=%p stxt_fn=%p stxt_data=%p worker=%p\n", (void*)&outer_site,
           (void*)&cov_target, (void*)&stxt_fn, (void*)g_stxt_data, (void*)&worker);
    CHECK(*(uint8_t*)&outer_site == 0xE8, "outer_site does not start with call rel32");
    CHECK(*(uint8_t*)&site_call == 0xE8 && *(uint8_t*)&nest_call == 0xE8, "site_call / nest_call do not start with call rel32");

    // the reference: site_call before anything is patched
    drive_site();
    uint32_t ref_seen[11], ref_back[4];
    double ref_st0 = g_seen_st0, ref_back_st[2] = {g_back_st[0], g_back_st[1]};
    memcpy(ref_seen, g_seen, sizeof ref_seen);
    memcpy(ref_back, g_back, sizeof ref_back);
    const uint32_t ref_esp = g_esp_before;
    CHECK(ref_seen[8] == ref_esp - 8 && ref_back[3] == ref_esp && ref_seen[10] == 0xC0FFEE11u,
          "reference site call: esp %08x / %08x vs %08x, argument %08x", ref_seen[8], ref_back[3], ref_esp, ref_seen[10]);

    FILE* f = fopen((dir + "\\gp4hook.ini").c_str(), "w");
    fprintf(f, "; written by test_hook_attach\n[hooks]\n0x00401d80=1\n\n[coverage]\nenabled=1\n\n");
    fprintf(f, "[telemetry]\ncallsite=0x%08x\n\n[watch]\n", (uint32_t)&outer_site);
    fprintf(f, "step=i32@0x%08x\nu16=u16@0x%08x\ni8=i8@0x%08x\nf32=f32@0x%08x\nf64=f64@0x%08x\n",
            (uint32_t)&g_counter, (uint32_t)&g_u16, (uint32_t)&g_i8, (uint32_t)&g_f32, (uint32_t)&g_f64);
    fprintf(f, "rec=i32@[0x%08x]+0x4\nhex=x16@0x%08x\nbogus=q99@0x%08x\n\n", (uint32_t)&g_rec_ptr,
            (uint32_t)&g_u16, (uint32_t)&g_counter);
    fprintf(f, "[marks]\nkey=0x87\n\n[measure]\nstxt_guard=1\ntest_host=1\n\n");
    fprintf(f, "[snapshot]\nenabled=1\nsession=harness\nfirst=20\nevery=0\nmax=30\nheap_ticks=5\n\n");
    fprintf(f, "[snapshot_sites]\n0x%08x=first=2 every=3 max=4 heap=1 wait=1\n0x%08x=first=1 max=1 heap=0 ; nested\n"
            "0x%08x=first=1\n", (uint32_t)&site_call, (uint32_t)&nest_call, (uint32_t)&cov_target);
    fclose(f);
    f = fopen((dir + "\\coverage_funcs.txt").c_str(), "w");
    fprintf(f, "0x%08x\n", (uint32_t)&cov_target);
    fclose(f);
    DeleteFileA((dir + "\\coverage.log").c_str());

    g_stop = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    g_touch = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    g_touched = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    HANDLE th = CreateThread(nullptr, 0, worker, nullptr, 0, nullptr);
    printf("worker_tid=%lu\n", GetThreadId(th));
    printf("inner_tick=%08x counter=%08x\n", (uint32_t)&inner_tick, (uint32_t)&g_counter);

    HMODULE h = LoadLibraryA(dll.c_str());
    CHECK(h != nullptr, "LoadLibrary failed (%lu)", GetLastError());
    if (!h) return 1;
    CHECK(*(uint8_t*)&cov_target == 0xCC, "coverage breakpoint not armed on cov_target");
    CHECK(*(uint8_t*)&outer_site == 0xE8, "telemetry patch is not a call");
    uint32_t target = (uint32_t)&outer_site + 5 + *(int32_t*)((uint8_t*)&outer_site + 1);
    CHECK(target != (uint32_t)&inner_tick, "telemetry call site not redirected");

    CHECK(cov_target(5) == 16, "cov_target result changed");
    CHECK(*(uint8_t*)&cov_target != 0xCC, "coverage breakpoint not restored after its hit");

    int r = g_stxt_data[1];                 // read -> guard fires, re-armed after one step
    g_stxt_data[2] = r + 40;                // write -> fires again
    CHECK(stxt_fn(1) == 8, "stxt_fn result changed");   // execute
    SetEvent(g_touch);
    CHECK(WaitForSingleObject(g_touched, 5000) == WAIT_OBJECT_0 && g_worker_read == 4, "worker read of stxtD");
    g_worker_read = g_stxt_data[3];         // re-armed after the worker's step: fires again here

    for (int i = 0; i < 1000; ++i) outer_site();
    CHECK(g_counter == 1000, "counter %d after 1000 calls", (int)g_counter);

    // [snapshot_sites]: the hooked site must be invisible to the target and to the caller
    CHECK(*(uint8_t*)&site_call == 0xE8 && (uint32_t)&site_call + 5 + *(int32_t*)((uint8_t*)&site_call + 1) !=
          (uint32_t)&site_target, "site_call not redirected");
    bool same = true;
    for (int i = 0; i < 7; ++i) {
        if (i < 6) drive_site();
        else nest_call();                     // site_call's 7th hit, inside the nest_call site
        bool direct = i < 6;
        for (int k = 0; k < 11; ++k)
            if (k != 8 && k != 9 && g_seen[k] != ref_seen[k]) {
                same = false;
                printf("call %d: seen[%d] %08x != %08x\n", i, k, g_seen[k], ref_seen[k]);
            }
        if (direct && g_seen[9] != ref_seen[9]) { same = false; printf("call %d: [esp+4] %08x != %08x\n", i, g_seen[9], ref_seen[9]); }
        if (g_seen[8] != g_esp_before - 8 || g_back[3] != g_esp_before || (direct && g_esp_before != ref_esp)) {
            same = false;
            printf("call %d: esp %08x / %08x around %08x\n", i, g_seen[8], g_back[3], g_esp_before);
        }
        for (int k = 0; k < 3; ++k)
            if (g_back[k] != ref_back[k]) { same = false; printf("call %d: back[%d] %08x != %08x\n", i, k, g_back[k], ref_back[k]); }
        if (memcmp(&g_seen_st0, &ref_st0, 8) || memcmp(g_back_st, ref_back_st, 16)) { same = false; printf("call %d: x87 differs\n", i); }
    }
    CHECK(same, "hooked site calls see and return exactly what the unhooked call did");
    CHECK(g_site_calls == 8, "site_target ran %d times (1 + 7)", (int)g_site_calls);
    printf("site_target=%08x site_call=%08x nest_call=%08x nest_target=%08x seen_esp=%08x seen_ret2=%08x seen_flags=%08x\n",
           (uint32_t)&site_target, (uint32_t)&site_call, (uint32_t)&nest_call, (uint32_t)&nest_target, ref_esp - 8,
           ref_seen[9], ref_seen[7]);

    // The proxy export forwards to the system DirectInput.
    typedef HRESULT(WINAPI * Create)(HINSTANCE, DWORD, REFIID, void**, IUnknown*);
    Create create = (Create)GetProcAddress(h, "DirectInput8Create");
    CHECK(create != nullptr, "DirectInput8Create not exported");
    if (create) {
        static const GUID IID_IDirectInput8A = {0xBF798030, 0x483A, 0x4DA2, {0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00}};
        void* di = nullptr;
        HRESULT hr = create(GetModuleHandleA(nullptr), 0x0800, IID_IDirectInput8A, &di, nullptr);
        CHECK(SUCCEEDED(hr) && di, "DirectInput8Create hr=0x%08lx", (unsigned long)hr);
        if (di) ((IUnknown*)di)->Release();
    }

    SetEvent(g_stop);
    WaitForSingleObject(th, 5000);
    printf(fails ? "HARNESS FAILED (%d)\n" : "HARNESS OK\n", fails);
    fflush(stdout);
    return fails ? 1 : 0;                   // ExitProcess -> DLL_PROCESS_DETACH flushes the logs
}
