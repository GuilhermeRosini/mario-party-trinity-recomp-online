// The data file system the three games share (each main's DataRead's), read from a ROM's bytes: src/boards.cpp's board
// pictures and src/logos.cpp's logos, and the sprite files MP3's code makes sprites of from them.
//
// Its form: u32 dirs, u32 offsets from its start; a dir u32 files, u32 offsets from the dir's start; a file u32 size,
// u32 compression (0 none, 1 LZSS: the board pictures' and the logos', 2 to 4 slide: most of MP3's models), its data.

#pragma once

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <vector>

namespace mainfs {

// A ROM's bytes from `at`, `n` of them (fewer at its end, none past it).
using Reader = std::function<std::vector<uint8_t>(size_t at, size_t n)>;

inline uint32_t be32(const std::vector<uint8_t>& d, size_t at) {
    return at + 4 > d.size() ? 0 : (uint32_t)d[at] << 24 | d[at + 1] << 16 | d[at + 2] << 8 | d[at + 3];
}

// A reader of bytes held.
inline Reader held(std::vector<uint8_t> bytes) {
    auto kept = std::make_shared<std::vector<uint8_t>>(std::move(bytes));
    return [kept](size_t at, size_t n) {
        if (at >= kept->size()) {
            return std::vector<uint8_t>{};
        }
        return std::vector<uint8_t>(kept->begin() + at, kept->begin() + std::min(at + n, kept->size()));
    };
}

// A reader of bytes someone else holds, for as long as the reader is used.
inline Reader viewed(const std::vector<uint8_t>& bytes) {
    const std::vector<uint8_t>* d = &bytes;
    return [d](size_t at, size_t n) {
        if (at >= d->size()) {
            return std::vector<uint8_t>{};
        }
        return std::vector<uint8_t>(d->begin() + at, d->begin() + std::min(at + n, d->size()));
    };
}

// A reader of a file on disk.
inline Reader stored(std::filesystem::path path) {
    return [path = std::move(path)](size_t at, size_t n) {
        std::vector<uint8_t> out(n);
        std::ifstream in(path, std::ios::binary);
        in.seekg(std::streamoff(at));
        in.read(reinterpret_cast<char*>(out.data()), std::streamsize(n));
        out.resize(size_t(std::max<std::streamsize>(in.gcount(), 0)));
        return out;
    };
}

// The file system at `fs`'s dir `dir`, file `f`, decoded, or empty.
inline std::vector<uint8_t> file(const Reader& read, uint32_t fs, uint32_t dir, uint32_t f) {
    if (dir >= be32(read(fs, 4), 0)) {
        return {};
    }
    const uint32_t d = fs + be32(read(fs + 4 + 4 * dir, 4), 0);
    if (f >= be32(read(d, 4), 0)) {
        return {};
    }
    const uint32_t at = d + be32(read(d + 4 + 4 * f, 4), 0);
    const std::vector<uint8_t> head = read(at, 8);
    const uint32_t size = be32(head, 0), compression = be32(head, 4);
    if (head.size() < 8 || size > 0x100000) {
        return {};
    }
    if (compression == 0) {
        std::vector<uint8_t> out = read(at + 8, size);
        return out.size() == size ? out : std::vector<uint8_t>{};
    }
    if (compression >= 2 && compression <= 4) { // slide: 4 bytes skipped, then 32 flags at a time, a set one a literal
        const std::vector<uint8_t> src = read(at + 8, size + size / 8 + 16); // its most
        std::vector<uint8_t> out;
        out.reserve(size);
        size_t i = 4;
        uint32_t flags = 0;
        for (int bits = 0; out.size() < size && i < src.size(); flags <<= 1, bits--) {
            if (bits == 0) {
                flags = be32(src, i);
                bits = 32;
                i += 4;
            }
            if (i + 1 > src.size() || (!(flags & 0x80000000u) && i + 2 > src.size())) {
                return {};
            }
            if (flags & 0x80000000u) {
                out.push_back(src[i++]);
                continue;
            }
            const size_t back = ((src[i] & 15) << 8 | src[i + 1]) + 1;
            size_t n = src[i] >> 4;
            i += 2;
            if (n == 0) {
                if (i >= src.size()) {
                    return {};
                }
                n = src[i++] + 16;
            }
            for (n += 2; n > 0 && out.size() < size; n--) {
                out.push_back(out.size() >= back ? out[out.size() - back] : 0);
            }
        }
        return out.size() == size ? out : std::vector<uint8_t>{};
    }
    if (compression != 1) {
        return {};
    }
    const std::vector<uint8_t> src = read(at + 8, size + size / 8 + 16); // LZSS's most
    std::vector<uint8_t> out;
    out.reserve(size);
    uint8_t window[1024]{};
    size_t w = 0x3BE, i = 0;
    while (out.size() < size && i < src.size()) {
        const uint8_t flags = src[i++];
        for (int bit = 0; bit < 8 && out.size() < size && i < src.size(); bit++) {
            if (flags & (1 << bit)) {
                out.push_back(window[w] = src[i++]);
                w = (w + 1) & 0x3FF;
                continue;
            }
            if (i + 2 > src.size()) {
                return {};
            }
            const size_t from = src[i] | (src[i + 1] & 0xC0) << 2;
            const int count = (src[i + 1] & 0x3F) + 3;
            i += 2;
            for (int k = 0; k < count; k++) {
                out.push_back(window[w] = window[(from + k) & 0x3FF]);
                w = (w + 1) & 0x3FF;
            }
        }
    }
    return out.size() == size ? out : std::vector<uint8_t>{};
}

inline std::vector<uint8_t> file(const std::vector<uint8_t>& rom, uint32_t fs, uint32_t dir, uint32_t f) {
    return file(viewed(rom), fs, dir, f);
}

// An MP3 sprite file of one RGBA32 image (as MP3's own logo's, its file 0x10/2), which func_80055810_main makes a
// sprite of: the header's words as that file has them (0x20, the pixels' offset twice, the file's end, where a palette
// would be, one image), then the image's pixels, size and centre.
inline std::vector<uint8_t> sprite_file(int w, int h, const std::vector<uint8_t>& rgba) {
    const uint32_t pixels = 0x2C, size = pixels + (uint32_t)w * h * 4;
    std::vector<uint8_t> file(size);
    auto u32 = [&](size_t at, uint32_t v) { file[at] = v >> 24; file[at + 1] = v >> 16; file[at + 2] = v >> 8; file[at + 3] = (uint8_t)v; };
    auto u16 = [&](size_t at, uint16_t v) { file[at] = v >> 8; file[at + 1] = (uint8_t)v; };
    u32(0x00, 0x20);
    u32(0x04, pixels);
    u32(0x08, pixels);
    u32(0x0C, size);
    u16(0x10, 1);
    u16(0x14, (uint16_t)w);
    u16(0x16, (uint16_t)h);
    u16(0x18, 0x20); // RGBA32
    u32(0x20, pixels);
    u16(0x24, (uint16_t)w);
    u16(0x26, (uint16_t)h);
    u16(0x28, (uint16_t)(w / 2));
    u16(0x2A, (uint16_t)(h / 2));
    std::copy(rgba.begin(), rgba.begin() + std::min(rgba.size(), (size_t)w * h * 4), file.begin() + pixels);
    return file;
}

} // namespace mainfs
