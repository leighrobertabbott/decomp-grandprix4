; port/rt/x87_hw.asm - hand-written x87 runtime base (LIFT_DESIGN.md section 4).
;
; The generated helpers (build/lift/gen/x87_ops.c, gp4re/lift/x87.py) execute guest x87
; instructions, one form each. This file holds the few FPU primitives the runtime itself needs
; and that are not guest instructions: the E_ thunks' debug depth canary, state snapshots for
; traces and tests, and the status/control words. Prototypes are in the generated x87_ops.h.
;
; Everything here sits in section .gp4x87 next to the generated helpers, so the build gate
; "no x87/MMX/SSE opcode outside .gp4x87/.gp4simd" (LIFT_DESIGN.md I3) covers this file too.
; All functions are __fastcall (argument in ecx), may change eax, ecx, edx and EFLAGS, and leave
; the FPU exactly as they found it unless their purpose is to change it (gp4l_x87_load).
;
;   ml /nologo /c /coff x87_hw.asm

        .686
        .model  flat

GP4X87  SEGMENT PARA PUBLIC FLAT READ EXECUTE ALIAS(".gp4x87") 'CODE'

; uint32_t __fastcall gp4l_x87_depth(void)
; Number of x87 registers in use (tag word entry != 11b, empty), 0..8.
; FNSTENV masks every exception after storing the environment, so FLDENV reloads the same
; 28-byte image: CW, SW, TW, FIP/FDP/FOP and the registers are left unchanged.
        PUBLIC  @gp4l_x87_depth@0
@gp4l_x87_depth@0 PROC
        sub     esp, 28
        fnstenv [esp]
        fldenv  [esp]
        movzx   ecx, word ptr [esp+8]       ; tag word: two bits per physical register
        add     esp, 28
        not     ecx                         ; empty (11b) -> 00b, in use -> non-zero
        xor     eax, eax
        mov     edx, 8
depth_next:
        test    cl, 3
        jz      depth_empty
        inc     eax
depth_empty:
        shr     ecx, 2
        dec     edx
        jnz     depth_next
        ret
@gp4l_x87_depth@0 ENDP

; void __fastcall gp4l_x87_save(void* img108)
; 108-byte FNSAVE image of the whole FPU state. FNSAVE re-initialises the FPU; FRSTOR of the
; same image puts every bit back.
        PUBLIC  @gp4l_x87_save@4
@gp4l_x87_save@4 PROC
        fnsave  [ecx]
        frstor  [ecx]
        ret
@gp4l_x87_save@4 ENDP

; void __fastcall gp4l_x87_load(const void* img108)
; Restore a 108-byte image taken by gp4l_x87_save (or any 32-bit FNSAVE image).
        PUBLIC  @gp4l_x87_load@4
@gp4l_x87_load@4 PROC
        frstor  [ecx]
        ret
@gp4l_x87_load@4 ENDP

; uint32_t __fastcall gp4l_x87_sw(void)
; The status word, zero-extended (FNSTSW does not change the FPU).
        PUBLIC  @gp4l_x87_sw@0
@gp4l_x87_sw@0 PROC
        xor     eax, eax
        fnstsw  ax
        ret
@gp4l_x87_sw@0 ENDP

; uint32_t __fastcall gp4l_x87_cw(void)
; The control word, zero-extended (FNSTCW does not change the FPU).
        PUBLIC  @gp4l_x87_cw@0
@gp4l_x87_cw@0 PROC
        push    0
        fnstcw  word ptr [esp]
        pop     eax
        ret
@gp4l_x87_cw@0 ENDP

GP4X87  ENDS
        END
