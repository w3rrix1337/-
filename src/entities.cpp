#include "entities.h"
#include "world.h"
#include <cmath>
#include <cstdlib>

void EntityManager::spawnParticles(const Vec3& p, uint8_t r, uint8_t g, uint8_t b, int count, float speed) {
    for (int i = 0; i < count; ++i) {
        if (particles.size() > 160) break;
        Vec3 v(((rand() % 200) / 100.0f - 1.0f) * speed,
               ((rand() % 100) / 100.0f + 0.3f) * speed,
               ((rand() % 200) / 100.0f - 1.0f) * speed);
        particles.push_back({p, v, 0.4f + (rand() % 40) / 100.0f, r, g, b, 0.12f});
    }
}

void EntityManager::spawnDrop(const Vec3& p, ItemID id, uint16_t count) {
    if (id == ITEM_NONE || count == 0) return;
    Entity e;
    e.type = ENT_DROP_ITEM;
    e.pos = p + Vec3(0, 0.4f, 0);
    e.vel = Vec3(((rand() % 100) / 100.0f - 0.5f) * 2.0f, 3.0f, ((rand() % 100) / 100.0f - 0.5f) * 2.0f);
    e.drop = {id, count};
    e.hp = 999;
    entities.push_back(e);
}

void EntityManager::spawnAmbient(World& w, const Vec3& playerPos, bool isNight) {
    int mobCount = 0;
    for (auto& e : entities) if (e.type != ENT_DROP_ITEM) mobCount++;
    if (mobCount >= 12) return;

    float ang = (rand() % 628) / 100.0f;
    float dist = 18.0f + (rand() % 22);
    int sx = (int)(playerPos.x + std::cos(ang) * dist);
    int sz = (int)(playerPos.z + std::sin(ang) * dist);
    int sy = w.getSurfaceY(sx, sz);
    if (sy <= 16) return;

    Entity e;
    int r = rand() % 100;
    if (isNight && r < 45) {
        e.type = ENT_BANDIT; e.hp = e.maxHp = 65;
    } else if (r < 40) {
        e.type = ENT_DEER; e.hp = e.maxHp = 35;
    } else if (r < 75) {
        e.type = ENT_BOAR; e.hp = e.maxHp = 45;
    } else {
        e.type = ENT_WOLF; e.hp = e.maxHp = 40;
    }
    e.pos = Vec3((float)sx + 0.5f, (float)sy + 1.2f, (float)sz + 0.5f);
    entities.push_back(e);
}

void EntityManager::spawnRaidWave(World& w, const Vec3& targetPos, int count) {
    for (int i = 0; i < count; ++i) {
        float ang = (i / (float)count) * 6.283f;
        int sx = (int)(targetPos.x + std::cos(ang) * 26.0f);
        int sz = (int)(targetPos.z + std::sin(ang) * 26.0f);
        int sy = w.getSurfaceY(sx, sz);
        Entity e;
        e.type = ENT_BANDIT;
        e.hp = e.maxHp = 75;
        e.pos = Vec3((float)sx + 0.5f, (float)sy + 1.5f, (float)sz + 0.5f);
        entities.push_back(e);
    }
}

