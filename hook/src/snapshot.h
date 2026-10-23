#pragma once
// snapshot.h - real-state snapshots at the telemetry call site (plan M2, capture side).
//
// Measurement only: nothing here changes what the game computes. Right before the sim step
// that the [telemetry] call site redirects (0x40f960: call 0x4362cd), the stub hands us its
// saved register block; we copy the entry state - registers, flags, the x87 state (FNSAVE,
// restored at once), the stack window and every page of the writable image that differs from
// the first snapshot - and a writer thread stores it in the shared capture format read by
// gp4re/capture.py (build/capture, session directory runtime/GP4/captures/<session>/):
//   session.json   exe sha256, the range, the function list (every function snapshotted)
//   base.bin       every page of the writable image at the first snapshot
//   <func>_<seq>.cap  one per snapshot: header, regs, FNSAVE + MXCSR, stack window, delta pages
// The oracle replays the step from these states and derives the entry states of the
// functions it calls. Pages are stored as zlib streams of stored (uncompressed) blocks.
//
// [snapshot] enabled=1  session=<name>  first=<n>  every=<k>  max=<m>
//   first: snapshot the first n steps; every: after those, every k-th step (0 = none);
//   max: stop after m snapshots. Snapshots that would overflow the writer queue are dropped
//   and counted (the sim thread never waits for the disk).
#include <stdint.h>

namespace snap {

typedef void (*LogFn)(const char* fmt, ...);

// Reads [snapshot] from `ini`; when enabled, prepares the session directory under `dir` and
// starts the writer thread. Returns true when snapshots are on.
bool install(const char* dir, const char* ini, LogFn log);

// On the sim thread, right before the step runs. `frame` is the stub's pushfd/pushad block:
// frame[0] = eflags, frame[1..8] = edi, esi, ebp, esp, ebx, edx, ecx, eax, where esp is the
// caller's esp before its call. `func` is the step's address, `ret` the original return
// address (written into the captured stack window), `tick` the 1-based step number.
void before_step(const uint32_t* frame, uint32_t func, uint32_t ret, unsigned long tick);

// At an extra call site ([snapshot_sites], gp4hook.cpp), right before the call's target runs:
// the same capture, with `func` = the target and `frame` as for before_step. `heap` takes the
// heap regions; `wait` lets a heap snapshot wait (up to 60 s) for the writer instead of dropping
// the heap when the queue is full - for one-shot moments such as session start or the track
// build, where a stall changes nothing the game computes. The schedule is the caller's.
void before_call(const uint32_t* frame, uint32_t func, uint32_t ret, bool heap, bool wait);

// Writes what is still queued (on the calling thread: at process exit the writer thread is
// already gone) and logs the summary line.
void shutdown();

}  // namespace snap
