// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// BITMAPV4HEADER with explicit BGRA masks, including straight alpha.
int32_t encode(const InfiltratrSurface *s, const InfiltratrFileSinkV1 *out) {
    if (!valid(s) || !out || !out->write_at) return INVALID;
    constexpr size_t offset = 14 + 108;
    const size_t bytes = s->width * s->height * 4;
    if (s->width > 65535 || s->height > 65535 || bytes > format_limit - offset) return LIMIT;
    u8 header[offset]{'B', 'M'};
    auto put = [&](size_t p, u32 n) {
        for (unsigned j = 0; j < 4; ++j) header[p+j] = u8(n >> (8*j));
    };
    put(2, offset + bytes);
    put(10, offset);
    put(14, 108);
    put(18, s->width);
    put(22, s->height);
    put(26, 1 | (32u << 16));
    put(30, 3);
    put(34, bytes);
    put(54, 0xff0000);
    put(58, 0x00ff00);
    put(62, 0x0000ff);
    put(66, 0xff000000);
    put(70, 0x73524742); // sRGB
    int status = out->write_at(out->context, 0, header, sizeof header);
    // The module targets little-endian amd64. Each ARGB word is already BGRA.
    for (size_t y = 0; !status && y < s->height; ++y) {
        const auto *p = s->pixels + (s->height - 1 - y) * s->width;
        status = out->write_at(out->context, offset + y*s->width*4, p, s->width*4);
        if (!status && out->progress && out->progress(out->context, y+1, s->height))
            return INFILTRATR_FILE_CANCELLED;
    }
    return status;
}
