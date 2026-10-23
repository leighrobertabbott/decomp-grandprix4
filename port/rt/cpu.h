/* port/rt/cpu.h - guest CPU state and the lifted C-shape ABI (docs/LIFT_DESIGN.md section 2).
 *
 * Float-free C, usable from C (/TC) and C++. Generated lifted TUs, the runtime (port/rt/*.c) and
 * the native tests include it; nothing here may introduce a float type, an FPU/SIMD intrinsic
 * or `volatile` (invariant I3: the guest x87/MMX/SSE state lives in the real registers and is
 * only touched by the generated helper module).
 *
 *   uint32_t __fastcall L_<A>(Cpu* c, uint32_t esp);   returns the guest esp after the body
 *
 * GPRs are C locals inside a lifted body (FILL on entry, SPILL at call boundaries, exits and
 * faults); *c is authoritative only at those boundaries. The arithmetic flags of the last
 * producer before a boundary are the lazy record (cc_op, cc_a, cc_b) of port/rt/flags_lazy.h.
 */
#ifndef GP4_PORT_RT_CPU_H
#define GP4_PORT_RT_CPU_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct gp4l_land;   /* innermost active non-local landing (port/rt/landing.c, section 9) */

typedef struct Cpu {
    uint32_t eax, ecx, edx, ebx, esp, ebp, esi, edi;  /* x86 order; esp valid at native boundaries */
    uint32_t eflags;              /* non-arithmetic bits; arith bits live iff cc_op == CC_NONE */
    uint32_t cc_op, cc_a, cc_b;   /* lazy arithmetic flags of the last producer (QEMU-style)   */
    uint32_t df;                  /* direction flag 0/1                                         */
    uint32_t ret_to;              /* value the last guest `ret` popped, or an indirect target   */
    uint32_t ret_slot;            /* guest stack address of that slot: identifies WHICH frame   */
    uint32_t fs_base;             /* this thread's virtual guest TIB (section 9)                */
    uint32_t host_sp;             /* side-stack resume point for native->lifted entry           */
    struct gp4l_land* land;       /* innermost active non-local landing (section 9)             */
} Cpu;                            /* thread-local; one per OS thread, lazily created            */

/* Field offsets, for the naked bridges (port/rt/bridge.c, x87_hw.asm) and the oracle, which
 * address the struct from assembly. Checked below; any edit to the struct must keep them. */
#define GP4L_CPU_EAX      0x00
#define GP4L_CPU_ECX      0x04
#define GP4L_CPU_EDX      0x08
#define GP4L_CPU_EBX      0x0c
#define GP4L_CPU_ESP      0x10
#define GP4L_CPU_EBP      0x14
#define GP4L_CPU_ESI      0x18
#define GP4L_CPU_EDI      0x1c
#define GP4L_CPU_EFLAGS   0x20
#define GP4L_CPU_CC_OP    0x24
#define GP4L_CPU_CC_A     0x28
#define GP4L_CPU_CC_B     0x2c
#define GP4L_CPU_DF       0x30
#define GP4L_CPU_RET_TO   0x34
#define GP4L_CPU_RET_SLOT 0x38
#define GP4L_CPU_FS_BASE  0x3c
#define GP4L_CPU_HOST_SP  0x40
#define GP4L_CPU_LAND     0x44
#define GP4L_CPU_SIZE_X86 0x48   /* sizeof(Cpu) on x86-32 (land is a 4-byte pointer there) */

