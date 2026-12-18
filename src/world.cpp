#include "world.h"
#include "textures.h"
#include <cmath>
#include <fstream>
#include <sys/stat.h>

World::~World() {
    for (auto& kv : chunks) delete kv.second;
    chunks.clear();
}

Chunk* World::getChunk(int cx, int cz) const {
    auto it = chunks.find(chunkKey(cx, cz));
    return it == chunks.end() ? nullptr : it->second;
}

uint8_t World::getBlock(int x, int y, int z) const {
    if (y < 0 || y >= Chunk::SY) return BLK_AIR;
    int cx = (x >= 0) ? (x / Chunk::SX) : ((x + 1) / Chunk::SX - 1);
    int cz = (z >= 0) ? (z / Chunk::SZ) : ((z + 1) / Chunk::SZ - 1);
    Chunk* c = getChunk(cx, cz);
    if (!c) return BLK_AIR;
    int lx = x - cx * Chunk::SX;
    int lz = z - cz * Chunk::SZ;
    return c->get(lx, y, lz);
}

void World::setBlock(int x, int y, int z, uint8_t b, bool markModified) {
    if (y <= 0 || y >= Chunk::SY) return;
    int cx = (x >= 0) ? (x / Chunk::SX) : ((x + 1) / Chunk::SX - 1);
    int cz = (z >= 0) ? (z / Chunk::SZ) : ((z + 1) / Chunk::SZ - 1);
    Chunk* c = getOrGenChunk(cx, cz);
    int lx = x - cx * Chunk::SX;
    int lz = z - cz * Chunk::SZ;
    c->set(lx, y, lz, b);
    if (markModified) c->modified = true;

    if (b == BLK_AIR) {
        blockHP.erase({x, y, z});
        chests.erase({x, y, z});
    } else {
        blockHP[{x, y, z}] = getBlockMaxHP(b);
    }

    if (b == BLK_CHEST && chests.find({x, y, z}) == chests.end()) {
        chests[{x, y, z}] = ChestData{};
    }

    if (lx == 0) if (Chunk* n = getChunk(cx - 1, cz)) n->dirty = true;
    if (lx == Chunk::SX - 1) if (Chunk* n = getChunk(cx + 1, cz)) n->dirty = true;
    if (lz == 0) if (Chunk* n = getChunk(cx, cz - 1)) n->dirty = true;
    if (lz == Chunk::SZ - 1) if (Chunk* n = getChunk(cx, cz + 1)) n->dirty = true;
    refreshLights();
}

int World::getSurfaceY(int x, int z) const {
    for (int y = Chunk::SY - 2; y >= 1; --y) {
        uint8_t b = getBlock(x, y, z);
        if (b != BLK_AIR && b != BLK_LEAVES && b != BLK_WATER) return y;
    }
    return 24;
}

Chunk* World::getOrGenChunk(int cx, int cz) {
    if (Chunk* c = getChunk(cx, cz)) return c;
    Chunk* c = new Chunk();
    c->cx = cx; c->cz = cz;
    chunks[chunkKey(cx, cz)] = c;
    generateChunk(c);
    for (int dx = -1; dx <= 1; ++dx)
        for (int dz = -1; dz <= 1; ++dz)
            if (Chunk* n = getChunk(cx + dx, cz + dz)) n->dirty = true;
    return c;
}

