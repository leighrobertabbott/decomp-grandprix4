#pragma once
// capture.h - in-game capture of real entry states for the replay oracle (plan M2).
//
// [capture] in gp4hook.ini arms a one-byte INT3 on the first byte of each listed
// function. The vectored handler (capture.cpp) sees the trapped thread's CONTEXT,
// decides from the sampling rules whether this call is captured, puts the original
// byte back, single-steps the first instruction (TF) and re-arms. A captured call is
// copied into a preallocated ring buffer: registers, EFLAGS, the FNSAVE image taken
// from the CONTEXT's FloatSave, MXCSR, a stack window and every page of the writable
// image range that differs from the session's base snapshot. A writer thread drains
// the ring into captures/<session>/ next to the DLL. When the ring is full the
// capture is dropped and counted: the game thread never waits for the disk.
//
// Files (little-endian; all zlib streams are RFC 1950 with one DEFLATE block):
//   session.json   {"exe_sha256", "created", "functions": [addr...], "base": "base.bin",
//                   "notes", ...extra keys: stats, config, range}
//   base.bin       for every page of [range_lo, range_hi) at the first capture:
//                   {u32 page_va, u32 raw_len (4096), u32 comp_len, comp_len bytes zlib}
//   AAAAAAAA_SSSSSS.cap  (function address 8 hex digits, capture index 6 digits)
//                   'GP4C' u32 version=1, u32 func, u32 seq, u32 tid, u32 step, u64 qpc
//                   u32 eax ecx edx ebx esp ebp esi edi eflags   (entry; esp -> return address)
//                   108-byte FNSAVE image, u32 mxcsr
//                   u32 n, n bytes [esp, esp+n)     n = min(stack_bytes, stack top - esp)
//                   u32 count, count x {u32 page_va, u32 comp_len, zlib bytes}   pages != base
//                   u32 count (0 in v1), count x {u32 va, u32 len, zlib bytes}   heap regions
//
// [capture] keys:
//   enabled=1  session=<name>  functions=0x418138,0x435b61:22,0x4362cd
//   max_per_function=64  every_nth=1  stride_ticks=0      (per function: addr:every:stride:max)
//   step_addr=0x63b830  range=0x601000-0xb52000  stack_bytes=4096
//   queue_mb=64 (queue_kb= overrides, tests)  max_total_mb=2048 (disk budget)
//
// Sampling, per function (n = trapped call number from 1, i = captures taken so far):
//   stride_ticks=0  capture call n when (n-1) % every_nth == 0, until max_per_function
//   stride_ticks=t  capture, then disarm until the step counter [step_addr] has advanced
//                   by t (or gone backwards); then let (i % every_nth) calls pass and
//                   capture the next. A per-car function with every_nth = number of cars
//                   therefore rotates through the cars from one stride to the next.
// A dropped capture (ring full, or the disk budget spent) is scheduled like a taken one
// but does not count towards max_per_function.
#include <stdint.h>
#include <string.h>
#include <vector>

#include "measure.h"

namespace capture {

struct Host {
    void (*log)(const char* fmt, ...);
    void (*first_hit)(uint32_t addr);   // coverage line for an address capture took over, or null
    bool (*patched)(uint32_t addr);     // true when one of the hook's permanent patches covers addr
    const char* dir;                    // the DLL's folder; captures/ goes below it
    const char* ini;                    // gp4hook.ini
    bool gp4;                           // host is GP4.exe (else a test host)
};

// Reads [capture]; arms the traps and starts the writer. False when disabled or unusable.
bool install(const Host& h);
// True when addr is a capture trap (coverage must leave it alone; capture logs its first hit).
bool owns(uint32_t addr);
// The traps as patches (original byte), for the integrity check's "ours".
void patches(std::vector<m0::Patch>& out);
// Once per simulation step from the telemetry stub: re-arms functions whose stride has passed.
void on_tick();
// DLL_PROCESS_DETACH: disarms, drains the ring, writes the final session.json and the
// "[capture] summary" line.
void shutdown();

}  // namespace capture

