#include <gp4/gp4.h>
#include <gp4/flags.h>

// Loads the language descriptor file. The file name "ldata\" + the language name stored at 0x008339b4
// ("english") + ".loc" is assembled in place at 0x00829754 (the language name is copied to 0x0082975a, the
// ".loc" tail follows with its terminator). The current directory is set through 0x005367b9 (selector 1), then
// CreateFileA(name, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL) through the thunk
// 0x005a48b8. The handle goes to [0x0081ea28] with the open flag [0x0081ea2c] = 0xff, its size (0x0053644d)
// must be exactly 0x16 bytes; ReadFile (thunk 0x005a48f4, count -> [0x0081ea38]) must return 1 and read them
// to 0x00822300. The handle is closed (thunk 0x005a48ee), the open flag cleared, the 0x16 bytes are copied to
// 0x0082973e, 0x0053728e runs and eax = -1. Any failure closes the handle (0x0053646a), builds the message
// from the script strings 2 and 3 around the file name (0x0054d798, 0x0054d7c0, 0x0054d1ad) in 0x00822300 and
// shows it with GP_MessageBoxWarn, returning eax = 0. esi, edi and ebp are saved and restored.
// FUNCTION: GP4 0x00537192
void __cdecl LoadLanguageFile(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    // lodsb / or al, al / stosb: copy the language name, stopping at (and not storing) its terminator
    uint32_t src = 0x008339b4u;
    uint32_t dst = 0x0082975au;
    for (;;) {
        const uint32_t ch = GP4_FIELD(uint8_t, src, 0);
        src += 1u;
        if (ch == 0u) {
            break;
        }
        GP4_FIELD(uint8_t, dst, 0) = static_cast<uint8_t>(ch);
        dst += 1u;
    }
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(0u));

    // mov esi, ".loc"; mov ecx, 5; rep movsb
    for (uint32_t i = 0; i < 5u; ++i) {
        GP4_FIELD(uint8_t, dst, i) = GP4_FIELD(uint8_t, 0x00829772u, i);
    }
    c.esi = 0x00829772u + 5u;
    c.edi = dst + 5u;
    c.ecx = 0u;

    c.eax = 1u;
    gp4::call_regs(0x005367b9, c);

    const uint32_t openArgs[7] = {0x00829754u, 0x80000000u, 0u, 0u, 3u, 0x80u, 0u};
    gp4::call_regs_stdcall(0x005a48b8, c, openArgs);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xffffffffu));

    bool loaded = false;
    if (c.eax != 0xffffffffu) {
        GP4_GLOBAL(uint32_t, 0x0081ea28) = c.eax;
        GP4_GLOBAL(uint8_t, 0x0081ea2c) = 0xff;
        gp4::call_regs(0x0053644d, c);
        if ((c.eflags & gp4::CF) == 0u) {
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0x16u));
            if (c.eax == 0x16u) {
                const uint32_t readArgs[5] = {GP4_GLOBAL(uint32_t, 0x0081ea28), 0x00822300u,
                                              GP4_GLOBAL(uint32_t, 0x0081ea30), 0x0081ea38u, 0u};
                gp4::call_regs_stdcall(0x005a48f4, c, readArgs);
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 1u));
                if (c.eax == 1u) {
                    const uint32_t closeArgs[1] = {GP4_GLOBAL(uint32_t, 0x0081ea28)};
                    gp4::call_regs_stdcall(0x005a48ee, c, closeArgs);
                    GP4_GLOBAL(uint8_t, 0x0081ea2c) = 0;
                    // mov esi, 0x822300; mov edi, 0x82973e; mov ecx, 0x16; rep movsb
                    for (uint32_t i = 0; i < 0x16u; ++i) {
                        GP4_FIELD(uint8_t, 0x0082973eu, i) = GP4_FIELD(uint8_t, 0x00822300u, i);
                    }
                    c.esi = 0x00822300u + 0x16u;
                    c.edi = 0x0082973eu + 0x16u;
                    c.ecx = 0u;
                    gp4::call_regs(0x0053728e, c);
                    c.eax = 0xffffffffu;
                    loaded = true;
                }
            }
        }
    }

    if (!loaded) {
        gp4::call_regs(0x0053646a, c);
        c.edi = 0x00822300u;
        c.esi = 2u;
        gp4::call_regs(0x0054d798, c);
        c.esi = 0x00829754u;
        gp4::call_regs(0x0054d7c0, c);
        c.esi = 3u;
        gp4::call_regs(0x0054d798, c);
        c.esi = 1u;
        gp4::call_regs(0x0054d1ad, c);
        c.edi = 0x00822300u;
        const uint32_t warnArgs[2] = {c.edi, c.esi};
        gp4::call_regs_stdcall(0x0054c257, c, warnArgs);
        c.eax = 0u;
    }

    // pop ebp; pop edi; pop esi
    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00537192, LoadLanguageFile, "regs() -> (eax, ecx, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798; gfields={0x008339b4*8/1:u8{=0x65,0x6e,0x67,0x6c,0x69,0x73,0x68,0}, 0x008339ae:u8{=0,1,2,0x7f,0x80}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}")