void World::generateChunk(Chunk* c) {
    const int seaLevel = 16;
    for (int lx = 0; lx < Chunk::SX; ++lx) {
        for (int lz = 0; lz < Chunk::SZ; ++lz) {
            int wx = c->cx * Chunk::SX + lx;
            int wz = c->cz * Chunk::SZ + lz;

            float distFromCenter = std::sqrt((float)(wx * wx + wz * wz)) / 260.0f;
            float islandFalloff = std::max(0.0f, distFromCenter - 0.55f) * 32.0f;

            float n1 = noise.fbm2(wx * 0.012f, wz * 0.012f, 4);
            float mountain = std::pow(noise.fbm2(wx * 0.025f + 50, wz * 0.025f + 50, 3), 2.0f) * 24.0f;
            int h = (int)(13.0f + n1 * 18.0f + mountain - islandFalloff);
            h = std::clamp(h, 4, Chunk::SY - 12);

            for (int y = 0; y < Chunk::SY; ++y) {
                uint8_t blk = BLK_AIR;
                if (y == 0) blk = BLK_CONCRETE;
                else if (y < h - 3) {
                    blk = BLK_STONE;
                    float oreR = noise.hash3(wx, y, wz);
                    if (y < 22 && oreR > 0.965f) blk = BLK_IRON_ORE;
                    else if (y < 18 && oreR > 0.945f) blk = BLK_SULFUR_ORE;
                    else if (y < 26 && oreR > 0.92f) blk = BLK_COAL_ORE;
                    else if (y < 12 && oreR > 0.985f) blk = BLK_HQM_ORE;
                } else if (y < h) {
                    blk = (h <= seaLevel + 1) ? BLK_SAND : BLK_DIRT;
                } else if (y == h) {
                    if (h <= seaLevel + 1) blk = BLK_SAND;
                    else if (h > 31) blk = BLK_STONE;
                    else blk = BLK_GRASS;
                } else if (y <= seaLevel) {
                    blk = BLK_WATER;
                }
                c->blocks[(y * Chunk::SZ + lz) * Chunk::SX + lx] = blk;
            }

            if (h > seaLevel + 1 && h <= 30) {
                float tr = noise.hash2(wx, wz);
                if (tr > 0.986f && lx >= 2 && lx <= 13 && lz >= 2 && lz <= 13) {
                    int th = 4 + (int)(noise.hash2(wx + 7, wz - 3) * 3);
                    for (int ty = 1; ty <= th; ++ty)
                        c->blocks[((h + ty) * Chunk::SZ + lz) * Chunk::SX + lx] = BLK_LOG;
                    for (int dy = th - 1; dy <= th + 2; ++dy) {
                        int r = (dy == th + 2) ? 1 : 2;
                        for (int dx = -r; dx <= r; ++dx)
                            for (int dz = -r; dz <= r; ++dz)
                                if (std::abs(dx) + std::abs(dz) <= r + 1) {
                                    int nx = lx + dx, nz = lz + dz, ny = h + dy;
                                    if (ny < Chunk::SY && c->get(nx, ny, nz) == BLK_AIR)
                                        c->blocks[(ny * Chunk::SZ + nz) * Chunk::SX + nx] = BLK_LEAVES;
                                }
                    }
                } else if (tr < 0.008f) {
                    c->blocks[((h + 1) * Chunk::SZ + lz) * Chunk::SX + lx] = BLK_BARREL;
                } else if (tr > 0.008f && tr < 0.013f) {
                    c->blocks[((h + 1) * Chunk::SZ + lz) * Chunk::SX + lx] = BLK_IRON_ORE;
                }
            }
        }
    }

    if ((std::abs(c->cx) % 5 == 2) && (std::abs(c->cz) % 5 == 2)) {
        int baseH = 20;
        for (int lx = 4; lx <= 11; ++lx)
            for (int lz = 4; lz <= 11; ++lz) {
                for (int y = baseH - 2; y <= baseH + 4; ++y) {
                    bool wall = (lx == 4 || lx == 11 || lz == 4 || lz == 11);
                    bool door = (lx == 7 && lz == 4 && y <= baseH + 2);
                    if (y == baseH) c->set(lx, y, lz, BLK_CONCRETE);
                    else if (y == baseH + 4) c->set(lx, y, lz, BLK_RUST_WALL);
                    else if (wall && !door && y > baseH) c->set(lx, y, lz, BLK_CONCRETE);
                    else if (y > baseH) c->set(lx, y, lz, BLK_AIR);
                }
            }
        c->set(8, baseH + 1, 8, BLK_CRATE);
        c->set(6, baseH + 1, 9, BLK_BARREL);
        c->set(9, baseH + 1, 6, BLK_BARREL);
    }
    c->dirty = true;
}

void World::refreshLights() {
    lightSources.clear();
    for (auto& kv : chunks) {
        Chunk* c = kv.second;
        for (int y = 1; y < Chunk::SY; ++y)
            for (int z = 0; z < Chunk::SZ; ++z)
                for (int x = 0; x < Chunk::SX; ++x)
                    if (isBlockLightSource(c->get(x, y, z)))
                        lightSources.push_back({c->cx * Chunk::SX + x, y, c->cz * Chunk::SZ + z});
    }
}

