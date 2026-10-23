# gp4lift design specification

Static lifter of `GP4.exe` to C, and the runtime it links into, adopted in
`build/research/fast_path_plan.md`. One decision per topic. This is the synthesis of three
candidate designs (`native-stack.md`, `pure-c.md`, `structured.md`) and three judge reviews:
the **readable-leaning / structured** design is the spine, the **native-stack** single-shape
MVP is grafted on to keep the risky prover off the critical path, and **pure-c**'s x87
measurements become the fidelity policy. Every claim a decision rests on was re-checked with
capstone over `gp4re.verify.gp4_binary()`, the ledger (`state/gp4re.sqlite`, read-only), the
sibling `build/lift/catalog.json`, `build/research/reserve_probe.md`, and one compiled probe
(`build/research/lift_design/synth/example/`, 131 host instructions, **0** FP/SIMD opcodes).

The hard constraint is unchanged and is the acceptance bar: **no wrappers, no shims, no
DirectX translation layer; no byte of GP4.exe's `.text` is present in the port and its code
range is reserved no-access; the deliverable is source whose behaviour is 1:1 identical to the
original.** Mechanically lifted C is the allowed intermediate, and it ships only when its
parity is proven per function in the existing Unicorn oracle.

---

## 1. Goals and invariants

**Goal.** Produce, from the sha-checked `GP4.exe`, a complete set of C source files — one
lifted function per code entry — that compile and link into `gp4port.exe`, a Windows x86-32
program that calls `d3d8`/`dinput8`/`dsound`/`winmm`/`ole32`/`binkw32`/`wsock32` directly as
the original does, and whose per-tick behaviour is bit-identical to the real game. Readable
reconstructions then replace lifted functions one address at a time behind a link-time switch,
simulation closure first. `libgp4sim` is the same build restricted to the tick closure.

**Invariants** (each has an automated gate; see §14):

- **I1 No original code executes in the port.** No `.text` byte is emitted anywhere. The code
  range is `PAGE_NOACCESS` before any guest code runs; a stray fetch into it faults and is
  either dispatched (known entry) or fatal with a guest backtrace (`gate: dumpbin /headers`
  asserts `.text` of the port starts at `0xb52000`; start-up re-protects the guest `.g_text`).
- **I2 No wrapper / no translation layer.** 243 of 246 import slots bind to the real OS
  exports. The 3 exceptions (§8) are a disclosed user decision, not a policy. No per-API code
  stands between guest and OS.
- **I3 Compiled C never touches the FPU/SIMD.** All x87/MMX/SSE run through generated naked
  helpers that execute the instruction on the real registers. `gate: dumpbin /disasm` finds
  zero `D8–DF`/MMX/SSE opcodes outside the helper module; a `float`/`double`/`volatile uint64`
  grep gate backs it (`/arch:IA32`).
- **I4 The artifact that ships is the artifact that is proven.** There is exactly one x87
  backend (the real FPU) and one stack model in the product and the oracle build. No
  "verified build ≠ shipped build" split. (This is why pure-c's soft-x87 product option is
  rejected for x86-32; see §5.)
- **I5 Guest data is never rewritten.** Code pointers in data, vtables and the IAT keep their
  original guest values at their original addresses (identity map, `GP4_MEM_BASE = 0`). The
  only relocation is of proven `.text`-resident *data-table* references (§1 address space,
  §12 verification), dataflow-gated so a plain integer that happens to look like a `.text`
  address is never touched.
- **I6 The verifier decides.** A function is proven only when the oracle prints parity under
  its spec. Reading lifted C never counts. Lifted results live in a separate `lift_status`
  ledger table and are never counted as readable (AGENTS rule 4/10 hold for readable code).

---

## 2. CPU state and the lifted function ABI

### Decision

One register-state shape ships first and is what every milestone through boot is built on.
A typed shape is a later, proven optimisation (§13) and is deliberately **off the critical
path**, because the interprocedural prover it needs is the single largest soundness and
schedule risk the judges identified.

`port/rt/cpu.h` (committed, lead-owned; float-free C):

```c
typedef struct Cpu {
    uint32_t eax, ecx, edx, ebx, esp, ebp, esi, edi;  /* x86 order; esp valid at native boundaries */
    uint32_t eflags;              /* non-arithmetic bits; arith bits live iff cc_op == CC_NONE */
    uint32_t cc_op, cc_a, cc_b;   /* lazy arithmetic flags of the last producer (QEMU-style)   */
    uint32_t df;                  /* direction flag 0/1                                         */
    uint32_t ret_to;              /* value the last guest `ret` popped, or an indirect target   */
    uint32_t ret_slot;           /* guest stack address of that slot: identifies WHICH frame   */
    uint32_t fs_base;             /* this thread's virtual guest TIB (section 9)                */
    uint32_t host_sp;             /* side-stack resume point for native->lifted entry           */
    struct gp4l_land* land;       /* innermost active non-local landing (section 9)             */
} Cpu;                            /* thread-local; one per OS thread, lazily created            */
```

**C-shape (the only shape to boot).** Every entry `A` lifts to

```c
uint32_t __fastcall L_<A>(Cpu* c, uint32_t esp);   /* returns the guest esp after the body     */
```

`c` arrives in `ecx` (one register of overhead). GPRs are loaded into C locals on entry
(`FILL`) and spilled to `*c` only at call boundaries, exits and faults (`SPILL`), so
straight-line integer code compiles to near-native host code keeping guest GPRs in host
registers. `esp` is a C local threaded through the body; the guest stack is reached only
through `MEM*`. Memory is the identity map:

```c
#define MEM32(a) (*(uint32_t*)(uintptr_t)(GP4_MEM_BASE + (uint32_t)(a)))  /* GP4_MEM_BASE==0 */
```

**Why return the guest esp, and carry `ret_to`+`ret_slot`.** Making `call`/`ret` operate on
real guest-stack data, and making a function's result be "where control goes and what stack it
leaves", is what makes return-slot rewrites, `popal;stc;ret`, tail jumps, mid-function entries
and non-local returns correct **by construction** rather than by special case (§6). The pair
`(ret_slot, ret_to)` — not the address alone — is matched when a non-local return unwinds, so
a recursive frame that pushed the same return address cannot catch the wrong ancestor (the
universal fix all three judges asked for).

