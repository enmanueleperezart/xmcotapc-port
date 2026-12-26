// SPDX-License-Identifier: GPL-3.0-only
// Part of cps2recomp (a change to it: a home console's menus round an arcade game).
//
// The letters of the console menus (port/console.h, and the colour editor's panel when they are on): the game's own,
// from its graphics ROMs, in colours like its own.
#pragma once

#include "console.h"
#include "game.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace cps2recomp::letters {

// The letters' colours: a ramp from light to dark (the pens of the small letters, 0-5; of the large, 8-13 and 0), then
// the shadow. The first is the game's own for its texts and rankings; the blues are those of its title.
struct Ink {
    uint32_t ramp[6], shadow, outline[3];
};
constexpr uint32_t Rgb(uint32_t c) {
    return ((c >> 16) & 0xFF) | (c & 0xFF00) | ((c & 0xFF) << 16);
}
enum { kText, kGold, kChosen, kBlue, kYellow, kGrey };
inline constexpr Ink kInks[] = {
    {{0xFFFFFF, 0xFFFFDD, 0xFFEEAA, 0xFFDD77, 0xFFBB44, 0xFF9911}, 0x442299, {0x001155, 0x001155, 0x001155}},
    {{0xFFFF99, 0xFFEE00, 0xFFCC00, 0xFFAA00, 0xFF8811, 0xDD6622}, 0x442299, {0x001155, 0x001155, 0x001155}},
    {{0xFFFFFF, 0xDDFFFF, 0xAAFFFF, 0x66FFFF, 0x22FFFF, 0x22DDDD}, 0x3300AA, {0x001155, 0x001155, 0x001155}},
    {{0x55DDFF, 0x33BBFF, 0x1199FF, 0x0088FF, 0x0077FF, 0x0055FF}, 0x220077, {0x001155, 0x001155, 0x001155}},
    {{0xFFFF99, 0xFFFF00, 0xFFEE00, 0xFFDD00, 0xFFCC00, 0xFFAA00}, 0x442299, {0x001155, 0x001155, 0x001155}},
    {{0xBBBBBB, 0xAAAAAA, 0x999999, 0x888888, 0x777777, 0x666666}, 0x220055, {0x001155, 0x001155, 0x001155}},
};

struct Canvas {
    uint32_t *pixels;
    int width, height, left; // (left: where the board's own columns begin)

    void Set(int x, int y, uint32_t colour) const {
        x += left;
        if (x >= 0 && x < width && y >= 0 && y < height) {
            pixels[static_cast<size_t>(y) * width + x] = Rgb(colour) | 0xFF000000u;
        }
    }
    // (a stretch of the picture itself, not of the board's columns)
    void Fill(int x, int y, int w, int h, uint32_t colour) const {
        for (int row = std::max(y, 0); row < std::min(y + h, height); row++) {
            for (int column = std::max(x, 0); column < std::min(x + w, width); column++) {
                pixels[static_cast<size_t>(row) * width + column] = Rgb(colour) | 0xFF000000u;
            }
        }
    }
    void Dim(int x, int y, int w, int h, int percent) const {
        const uint32_t part = static_cast<uint32_t>(percent * 256 / 100);
        for (int row = std::max(y, 0); row < std::min(y + h, height); row++) {
            for (int column = std::max(x, 0); column < std::min(x + w, width); column++) {
                uint32_t &p = pixels[static_cast<size_t>(row) * width + column];
                p = (((p & 0xFF00FF) * part >> 8) & 0xFF00FF) | (((p & 0x00FF00) * part >> 8) & 0x00FF00) | (p & 0xFF000000u);
            }
        }
    }
    void Dim(int percent) const { // (what is left of the picture)
        const uint32_t part = static_cast<uint32_t>(percent * 256 / 100);
        for (size_t n = 0; n < static_cast<size_t>(width) * height; n++) {
            const uint32_t p = pixels[n];
            pixels[n] = (((p & 0xFF00FF) * part >> 8) & 0xFF00FF) | (((p & 0x00FF00) * part >> 8) & 0x00FF00) | (p & 0xFF000000u);
        }
    }
};