void World::rebuildChunkMesh(Chunk* c) {
    c->solidVerts.clear(); c->solidIdx.clear();
    c->waterVerts.clear(); c->waterIdx.clear();

    static const int dirs[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    static const float facePos[6][4][3] = {
        {{1,0,1},{1,0,0},{1,1,0},{1,1,1}},
        {{0,0,0},{0,0,1},{0,1,1},{0,1,0}},
        {{0,1,1},{1,1,1},{1,1,0},{0,1,0}},
        {{0,0,0},{1,0,0},{1,0,1},{0,0,1}},
        {{0,0,1},{1,0,1},{1,1,1},{0,1,1}},
        {{1,0,0},{0,0,0},{0,1,0},{1,1,0}}
    };
    static const float faceShade[6] = {0.82f, 0.78f, 1.0f, 0.55f, 0.88f, 0.72f};

    auto occ = [&](int wx, int wy, int wz) -> int {
        uint8_t b = getBlock(wx, wy, wz);
        return (!isBlockTransparent(b)) ? 1 : 0;
    };

    for (int y = 0; y < Chunk::SY; ++y) {
        for (int z = 0; z < Chunk::SZ; ++z) {
            for (int x = 0; x < Chunk::SX; ++x) {
                uint8_t blk = c->get(x, y, z);
                if (blk == BLK_AIR) continue;
                int wx = c->cx * Chunk::SX + x;
                int wz = c->cz * Chunk::SZ + z;
                bool isWater = (blk == BLK_WATER);

                for (int f = 0; f < 6; ++f) {
                    int nx = wx + dirs[f][0], ny = y + dirs[f][1], nz = wz + dirs[f][2];
                    uint8_t nb = getBlock(nx, ny, nz);
                    if (isWater) {
                        if (nb == BLK_WATER || !isBlockTransparent(nb)) continue;
                    } else {
                        if (!isBlockTransparent(nb)) continue;
                        if (blk == BLK_GLASS && nb == BLK_GLASS) continue;
                    }

                    uint8_t tex = 0;
                    getBlockTex(blk, f, tex);
                    float u0, v0, u1, v1;
                    TextureAtlas::getTileUV(tex, u0, v0, u1, v1);
                    float uvs[4][2] = {{u0, v1}, {u1, v1}, {u1, v0}, {u0, v0}};

                    float torch = 0.0f;
                    for (const auto& ls : lightSources) {
                        float dx = (float)(ls.x - nx), dy = (float)(ls.y - ny), dz = (float)(ls.z - nz);
                        float d2 = dx*dx + dy*dy + dz*dz;
                        if (d2 < 81.0f) {
                            float t = 1.0f - std::sqrt(d2) / 9.0f;
                            if (t > torch) torch = t;
                        }
                    }

                    auto& verts = isWater ? c->waterVerts : c->solidVerts;
                    auto& idx = isWater ? c->waterIdx : c->solidIdx;
                    if (verts.size() + 4 >= 65530) continue;

                    uint16_t base = (uint16_t)verts.size();
                    for (int v = 0; v < 4; ++v) {
                        float vx = wx + facePos[f][v][0];
                        float vy = y + facePos[f][v][1] - (isWater && f == 2 ? 0.12f : 0.0f);
                        float vz = wz + facePos[f][v][2];

                        int aoOcc = 0;
                        if (!isWater && f == 2) {
                            int ox = (facePos[f][v][0] > 0.5f) ? 1 : -1;
                            int oz = (facePos[f][v][2] > 0.5f) ? 1 : -1;
                            aoOcc = occ(wx + ox, y + 1, wz) + occ(wx, y + 1, wz + oz) + occ(wx + ox, y + 1, wz + oz);
                        } else if (!isWater && f != 3) {
                            int oy = (facePos[f][v][1] > 0.5f) ? 1 : -1;
                            aoOcc = occ(nx, ny + oy, nz);
                        }
                        float ao = 1.0f - aoOcc * 0.13f;
                        float light = faceShade[f] * ao;

                        uint8_t cr = (uint8_t)std::clamp((light + torch * 0.9f) * 255.0f, 0.0f, 255.0f);
                        uint8_t cg = (uint8_t)std::clamp((light + torch * 0.62f) * 255.0f, 0.0f, 255.0f);
                        uint8_t cb = (uint8_t)std::clamp((light + torch * 0.28f) * 255.0f, 0.0f, 255.0f);
                        uint8_t ca = isWater ? 190 : (uint8_t)(torch * 255.0f);
                        verts.push_back({vx, vy, vz, uvs[v][0], uvs[v][1], cr, cg, cb, ca});
                    }
                    idx.push_back(base); idx.push_back(base + 1); idx.push_back(base + 2);
                    idx.push_back(base); idx.push_back(base + 2); idx.push_back(base + 3);
                }
            }
        }
    }
    c->dirty = false;
    c->gpuDirty = true;
}

void World::updateAroundPlayer(const Vec3& pos) {
    int pcx = (int)std::floor(pos.x / Chunk::SX);
    int pcz = (int)std::floor(pos.z / Chunk::SZ);

    int rebuilt = 0;
    for (int dx = -viewDist; dx <= viewDist; ++dx) {
        for (int dz = -viewDist; dz <= viewDist; ++dz) {
            Chunk* c = getOrGenChunk(pcx + dx, pcz + dz);
            if (c->dirty && rebuilt < 2) {
                rebuildChunkMesh(c);
                rebuilt++;
            }
        }
    }
}

RaycastHit World::raycast(const Vec3& origin, const Vec3& dir, float maxDist) const {
    RaycastHit res;
    Vec3 p = origin;
    Vec3 step = dir.normalized() * 0.05f;
    int px = (int)std::floor(p.x), py = (int)std::floor(p.y), pz = (int)std::floor(p.z);

    for (float d = 0; d < maxDist; d += 0.05f) {
        p += step;
        int bx = (int)std::floor(p.x), by = (int)std::floor(p.y), bz = (int)std::floor(p.z);
        if (bx == px && by == py && bz == pz) continue;
        uint8_t b = getBlock(bx, by, bz);
        if (b != BLK_AIR && b != BLK_WATER) {
            res.hit = true;
            res.bx = bx; res.by = by; res.bz = bz;
            res.nx = px - bx; res.ny = py - by; res.nz = pz - bz;
            res.blk = b;
            return res;
        }
        px = bx; py = by; pz = bz;
    }
    return res;
}

void World::explode(const Vec3& center, float radius) {
    int r = (int)std::ceil(radius);
    int cx = (int)std::floor(center.x);
    int cy = (int)std::floor(center.y);
    int cz = (int)std::floor(center.z);
    for (int dy = -r; dy <= r; ++dy)
        for (int dz = -r; dz <= r; ++dz)
            for (int dx = -r; dx <= r; ++dx) {
                float d = std::sqrt((float)(dx*dx + dy*dy + dz*dz));
                if (d <= radius && cy + dy > 1) {
                    uint8_t b = getBlock(cx + dx, cy + dy, cz + dz);
                    if (b != BLK_AIR && b != BLK_CONCRETE) {
                        int& hp = blockHP[{cx + dx, cy + dy, cz + dz}];
                        if (hp <= 0) hp = getBlockMaxHP(b);
                        hp -= (int)(260.0f * (1.0f - d / (radius + 0.5f)));
                        if (hp <= 0) setBlock(cx + dx, cy + dy, cz + dz, BLK_AIR);
                    }
                }
            }
}

bool World::saveToFile(const std::string& path, const Vec3& playerPos, float hp, float hunger,
                       float thirst, float warmth, float timeOfDay, int dayCount,
                       const ItemStack* inv, int invSize, bool hasArmor) {
    mkdir("saves", 0755);
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    uint32_t magic = 0x52435331;
    f.write((char*)&magic, 4);
    f.write((char*)&seed, 4);
    f.write((char*)&playerPos, sizeof(Vec3));
    f.write((char*)&hp, 4); f.write((char*)&hunger, 4);
    f.write((char*)&thirst, 4); f.write((char*)&warmth, 4);
    f.write((char*)&timeOfDay, 4); f.write((char*)&dayCount, 4);
    f.write((char*)&hasSleepingBag, sizeof(bool));
    f.write((char*)&respawnPos, sizeof(Vec3));
    f.write((char*)&hasArmor, sizeof(bool));
    f.write((char*)&invSize, 4);
    f.write((char*)inv, sizeof(ItemStack) * invSize);

    std::vector<Chunk*> modChunks;
    for (auto& kv : chunks) if (kv.second->modified) modChunks.push_back(kv.second);
    uint32_t mc = (uint32_t)modChunks.size();
    f.write((char*)&mc, 4);
    for (Chunk* c : modChunks) {
        f.write((char*)&c->cx, 4);
        f.write((char*)&c->cz, 4);
        f.write((char*)c->blocks, sizeof(c->blocks));
    }

    uint32_t cc = (uint32_t)chests.size();
    f.write((char*)&cc, 4);
    for (auto& kv : chests) {
        f.write((char*)&kv.first, sizeof(BlockCoord));
        f.write((char*)&kv.second, sizeof(ChestData));
    }
    return true;
}

bool World::loadFromFile(const std::string& path, Vec3& playerPos, float& hp, float& hunger,
                         float& thirst, float& warmth, float& timeOfDay, int& dayCount,
                         ItemStack* inv, int invSize, bool& hasArmor) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    uint32_t magic = 0;
    f.read((char*)&magic, 4);
    if (magic != 0x52435331) return false;
    f.read((char*)&seed, 4);
    noise.seed = seed;
    f.read((char*)&playerPos, sizeof(Vec3));
    f.read((char*)&hp, 4); f.read((char*)&hunger, 4);
    f.read((char*)&thirst, 4); f.read((char*)&warmth, 4);
    f.read((char*)&timeOfDay, 4); f.read((char*)&dayCount, 4);
    f.read((char*)&hasSleepingBag, sizeof(bool));
    f.read((char*)&respawnPos, sizeof(Vec3));
    f.read((char*)&hasArmor, sizeof(bool));
    int savedInv = 0;
    f.read((char*)&savedInv, 4);
    f.read((char*)inv, sizeof(ItemStack) * std::min(invSize, savedInv));

    uint32_t mc = 0;
    f.read((char*)&mc, 4);
    for (uint32_t i = 0; i < mc; ++i) {
        int cx, cz;
        f.read((char*)&cx, 4); f.read((char*)&cz, 4);
        Chunk* c = getOrGenChunk(cx, cz);
        f.read((char*)c->blocks, sizeof(c->blocks));
        c->modified = true;
        c->dirty = true;
    }

    uint32_t cc = 0;
    f.read((char*)&cc, 4);
    chests.clear();
    for (uint32_t i = 0; i < cc; ++i) {
        BlockCoord bc; ChestData cd;
        f.read((char*)&bc, sizeof(BlockCoord));
        f.read((char*)&cd, sizeof(ChestData));
        chests[bc] = cd;
    }
    refreshLights();
    return true;
}
```

#### `src/entities.h`
```cpp
#pragma once
#include "math.h"
#include "items.h"
#include <vector>

