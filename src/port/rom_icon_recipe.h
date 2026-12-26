// SPDX-License-Identifier: GPL-3.0-only
// Where this game's ROMs have the portraits of its icon (rom_icon.cpp): the numbers of their tiles, where each goes on
// the screen and the addresses of their colours in the program. The pictures and the colours stay in the ROMs.
#pragma once

#include <cstddef>
#include <cstdint>

namespace port::rom_icon {

struct Tile {
    int16_t x, y;
    uint32_t tile;
    uint8_t flip, palette, w, h; // (flip: 1 sideways, 2 upside down; w, h: 16 x 16 tiles)
};
inline constexpr int kRamp = 6;
struct Portrait {
    size_t first, count;          // its tiles
    int left, top, right, bottom; // the part of the screen taken
    double scale;
    int x, y; // where it goes in the icon, 1024 x 1024
    bool turned;
    int side; // (two portraits: -1 left, 1 right)
    uint32_t ramp[kRamp]; // the rays behind it
    double more;          // ... and how much brighter
};

// The game's data all this reads, summed: another set's is not drawn
inline constexpr uint32_t kSum = 0xD1AC624D;
inline constexpr bool kWeb = false;
// Two portraits: where the line between them is, at the icon's top and bottom (one: -1)
inline constexpr int kSeamTop = -1, kSeamBottom = -1;
inline constexpr uint32_t kFrame[5] = {0x7A3A10, 0xA85C18, 0xD88C28, 0xF8C048, 0xFFF0B0};
inline constexpr uint32_t kPalettes[] = {0x136ED4};
inline constexpr Portrait kPortraits[] = {
    // Wolverine
    {0, 37, 0, 0, 111, 96, 10, -92, 30, false, -1, {0x30041C, 0x5C0828, 0x981428, 0xD03028, 0xF06430, 0xFFA848}, 1.6},
};
inline constexpr Tile kTiles[] = {
    {0, 0, 0x164F6, 1, 0, 1, 1}, {16, 0, 0x164F5, 1, 0, 1, 1}, {80, 0, 0x164F1, 1, 0, 1, 1}, {0, 16, 0x16516, 1, 0, 1, 1},
    {16, 16, 0x16515, 1, 0, 1, 1}, {32, 16, 0x16514, 1, 0, 1, 1}, {48, 16, 0x16513, 1, 0, 1, 1}, {64, 16, 0x16512, 1, 0, 1, 1},
    {80, 16, 0x16511, 1, 0, 1, 1}, {0, 32, 0x16536, 1, 0, 1, 1}, {16, 32, 0x16535, 1, 0, 1, 1}, {32, 32, 0x16534, 1, 0, 1, 1},
    {48, 32, 0x16533, 1, 0, 1, 1}, {64, 32, 0x16532, 1, 0, 1, 1}, {80, 32, 0x16531, 1, 0, 1, 1}, {96, 32, 0x16530, 1, 0, 1, 1},
    {0, 48, 0x16556, 1, 0, 1, 1}, {16, 48, 0x16555, 1, 0, 1, 1}, {32, 48, 0x16554, 1, 0, 1, 1}, {48, 48, 0x16553, 1, 0, 1, 1},
    {64, 48, 0x16552, 1, 0, 1, 1}, {80, 48, 0x16551, 1, 0, 1, 1}, {96, 48, 0x16550, 1, 0, 1, 1}, {0, 64, 0x16576, 1, 0, 1, 1},
    {16, 64, 0x16575, 1, 0, 1, 1}, {32, 64, 0x16574, 1, 0, 1, 1}, {48, 64, 0x16573, 1, 0, 1, 1}, {64, 64, 0x16572, 1, 0, 1, 1},
    {80, 64, 0x16571, 1, 0, 1, 1}, {96, 64, 0x16570, 1, 0, 1, 1}, {0, 80, 0x16596, 1, 0, 1, 1}, {16, 80, 0x16595, 1, 0, 1, 1},
    {32, 80, 0x16594, 1, 0, 1, 1}, {48, 80, 0x16593, 1, 0, 1, 1}, {64, 80, 0x16592, 1, 0, 1, 1}, {80, 80, 0x16591, 1, 0, 1, 1},
    {96, 80, 0x16590, 1, 0, 1, 1},
};

} // namespace port::rom_icon
