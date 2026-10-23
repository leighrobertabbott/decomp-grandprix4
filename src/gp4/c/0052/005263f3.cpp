#include <gp4/gp4.h>

// Session setup step: loads the camera/view state from the record at [0x00679d2c] (the current
// "start" record): the dword pair +0/+4 goes to 0x00679b80/0x00679b84, the words +0x18, +0xe, +0x12,
// +0x16 to the three angles 0x00679b5c / 0x00679b90 / 0x00679b5e / 0x00891510, and the pointer at
// +0x1c (clamped to 0x00891504 when it is not below 0x00891500) to 0x00679d20. 0x0040824b
// (|[esi+0x98]| >> 8) then supplies a magnitude that is shifted down another 8 bits into 0x00679b6c,
// and the two renderer routines 0x0050ae8a and 0x0050b974 rebuild their tables from the new angles.
// esi (record) and edi (clamped pointer) stay live; the other registers and the flags come from
// the callee chain.
// FUNCTION: GP4 0x005263f3
void __cdecl FUN_005263f3(gp4::Regs* r) {
    uint8_t* record = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(GP4_GLOBAL(uint32_t, 0x00679d2c)));

    uint32_t pointer = GP4_FIELD(uint32_t, record, 0x1c);
    if (!(pointer < GP4_GLOBAL(uint32_t, 0x00891500))) {
        pointer = GP4_GLOBAL(uint32_t, 0x00891504);
    }
    GP4_GLOBAL(uint32_t, 0x00679d20) = pointer;

    GP4_GLOBAL(uint32_t, 0x00679b80) = GP4_FIELD(uint32_t, record, 0);
    GP4_GLOBAL(uint32_t, 0x00679b84) = GP4_FIELD(uint32_t, record, 4);
    GP4_GLOBAL(uint16_t, 0x00679b5c) = GP4_FIELD(uint16_t, record, 0x18);
    GP4_GLOBAL(uint16_t, 0x00679b90) = GP4_FIELD(uint16_t, record, 0x0e);
    GP4_GLOBAL(uint16_t, 0x00679b5e) = GP4_FIELD(uint16_t, record, 0x12);
    GP4_GLOBAL(uint16_t, 0x00891510) = GP4_FIELD(uint16_t, record, 0x16);

    gp4::Regs c = *r;
    c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(record));
    c.edi = pointer;
    gp4::call_regs(0x0040824b, c);
    c.eax = static_cast<uint32_t>(static_cast<int32_t>(c.eax) >> 8);
    GP4_GLOBAL(uint32_t, 0x00679b6c) = c.eax;
    gp4::call_regs(0x0050ae8a, c);
    gp4::call_regs(0x0050b974, c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}
GP4_IMPL(0x005263f3, FUN_005263f3, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00679d2c:ptr[0xa8]:bytes}")