enum EntityType {
    ENT_DEER = 0,
    ENT_BOAR,
    ENT_WOLF,
    ENT_BANDIT,
    ENT_DROP_ITEM
};

struct Entity {
    EntityType type;
    Vec3 pos;
    Vec3 vel;
    float yaw = 0;
    float hp = 40;
    float maxHp = 40;
    float aiTimer = 0;
    float attackCooldown = 0;
    ItemStack drop{ITEM_NONE, 0};
    bool dead = false;
};

struct Projectile {
    Vec3 pos;
    Vec3 vel;
    float damage = 20;
    float life = 3.0f;
    bool fromPlayer = true;
    bool isExplosive = false;
};

struct Particle {
    Vec3 pos;
    Vec3 vel;
    float life = 0.5f;
    uint8_t r, g, b;
    float size = 0.14f;
};

struct PlacedC4 {
    int bx, by, bz;
    float timer = 3.5f;
};

class World;

class EntityManager {
public:
    std::vector<Entity> entities;
    std::vector<Projectile> projectiles;
    std::vector<Particle> particles;
    std::vector<PlacedC4> activeC4;

    void spawnParticles(const Vec3& p, uint8_t r, uint8_t g, uint8_t b, int count, float speed = 3.5f);
    void spawnDrop(const Vec3& p, ItemID id, uint16_t count);
    void spawnAmbient(World& w, const Vec3& playerPos, bool isNight);
    void spawnRaidWave(World& w, const Vec3& targetPos, int count);
    void update(float dt, World& w, const Vec3& playerPos, float& playerHP, bool hasArmor, bool& playerHitFlag);
};