inline Ink InkOf(int ink) {
    const uint32_t *own = TheGame().console->gold;
    if (ink != kGold || !own) {
        return kInks[ink];
    }
    return {{own[0], own[1], own[2], own[3], own[4], own[5]}, own[6], {own[7], own[8], own[9]}};
}
// The size of a font's letters; the largest are as wide as each is
constexpr int kSizes[3] = {8, 16, 32};
inline bool HasOutlined() {
    return TheGame().console->glyph(2, 'A') != 0;
}
// The pen of a letter's pixel (15: clear), its tile a bit plane a byte (video/video.cpp)
inline int PenAt(const std::vector<uint8_t> &graphics, uint32_t tile, int column, int row) {
    tile += static_cast<uint32_t>((column >> 4) + (row >> 4) * 16);
    if ((static_cast<size_t>(tile) + 1) * 128 > graphics.size()) {
        return 15;
    }
    column &= 15;
    const uint8_t *part = &graphics[static_cast<size_t>(tile) * 128] + (row & 15) * 8 + (column >> 3) * 4;
    const int s = 7 - (column & 7);
    return ((part[0] >> s) & 1) | (((part[1] >> s) & 1) << 1) | (((part[2] >> s) & 1) << 2) | (((part[3] >> s) & 1) << 3);
}
// Where a letter of 32 has its first column with anything in it, and how wide it is from there
inline void Extent(const std::vector<uint8_t> &graphics, char c, int &from, int &wide) {
    from = 0;
    wide = 14;
    const uint32_t tile = TheGame().console->glyph(2, c);
    if (!tile) {
        return;
    }
    int low = 32, high = -1;
    for (int row = 0; row < 32; row++) {
        for (int column = 0; column < 32; column++) {
            if (PenAt(graphics, tile, column, row) != 15) {
                low = std::min(low, column);
                high = std::max(high, column);
            }
        }
    }
    if (high >= 0) {
        from = low;
        wide = high - low + 1;
    }
}
inline void Letter(const Canvas &canvas, const std::vector<uint8_t> &graphics, int x, int y, int font, char c, int ink) {
    const ConsoleGame &game = *TheGame().console;
    const uint32_t tile = game.glyph(font, c);
    if (!tile) {
        return;
    }
    const Ink colours = InkOf(ink);
    for (int row = 0; row < kSizes[font]; row++) {
        for (int column = 0; column < kSizes[font]; column++) {
            const int pen = PenAt(graphics, tile, column, row);
            if (pen == 15) {
                continue;
            }
            const int part = game.pen ? game.pen(font, pen) : (font == 0 ? pen >= 6 : pen == 7) ? 6 : std::min(font == 0 ? pen : pen & 7, 5);
            canvas.Set(x + column, y + row, part < 6 ? colours.ramp[part] : part == 6 ? colours.shadow : colours.outline[std::min(part - 7, 2)]);
        }
    }
}
inline int Width(int font, const std::string &text) {
    return static_cast<int>(text.size()) * kSizes[font];
}
inline int Width(const std::vector<uint8_t> &graphics, int font, const std::string &text) {
    if (font != 2) {
        return Width(font, text);
    }
    int width = 0;
    for (const char c : text) {
        int from, wide;
        Extent(graphics, c, from, wide);
        width += wide - 2; // (their outlines over each other)
    }
    return width + 2;
}
inline void Text(const Canvas &canvas, const std::vector<uint8_t> &graphics, int x, int y, int font, const std::string &text, int ink) {
    for (const char c : text) {
        int from = 0, wide = kSizes[font] + 2;
        if (font == 2) {
            Extent(graphics, c, from, wide);
        }
        Letter(canvas, graphics, x - from, y, font, c, ink);
        x += wide - 2;
    }
}
inline void Middle(const Canvas &canvas, const std::vector<uint8_t> &graphics, int y, int font, const std::string &text, int ink) {
    Text(canvas, graphics, (384 - Width(graphics, font, text)) / 2, y, font, text, ink);
}
// (the game's letters have no star: this one)
inline void Star(const Canvas &canvas, int x, int y, int ink) {
    static constexpr uint8_t kStar[8] = {0b00010000, 0b00010000, 0b01111100, 0b00111000, 0b00111000, 0b01101100, 0b01000100, 0};
    for (int row = 0; row < 8; row++) {
        for (int column = 0; column < 8; column++) {
            if ((kStar[row] >> (7 - column)) & 1) {
                canvas.Set(x + column + 1, y + row + 1, kInks[ink].shadow);
            }
        }
    }
    for (int row = 0; row < 8; row++) {
        for (int column = 0; column < 8; column++) {
            if ((kStar[row] >> (7 - column)) & 1) {
                canvas.Set(x + column, y + row, kInks[ink].ramp[std::min(row, 5)]);
            }
        }
    }
}

} // namespace cps2recomp::letters
