#include <gp4/gp4.h>
#include <gp4/flags.h>

// Opens the file named by a block descriptor record (edx; +4 = file name, +8 = flag dword, +0xc = drive
// selector byte, +0 receives the file size) inside a pushal/popal pair, so every general register comes back
// as it was and only the flags are left. The drive selector byte goes through 0x005367b9 (current directory),
// then CreateFileA(name, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL) through the thunk
// 0x005a48b8 (ebx/ecx/edx are saved around the call). A handle other than -1 goes to [0x0081ea28] with the
// open flag [0x0081ea2c] = 0xff, its size (0x0053644d) to [edx], the handle is closed (0x0053646a) and the
// routine returns CF clear. Any failure closes the handle too; if the record flag 0x4000 is set the message
// "Unable to find file: <name>" is built in the scratch buffer 0x00823100 with the string expander 0x0054d7c0
// and shown with GP_MessageBoxWarn ("Error"), then control jumps through the handler pointer stored at
// [0x008334d7]. Otherwise flag 0x8000 is set in the record and the routine returns CF set.
// FUNCTION: GP4 0x005379b7
void __cdecl FUN_005379b7(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t record = r->edx;

    // movzx eax, byte [edx + 0xc]; call 0x005367b9
    c.eax = GP4_FIELD(uint8_t, record, 0xc);
    gp4::call_regs(0x005367b9, c);

    // push edx/ebx/ecx/edx ... CreateFileA ... pop edx/ecx/ebx/edx
    const uint32_t ebx0 = c.ebx;
    const uint32_t ecx0 = c.ecx;
    const uint32_t edx0 = c.edx;
    const uint32_t openArgs[7] = {GP4_FIELD(uint32_t, record, 4), 0x80000000u, 0u, 0u, 3u, 0x80u, 0u};
    gp4::call_regs_stdcall(0x005a48b8, c, openArgs);
    c.ebx = ebx0;
    c.ecx = ecx0;
    c.edx = edx0;

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xffffffffu));
    if (c.eax != 0xffffffffu) {
        GP4_GLOBAL(uint32_t, 0x0081ea28) = c.eax;
        GP4_GLOBAL(uint8_t, 0x0081ea2c) = 0xff;
        gp4::call_regs(0x0053644d, c);
        if ((c.eflags & gp4::CF) == 0u) {
            GP4_FIELD(uint32_t, record, 0) = c.eax;
            gp4::call_regs(0x0053646a, c);
            // clc; popal
            r->eflags = gp4::flags::merge(r->eflags, c.eflags & ~gp4::CF);
            return;
        }
    }

    gp4::call_regs(0x0053646a, c);
    const uint32_t flagWord = GP4_FIELD(uint32_t, record, 8);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(flagWord & 0x4000u));
    if ((flagWord & 0x4000u) == 0u) {
        const uint32_t updated = flagWord | 0x8000u;
        GP4_FIELD(uint32_t, record, 8) = updated;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(updated));
        // stc; popal
        r->eflags = gp4::flags::merge(r->eflags, c.eflags | gp4::CF);
        return;
    }

    c.edi = 0x00823100u;
    c.esi = 0x00829820u;
    gp4::call_regs(0x0054d7c0, c);
    c.esi = GP4_FIELD(uint32_t, record, 4);
    gp4::call_regs(0x0054d7c0, c);
    const uint32_t warnArgs[2] = {0x00823100u, 0x008297c4u};
    gp4::call_regs_stdcall(0x0054c257, c, warnArgs);
    gp4::call_regs(GP4_GLOBAL(uint32_t, 0x008334d7), c);
    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x005379b7, FUN_005379b7, "regs(eax:u32{=0x0054e232}, esi:u32{=0x0054e232}, edi:u32{=0x00448f80}, edx:ptr[0x40]:{4:ptr[0x40]:u8{=0x41,0x42,0x2e,0x74,0x78,0x74,0x5c,0}, 8:u32{=0,0x1000,0x4000,0x5000,0x8000}, 0xc:u8{=0,1,0x7f,0x80,0xff}}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); gfields={0x008334d7:u32{=0x0054e232}, 0x008339ae:u8{=0,1,0x7f,0x80,0xff}, 0x0081ea2c:u8{=0,0xff}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}")
