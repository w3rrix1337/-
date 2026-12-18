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
