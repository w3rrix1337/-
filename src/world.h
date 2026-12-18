#pragma once
#include "math.h"
#include "items.h"
#include <array>
#include <cstdint>
#include <map>
#include <unordered_map>
#include <vector>

struct WorldVertex {
    float x, y, z;
    float u, v;
    uint8_t r, g, b, a;
};

struct BlockCoord {
    int x, y, z;
    bool operator<(const BlockCoord& o) const {
        if (x != o.x) return x < o.x;
        if (y != o.y) return y < o.y;
        return z < o.z;
    }
};

struct ChestData {
    std::array<ItemStack, 16> slots{};
};

struct RaycastHit {
    bool hit = false;
    int bx = 0, by = 0, bz = 0;
    int nx = 0, ny = 0, nz = 0;
    uint8_t blk = 0;
};

struct Chunk {
    static constexpr int SX = 16;
    static constexpr int SY = 64;
    static constexpr int SZ = 16;

    int cx = 0, cz = 0;
    uint8_t blocks[SX * SY * SZ] = {0};
    bool dirty = true;
    bool modified = false;

    std::vector<WorldVertex> solidVerts;
    std::vector<uint16_t> solidIdx;
    std::vector<WorldVertex> waterVerts;
    std::vector<uint16_t> waterIdx;

    unsigned int vboSolid = 0, iboSolid = 0;
    unsigned int vboWater = 0, iboWater = 0;
    int solidCount = 0, waterCount = 0;
    bool gpuDirty = false;

    inline uint8_t get(int x, int y, int z) const {
        return blocks[(y * SZ + z) * SX + x];
    }
    inline void set(int x, int y, int z, uint8_t b) {
        blocks[(y * SZ + z) * SX + x] = b;
        dirty = true;
    }
};

class World {
public:
    uint32_t seed = 424242;
    FastNoise noise;
    int viewDist = 4;

    std::unordered_map<int64_t, Chunk*> chunks;
    std::map<BlockCoord, ChestData> chests;
    std::map<BlockCoord, int> blockHP;
    std::vector<BlockCoord> lightSources;

    bool hasSleepingBag = false;
    Vec3 respawnPos{0, 34, 0};
    bool hasTC = false;
    Vec3 tcPos{0, 0, 0};

    World() : noise(seed) {}
    ~World();

    static int64_t chunkKey(int cx, int cz) {
        return ((int64_t)cx << 32) | (uint32_t)cz;
    }

    Chunk* getChunk(int cx, int cz) const;
    Chunk* getOrGenChunk(int cx, int cz);
    void generateChunk(Chunk* c);
    void rebuildChunkMesh(Chunk* c);
    void updateAroundPlayer(const Vec3& pos);

    uint8_t getBlock(int x, int y, int z) const;
    void setBlock(int x, int y, int z, uint8_t b, bool markModified = true);
    int getSurfaceY(int x, int z) const;

    RaycastHit raycast(const Vec3& origin, const Vec3& dir, float maxDist) const;
    void explode(const Vec3& center, float radius);
    void refreshLights();

    bool saveToFile(const std::string& path, const Vec3& playerPos, float hp, float hunger,
                    float thirst, float warmth, float timeOfDay, int dayCount,
                    const ItemStack* inv, int invSize, bool hasArmor);
    bool loadFromFile(const std::string& path, Vec3& playerPos, float& hp, float& hunger,
                      float& thirst, float& warmth, float& timeOfDay, int& dayCount,
                      ItemStack* inv, int invSize, bool& hasArmor);
};
