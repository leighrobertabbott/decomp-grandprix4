// test_capz.cpp - writes capz::zlib streams of test buffers for tests/test_capz.py, which
// inflates them with Python's zlib and compares. Usage: test_capz <in.bin> <out.z>
// (one buffer per call; the caller passes zeros, random bytes, text and real game pages).
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <vector>
#include "../../hook/src/capture.h"

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    FILE* f = fopen(argv[1], "rb");
    if (!f) return 3;
    std::vector<uint8_t> in;
    uint8_t buf[1 << 16];
    for (size_t n; (n = fread(buf, 1, sizeof buf, f)) > 0;) in.insert(in.end(), buf, buf + n);
    fclose(f);
    if (in.size() > 32768) return 4;
    std::vector<uint8_t> out(capz::stored_size(in.size()));
    size_t len = capz::zlib(in.data(), in.size(), out.data(), out.size());
    if (!len) return 5;
    f = fopen(argv[2], "wb");
    fwrite(out.data(), 1, len, f);
    fclose(f);
    printf("%zu -> %zu\n", in.size(), len);
    return 0;
}