/* Compile-time checks that work in C89/C99 and C++ alike (a negative array size fails). */
#define GP4L_STATIC_CHECK(name, cond) typedef char gp4l_check_##name[(cond) ? 1 : -1]
GP4L_STATIC_CHECK(cpu_eax, offsetof(Cpu, eax) == GP4L_CPU_EAX);
GP4L_STATIC_CHECK(cpu_ecx, offsetof(Cpu, ecx) == GP4L_CPU_ECX);
GP4L_STATIC_CHECK(cpu_edx, offsetof(Cpu, edx) == GP4L_CPU_EDX);
GP4L_STATIC_CHECK(cpu_ebx, offsetof(Cpu, ebx) == GP4L_CPU_EBX);
GP4L_STATIC_CHECK(cpu_esp, offsetof(Cpu, esp) == GP4L_CPU_ESP);
GP4L_STATIC_CHECK(cpu_ebp, offsetof(Cpu, ebp) == GP4L_CPU_EBP);
GP4L_STATIC_CHECK(cpu_esi, offsetof(Cpu, esi) == GP4L_CPU_ESI);
GP4L_STATIC_CHECK(cpu_edi, offsetof(Cpu, edi) == GP4L_CPU_EDI);
GP4L_STATIC_CHECK(cpu_eflags, offsetof(Cpu, eflags) == GP4L_CPU_EFLAGS);
GP4L_STATIC_CHECK(cpu_cc_op, offsetof(Cpu, cc_op) == GP4L_CPU_CC_OP);
GP4L_STATIC_CHECK(cpu_cc_a, offsetof(Cpu, cc_a) == GP4L_CPU_CC_A);
GP4L_STATIC_CHECK(cpu_cc_b, offsetof(Cpu, cc_b) == GP4L_CPU_CC_B);
GP4L_STATIC_CHECK(cpu_df, offsetof(Cpu, df) == GP4L_CPU_DF);
GP4L_STATIC_CHECK(cpu_ret_to, offsetof(Cpu, ret_to) == GP4L_CPU_RET_TO);
GP4L_STATIC_CHECK(cpu_ret_slot, offsetof(Cpu, ret_slot) == GP4L_CPU_RET_SLOT);
GP4L_STATIC_CHECK(cpu_fs_base, offsetof(Cpu, fs_base) == GP4L_CPU_FS_BASE);
GP4L_STATIC_CHECK(cpu_host_sp, offsetof(Cpu, host_sp) == GP4L_CPU_HOST_SP);
GP4L_STATIC_CHECK(cpu_land, offsetof(Cpu, land) == GP4L_CPU_LAND);
#if defined(_M_IX86) || defined(__i386__)
GP4L_STATIC_CHECK(cpu_size, sizeof(Cpu) == GP4L_CPU_SIZE_X86);
#endif

/* EFLAGS bits. GP4L_ARITH is the six arithmetic (status) flags the lazy record covers; DF is
 * kept separately in c->df; every other bit (bit 1, IF, ...) lives only in c->eflags. */
#define GP4L_CF    0x00000001u
#define GP4L_PF    0x00000004u
#define GP4L_AF    0x00000010u
#define GP4L_ZF    0x00000040u
#define GP4L_SF    0x00000080u
#define GP4L_TF    0x00000100u
#define GP4L_IF    0x00000200u
#define GP4L_DF    0x00000400u
#define GP4L_OF    0x00000800u
#define GP4L_ARITH 0x000008d5u   /* CF|PF|AF|ZF|SF|OF */

/* Calling convention and inlining. __fastcall puts `c` in ecx and `esp` in edx (section 2); a
 * later portable backend (section 13) compiles the same TUs with an empty GP4L_FASTCALL. */
#if defined(_M_IX86) && defined(_MSC_VER)
#define GP4L_FASTCALL __fastcall
#else
#define GP4L_FASTCALL
#endif
#if defined(_MSC_VER)
#define GP4L_INLINE static __inline
#else
#define GP4L_INLINE static inline
#endif

/* The C-shape entry type: L_<A>, C_<A> and every dispatcher-table target have this type. */
typedef uint32_t (GP4L_FASTCALL* gp4l_cfn)(Cpu* c, uint32_t esp);

/* Guest memory is the identity map on x86-32 (GP4_MEM_BASE == 0, invariant I5); the portable
 * backend defines GP4_MEM_BASE as the host address of a 4 GB guest window before including
 * this header. Guest addresses are always 32-bit (the uint32_t cast wraps like the CPU). */
#ifndef GP4_MEM_BASE
#define GP4_MEM_BASE 0u
#endif
#define MEM8(a)  (*(uint8_t*)((uintptr_t)GP4_MEM_BASE + (uint32_t)(a)))
#define MEM16(a) (*(uint16_t*)((uintptr_t)GP4_MEM_BASE + (uint32_t)(a)))
#define MEM32(a) (*(uint32_t*)((uintptr_t)GP4_MEM_BASE + (uint32_t)(a)))

#ifdef __cplusplus
}  /* extern "C" */
#endif

#endif /* GP4_PORT_RT_CPU_H */