void EntityManager::update(float dt, World& w, const Vec3& playerPos, float& playerHP, bool hasArmor, bool& playerHitFlag) {
    for (size_t i = 0; i < activeC4.size();) {
        activeC4[i].timer -= dt;
        if (activeC4[i].timer <= 0) {
            Vec3 c(activeC4[i].bx + 0.5f, activeC4[i].by + 0.5f, activeC4[i].bz + 0.5f);
            w.setBlock(activeC4[i].bx, activeC4[i].by, activeC4[i].bz, BLK_AIR);
            w.explode(c, 3.6f);
            spawnParticles(c, 255, 130, 30, 28, 8.0f);
            for (auto& e : entities) {
                if (e.type != ENT_DROP_ITEM && (e.pos - c).len() < 6.0f) {
                    e.hp -= 120.0f;
                    if (e.hp <= 0) e.dead = true;
                }
            }
            activeC4.erase(activeC4.begin() + i);
        } else {
            ++i;
        }
    }

    for (size_t i = 0; i < particles.size();) {
        particles[i].vel.y -= 12.0f * dt;
        particles[i].pos += particles[i].vel * dt;
        particles[i].life -= dt;
        if (particles[i].life <= 0) particles.erase(particles.begin() + i);
        else ++i;
    }

    for (size_t i = 0; i < projectiles.size();) {
        Projectile& p = projectiles[i];
        p.vel.y -= (p.isExplosive ? 14.0f : 4.5f) * dt;
        Vec3 next = p.pos + p.vel * dt;
        p.life -= dt;

        bool remove = (p.life <= 0);
        if (isBlockSolid(w.getBlock((int)std::floor(next.x), (int)std::floor(next.y), (int)std::floor(next.z)))) {
            if (p.isExplosive) {
                w.explode(next, 3.0f);
                spawnParticles(next, 255, 120, 30, 24, 7.0f);
            } else {
                spawnParticles(next, 200, 200, 180, 5, 2.5f);
            }
            remove = true;
        } else if (p.fromPlayer) {
            for (auto& e : entities) {
                if (e.type == ENT_DROP_ITEM || e.dead) continue;
                if ((e.pos + Vec3(0, 0.9f, 0) - next).len() < 1.0f) {
                    e.hp -= p.damage;
                    spawnParticles(next, 200, 30, 30, 8, 3.0f);
                    if (e.hp <= 0) e.dead = true;
                    remove = true;
                    break;
                }
            }
        } else {
            if ((playerPos + Vec3(0, 1.0f, 0) - next).len() < 0.85f) {
                float dmg = p.damage * (hasArmor ? 0.55f : 1.0f);
                playerHP -= dmg;
                playerHitFlag = true;
                remove = true;
            }
        }
        p.pos = next;
        if (remove) projectiles.erase(projectiles.begin() + i);
        else ++i;
    }

    for (size_t i = 0; i < entities.size();) {
        Entity& e = entities[i];
        if (e.dead) {
            if (e.type == ENT_DEER || e.type == ENT_BOAR || e.type == ENT_WOLF) {
                spawnDrop(e.pos, ITEM_RAW_MEAT, 2 + rand() % 2);
                spawnDrop(e.pos, ITEM_LEATHER, 1 + rand() % 3);
            } else if (e.type == ENT_BANDIT) {
                spawnDrop(e.pos, ITEM_SCRAP, 3 + rand() % 5);
                spawnDrop(e.pos, ITEM_AMMO, 4 + rand() % 6);
                if (rand() % 3 == 0) spawnDrop(e.pos, ITEM_SYRINGE, 1);
            }
            entities.erase(entities.begin() + i);
            continue;
        }

        Vec3 toPlayer = playerPos - e.pos;
        float dist = toPlayer.len();
        if (dist > 64.0f && e.type != ENT_DROP_ITEM) {
            entities.erase(entities.begin() + i);
            continue;
        }

        if (e.type == ENT_DROP_ITEM) {
            e.vel.y -= 18.0f * dt;
            e.pos += e.vel * dt;
            if (isBlockSolid(w.getBlock((int)std::floor(e.pos.x), (int)std::floor(e.pos.y - 0.1f), (int)std::floor(e.pos.z)))) {
                e.vel = Vec3(0, 0, 0);
                e.pos.y = std::floor(e.pos.y) + 0.15f;
            }
            ++i;
            continue;
        }

        e.aiTimer -= dt;
        e.attackCooldown -= dt;

        Vec3 moveDir(0, 0, 0);
        float speed = 2.6f;
        if (e.type == ENT_DEER) {
            if (dist < 10.0f) {
                moveDir = (e.pos - playerPos).normalized();
                speed = 4.6f;
            } else if (e.aiTimer <= 0) {
                e.yaw = ((rand() % 628) / 100.0f);
                e.aiTimer = 2.0f + (rand() % 3);
            } else {
                moveDir = Vec3(std::sin(e.yaw), 0, std::cos(e.yaw));
                speed = 1.4f;
            }
        } else if (e.type == ENT_WOLF || e.type == ENT_BOAR) {
            if (dist < 14.0f) {
                moveDir = Vec3(toPlayer.x, 0, toPlayer.z).normalized();
                speed = (e.type == ENT_WOLF) ? 4.4f : 3.4f;
                if (dist < 1.6f && e.attackCooldown <= 0) {
                    playerHP -= (e.type == ENT_WOLF ? 12.0f : 9.0f) * (hasArmor ? 0.6f : 1.0f);
                    playerHitFlag = true;
                    e.attackCooldown = 1.2f;
                }
            } else if (e.aiTimer <= 0) {
                e.yaw = ((rand() % 628) / 100.0f);
                e.aiTimer = 2.5f;
            }
        } else if (e.type == ENT_BANDIT) {
            if (dist < 24.0f) {
                if (dist > 7.5f) {
                    moveDir = Vec3(toPlayer.x, 0, toPlayer.z).normalized();
                    speed = 3.0f;
                }
                if (e.attackCooldown <= 0) {
                    Vec3 aim = (playerPos + Vec3(0, 1.1f, 0) - (e.pos + Vec3(0, 1.3f, 0))).normalized();
                    projectiles.push_back({e.pos + Vec3(0, 1.3f, 0), aim * 26.0f, 11.0f, 2.0f, false, false});
                    e.attackCooldown = 1.5f;
                }
            }
        }

        if (w.getBlock((int)std::floor(e.pos.x), (int)std::floor(e.pos.y + 0.2f), (int)std::floor(e.pos.z)) == BLK_SPIKES) {
            e.hp -= 18.0f * dt;
            if (e.hp <= 0) e.dead = true;
        }

        if (moveDir.lenSq() > 0.01f) e.yaw = std::atan2(moveDir.x, moveDir.z);
        e.vel.x = moveDir.x * speed;
        e.vel.z = moveDir.z * speed;
        e.vel.y -= 20.0f * dt;

        Vec3 np = e.pos + e.vel * dt;
        if (isBlockSolid(w.getBlock((int)std::floor(np.x), (int)std::floor(e.pos.y + 0.5f), (int)std::floor(np.z)))) {
            if (!isBlockSolid(w.getBlock((int)std::floor(np.x), (int)std::floor(e.pos.y + 1.5f), (int)std::floor(np.z)))) {
                e.vel.y = 6.5f;
            } else {
                np.x = e.pos.x; np.z = e.pos.z;
            }
        }
        if (isBlockSolid(w.getBlock((int)std::floor(np.x), (int)std::floor(np.y), (int)std::floor(np.z)))) {
            np.y = std::floor(np.y) + 1.0f;
            e.vel.y = 0;
        }
        e.pos = np;
        ++i;
    }
}
