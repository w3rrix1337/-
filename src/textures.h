#pragma once
#include <cstdint>
#include <vector>

class TextureAtlas {
public:
    static constexpr int ATLAS_SIZE = 256;
    static constexpr int TILE_SIZE = 16;
    static constexpr int TILES_PER_ROW = 16;

    std::vector<uint8_t> pixels;

    void generate();
    static void getTileUV(uint8_t tileIdx, float& u0, float& v0, float& u1, float& v1);
};
```

#### `src/textures.cpp`
```cpp
#include "textures.h"
#include <algorithm>
#include <cstdlib>

static inline uint32_t thash(int x, int y, int seed) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)seed * 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

void TextureAtlas::getTileUV(uint8_t tileIdx, float& u0, float& v0, float& u1, float& v1) {
    int tx = tileIdx % TILES_PER_ROW;
    int ty = tileIdx / TILES_PER_ROW;
    const float eps = 0.0012f;
    u0 = tx / (float)TILES_PER_ROW + eps;
    v0 = ty / (float)TILES_PER_ROW + eps;
    u1 = (tx + 1) / (float)TILES_PER_ROW - eps;
    v1 = (ty + 1) / (float)TILES_PER_ROW - eps;
}

void TextureAtlas::generate() {
    pixels.assign(ATLAS_SIZE * ATLAS_SIZE * 4, 255);

    auto setPx = [&](int tile, int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
        int ax = (tile % TILES_PER_ROW) * TILE_SIZE + x;
        int ay = (tile / TILES_PER_ROW) * TILE_SIZE + y;
        int idx = (ay * ATLAS_SIZE + ax) * 4;
        pixels[idx] = r; pixels[idx + 1] = g; pixels[idx + 2] = b; pixels[idx + 3] = a;
    };

    auto noiseFill = [&](int tile, int r, int g, int b, int var, int seed) {
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                int d = (int)(thash(x, y, seed) % (var * 2 + 1)) - var;
                setPx(tile, x, y,
                      (uint8_t)std::clamp(r + d, 0, 255),
                      (uint8_t)std::clamp(g + d, 0, 255),
                      (uint8_t)std::clamp(b + d, 0, 255));
            }
    };

    noiseFill(0, 74, 128, 52, 18, 1);
    noiseFill(1, 108, 76, 48, 14, 2);
    for (int x = 0; x < 16; ++x) {
        int h = 3 + (thash(x, 0, 99) % 3);
        for (int y = 0; y < h; ++y) {
            int d = (int)(thash(x, y, 5) % 24) - 12;
            setPx(1, x, y, std::clamp(74 + d, 0, 255), std::clamp(128 + d, 0, 255), std::clamp(52 + d, 0, 255));
        }
    }
    noiseFill(2, 105, 74, 46, 15, 3);
    noiseFill(3, 118, 120, 124, 18, 4);
    noiseFill(4, 208, 190, 134, 12, 5);
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            int streak = (thash(x / 2, y / 4, 7) % 26) - 13;
            setPx(5, x, y, std::clamp(88 + streak, 0, 255), std::clamp(58 + streak, 0, 255), std::clamp(36 + streak, 0, 255));
        }
    noiseFill(6, 168, 130, 82, 10, 8);
    for (int i = 0; i < 16; ++i) {
        setPx(6, i, 0, 82, 54, 32); setPx(6, i, 15, 82, 54, 32);
        setPx(6, 0, i, 82, 54, 32); setPx(6, 15, i, 82, 54, 32);
    }
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            bool seam = (y % 4 == 0) || (x == ((y / 4) * 5) % 16);
            int d = seam ? -35 : ((int)(thash(x, y, 10) % 16) - 8);
            setPx(7, x, y, std::clamp(158 + d, 0, 255), std::clamp(118 + d, 0, 255), std::clamp(74 + d, 0, 255));
        }
    noiseFill(8, 104, 106, 110, 24, 11);
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x)
            if (y % 5 == 0 || (x + (y / 5) * 4) % 8 == 0) setPx(8, x, y, 62, 64, 68);
    noiseFill(9, 135, 146, 158, 8, 12);
    for (int i = 0; i < 16; ++i) {
        setPx(9, i, 0, 80, 88, 96); setPx(9, i, 15, 80, 88, 96);
        setPx(9, 0, i, 80, 88, 96); setPx(9, 15, i, 80, 88, 96);
    }
    setPx(9, 2, 2, 200, 210, 220); setPx(9, 13, 2, 200, 210, 220);
    setPx(9, 2, 13, 200, 210, 220); setPx(9, 13, 13, 200, 210, 220);
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            bool rust = (thash(x / 2, y / 2, 44) % 5) < 2;
            int r = rust ? 142 : 95, g = rust ? 68 : 98, b = rust ? 36 : 102;
            int d = (thash(x, y, 13) % 20) - 10;
            if (x % 4 == 0) { r -= 16; g -= 16; b -= 16; }
            setPx(10, x, y, std::clamp(r + d, 0, 255), std::clamp(g + d, 0, 255), std::clamp(b + d, 0, 255));
        }
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            if (thash(x, y, 14) % 6 == 0) setPx(11, x, y, 25, 48, 22, 0);
            else {
                int d = (thash(x, y, 15) % 24) - 12;
                setPx(11, x, y, std::clamp(44 + d, 0, 255), std::clamp(92 + d, 0, 255), std::clamp(40 + d, 0, 255));
            }
        }
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            int wave = ((x + y) % 6 == 0) ? 25 : 0;
            setPx(12, x, y, 32 + wave, 112 + wave, 185 + wave / 2, 185);
        }
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            bool edge = (x == 0 || y == 0 || x == 15 || y == 15);
            if (edge) setPx(13, x, y, 170, 200, 215, 220);
            else if (x == y - 2 || x == y + 3) setPx(13, x, y, 220, 240, 250, 120);
            else setPx(13, x, y, 120, 180, 210, 45);
        }
    noiseFill(14, 138, 136, 128, 14, 16);
    for (int x = 0; x < 16; ++x) setPx(14, x, 8, 98, 96, 90);

    auto makeOre = [&](int tile, uint8_t or_, uint8_t og, uint8_t ob, int seed) {
        noiseFill(tile, 114, 116, 120, 15, seed);
        for (int i = 0; i < 18; ++i) {
            int ox = 2 + (thash(i, 1, seed) % 12);
            int oy = 2 + (thash(i, 2, seed) % 12);
            setPx(tile, ox, oy, or_, og, ob);
            setPx(tile, ox + 1, oy, or_, og, ob);
        }
    };
    makeOre(15, 26, 26, 30, 20);
    makeOre(16, 198, 122, 74, 21);
    makeOre(17, 224, 205, 48, 22);
    makeOre(18, 66, 196, 212, 23);

    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            if (x >= 6 && x <= 9 && y >= 5) setPx(19, x, y, 120, 78, 42);
            else if (x >= 6 && x <= 9 && y >= 1 && y <= 4) setPx(19, x, y, 255, 190 - y * 20, 40);
            else setPx(19, x, y, 0, 0, 0, 0);
        }
    noiseFill(20, 82, 48, 28, 10, 24);
    for (int y = 3; y < 13; ++y)
        for (int x = 4; x < 12; ++x)
            if ((x - 8)*(x - 8) + (y - 8)*(y - 8) < 14) setPx(20, x, y, 255, 130 + (y % 4) * 25, 20);

    noiseFill(21, 96, 98, 102, 12, 25);
    noiseFill(22, 96, 98, 102, 12, 25);
    for (int y = 7; y <= 14; ++y)
        for (int x = 4; x <= 11; ++x)
            setPx(21, x, y, (y > 9) ? 255 : 40, (y > 9) ? 110 : 35, 20);

    noiseFill(23, 146, 102, 62, 10, 26);
    for (int x = 2; x < 14; ++x) { setPx(23, x, 3, 180, 185, 190); setPx(23, x, 12, 90, 58, 30); }
    noiseFill(24, 128, 86, 48, 8, 27);
    for (int x = 1; x < 15; ++x) setPx(24, x, 8, 52, 34, 20);
    setPx(24, 11, 6, 210, 190, 60); setPx(24, 11, 10, 210, 190, 60);
    noiseFill(25, 138, 92, 44, 10, 28);
    for (int i = 0; i < 16; ++i) { setPx(25, i, 5, 50, 52, 55); setPx(25, 0, i, 50, 52, 55); setPx(25, 15, i, 50, 52, 55); }
    setPx(25, 7, 6, 220, 200, 70); setPx(25, 8, 6, 220, 200, 70);
    noiseFill(26, 48, 96, 56, 8, 29);
    for (int x = 2; x < 14; ++x) for (int y = 1; y < 5; ++y) setPx(26, x, y, 180, 175, 160);
    noiseFill(27, 130, 88, 48, 12, 30);
    setPx(27, 12, 8, 220, 200, 60);
    noiseFill(28, 102, 112, 122, 10, 31);
    setPx(28, 12, 8, 210, 80, 40);
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            bool spike = ((x == 3 || x == 8 || x == 12) && y > 2) || (y > 12);
            setPx(29, x, y, spike ? 148 : 0, spike ? 105 : 0, spike ? 60 : 0, spike ? 255 : 0);
        }
    noiseFill(30, 156, 54, 42, 10, 32);
    for (int x = 0; x < 16; ++x) { setPx(30, x, 4, 70, 72, 76); setPx(30, x, 11, 70, 72, 76); }
    noiseFill(31, 68, 86, 54, 10, 33);
    for (int i = 0; i < 16; ++i) { setPx(31, i, 0, 35, 45, 30); setPx(31, i, 15, 35, 45, 30); }
    setPx(31, 7, 7, 230, 190, 50); setPx(31, 8, 7, 230, 190, 50);
    noiseFill(32, 46, 104, 168, 10, 34);
    for (int i = 0; i < 16; ++i) { setPx(32, i, 7, 230, 210, 50); setPx(32, 7, i, 230, 210, 50); }
    noiseFill(33, 64, 68, 62, 6, 35);
    setPx(33, 8, 5, 255, 40, 40); setPx(33, 9, 5, 255, 40, 40);

    auto iconShape = [&](int tile, uint8_t r, uint8_t g, uint8_t b, int mode) {
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                bool fill = false;
                if (mode == 0) fill = (x + y >= 13 && x + y <= 16 && x > 2 && y > 2) || (x > 9 && y < 7);
                else if (mode == 1) fill = (y >= 6 && y <= 10 && x >= 2 && x <= 13) || (x >= 3 && x <= 6 && y >= 9 && y <= 14);
                else if (mode == 2) fill = (x - 8)*(x - 8) + (y - 8)*(y - 8) <= 22;
                else if (mode == 3) fill = (x >= 5 && x <= 10 && y >= 2 && y <= 13);
                else fill = (x >= 3 && x <= 12 && y >= 3 && y <= 12);
                if (fill) {
                    int d = (thash(x, y, tile) % 24) - 12;
                    setPx(tile, x, y, std::clamp((int)r + d, 0, 255), std::clamp((int)g + d, 0, 255), std::clamp((int)b + d, 0, 255));
                } else {
                    setPx(tile, x, y, 0, 0, 0, 0);
                }
            }
    };

    iconShape(34, 155, 155, 160, 0);
    iconShape(35, 130, 145, 155, 0);
    iconShape(36, 200, 210, 225, 0);
    iconShape(37, 195, 220, 235, 0);
    iconShape(38, 165, 120, 72, 0);
    iconShape(39, 150, 115, 75, 0);
    iconShape(40, 185, 190, 195, 0);
    iconShape(41, 160, 110, 58, 0);
    iconShape(42, 138, 92, 54, 1);
    iconShape(43, 125, 128, 135, 1);
    iconShape(44, 165, 95, 42, 1);
    iconShape(45, 210, 60, 50, 4);
    iconShape(46, 175, 140, 90, 3);
    iconShape(47, 190, 48, 48, 3);
    iconShape(48, 215, 175, 65, 3);
    iconShape(49, 148, 102, 58, 4);
    iconShape(50, 132, 134, 138, 2);
    iconShape(51, 38, 38, 44, 2);
    iconShape(52, 196, 112, 68, 2);
    iconShape(53, 185, 195, 205, 4);
    iconShape(54, 65, 195, 215, 2);
    iconShape(55, 95, 225, 240, 4);
    iconShape(56, 222, 205, 58, 2);
    iconShape(57, 240, 225, 75, 2);
    iconShape(58, 72, 72, 78, 2);
    iconShape(59, 215, 210, 195, 4);
    iconShape(60, 138, 84, 46, 4);
    iconShape(61, 168, 128, 82, 2);
    iconShape(62, 205, 42, 78, 2);
    iconShape(63, 195, 145, 95, 2);
    iconShape(64, 195, 62, 62, 2);
    iconShape(65, 152, 82, 42, 2);
    iconShape(66, 65, 165, 235, 3);
    iconShape(67, 235, 235, 235, 4);
    iconShape(68, 85, 225, 125, 3);
    iconShape(69, 88, 112, 132, 4);
}
