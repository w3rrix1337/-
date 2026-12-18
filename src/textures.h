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