**Typed shape (`T-shape`, later; §13).** `R __fastcall F_<A>(Cpu* c, uint32_t esp, args…)`
with the function's `GP4_IMPL` signature, emitted only where a static prover shows the
convention holds in the body and at every caller, including indirect callers. Floats are never
C types anywhere; f32/f64 pass as raw `uint32_t`/`uint64_t` bits and an f-result stays in st0.

### Evidence

Compiled `L_00416708` (the worked example, §"worked example"): `c` stays in `esi`, guest GPRs
live in host registers between syncs, 131 host instructions for 13 guest instructions, 0 FP
opcodes (dumpbin-verified). Game entries to lift by region (ledger): R1 1895, R2 1982, R3
3298, R5 1354, plus R4 library and R6; 11,618 code entries total (catalog).

---

## 3. EFLAGS

### Decision

Eager computation with per-function, per-flag liveness; fusion into C relations; a lazy record
only at boundaries.

- **Inside a body.** Backward liveness over the CFG decides which of CF/PF/AF/ZF/SF/OF each
  instruction must produce; most produce none. A producer whose only consumers are
  `jcc`/`setcc`/`cmovcc`/`adc`/`sbb` is **fused** into a C relation: `cmp ebx,0x638cd8; jne` →
  `if (ebx != 0x00638cd8u)`, `cmp;jl` → `(int32_t)a < (int32_t)b`. MSVC folds these back into
  the original `cmp`/`jcc`. Other live flags use the host-verified formulas in
  `include/gp4/flags.h` (`sub32`, `add32`, `logic32`, `inc32`/`dec32`, …), already checked
  against the host CPU by `tests/native/test_flags.cpp`.
- **At boundaries** (C-shape exit, bridge, `pushfd`). A lazy record `cc_op/cc_a/cc_b` captures
  the last producer; `CC_CF(c)`/`CC_ZF(c)`/`gp4l_eflags(c)` materialise it. Readers: the 440
  callers that read a callee's flags, the 41 functions with flag inputs, `pushfd`, regs
  adapters, and the oracle. `CC_NONE` means `c->eflags` already holds the bits.
