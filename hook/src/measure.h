#pragma once
// measure.h - measurement-only probes for the first in-game run (plan milestone M0).
//
// Nothing here changes what the game computes. The probes read memory, query the OS
// and write logs next to the DLL:
//   gp4hook.log     integrity lines (in-memory sections vs the exe on disk), thread
//                   lists, stxt-touch events
//   gp4hook_vm.log  VirtualQuery maps of the whole user address space
// The one optional exception is the stxt guard: one-shot PAGE_GUARD traps on the
// stxt* wrapper sections, which tell us whether anything ever touches them. A trap
// is consumed by the access it reports and the instruction then runs as before.
#include <stdint.h>
#include <string>
#include <vector>

namespace m0 {

typedef void (*LogFn)(const char* fmt, ...);

// A code patch the hook itself made; integrity checks put `orig` back before comparing.
struct Patch {
    uint32_t addr;
    uint32_t len;
    uint8_t orig[8];
};

// Current telemetry row (0 before the first row); stamped on asynchronous events.
extern volatile unsigned long tick;
// The thread that ran DllMain(PROCESS_ATTACH): the main thread when GP4 imports us statically.
extern unsigned long main_tid;
// List threads with a Toolhelp32 snapshot instead of NtGetNextThread ([measure] toolhelp=1).
extern bool use_toolhelp;

// Opens gp4hook_vm.log in `dir` and reads the section bytes of the running exe's file
// (GetModuleFileName(NULL)) for the integrity checks.
void init(const char* dir, LogFn log);
void shutdown();

// True when the main module's PE header is GP4.exe's (base, size, entry, timestamp).
bool host_is_gp4();

// SHA-256 (hex) of the running exe's file on disk.
std::string exe_file_sha256();

// Compares .text, .rdata, .rsrc, the stxt* sections and the PE header in memory
// against the file. `ours` lists the hook's own patches; differences inside them
// and inside the IAT (rewritten by the loader) are reported but do not fail the check.
void integrity(const char* label, const std::vector<Patch>& ours);

// One VirtualQuery line per region of the user address space, to gp4hook_vm.log.
void vmmap(const char* label);

// Thread list of this process (NtGetNextThread, or a Toolhelp32 snapshot): tid, Win32
// start address, owning module, relative priority and stack range.
void threads(const char* label);

// Arms PAGE_GUARD on every page of the stxt* sections and logs each touch.
void arm_stxt_guard();

}  // namespace m0