// ------------------------------------------------------------------ zlib encoder
// A small RFC 1950/1951 encoder, so the hook needs no third-party code: one fixed-Huffman
// DEFLATE block with greedy LZ77 (one hash candidate per position, the whole input as the
// window), or a stored block when that is smaller. Inputs up to 32 KB (pages are 4 KB).
// Any zlib inflater (Python's zlib.decompress) reads the result.
namespace capz {

inline uint32_t adler32(const uint8_t* p, size_t n) {
    uint32_t a = 1, b = 0;
    while (n) {
        size_t k = n < 5552 ? n : 5552;
        n -= k;
        while (k--) { a += *p++; b += a; }
        a %= 65521;
        b %= 65521;
    }
    return (b << 16) | a;
}

struct Bits {
    uint8_t* p;
    uint8_t* end;
    uint32_t acc = 0;
    int n = 0;
    bool over = false;
    void put(uint32_t v, int k) {          // k <= 16
        acc |= v << n;
        n += k;
        while (n >= 8) {
            if (p < end) *p++ = (uint8_t)acc;
            else over = true;
            acc >>= 8;
            n -= 8;
        }
    }
    void align() { if (n) put(0, 8 - n); }
};

inline uint32_t rev(uint32_t v, int k) {
    uint32_t r = 0;
    while (k--) { r = (r << 1) | (v & 1); v >>= 1; }
    return r;
}

// fixed literal/length code (RFC 1951 3.2.6), Huffman codes go out MSB first
inline void sym(Bits& b, uint32_t v) {
    if (v < 144) b.put(rev(0x30 + v, 8), 8);
    else if (v < 256) b.put(rev(0x190 + v - 144, 9), 9);
    else if (v < 280) b.put(rev(v - 256, 7), 7);
    else b.put(rev(0xC0 + v - 280, 8), 8);
}

inline constexpr uint16_t kLenBase[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                          31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
inline constexpr uint8_t kLenExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                          2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
inline constexpr uint16_t kDistBase[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,
                                           33,  49,  65,  97,  129, 193,  257,  385,  513,  769,
                                           1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
inline constexpr uint8_t kDistExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3,  3,  4,  4,  5,  5,  6,
                                           6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

inline void match(Bits& b, uint32_t len, uint32_t dist) {
    int c = 28;
    while (kLenBase[c] > len) --c;
    sym(b, 257 + c);
    if (kLenExtra[c]) b.put(len - kLenBase[c], kLenExtra[c]);
    int d = 29;
    while (kDistBase[d] > dist) --d;
    b.put(rev(d, 5), 5);
    if (kDistExtra[d]) b.put(dist - kDistBase[d], kDistExtra[d]);
}

inline size_t stored_size(size_t n) { return 2 + 5 * (n / 65535 + 1) + n + 4; }

// Compresses src[0, n) (n <= 32768) into out[0, cap). Returns the stream length, or 0 when
// cap < stored_size(n). Never longer than stored_size(n).
inline size_t zlib(const uint8_t* src, size_t n, uint8_t* out, size_t cap) {
    size_t stored = stored_size(n);
    if (cap < stored || n > 32768) return 0;
    uint32_t adler = adler32(src, n);
    out[0] = 0x78;                         // CM=8 (deflate), CINFO=7 (32 KB window)
    out[1] = 0x01;                         // FLEVEL=0 (fastest), FCHECK: 0x7801 % 31 == 0
    Bits b{out + 2, out + stored - 4};
    b.put(1, 1);                           // BFINAL
    b.put(1, 2);                           // BTYPE=01 fixed Huffman
    const int kHashBits = 12;
    int32_t head[1 << kHashBits];
    for (int32_t& h : head) h = -1;
    size_t i = 0;
    while (i < n && !b.over) {
        if (i + 3 <= n) {
            uint32_t key = (uint32_t)src[i] << 16 | (uint32_t)src[i + 1] << 8 | src[i + 2];
            uint32_t h = (key * 2654435761u) >> (32 - kHashBits);
            int32_t cand = head[h];
            head[h] = (int32_t)i;
            if (cand >= 0 && src[cand] == src[i] && src[cand + 1] == src[i + 1] && src[cand + 2] == src[i + 2]) {
                size_t len = 3, maxlen = n - i < 258 ? n - i : 258;
                while (len < maxlen && src[cand + len] == src[i + len]) ++len;
                match(b, (uint32_t)len, (uint32_t)(i - cand));
                for (size_t k = i + 1; k < i + len && k + 3 <= n; ++k) {
                    uint32_t kk = (uint32_t)src[k] << 16 | (uint32_t)src[k + 1] << 8 | src[k + 2];
                    head[(kk * 2654435761u) >> (32 - kHashBits)] = (int32_t)k;
                }
                i += len;
                continue;
            }
        }
        sym(b, src[i]);
        ++i;
    }
    sym(b, 256);                           // end of block
    b.align();
    size_t len = (size_t)(b.p - out);
    if (b.over || len + 4 > stored) {      // incompressible: stored block(s)
        uint8_t* p = out + 2;
        size_t left = n;
        const uint8_t* s = src;
        do {
            size_t k = left < 65535 ? left : 65535;
            left -= k;
            *p++ = left ? 0 : 1;           // BFINAL on the last, BTYPE=00
            p[0] = (uint8_t)k; p[1] = (uint8_t)(k >> 8);
            p[2] = (uint8_t)~k; p[3] = (uint8_t)(~k >> 8);
            p += 4;
            memcpy(p, s, k);
            p += k;
            s += k;
        } while (left);
        len = (size_t)(p - out);
    }
    out[len] = (uint8_t)(adler >> 24);
    out[len + 1] = (uint8_t)(adler >> 16);
    out[len + 2] = (uint8_t)(adler >> 8);
    out[len + 3] = (uint8_t)adler;
    return len + 4;
}

}  // namespace capz