- **Undefined flags follow the pinned Unicorn 2.1.x model** (which is `flags.h`'s convention),
  so the lift and the original agree in the oracle. There is essentially **one** live read of
  an architecturally-undefined flag in game code — `div ecx` at `0x52107f` feeding `je` at
  `0x521086` (R3). At that single site the producer runs through a **hardware helper** that
  executes the `div` and captures EFLAGS, so the port matches the user's CPU; it is listed in
  `specs/flag_exempt.json` (which already exists for this purpose). The structured census's
  other "undefined" sites (`0x52b1da` is `test;je` = defined; `0x54007e`/`0x58001e` are data
  decoded as code) are mis-decodes and are dropped.
- **DF** lives in `c->df`. 2,386 functions rely on the ABI `DF=0`; only the 7 `std` sites and
  their forward reach read `c->df` in a rep op. Bridges assert `DF=0`.
- **Flags after imports** (2 sites: `dsound #2`, `TextOutA): the `_f` bridge variant captures
  EFLAGS with `pushfd`, so the port sees what the real OS leaves.

### Evidence

Catalog flags: 440 out (CF 406), 41 in, 2,386 DF-reliant / 7 `std`, 2 flags-after-import, 5
flags-after-indirect, "3 conditional reads of an undefined flag" of which 1 survives
disassembly (`0x521086`). `flag_exempt.json` present.

---

## 4. x87

### Decision

**Guest x87 state stays in the real FPU for the whole run.** Each x87 instruction becomes one
call to a generated **naked `__fastcall` helper** that executes exactly that instruction, with
the effective address computed in C and passed in `ecx`:

```c
x87_fild_m32(0x00603020u + ecx * 4u);   /* helper body: fild dword ptr [ecx]; ret */
x87_fmul_m64(0x006f29c4u);              /* fmul qword ptr [ecx]; ret              */
x87_fchs();                             /* fchs; ret                              */
```

Helpers are generated by `gp4re/lift/x87.py` into `build/lift/gen/x87_ops.c` (section
`.gp4x87`), encoded from *our own* ModRM with an `[ecx]` base — never copied from GP4 bytes
(I1). The compiled lifted C emits no float type and no FPU opcode (I3). The 80-bit stack is
shared by all lifted frames automatically, because it is the one real FPU; it survives calls
and bridges untouched (bridges and `E_` thunks never touch the FPU).

- **Control word** is the guest's: `fninit`/`fldcw`/`frstor`/`fldenv` execute via helpers.
  The core sets it at `0x527453` (`fninit; fnstcw [0x6f29a6]`, then derives `[0x6f29a4]`).
  **`[0x6f29a6]` is the normal word `0x037F`; `[0x6f29a4]` is the round-down word `0x077F`**
  (verified: `0x527464 and eax,0xf7ff; 0x527469 or eax,0x400; mov [0x6f29a4],ax`). Earlier
  docs that swapped these two are wrong.
- **Compare + `fnstsw` + `sahf`/`test ah,k` + `jcc`** sequences with no x87 op in between are
  fused into a status-word test.
- **Transcendentals** (`fsin` 34, `fcos` 32, `fsincos` 34, `fpatan` 75, `fptan` 14, `f2xm1`,
  `fyl2x`, `fprem`, `frndint`) run on the hardware, giving the same bits as the real game on
  the same CPU; inside Unicorn both the original and the lift run Unicorn's implementation, so
  T1L is self-consistent. Hardware truth is settled by the plan's capture lockstep, not by the
  oracle.
- **Debug canary.** `E_` thunks carry an `fnstenv` tag-word-depth check in debug builds.
  FIP/FDP/FOP hold helper addresses (CRT `fnsave`/`fnstenv` only, 2+2 sites); the lifter
  reports any guest read of them as a named oracle limitation.

**Policy from pure-c's measurements (adopted, not its architecture).** Soft-C x87 arithmetic
(add/sub/mul/div/sqrt/convert/compare/round) was measured bit-exact to hardware and to Unicorn
across 800k random cases over all 12 PC/RC words; but soft-C **transcendentals cannot be both
hardware-bit-exact and Unicorn-checkable** (Unicorn off by up to 2^11 ulp; hardware itself not
correctly-rounded and CPU-dependent). Therefore **mpmath is not an oracle, the real FPU is the
only x87 backend of the x86-32 build**, and soft-x87 is reserved for the later portable
backend (§13), where the transcendental contract downgrades to tick-hash identity with a
bounded, listed deviation.

### Evidence

`scan.json`: ~25k game x87 instructions, counts above. Catalog `fpu_control`: 81 `fldcw` (6 in
R1 at `0x411891`/`0x411a22`), 1 `fninit` (`0x527455`), `frstor`/`fldenv` library-only.
`include/gp4/x87.h` already executes the instruction for transcendentals via inline asm, so the
helper model is the project's existing fidelity principle. The compiled example proves the
emitted shape carries zero FPU opcodes while three x87 helper calls remain (dumpbin).

---

## 5. MMX / SSE / 3DNow (library code only)

### Decision

Same helper model as x87 (`gp4re/lift/simd.py` → `build/lift/gen/simd_ops.c`, section
`.gp4simd`): one naked helper per instruction, MM/XMM state in the real registers, `cpuid`
(17 sites) and `rdtsc` as host passthrough, `3DNow` emitted as a trap form (unreachable on
current CPUs, Unicorn-conform only). `/arch:IA32` guarantees the compiler never allocates XMM.

**Pure-c's "SIMD lifted as C on separate `c->xmm`" is rejected**: in the product build it would
break MMX's aliasing of the x87 register file (TOP/tags/`emms`), and C float code under
`/arch:IA32` emits x87 and clobbers the guest FPU (the judges' fatal finding against Plan 1).

### Evidence

Catalog `simd`: 143 functions, **all in R4** (D3DX/libpng/zlib): MMX 4,886, SSE 1,830, 3DNow
2,745; zero SIMD in game regions R1/R2/R3/R5. So this is confined to library code that rule 9
keeps lifted for good, and never touches the simulation.

---

## 6. Stack, call/ret, return-slot tricks, tails, mid-function entries

### Decision

- **The guest stack is the real, TEB-registered OS thread stack**, in the original's exact
  layout; lifted host frames live on a **per-thread side stack** (4 MB main, 1 MB others, with
  a guard page), switched only at native boundaries (§8). This is the central graft from
  structured: because the guest stack is a real TEB stack, native callees that register SEH
  internally pass `RtlDispatchException`'s `StackBase`/`StackLimit` check, `_chkstk` guard-page
  growth works, and native callees pop their own arguments — so **no argument count is ever
  needed** anywhere. (native-stack and pure-c's VirtualAlloc'd guest stacks sit outside the TEB
  limits and were shown fatal: `OutputDebugStringA`, called from WinMain `0x508740` and ~200
  R2/R5 functions, raises and catches `DBG_PRINTEXCEPTION_C` and would terminate the process.)
- **Stack contract.** Bytes below the live guest esp are dead — the oracle's existing rule.
  `lift report uninit-stack` lists any static read-before-write of a frame slot; those readers
  keep their callers exact.
- **call.** `PUSH32(<original return address>); s = esp; SPILL(); esp = L_<B>(c, esp);`. A
  **Returns-Normally (RN)** callee needs no check. A non-RN callee is followed by
  `if (!RETURNED(s, ret)) { esp = gp4l_resolve(c, esp, s, ret); if (c->ret_slot != s) return esp; }`
  — propagate the transfer up the host stack until the frame whose slot was consumed is
  reached. `RETURNED(s,ret)` is `c->ret_slot==s && c->ret_to==ret` (the pair, per §2).
- **ret.** `SPILL(); c->ret_slot = esp; c->ret_to = MEM32(esp); return esp + 4 + N;`. `ret N`
  adds N on the callee's own stack, so `ret`/`ret 4`/`ret 8`/`ret C` need no arg count.
- **Return-slot rewrites, verified present and handled by the (slot,ret) protocol:**
  - `0x43021c` (`push eax; …; pop eax; …; ret` returning to the grandparent via ret-with-delta
    at `0x430336`/`0x430338`): the parent sees a slot/ret mismatch and propagates; the
    grandparent matches.
  - `0x4319dd` (`popal; stc; ret`, 32-byte delta, entered by jmp after a far pushal): plain
    C-shape memory+register ops; correct because the bytes are simply at the address the
    original used.
  - `gp4l_resolve` also handles the 3 `push reg; ret` ret-dispatch sites (`0x5dd54e`,
    `0x5de036`, `0x5e1a98`) as indirect jumps, and the 90 pop-ret-slot / 10 popal-across-ret
    sites.
- **Tail jumps** (1,005 edges): `return L_<B>(c, esp);`. The **5 tail-call SCCs** —
  `{0x5330b0,0x533105}`, `{0x53310d,0x5331c3}`, `{0x540e8d,0x540ef2,0x540f1e}`,
  `{0x5410a7,0x54111e,0x541159,0x541163,0x54116d,0x541177}`,
  `{0x548a22,0x548a9e,0x548aa8}` (confirmed by Tarjan over the ledger tail edges; native-stack's
  "0 cycles" claim is false) — are each fused into **one** C function with a label per member,
  so the host stack does not grow per iteration. No trampoline needed.
- **Mid-function entries and shared tails.** Lifting is per-entry recursive descent, not
  bounded by ledger extents. 3,740 shared instructions (103 groups) are duplicated unless the
  shared head is itself an entry (then it is a tail call). 57 mid-instruction entries, the 112
  fall-throughs and 35 cross-entry conditional jumps resolve to real labels or entries.

### Evidence

Catalog stack events: pop-ret-slot 90, write-ret-slot 29, ret-with-delta 72, popal-across 10,
esp-load 70, ret-dispatch 3, mid-insn-entry 57; `0x4319dd` and `0x43021c` disassembled above.
Tail SCCs recomputed here from `edges`. Probe `results.txt`: a callback into the range on the
winmm thread fires 499–500/500, confirming the real-thread-stack model.

---

## 7. Indirect control flow and dispatch

### Decision

- **Jump tables** (350 jmp tables, ~2,497 targets; 3 live in data) become C `switch` with the
  original bound check; an unbounded table's `default` calls `gp4l_ijmp`. The writable R1
  table `0x601270` and the run-time call table `0x817270` are switches over their contents plus
  a dynamic `default`.
- **One dispatcher keyed on the guest address.** `gp4l_icall`/`gp4l_ijmp` index a `uint16`
  table over the code range (`0x401000–0x5f0000`, 3.96 MB) to the generic entry `C_<A>`; a
  landing label of an active frame goes to `gp4l_land_go`; a native target (IAT value, COM
  vtable slot, `GetProcAddress` result) goes to `gp4l_ncall_at`. A miss is a fatal
  dispatcher-miss report (I1) — the catalog then adds the entry and the TU regenerates. The
  table is the fast path; the VEH (§8) is only the catch-all for a stray OS-driven fetch.
- **Code pointers in data (4,636 slots) and code immediates (1,037) keep their original guest
  values** (I5). A `call [reg+disp]` (3,262 vtable sites) loads the guest address and
  dispatches; native COM objects have native vtables and take the native path automatically.
  `call [IAT]` (1,486) and `mov esi,[IAT]; call esi` (769) are statically native.
- Devirtualisation of hot monomorphic sites is a later, profile-gated, performance-only step.

### Evidence

Catalog indirect sites (7,585): vtable 3,262, import 1,486, import-reg 769, reg 1,299,
global-ptr 67/68, jump-table 350, ret-dispatch 3; dispatcher must map 3,248 targets
(entry 2,999, internal 245). Probe Q1: a C function pointer redirected into the NOACCESS range
works at 6–8 µs/call — correct but ~1000× a normal indirect call, hence the table is primary
and the VEH is the catch-all.

---

## 8. Imports, callbacks, COM (no argument counts anywhere)

### Decision

- **243 of 246 import slots bind to the real exports** (I2): `d3d8`/`dinput8`/`dsound`/
  `ole32`/`winmm`/`gdi32`/`user32`/`advapi32`/`wsock32` directly, `binkw32.dll` from the user's
  install. The IAT lives at `0x5f0000–0x5f0408` in `.rdata` and is filled at start-up by name
  or ordinal. **This range is READABLE, never inside the NOACCESS code range** — fixing
  pure-c's fatal overlap that would have faulted every `call [IAT]`.
- **Lifted → native** (`gp4l_ncall_at`, naked): set real `esp = guest esp + 4` so the native
  call's return address overwrites the guest return slot, load GPRs from `*c`, `call fn`, store
  `eax/ecx/edx` (and EFLAGS in the `_f` variant) back, restore the overwritten return slot, and
  return the post-call esp. Because esp is the real guest stack, cdecl/stdcall/thiscall all
  work with **no arg count** (stdcall's `ret N` adjusts the real esp). `ecx/edx/EFLAGS` are
  treated as clobbered across native calls; a scan confirmed only a handful of import sites read
  `ecx/edx` before writing, each after a function that preserves them.
- **Native → lifted** uses a per-entry stub that **does not clobber any guest register**:

  ```asm
  E_<A>:  push  offset C_<A>          ; a code pointer: touches no GPR, only esp (+4)
          jmp   gp4l_enter_native     ; shared; naked
  ```

  `gp4l_enter_native` captures `eax..edi` and EFLAGS into the thread's `Cpu` (guest esp = real
  esp + 4, undoing the push), switches to the side stack, calls `C_<A>(c, esp)`, restores
  registers/flags and `jmp [c->ret_to]`. **This is the fix for the structured design's
  `mov edx, C_<A>` clobber**, which corrupted `edx` before capture and broke every edx-input
  regs/fastcall entry; `push imm32` is the correct zero-clobber encoding.
- **OS callbacks** (`WndProc` via `RegisterClassExA` at `0x5090a0`/`0x5a8707`; the winmm timer
  `0x50a190` via `timeSetEvent` at `0x50a0c0`; `EnumSystemLocalesA` ×3; `SetUnhandledException
  Filter`; `dsound #2`; DirectInput `Enum*`; DirectPlay handlers) receive the **unchanged**
  guest code address. When the OS calls it, the fetch faults on NOACCESS; the first-registered
  VEH (`port/rt/veh.cpp`), keyed on `ExceptionAddress` (not fault kind — the probe shows the
  kind differs with DEP), sets `Eip = E_<A>`. So no registration-site immediate is rewritten
  (native-stack's rewrite was a guest-visible deviation) and `GetWindowLongA(GWL_WNDPROC)`
  reads back the original value.
- **COM** works both directions with no interface list: guest → native through native vtables
  via `gp4l_ncall_at`; native → guest through the VEH redirect. `gp4re/com.py` models are
  oracle-only.
- **Three imports bound to guest-runtime functions — a disclosed user decision (§"open
  questions"):** `RaiseException` (`0x5e1147`,`0x5ec76a`) and `RtlUnwind` (`0x5ec516`) act on
  the virtual guest SEH chain (§9); **`IsBadCodePtr`** (IAT `0x5f0150`, called from CRT EH at
  `0x5e9579` ← `0x5dfd3e`/`0x5dfbe3`/`0x5e94dd`) would otherwise report every lifted funclet
  address in the NOACCESS range as bad and make the guest EH runtime terminate on the first
  unwind. native-stack and pure-c miss this entirely.

### Evidence

PE imports: 12 DLLs (not the "16" one judge flagged), 246 symbols; `d3d8` 1, `dinput8` 1,
`dsound` 2, `binkw32` 11, `wsock32` 4, `ole32` 3; **no `CreateThread`, no `AddVectoredException
Handler`, no `VirtualProtect`** imported. IAT `0x5f0000–0x5f0400`. `IsBadCodePtr` disassembly
and CRT-EH caller chain verified above. Probe Q2/Q3: the OS SEH dispatcher refuses a handler
inside the NOACCESS range, so the guest SEH chain must be virtual (§9).

---

## 9. SEH, C++ EH, setjmp-style landings

### Decision

- **Virtual guest SEH.** Each thread has a guest TIB page (`c->fs_base`): `[0]` ExceptionList,
  `[4]/[8]` stack bounds copied from the real TEB, `[0x18]` self. Lifted `fs:[k]` →
  `MEM32(c->fs_base+k)`; only `fs:[0]` occurs. Guest SEH records never enter the real TEB chain
  (the OS rejects NOACCESS handlers — probe-confirmed).
- **v0 (to boot):** the `RaiseException` binding and any fault in lifted code print a guest
  backtrace and terminate. The only throwers on the boot/sim path are CRT STL errors and
  `_87except` (masked under CW `0x037F`), so fatal-v0 is safe to boot and race.
- **v1 (after coverage shows a handler runs):** `gp4l_guest_dispatch`/`gp4l_guest_unwind` walk
  the guest chain and call handlers through `C_<handler>` with a guest `EXCEPTION_RECORD`/
  `CONTEXT`. The 185 C++-EH frame set-ups (shared frame handler `0x5dab74`), 595 unwind
  funclets, 20 filters and 35 handlers are C-shape entries; `__except`/catch continuations
  register as landings.
- **The three setjmp-style landings** are host-stack `gp4l_land_set`/`gp4l_land_go` (save/restore
  host callee-saved regs, host esp, real `fs:[0]`, `host_sp`), so they cross readable C frames
  safely:
  - `0x53740d`: `pushal; mov [0x8334d3],esp; mov [0x8334d7],0x53742d`. The store of a same-
    function label to a global emits `if (gp4l_land_set(c,&lnd,0x53742d)) goto L_0053742d;`. The
    **7** `jmp [0x8334d7]` sites (`0x531fd2,0x533663,0x5378ad,0x537a39,0x537a99,0x538297,
    0x54c2f8`) dispatch to it; the guest then does `mov esp,[0x8334d3]` itself.
  - `0x54bd3d`: saves esp at `[0x8334db]`, resume label `0x54bdbe` in `[0x8334df]`; restored at
    `0x54bdbe`. Same pattern.
  - `0x512240` (`cld; mov [0x88f5f4],esp`): its restore sites unwind via the `(slot,ret)`
    propagation of §6; no explicit landing needed.

A `bindcheck` rule keeps lifted any readable candidate that lies on a return-to-ancestor /
landing path, because readable frames cannot propagate `(slot,ret)`.

### Evidence

Byte-scan of `.text` confirms the landing globals and exactly the 7 `jmp [0x8334d7]` sites, the
2 `0x8334db` sites and the 2 `0x8334d3` sites; catalog SEH: 210 `fs:[0]` links (185 C++ EH,
1 SEH3), funclets unwind 595 / seh_filter 20 / seh_handler 35 / catch 0.

---

## 10. Threads

### Decision

The first entry on any OS thread (an `E_` or a VEH redirect) finds the TLS slot empty and
lazily allocates its `Cpu`, side stack and guest TIB. GP4 imports no `CreateThread`; the only
extra thread is the winmm timer callback (`0x50a190 = call 0x54e757; ret 0x14`), plus any
DirectPlay worker. x87/SIMD need nothing — it is the real per-thread hardware state. The 9
globals the timer closure `{0x50a190, 0x509fa0, 0x54e757}` shares with other code —
`0x7a9470, 0x7a9476, 0x7a9478, 0x7aafff, 0x7ab003, 0x81e5bc, 0x83000c, 0x838e74, 0xb1d3dc` —
are read through `VMEM*` (volatile) at every absolute reference, so MSVC cannot hoist a polling
loop. Original data races are reproduced, not fixed. A readable function that polls one of these
in a call-free loop stays lifted (rule 7 bans `volatile` in reconstructions) until a lead-
approved accessor exists.

### Evidence

Import list has no `CreateThread`; timer closure and its 9 shared globals from `edges`/
`func_globals`.

---

## 11. Readable interop and the per-address switch

### Decision

Each entry `A` has three link symbols, each defaulting via `#pragma comment(linker,
"/alternatename:…")` to its lifted definition:

- `L_<A>` (C-shape ABI; later also `F_<A>` typed) — direct calls from lifted code, zero
  overhead;
- `C_<A>` (generic `Cpu*,esp`) — the dispatcher, landings, SEH;
- `E_<A>` (native machine ABI) — readable code, OS callbacks, and T1L.

**Binding `A` to readable** regenerates one TU, `build/lift/gen/bind.c` (from `bind.json`), and
relinks; no lifted TU changes. `bind.c` defines `L_/C_<A>` as bridges to the readable `FUN_<A>`
and points `E_<A>`'s dispatcher slot at the readable impl (C conventions) or at its **static**
regs thunk (regs convention — the `hook/src/adapter.cpp` `make_regs_thunk` logic compiled
statically, no RWX `VirtualAlloc`), already unit-tested by `tests/native/test_adapter.cpp`.

- **Readable → anything:** a lead edit adds `GP4_PORT` mode to `include/gp4/gp4.h` so
  `gp4::cdecl_/stdcall_/thiscall_<A,R>` and `gp4::call_regs` resolve through
  `gp4_port_entry(A)` (two loads from the dispatcher index) → `E_<A>` or the bound readable
  impl. `GP4_GLOBAL`/`GP4_IAT` are unchanged because guest data and the IAT sit at their
  original addresses. The 4,916 accepted reconstructions already call callees by original
  address through these templates, so only the resolution target changes; the mechanism is
  symmetric (readable calls lifted and lifted calls readable).
- **Dev flavour:** `GP4L_BIND=table` routes every cross-entry lifted call through a slot table,
  and `port.ini [use] 0x…=lifted|readable` flips any address at start-up for bisection without
  relinking.
- **`lift bindcheck`** gates a readable binding and names its reason: (1) accepted T1/T1r and
  passes T2L in situ; (2) x87 peak-depth ≤ 8 (readable callee's static peak plus live depth at
  A's call sites — asm callers keep st values across calls at ~43 R1, ~893 R2, ~191 R5 sites);
  (3) no NL callee whose landing lies outside it; (4) no timer-shared-global polling loop;
  (5) signature equals the T-signature, or the regs outputs cover `OUT_LIVE(A)`.

### Evidence

`include/gp4/gp4.h` registry + `gp4::cdecl_/call_regs`; `hook/src/adapter.cpp` reused; accepted
specs by convention (`m_specs.py`): regs 3,935, cdecl 503, thiscall 480, stdcall 91, fastcall 1.

---

## 12. Verification: tiers L0 / T1L (iso + conform) and the lift path

### Decision

**Reuse `gp4re/emu.py` unchanged in substance (~40 lines added).** A lifted function is entered
from every spec convention through `E_<A>`, which is machine-ABI-identical to the original, so
the oracle runs the lift exactly as it runs the original: same generated case, same absolute
stack addresses, same `m.call(...)`, same comparison of GPRs, flags, `st_extended`, caller
stack, x87 depth/CW, dirty pages and the stub log — with **no `gp4::Regs*` block and no
16-byte stack shift** that the current regs path carries (`stack = pack(REGS_ADDR)+stack_o`,
`esp_at = entry_esp-4`). emu.py changes: read a `.gp4lift` registry (same 16-byte record,
`spec` copied from the accepted record), an `Impl.kind=="lifted"` branch taking the original-
style run/compare for all conventions, excluding the DLL's `.gp4lrt` private section (side
stack, static Cpu, guest TIB) from `compare_pages`, and an optional `compare_mask`.

**Tiers:**

| Tier | What runs | Proves |
|---|---|---|
| **L0 lift conform** | each of the ~626 forms × up to 8 real instances × 512 random states (GPRs, all flags, DF, x87 depth 0–8 with specials, 4 CWs, MXCSR variants, memory operands into scratch) vs Unicorn | the per-instruction lifter is correct, independent of any spec |
| **T1L-iso** (`GP4L_ISO=1`) | the lifted function with its *direct callees executed as original code in Unicorn* (`gp4l_ncall_regs`), under the function's accepted spec, full comparison | the body is correct in isolation — localises a bug to one function |
| **T1L-linked** | callees resolved as in the port (lifted, or readable where bound), compared under `compare_mask = OUT_LIVE(A) ∪ spec memory/stack outputs`; memory/stack/x87 always full | composition: summaries, bindings, bridges, dispatcher |
| **TC / TG / T2L** (plan) | native lockstep on captures, per tick and game-scale; per-address readable/lifted bisection in situ | whole-game and hybrid parity on the user's CPU |

The 4,916 earned specs become lifter evidence at zero authoring cost. Transcendental sites use
the hardware helper in the oracle build too (so lift and original both run Unicorn's x87).
Results go to a separate `lift_status` table and `progress/lift_report.json`; never counted as
readable (I6). Targets: ≥99.5% of the 1,860 R1 specs at M2, ≥99.8% of the 4,916 by M4, each
failure named (lifter bug fixed, or a documented oracle limitation — FIP/FDP, the one
hardware-defined flag).

**The honest verifiability gap (all three designs share it; stated, with a mitigation).** T1L
proves only the ~4,916 functions that already have accepted specs. The ~6,700 functions that
ship lifted without a spec get only L0 conform + game-scale lockstep. Mitigation on the backlog:
`gp4re lift autospec` derives a provisional spec from the lifter's own IN/WRITE/OUT_LIVE
summary and exercises it with **captured real entry state** (the plan's capture oracle), giving
each such function per-function evidence short of a hand-authored spec. This is explicitly a
later task, not a boot blocker.

### Evidence

emu.py `differential`/`Machine.call`/`compare_pages`/`read_registry` read; the regs path's
`REGS_ADDR`+offset confirmed at emu.py ~1205; `flag_exempt.json` present; forms count 626/635
(catalog).

---

## 13. Codegen, build, performance, portability

**Codegen.** Recursive-descent emitter per entry → C (`/TC`, no EH/mangling), ~160 content-
hashed TUs under `build/lift/gen/` (git-ignored), one TU per ~16 KB of entry address plus the
fused tail SCCs. Each TU header carries the lifter version + an input hash; only changed TUs
recompile. `#line <guest-address> "GP4.exe"` on each instruction so a debugger and the
disassembly map host code to guest addresses (verified: guest addresses appear in the compiled
object's CodeView line table). `/arch:IA32 /O2 /MP` (`/O1` for outliers; `#pragma optimize`
for the 3 functions > 2,000 instructions). Build gates: the no-float grep, the dumpbin
FPU/SIMD gate, `.text` at `0xb52000`, zero unresolved `L_/C_/E_` symbols.

**Build size / time.** ~573k unique instructions → ~0.8 M lines, ~8 MB of objects, a
10–15 MB exe plus the 7.3 MB file-backed guest-layout sections. Measured MSVC throughput
~9k guest-insn/s/core (~16–46k lines/s); a full `/MP` rebuild is well under 2 minutes, a
one-function change recompiles one TU.

**Address space** (reserve-probe option (b), **200/200** vs the launcher's 0/20 under a 2 MB
stack): link `gp4port.exe` `/BASE:0x400000 /FIXED /NXCOMPAT` (no `/DYNAMICBASE`, no LAA) with a
generated COFF object `gp4_guest_layout.obj` first on the link line — sections `.g_text`
(0x401000, zero, → NOACCESS at start), `.g_rdat` (0x5f0000, generated `.rdata` incl. the IAT,
READONLY after fill), `.g_data` (0x601000, generated `.data`), `.g_dat1`, `.g_rsrc`, `.g_stxt`
(→ NOACCESS) — the port's own `.text` at `0xb52000`. The kernel maps the image at 0x400000
before the PEB/heap/stacks exist, so the range is owned from process creation and `hInstance ==
0x400000` as in GP4; no launcher. `DllCharacteristics 0x0` (DEP off, no ASLR), characteristics
`0x10f` (relocs stripped) match the original. The port installs as `GP4.exe` in its own runtime
dir; its `.rsrc` is generated from GP4's so `FindResource`/`LoadIcon` with hInstance 0x400000
work. **`.text`-resident data** (292 reads: 274 switch-table indexed, 18 data; 220 immediates)
is handled two ways and **the arith immediates are never relocated**: table runs proven by
dataflow to be address-used are copied to a port constant section and their references rewritten
through one layout-preserving `TD(a)`; the 135 arith + 6 mid-insn immediates that are plain
numbers (`cmp eax,0x5b8d80` = 6,000,000 at `0x4099a4`; `mov esi,0x52a90d` is a real pointer and
*is* relocated) are left as literals. The user-approved alternative is to commit those specific
table runs READONLY at their original VAs, leaving the rest of the range NOACCESS (an open
question, because the range is then not uniformly NOACCESS).

**Performance.** Memory/registers cost nothing; fused flags cost nothing; one `call`/`ret`
(~2–4 cycles, measured ~1 ns) per x87 instruction; one `(slot,ret)` compare only at non-RN call
sites; indirect call = two loads; native bridge ~20–30 cycles; VEH callback ~6–8 µs but at
WndProc/timer rates (~1 k/s) it is ~0.2–0.5% of a core. Expected ~1.5–3× the original's
per-instruction cost on hardware with >10× its headroom (GP4 targeted ~1 GHz, one sim step per
frame). Gate at M5: `gp4port --bench` on captured ticks must sustain the step rate with ≥4×
margin; if missed, devirtualise hot sites, then promote hot functions to T-shape.

**Portability (x64/ARM, later).** The emitted C already uses `uint32_t` guest state through
`MEM*`/`GP4_MEM_BASE`. A backend swap provides (a) non-zero `GP4_MEM_BASE` + a 32-bit guest heap
window, (b) `port/rt/soft/x87_soft.c` (extF80 honouring PC/RC) and soft-SIMD under the same
helper names, (c) portable bridge/landings (explicit guest-stack arena, setjmp landings). The
gate is per-tick hash identity with the x86-32 reference; off-x86 transcendentals carry the
bounded, listed deviation of §4. This is a backend swap, not a re-lift, and not a translation
layer (native imports are source-level rewrites on the plan's schedule).

---

## Worked example — `0x00416708` (R1, 13 instructions, x87 loop + pushal/popal + reg-interface callee)

Accepted readable `src/gp4/c/0041/00416708.cpp`; spec `regs() -> (cf, pf, af, zf, sf, of);
globals=fuzz:i32+layout=state_00416708`. Disassembly (capstone over `gp4_binary()`):

```
0x416708  pushal
0x416709  mov ebx, 0x6380d8
0x41670e  mov ecx, 0
0x416713  fild dword ptr [ecx*4 + 0x603020]      ; loop head
0x41671a  fmul qword ptr [0x6f29c4]
0x416720  fchs
0x416722  call 0x411922        ; regs(ecx:u32[0..3], st0:f64) -> (eax,edx,flags); IN{ecx,st0}; RN
0x416727  inc ecx
0x416728  add ebx, 0x300
0x41672e  cmp ebx, 0x638cd8
0x416734  jne 0x416713
0x416736  popal
0x416737  ret
```

Emitted C (actually compiled; see below). `pushal`/`popal` are literal `MEM32` stores/loads on
the guest stack, with the saved-esp slot skipped on `popal` exactly as hardware does; `fild`/
`fmul`/`fchs` are helper calls on the real FPU so st0 stays live across the call; the call
pushes the real return dword, spills, calls `L_00411922`, and checks `(slot,ret)`; `inc`/`add`
emit no flag code (dead); `cmp;jne` fuse; the cmp's flags are set into the lazy record at both
exit edges (live-out per the spec); `ret` returns the dword popped.

```c
#include "gp4l.h"
GP4L_DECL(00411922);   /* regs(ecx:u32[0..3], st0:f64) -> (eax, edx, flags); lifted or bound */

/* 0x00416708 R1 FUN_00416708 [accepted T1]  spec: regs() -> (cf,pf,af,zf,sf,of); layout=state_00416708 */
GP4L_DEF(00416708)
{
    uint32_t eax = c->eax, ecx = c->ecx, edx = c->edx, ebx = c->ebx;
    uint32_t ebp = c->ebp, esi = c->esi, edi = c->edi;
    uint32_t s;
    /* 0x416708 pushal */
    MEM32(esp-4)=eax; MEM32(esp-8)=ecx; MEM32(esp-12)=edx; MEM32(esp-16)=ebx;
    MEM32(esp-20)=esp; MEM32(esp-24)=ebp; MEM32(esp-28)=esi; MEM32(esp-32)=edi; esp -= 32;
    ebx = 0x006380d8u;                                   /* 0x416709 */
    ecx = 0x00000000u;                                   /* 0x41670e */
L_00416713:
    x87_fild_m32(0x00603020u + ecx * 4u);                /* 0x416713 helper: fild dword [ecx]; ret */
    x87_fmul_m64(0x006f29c4u);                           /* 0x41671a */
    x87_fchs();                                          /* 0x416720 */
    esp -= 4; MEM32(esp) = 0x00416727u; s = esp;         /* 0x416722 push return addr */
    SPILL();
    esp = L_00411922(c, esp);                            /* RN: no propagation needed, but guarded: */
    if (!RETURNED(s, 0x00416727u)) {                     /* return-slot trick / jump / landing */
        esp = gp4l_resolve(c, esp, s, 0x00416727u);
        if (c->ret_slot != s) return esp;                /* an ancestor's slot was consumed */
    }
    FILL();
    ecx += 1u;                                           /* 0x416727 inc  (flags dead) */
    ebx += 0x00000300u;                                  /* 0x416728 add  (flags dead) */
    if (ebx != 0x00638cd8u) { CC_SET(CC_SUB32, ebx, 0x00638cd8u); goto L_00416713; }  /* 0x41672e/34 fused */
    CC_SET(CC_SUB32, ebx, 0x00638cd8u);                  /* live-out flags at the ret boundary */
    edi=MEM32(esp); esi=MEM32(esp+4); ebp=MEM32(esp+8);  /* 0x416736 popal (+12 skipped) */
    ebx=MEM32(esp+16); edx=MEM32(esp+20); ecx=MEM32(esp+24); eax=MEM32(esp+28); esp += 32;
    SPILL();
    c->ret_slot = esp; c->ret_to = MEM32(esp);           /* 0x416737 ret */
    return esp + 4;
}
```

Compiled MSVC `/O2 /arch:IA32 /TC`: **131 host instructions, 0 x87/MMX/SSE opcodes**
(dumpbin `/disasm`). `c` is held in `esi`; the three `x87_*` calls and `L_00411922` are the
only calls; `/alternatename:@L_00416708@8=@L_00416708_lift@8` is emitted; guest addresses
`0x416709..0x416737` appear in the object's CodeView line table. Full source and object:
`build/research/lift_design/synth/example/`.

T1L: the record `{0x416708, E_00416708, "<spec>"}` goes to the oracle, which runs the original
and then `E_00416708` the same way. Compared: all 7 GPRs; ZF=PF=1 from the lazy SUB32 record;
dirty pages at `0x601510 + 0x158·k` written by `0x411922`; the stub log; x87 depth 0 and CW; the
caller stack. In iso mode `L_00411922` runs as original code in Unicorn; in linked mode it runs
the lifted callee and `compare_mask` drops the flags (dead at every caller).

---

## File layout

```
gp4re/lift/            catalog.py (exists), decode.py, cfg.py, stack.py, dataflow.py, conv.py,
                       x87.py, simd.py, emit.py, gdata.py, rsrc.py, bind.py, build.py,
                       conform.py, regress.py, autospec.py, draft.py, report.py
port/rt/               cpu.h, flags_lazy.h, bridge.c, dispatch.c, veh.c, seh.c, landing.c,
                       thread.c, start.c, x87_hw.asm (naked helpers), gp4_rt_port.cpp,
                       adapter_static.cpp, trace.cpp
port/rt/soft/          x87_soft.c, simd_soft.c            (portable backend, later)
port/plat/             iat.c (binds 243 real exports + the 3 runtime functions)
build/lift/gen/        tu_NNN.c, x87_ops.c, simd_ops.c, entries.c, bind.c, bind.json,
                       shapes.json, gp4_guest_layout.obj, gp4.res   (ALL git-ignored)
tests/native/          test_lift_bridge.cpp, test_lift_flags.cpp, test_libdispatch.cpp
                       (existing: test_adapter.cpp, test_flags.cpp)
emu.py                 +~40 lines: .gp4lift registry, lifted-kind compare path, .gp4lrt exclude
state/gp4re.sqlite     + table lift_status (lead-only, separate from the readable ledger)
progress/              lift_report.json
```

---

## First two weeks — ordered task list (each one session, each with a concrete check)

1. **`gp4re/lift/conv.py` + `gp4re lift shapes`** → `shapes.json` (per entry: RN/NL, IN/WRITE/
   OUT_LIVE, x87 depth in/out, stack-resolved?). *Check:* deterministic hash on re-run; the RN
   set agrees with the catalog hard-cases (every pop-ret-slot/ret-dispatch/esp-load entry is
   NL); flag OUT_LIVE ⊇ catalog's 440 out / 41 in.
2. **`port/rt/cpu.h` + `flags_lazy.h`** (C-shape only, no T-shape) and **`tests/native/
   test_lift_flags.cpp`**. *Check:* lazy record materialises to the same EFLAGS as `pushfd` for
   all 64 arithmetic-flag combinations, on the user's CPU and inside Unicorn.
3. **`x87.py` helper generator → `x87_ops.c` + `port/rt/x87_hw.asm`.** *Check:* `dumpbin` shows
   the helper module contains the FPU opcodes and nothing else; a 20-instruction hand test gives
   bit-identical FNSAVE images vs inline asm.
4. **`port/rt/bridge.c` (`gp4l_ncall_at`, `gp4l_enter_native` with the `push imm32` entry) +
   `dispatch.c` + `test_lift_bridge.cpp`.** *Check:* an 8-deep 80-bit x87 stack survives
   `E_`→lifted→`ncall`; 4-deep native/lifted nesting reuses the side stack; a stdcall `ret N`
   leaves esp correct; **edx input survives the `E_` entry** (the clobber regression test).
5. **`decode.py` + `cfg.py` + `emit.py` for the 174 R1 forms covering 99% of R1.** *Check:*
   R1's 99% compiles; the `0x416708` example reproduces (0 FP opcodes).
6. **`gp4l_resolve` + the 5 fused tail SCCs + landings (`landing.c`).** *Check:* a unit test
   drives `0x43021c`-style return-to-grandparent and a `0x53740d`-style landing; host stack does
   not grow across 10^6 tail-SCC iterations.
7. **emu.py `.gp4lift` path (~40 lines) + `conform.py` (L0) for the R1 forms.** *Check:* L0
   passes 100% of the 174 R1-99% forms × 8 instances × 512 states vs Unicorn.
8. **`regress.py` (build-once, parallel pool) + T1L-iso over R1.** *Check:* ≥99.5% of the 1,860
   R1 specs pass T1L-iso; every failure named to a form or a documented limitation.
9. **`build.py` gates** (no-float grep, `dumpbin /disasm` FPU/SIMD, `/headers` `.text`@0xb52000,
   unresolved-symbol count) wired into `regress`. *Check:* a deliberately FP-emitting TU fails
   the gate.
10. **`gdata.py` (COFF guest layout) + a `start.c` skeleton that reserves the range** and a
    `dumpbin /headers` assertion harness built on `reserve_probe.py`'s `parse_headers`. *Check:*
    a stub exe links `/BASE:0x400000 /FIXED` with `.text` at `0xb52000` and the guest sections
    at their original VAs.
11. **`emit.py` for all 309 R1 forms + T1L-iso over all of R1.** *Check:* 100% of the 309 R1
    forms at L0; R1 T1L-iso ≥99.5%.
12. **`conv.py` cross-check report** against the compiled-convention specs and the hard-cases,
    and a first `autospec.py` draft for 20 spec-less R1 functions fed with generated state.
    *Check:* every disagreement with an accepted spec's convention/ret_pop is listed; autospec
    specs pass T1L-iso on the valid cases.

---

## Open questions for the user

1. **Three OS imports bound to guest-runtime functions** — `RaiseException`, `RtlUnwind`,
   `IsBadCodePtr` (§8/§9). They act on state the port virtualised; without them, guest SEH/C++
   EH is fatal-only (v0). Approve, or require a different mechanism? (`IsBadCodePtr` is the one
   that actually gates EH v1: it reports every NOACCESS code address as bad.)
2. **`.text`-resident data tables** (§1/§13). Default: relocate the dataflow-proven table runs
   into a port constant section (`TD(a)`), leaving the arith immediates as literals. Alternative:
   commit those specific runs READONLY at their original VAs so pointer values are unchanged —
   but then the code range is not uniformly NOACCESS. Which?
3. **VEH fault redirect for OS→guest callbacks** (§8) vs generated trampolines inside the code
   range. The redirect needs no pointer changes and no import interception, at ~6–8 µs/call;
   trampolines would be faster but place a few bytes of our code at guest addresses. Default is
   the redirect; confirm, or approve trampolines as a fallback for a hot callback.
4. **T-shape timing.** Default: ship C-shape everywhere to boot, add the typed shape later as a
   proven readability/performance pass so the interprocedural prover is off the critical path.
   Confirm, or prioritise typed signatures earlier for readability.
5. **The spec-less backlog** (~6,700 functions; §12). Accept `autospec` + captured-state
   evidence + game-scale lockstep as sufficient for lifted functions that will later be
   replaced, or require a hand-authored spec before any such function may ship?
