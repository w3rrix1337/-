#include "game.h"
#include "font8x8.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

bool Game::init(int w, int h) {
    input.init();
    audio.init();
    if (!renderer.init(w, h)) return false;

    bool loaded = world.loadFromFile(savePath, playerPos, hp, hunger, thirst, warmth,
                                     timeOfDay, dayCount, inv.data(), INV_SIZE, hasArmor);
    if (!loaded) {
        inv[0] = {ITEM_STONE_HATCHET, 1};
        inv[1] = {ITEM_STONE_PICKAXE, 1};
        inv[2] = {ITEM_TORCH, 4};
        inv[3] = {ITEM_BERRIES, 6};
        inv[4] = {ITEM_BANDAGE, 2};
        inv[5] = {ITEM_PLANKS, 12};

        world.updateAroundPlayer(playerPos);
        int sy = world.getSurfaceY(0, 0);
        playerPos = Vec3(0.5f, (float)sy + 2.0f, 0.5f);
        world.respawnPos = playerPos;
        showToast("ДОБРО ПОЖАЛОВАТЬ В RUSTCRAFT R36S!");
    } else {
        world.updateAroundPlayer(playerPos);
        showToast("МИР ЗАГРУЖЕН");
    }
    return true;
}

void Game::shutdown() {
    saveAndNotify();
    for (auto& kv : world.chunks) renderer.freeChunk(kv.second);
    renderer.shutdown();
    audio.shutdown();
    input.shutdown();
}

void Game::showToast(const std::string& msg) {
    toastMsg = msg;
    toastTimer = 2.6f;
}

void Game::saveAndNotify() {
    world.saveToFile(savePath, playerPos, hp, hunger, thirst, warmth,
                     timeOfDay, dayCount, inv.data(), INV_SIZE, hasArmor);
    showToast("МИР СОХРАНЕН");
}

int Game::countItem(ItemID id) const {
    int total = 0;
    for (const auto& s : inv) if (s.id == id) total += s.count;
    return total;
}

bool Game::addItem(ItemID id, uint16_t count) {
    if (id == ITEM_NONE || count == 0) return true;
    const ItemDef& def = getItemDef(id);
    for (auto& s : inv) {
        if (s.id == id && s.count < def.maxStack) {
            uint16_t add = std::min<uint16_t>(count, def.maxStack - s.count);
            s.count += add; count -= add;
            if (count == 0) return true;
        }
    }
    for (auto& s : inv) {
        if (s.id == ITEM_NONE || s.count == 0) {
            uint16_t add = std::min<uint16_t>(count, def.maxStack);
            s = {id, add}; count -= add;
            if (count == 0) return true;
        }
    }
    return false;
}

bool Game::consumeItem(ItemID id, uint16_t count) {
    if (countItem(id) < count) return false;
    for (auto& s : inv) {
        if (s.id == id) {
            uint16_t take = std::min<uint16_t>(count, s.count);
            s.count -= take; count -= take;
            if (s.count == 0) s.id = ITEM_NONE;
            if (count == 0) return true;
        }
    }
    return true;
}

bool Game::nearBlock(uint8_t blk, float radius) const {
    int r = (int)std::ceil(radius);
    int px = (int)std::floor(playerPos.x), py = (int)std::floor(playerPos.y), pz = (int)std::floor(playerPos.z);
    for (int dy = -2; dy <= 3; ++dy)
        for (int dz = -r; dz <= r; ++dz)
            for (int dx = -r; dx <= r; ++dx)
                if (world.getBlock(px + dx, py + dy, pz + dz) == blk) return true;
    return false;
}

void Game::update(float dt) {
    if (toastTimer > 0) toastTimer -= dt;
    if (hitFlash > 0) hitFlash -= dt * 3.0f;
    if (swingAnim > 0) swingAnim = std::max(0.0f, swingAnim - dt * 4.0f);
    if (actionCooldown > 0) actionCooldown -= dt;

    if (input.selectStartCombo()) {
        saveAndNotify();
        running = false;
        return;
    }

    if (input.pressed(BTN_Y)) {
        audio.play(SFX_UI);
        uiState = (uiState == UI_INV_CRAFT) ? UI_GAME : UI_INV_CRAFT;
        invSwapSlot = -1;
    } else if (input.pressed(BTN_START)) {
        audio.play(SFX_UI);
        uiState = (uiState == UI_PAUSE) ? UI_GAME : UI_PAUSE;
    } else if (input.pressed(BTN_SELECT)) {
        audio.play(SFX_UI);
        uiState = (uiState == UI_MAP) ? UI_GAME : UI_MAP;
    } else if (input.pressed(BTN_B) && uiState != UI_GAME) {
        audio.play(SFX_UI);
        uiState = UI_GAME;
        invSwapSlot = -1;
    }

    if (uiState == UI_PAUSE) {
        if (input.pressed(BTN_UP)) { pauseCursor = (pauseCursor + 4) % 5; audio.play(SFX_UI); }
        if (input.pressed(BTN_DOWN)) { pauseCursor = (pauseCursor + 1) % 5; audio.play(SFX_UI); }
        if (input.pressed(BTN_A)) {
            audio.play(SFX_UI);
            if (pauseCursor == 0) uiState = UI_GAME;
            else if (pauseCursor == 1) { world.viewDist = (world.viewDist == 4) ? 5 : (world.viewDist == 5 ? 3 : 4); }
            else if (pauseCursor == 2) { input.stickSensitivity = (input.stickSensitivity > 1.4f) ? 0.7f : input.stickSensitivity + 0.3f; }
            else if (pauseCursor == 3) { saveAndNotify(); uiState = UI_GAME; }
            else if (pauseCursor == 4) { saveAndNotify(); running = false; }
        }
        return;
    }

    if (uiState == UI_INV_CRAFT) {
        if (input.pressed(BTN_L1)) { craftCat = (craftCat + 4) % 5; craftCursor = 0; audio.play(SFX_UI); }
        if (input.pressed(BTN_R1)) { craftCat = (craftCat + 1) % 5; craftCursor = 0; audio.play(SFX_UI); }
        if (input.pressed(BTN_LEFT)) { invCursor = (invCursor + INV_SIZE - 1) % INV_SIZE; audio.play(SFX_UI); }
        if (input.pressed(BTN_RIGHT)) { invCursor = (invCursor + 1) % INV_SIZE; audio.play(SFX_UI); }
        if (input.pressed(BTN_UP)) { craftCursor = std::max(0, craftCursor - 1); audio.play(SFX_UI); }
        if (input.pressed(BTN_DOWN)) { craftCursor++; audio.play(SFX_UI); }

        if (input.pressed(BTN_X)) {
            if (invSwapSlot < 0) invSwapSlot = invCursor;
            else { std::swap(inv[invSwapSlot], inv[invCursor]); invSwapSlot = -1; }
            audio.play(SFX_UI);
        }

        std::vector<const Recipe*> catRecs;
        for (const auto& r : getRecipes()) if (r.cat == craftCat) catRecs.push_back(&r);
        if (!catRecs.empty()) {
            craftCursor %= (int)catRecs.size();
            if (input.pressed(BTN_A)) {
                const Recipe* rec = catRecs[craftCursor];
                bool stationOK = (rec->reqStation == 0) ||
                    (rec->reqStation == 1 && nearBlock(BLK_WORKBENCH, 5.0f)) ||
                    (rec->reqStation == 2 && nearBlock(BLK_FURNACE, 5.0f)) ||
                    (rec->reqStation == 3 && nearBlock(BLK_CAMPFIRE, 5.0f));
                if (!stationOK) {
                    showToast(rec->reqStation == 1 ? "НУЖЕН ВЕРСТАК РЯДОМ!" :
                              (rec->reqStation == 2 ? "НУЖНА ПЕЧЬ РЯДОМ!" : "НУЖЕН КОСТЕР РЯДОМ!"));
                } else {
                    bool hasAll = true;
                    for (const auto& req : rec->reqs) if (countItem(req.id) < req.count) hasAll = false;
                    if (hasAll) {
                        for (const auto& req : rec->reqs) consumeItem(req.id, req.count);
                        addItem(rec->output, rec->outCount);
                        audio.play(SFX_PLACE);
                        showToast("СКРАФЧЕНО: " + getItemDef(rec->output).name);
                    } else {
                        showToast("МАЛО РЕСУРСОВ!");
                    }
                }
            }
        }
        return;
    }

    if (uiState == UI_CHEST) {
        auto it = world.chests.find(openChestCoord);
        if (it == world.chests.end()) { uiState = UI_GAME; return; }
        if (input.pressed(BTN_LEFT)) chestCursor = (chestCursor + 15) % 16;
        if (input.pressed(BTN_RIGHT)) chestCursor = (chestCursor + 1) % 16;
        if (input.pressed(BTN_UP)) chestCursor = (chestCursor + 12) % 16;
        if (input.pressed(BTN_DOWN)) chestCursor = (chestCursor + 4) % 16;
        if (input.pressed(BTN_A)) {
            ItemStack& cs = it->second.slots[chestCursor];
            if (cs.id != ITEM_NONE && cs.count > 0) {
                addItem(cs.id, cs.count);
                cs = {ITEM_NONE, 0};
                audio.play(SFX_UI);
            }
        }
        if (input.pressed(BTN_X)) {
            ItemStack& hs = inv[hotbarSel];
            ItemStack& cs = it->second.slots[chestCursor];
            if (hs.id != ITEM_NONE && cs.id == ITEM_NONE) {
                cs = hs; hs = {ITEM_NONE, 0};
                audio.play(SFX_UI);
            }
        }
        return;
    }

    if (uiState == UI_MAP) return;

    timeOfDay += dt / 360.0f;
    if (timeOfDay >= 1.0f) {
        timeOfDay -= 1.0f;
        dayCount++;
        showToast("ДЕНЬ " + std::to_string(dayCount));
        if (dayCount % 3 == 0) {
            entities.spawnRaidWave(world, playerPos, 2 + dayCount / 3);
            showToast("ВНИМАНИЕ! РЕЙД МАРОДЕРОВ!");
        }
    }
    bool isNight = (timeOfDay < 0.22f || timeOfDay > 0.78f);

    hunger = std::max(0.0f, hunger - dt * 0.28f);
    thirst = std::max(0.0f, thirst - dt * 0.36f);
    bool nearHeat = nearBlock(BLK_CAMPFIRE, 5.0f) || nearBlock(BLK_FURNACE, 5.0f);
    float targetWarmth = nearHeat ? 100.0f : (isNight ? 20.0f : 75.0f) + (hasArmor ? 20.0f : 0.0f);
    warmth += (std::clamp(targetWarmth, 0.0f, 100.0f) - warmth) * dt * 0.15f;

    if (hunger <= 0.1f || thirst <= 0.1f || warmth <= 5.0f) hp -= dt * 2.5f;
    else if (hunger > 65.0f && thirst > 65.0f && hp < 100.0f) hp = std::min(100.0f, hp + dt * 0.8f);

    if (hp <= 0) {
        hp = 100.0f; hunger = 70.0f; thirst = 70.0f; warmth = 75.0f;
        playerPos = world.hasSleepingBag ? world.respawnPos : Vec3(0.5f, (float)world.getSurfaceY(0, 0) + 2.0f, 0.5f);
        playerVel = Vec3(0, 0, 0);
        showToast(world.hasSleepingBag ? "ВОЗРОЖДЕНИЕ У СПАЛЬНИКА" : "ВЫ ПОГИБЛИ");
    }

    spawnTimer -= dt;
    if (spawnTimer <= 0) {
        entities.spawnAmbient(world, playerPos, isNight);
        spawnTimer = 6.0f;
    }
    airdropTimer -= dt;
    if (airdropTimer <= 0) {
        airdropTimer = 240.0f;
        int ax = (int)playerPos.x + (rand() % 40) - 20;
        int az = (int)playerPos.z + (rand() % 40) - 20;
        int ay = world.getSurfaceY(ax, az) + 1;
        world.setBlock(ax, ay, az, BLK_AIRDROP);
        showToast("СБРОШЕН АИРДРОП НЕДАЛЕКО!");
    }

    yaw += input.lookX * 2.4f * dt;
    pitch = std::clamp(pitch - input.lookY * 2.0f * dt, -1.45f, 1.45f);

    Vec3 forward(std::sin(yaw), 0, -std::cos(yaw));
    Vec3 right(std::cos(yaw), 0, std::sin(yaw));
    Vec3 wish = forward * (-input.moveY) + right * input.moveX;
    if (wish.lenSq() > 1.0f) wish = wish.normalized();

    float moveSpd = input.held(BTN_B) ? 2.8f : 5.6f;
    playerVel.x = wish.x * moveSpd;
    playerVel.z = wish.z * moveSpd;

    bool inWater = (world.getBlock((int)std::floor(playerPos.x), (int)std::floor(playerPos.y + 0.3f), (int)std::floor(playerPos.z)) == BLK_WATER);
    if (inWater) {
        playerVel.y = std::max(-2.5f, playerVel.y - 8.0f * dt);
        if (input.held(BTN_A)) playerVel.y = 3.8f;
    } else {
        playerVel.y -= 21.0f * dt;
        if (onGround && input.pressed(BTN_A)) {
            playerVel.y = 7.4f;
            onGround = false;
        }
    }

    auto collides = [&](const Vec3& p) {
        for (float dy : {0.1f, 0.9f, 1.65f}) {
            for (float dx : {-0.28f, 0.28f}) {
                for (float dz : {-0.28f, 0.28f}) {
                    if (isBlockSolid(world.getBlock((int)std::floor(p.x + dx), (int)std::floor(p.y + dy), (int)std::floor(p.z + dz))))
                        return true;
                }
            }
        }
        return false;
    };

    Vec3 nx(playerPos.x + playerVel.x * dt, playerPos.y, playerPos.z);
    if (!collides(nx)) playerPos.x = nx.x;
    Vec3 nz(playerPos.x, playerPos.y, playerPos.z + playerVel.z * dt);
    if (!collides(nz)) playerPos.z = nz.z;
    Vec3 ny(playerPos.x, playerPos.y + playerVel.y * dt, playerPos.z);
    if (!collides(ny)) {
        playerPos.y = ny.y;
        onGround = false;
    } else {
        if (playerVel.y < 0) onGround = true;
        playerVel.y = 0;
    }

    for (auto& e : entities.entities) {
        if (e.type == ENT_DROP_ITEM && !e.dead && (e.pos - playerPos).len() < 1.8f) {
            if (addItem(e.drop.id, e.drop.count)) {
                e.dead = true;
                audio.play(SFX_UI);
            }
        }
    }

    if (input.pressed(BTN_L1)) { hotbarSel = (hotbarSel + 5) % 6; audio.play(SFX_UI); }
    if (input.pressed(BTN_R1)) { hotbarSel = (hotbarSel + 1) % 6; audio.play(SFX_UI); }

    if (input.pressed(BTN_UP)) {
        if (consumeItem(ITEM_SYRINGE, 1)) { hp = std::min(100.0f, hp + 60.0f); audio.play(SFX_EAT); showToast("ШПРИЦ +60 HP"); }
        else if (consumeItem(ITEM_BANDAGE, 1)) { hp = std::min(100.0f, hp + 25.0f); audio.play(SFX_EAT); showToast("БИНТ +25 HP"); }
    }

    world.updateAroundPlayer(playerPos);

    Vec3 eye = playerPos + Vec3(0, input.held(BTN_B) ? 1.2f : 1.58f, 0);
    Vec3 lookDir(std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch));
    RaycastHit hit = world.raycast(eye, lookDir, 5.0f);

    ItemStack& held = inv[hotbarSel];
    const ItemDef& def = getItemDef(held.id);

    if (input.pressed(BTN_X)) {
        if (hit.hit) {
            if (hit.blk == BLK_WOOD_DOOR_CLOSED) { world.setBlock(hit.bx, hit.by, hit.bz, BLK_WOOD_DOOR_OPEN); audio.play(SFX_DOOR); }
            else if (hit.blk == BLK_WOOD_DOOR_OPEN) { world.setBlock(hit.bx, hit.by, hit.bz, BLK_WOOD_DOOR_CLOSED); audio.play(SFX_DOOR); }
            else if (hit.blk == BLK_METAL_DOOR_CLOSED) { world.setBlock(hit.bx, hit.by, hit.bz, BLK_METAL_DOOR_OPEN); audio.play(SFX_DOOR); }
            else if (hit.blk == BLK_METAL_DOOR_OPEN) { world.setBlock(hit.bx, hit.by, hit.bz, BLK_METAL_DOOR_CLOSED); audio.play(SFX_DOOR); }
            else if (hit.blk == BLK_CHEST) { openChestCoord = {hit.bx, hit.by, hit.bz}; uiState = UI_CHEST; audio.play(SFX_UI); }
            else if (hit.blk == BLK_CRATE || hit.blk == BLK_AIRDROP) {
                bool air = (hit.blk == BLK_AIRDROP);
                world.setBlock(hit.bx, hit.by, hit.bz, BLK_AIR);
                addItem(ITEM_SCRAP, air ? 25 : 8);
                addItem(ITEM_METAL_FRAGS, air ? 30 : 12);
                addItem(ITEM_AMMO, air ? 24 : 8);
                addItem(air ? ITEM_AK47 : ITEM_REVOLVER, 1);
                if (air) addItem(ITEM_C4, 1);
                audio.play(SFX_UI);
                showToast(air ? "АИРДРОП СОБРАН!" : "ЯЩИК ОБЫСКАН!");
            }
        } else if (inWater) {
            thirst = std::min(100.0f, thirst + 25.0f);
            audio.play(SFX_EAT);
            showToast("ВЫ ПОПИЛИ ВОДЫ");
        }
    }

    if (input.held(BTN_R2) && actionCooldown <= 0) {
        swingAnim = 1.0f;
        if (def.isFood) {
            hp = std::clamp(hp + def.healVal, 0.0f, 100.0f);
            hunger = std::min(100.0f, hunger + def.foodVal);
            thirst = std::min(100.0f, thirst + def.waterVal);
            consumeItem(held.id, 1);
            audio.play(SFX_EAT);
            actionCooldown = 0.45f;
        } else if (held.id == ITEM_ARMOR_VEST) {
            hasArmor = true;
            consumeItem(ITEM_ARMOR_VEST, 1);
            audio.play(SFX_UI);
            showToast("БРОНЕЖИЛЕТ НАДЕТ (+ЗАЩИТА)");
            actionCooldown = 0.4f;
        } else if (def.isRanged) {
            if (consumeItem(def.ammoType, 1)) {
                float spd = (held.id == ITEM_BOW) ? 26.0f : 44.0f;
                entities.projectiles.push_back({eye + lookDir * 0.4f, lookDir * spd, def.damage, 2.2f, true, false});
                audio.play(held.id == ITEM_BOW ? SFX_SHOT_BOW : SFX_SHOT_GUN);
                actionCooldown = (held.id == ITEM_AK47) ? 0.16f : (held.id == ITEM_REVOLVER ? 0.32f : 0.65f);
            } else {
                showToast("НЕТ ПАТРОНОВ: " + getItemDef(def.ammoType).name);
                actionCooldown = 0.5f;
            }
        } else {
            bool hitMob = false;
            for (auto& e : entities.entities) {
                if (e.type == ENT_DROP_ITEM || e.dead) continue;
                Vec3 d = (e.pos + Vec3(0, 0.8f, 0)) - eye;
                if (d.len() < 3.4f && d.normalized().dot(lookDir) > 0.72f) {
                    e.hp -= def.damage;
                    entities.spawnParticles(e.pos + Vec3(0, 0.8f, 0), 210, 30, 30, 8, 3.0f);
                    audio.play(SFX_HIT);
                    if (e.hp <= 0) e.dead = true;
                    hitMob = true;
                    break;
                }
            }
            if (!hitMob && hit.hit && hit.blk != BLK_CONCRETE) {
                if (held.id == ITEM_HAMMER) {
                    if (hit.blk == BLK_PLANKS && consumeItem(ITEM_STONE, 5)) {
                        world.setBlock(hit.bx, hit.by, hit.bz, BLK_COBBLE); audio.play(SFX_PLACE); showToast("УЛУЧШЕНО: КАМЕНЬ");
                    } else if (hit.blk == BLK_COBBLE && consumeItem(ITEM_METAL_FRAGS, 6)) {
                        world.setBlock(hit.bx, hit.by, hit.bz, BLK_RUST_WALL); audio.play(SFX_PLACE); showToast("УЛУЧШЕНО: МЕТАЛЛ");
                    } else if (hit.blk == BLK_RUST_WALL && consumeItem(ITEM_HQM, 2)) {
                        world.setBlock(hit.bx, hit.by, hit.bz, BLK_IRON_WALL); audio.play(SFX_PLACE); showToast("УЛУЧШЕНО: БРОНЯ");
                    }
                } else {
                    int& bhp = world.blockHP[{hit.bx, hit.by, hit.bz}];
                    if (bhp <= 0) bhp = getBlockMaxHP(hit.blk);
                    int dmg = (int)(12.0f * def.minePower);
                    bhp -= dmg;
                    bool isWood = (hit.blk == BLK_LOG || hit.blk == BLK_PLANKS || hit.blk == BLK_BARREL || hit.blk == BLK_LEAVES);
                    audio.play(isWood ? SFX_MINE_WOOD : SFX_MINE_STONE);
                    entities.spawnParticles(Vec3(hit.bx + 0.5f, hit.by + 0.5f, hit.bz + 0.5f),
                                            isWood ? 160 : 140, isWood ? 110 : 140, isWood ? 60 : 145, 5, 2.5f);

                    if (bhp <= 0) {
                        uint8_t old = hit.blk;
                        world.setBlock(hit.bx, hit.by, hit.bz, BLK_AIR);
                        if (old == BLK_LOG) addItem(ITEM_WOOD, 4);
                        else if (old == BLK_LEAVES) { if (rand() % 3 == 0) addItem(ITEM_BERRIES, 2); else addItem(ITEM_CLOTH, 1); }
                        else if (old == BLK_STONE) addItem(ITEM_STONE, 3);
                        else if (old == BLK_COAL_ORE) addItem(ITEM_COAL, 3);
                        else if (old == BLK_IRON_ORE) addItem(ITEM_IRON_ORE, 2);
                        else if (old == BLK_SULFUR_ORE) addItem(ITEM_SULFUR_ORE, 2);
                        else if (old == BLK_HQM_ORE) addItem(ITEM_HQM_ORE, 1);
                        else if (old == BLK_BARREL) { addItem(ITEM_SCRAP, 4 + rand() % 5); addItem(ITEM_CLOTH, 2); if (rand() % 2) addItem(ITEM_METAL_FRAGS, 4); }
                        else if (old == BLK_GRASS || old == BLK_DIRT) addItem(ITEM_DIRT, 1);
                        else if (old == BLK_SAND) addItem(ITEM_SAND, 1);
                        else if (old == BLK_PLANKS) addItem(ITEM_PLANKS, 1);
                        else if (old == BLK_COBBLE) addItem(ITEM_COBBLE, 1);
                        else if (old == BLK_RUST_WALL) addItem(ITEM_RUST_WALL, 1);
                        else if (old == BLK_IRON_WALL) addItem(ITEM_IRON_WALL, 1);
                    }
                }
            }
            actionCooldown = 0.28f;
        }
    }

    if (input.pressed(BTN_L2) && hit.hit && def.placeBlock != 0) {
        int px = hit.bx + hit.nx, py = hit.by + hit.ny, pz = hit.bz + hit.nz;
        if (py > 1 && py < Chunk::SY - 1) {
            if (def.placeBlock == BLK_C4_PLACED) {
                world.setBlock(px, py, pz, BLK_C4_PLACED);
                entities.activeC4.push_back({px, py, pz, 3.5f});
                consumeItem(held.id, 1);
                audio.play(SFX_PLACE);
                showToast("С4 УСТАНОВЛЕНА! ОТОЙДИТЕ!");
            } else {
                world.setBlock(px, py, pz, def.placeBlock);
                if (def.placeBlock == BLK_SLEEPING_BAG) {
                    world.hasSleepingBag = true;
                    world.respawnPos = Vec3(px + 0.5f, (float)py + 1.1f, pz + 0.5f);
                    showToast("ТОЧКА ВОЗРОЖДЕНИЯ СОХРАНЕНА!");
                } else if (def.placeBlock == BLK_TC) {
                    world.hasTC = true;
                    world.tcPos = Vec3(px + 0.5f, (float)py, pz + 0.5f);
                    showToast("ШКАФ TC УСТАНОВЛЕН (БАЗА ЗАЩИЩЕНА)");
                }
                consumeItem(held.id, 1);
                audio.play(SFX_PLACE);
            }
        }
    }

    bool hitFlag = false;
    entities.update(dt, world, playerPos, hp, hasArmor, hitFlag);
    if (hitFlag) { hitFlash = 1.0f; audio.play(SFX_HIT); }
}

void Game::render(float timeSec) {
    float sun = std::sin((timeOfDay - 0.25f) * 2.0f * RC_PI);
    float dayLight = std::clamp(sun * 0.8f + 0.35f, 0.14f, 1.0f);
    float sunset = std::max(0.0f, 1.0f - std::abs(sun) * 3.5f);
    Vec3 skyCol(
        0.05f + 0.42f * std::max(0.0f, sun) + 0.45f * sunset,
        0.07f + 0.62f * std::max(0.0f, sun) + 0.22f * sunset,
        0.14f + 0.80f * std::max(0.0f, sun) + 0.08f * sunset
    );

    renderer.beginFrame(skyCol);

    Vec3 eye = playerPos + Vec3(0, input.held(BTN_B) ? 1.2f : 1.58f, 0);
    Vec3 dir(std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch));
    Mat4 proj = Mat4::perspective(68.0f, renderer.width / (float)renderer.height, 0.1f, 110.0f);
    Mat4 view = Mat4::lookAt(eye, eye + dir, Vec3(0, 1, 0));

    RaycastHit hit = world.raycast(eye, dir, 5.0f);
    renderer.renderWorld(world, entities, proj, view, eye, skyCol, dayLight, timeSec, hit, inv[hotbarSel].id, swingAnim);

    renderer.beginUI();

    if (hitFlash > 0.01f) {
        renderer.drawRect(0, 0, (float)renderer.width, (float)renderer.height, 200, 20, 20, (uint8_t)(hitFlash * 90));
    }

    if (uiState == UI_GAME) {
        float cx = renderer.width * 0.5f, cy = renderer.height * 0.5f;
        renderer.drawRect(cx - 6, cy - 1, 12, 2, 255, 255, 255, 210);
        renderer.drawRect(cx - 1, cy - 6, 2, 12, 255, 255, 255, 210);
    }

    auto drawBar = [&](float y, float val, uint8_t r, uint8_t g, uint8_t b, const char* lbl) {
        renderer.drawRect(10, y, 126, 14, 20, 22, 26, 190);
        renderer.drawRect(12, y + 2, 1.22f * std::clamp(val, 0.0f, 100.0f), 10, r, g, b, 235);
        renderer.drawText(15, y + 3, lbl, 1.0f, 255, 255, 255);
    };
    drawBar(10, hp, 195, 52, 48, "HP");
    drawBar(27, hunger, 210, 138, 42, "ЕДА");
    drawBar(44, thirst, 48, 152, 215, "ВОДА");
    drawBar(61, warmth, 235, 190, 62, "ТЕПЛО");

    renderer.drawRect(renderer.width - 150.0f, 10, 140, 24, 20, 22, 26, 180);
    renderer.drawText(renderer.width - 142.0f, 16, "ДЕНЬ " + std::to_string(dayCount) + (hasArmor ? " [БР]" : ""), 1.2f, 235, 230, 200);

    float hbW = 6 * 52.0f;
    float hbX = (renderer.width - hbW) * 0.5f;
    float hbY = renderer.height - 56.0f;
    for (int i = 0; i < 6; ++i) {
        float sx = hbX + i * 52.0f;
        renderer.drawRect(sx, hbY, 48, 48, 24, 26, 30, 210);
        if (i == hotbarSel) renderer.drawRectOutline(sx, hbY, 48, 48, 240, 175, 45, 255);
        else renderer.drawRectOutline(sx, hbY, 48, 48, 75, 80, 90, 200);

        if (inv[i].id != ITEM_NONE && inv[i].count > 0) {
            renderer.drawTile(sx + 8, hbY + 6, 32, 32, getItemDef(inv[i].id).texIndex);
            renderer.drawText(sx + 6, hbY + 37, std::to_string(inv[i].count), 1.0f, 255, 255, 255);
        }
    }
    if (inv[hotbarSel].id != ITEM_NONE) {
        renderer.drawText(hbX, hbY - 14, getItemDef(inv[hotbarSel].id).name, 1.2f, 255, 235, 160);
    }

    if (toastTimer > 0) {
        renderer.drawRect(140, 74, 360, 24, 15, 18, 22, 215);
        renderer.drawRectOutline(140, 74, 360, 24, 230, 150, 50, 255);
        renderer.drawText(152, 81, toastMsg, 1.2f, 255, 240, 200);
    }

    if (uiState == UI_INV_CRAFT) {
        renderer.drawRect(24, 24, 592, 396, 18, 20, 24, 235);
        renderer.drawRectOutline(24, 24, 592, 396, 180, 110, 45, 255);
        renderer.drawText(36, 32, "ИНВЕНТАРЬ (X-ПЕРЕМЕСТИТЬ) | КРАФТ (L1/R1 КАТЕГОРИЯ, A-СКРАФТИТЬ)", 1.0f, 240, 200, 120);

        for (int i = 0; i < INV_SIZE; ++i) {
            int col = i % 6, row = i / 6;
            float sx = 36 + col * 44.0f, sy = 56 + row * 44.0f;
            renderer.drawRect(sx, sy, 40, 40, 34, 36, 42, 255);
            if (i == invSwapSlot) renderer.drawRectOutline(sx, sy, 40, 40, 80, 240, 100, 255);
            else if (i == invCursor) renderer.drawRectOutline(sx, sy, 40, 40, 255, 190, 50, 255);
            if (inv[i].id != ITEM_NONE) {
                renderer.drawTile(sx + 4, sy + 4, 32, 32, getItemDef(inv[i].id).texIndex);
                renderer.drawText(sx + 4, sy + 29, std::to_string(inv[i].count), 1.0f, 255, 255, 255);
            }
        }

        const char* cats[5] = {"СТРОЙКА", "ИНСТР.", "ОРУЖИЕ", "ВЫЖИВ.", "ПЕЧЬ/КОСТ."};
        renderer.drawText(320, 54, std::string("КАТЕГОРИЯ: ") + cats[craftCat], 1.2f, 120, 210, 255);

        std::vector<const Recipe*> catRecs;
        for (const auto& r : getRecipes()) if (r.cat == craftCat) catRecs.push_back(&r);
        int start = std::max(0, craftCursor - 4);
        for (int i = start; i < (int)catRecs.size() && i < start + 7; ++i) {
            const Recipe* r = catRecs[i];
            float ry = 80 + (i - start) * 44.0f;
            renderer.drawRect(320, ry, 280, 40, (i == craftCursor) ? 62 : 34, (i == craftCursor) ? 54 : 36, 44, 255);
            if (i == craftCursor) renderer.drawRectOutline(320, ry, 280, 40, 255, 190, 50, 255);
            renderer.drawTile(324, ry + 4, 32, 32, getItemDef(r->output).texIndex);
            renderer.drawText(362, ry + 6, getItemDef(r->output).name + " X" + std::to_string(r->outCount), 1.0f, 255, 255, 255);
            std::string reqStr;
            for (const auto& rq : r->reqs) reqStr += Font8x8::utf8Prefix(getItemDef(rq.id).name, 5) + ":" + std::to_string(rq.count) + " ";
            renderer.drawText(362, ry + 22, reqStr, 1.0f, 180, 190, 200);
        }
    }

    if (uiState == UI_CHEST) {
        renderer.drawRect(140, 90, 360, 260, 20, 22, 26, 240);
        renderer.drawRectOutline(140, 90, 360, 260, 210, 150, 60, 255);
        renderer.drawText(156, 102, "СУНДУК (A-ВЗЯТЬ, X-ПОЛОЖИТЬ ИЗ ХОТБАРА)", 1.0f, 255, 220, 140);
        auto it = world.chests.find(openChestCoord);
        if (it != world.chests.end()) {
            for (int i = 0; i < 16; ++i) {
                int col = i % 4, row = i / 4;
                float sx = 220 + col * 52.0f, sy = 132 + row * 52.0f;
                renderer.drawRect(sx, sy, 46, 46, 38, 40, 46, 255);
                if (i == chestCursor) renderer.drawRectOutline(sx, sy, 46, 46, 255, 190, 50, 255);
                const ItemStack& s = it->second.slots[i];
                if (s.id != ITEM_NONE) {
                    renderer.drawTile(sx + 7, sy + 7, 32, 32, getItemDef(s.id).texIndex);
                    renderer.drawText(sx + 5, sy + 35, std::to_string(s.count), 1.0f, 255, 255, 255);
                }
            }
        }
    }

    if (uiState == UI_MAP) {
        renderer.drawRect(160, 90, 320, 230, 18, 22, 26, 235);
        renderer.drawRectOutline(160, 90, 320, 230, 90, 180, 230, 255);
        renderer.drawText(180, 108, "СТАТУС ВЫЖИВШЕГО", 1.4f, 120, 210, 255);
        renderer.drawText(180, 140, "КООРДИНАТЫ X:" + std::to_string((int)playerPos.x) + " Z:" + std::to_string((int)playerPos.z), 1.2f, 255, 255, 255);
        renderer.drawText(180, 165, "ВЫСОТА Y:" + std::to_string((int)playerPos.y), 1.2f, 255, 255, 255);
        renderer.drawText(180, 195, world.hasSleepingBag ? "СПАЛЬНИК: УСТАНОВЛЕН" : "СПАЛЬНИК: НЕТ", 1.1f, 180, 255, 160);
        renderer.drawText(180, 220, world.hasTC ? "ШКАФ TC: УСТАНОВЛЕН" : "ШКАФ TC: НЕТ", 1.1f, 255, 210, 140);
        renderer.drawText(180, 265, "SELECT+START = СОХРАНИТЬ И ВЫЙТИ", 1.0f, 220, 160, 160);
    }

    if (uiState == UI_PAUSE) {
        renderer.drawRect(170, 95, 300, 235, 18, 20, 24, 240);
        renderer.drawRectOutline(170, 95, 300, 235, 210, 120, 45, 255);
        renderer.drawText(245, 112, "ПАУЗА", 1.8f, 255, 210, 120);
        std::string opts[5] = {
            "ПРОДОЛЖИТЬ",
            "ДАЛЬНОСТЬ ЧАНКОВ: " + std::to_string(world.viewDist),
            "ЧУВСТВИТ. СТИКА: " + std::to_string((int)(input.stickSensitivity * 100)) + "%",
            "СОХРАНИТЬ МИР",
            "СОХРАНИТЬ И ВЫЙТИ"
        };
        for (int i = 0; i < 5; ++i) {
            float oy = 152 + i * 32.0f;
            if (i == pauseCursor) renderer.drawRect(188, oy - 4, 264, 24, 70, 58, 42, 255);
            renderer.drawText(198, oy, opts[i], 1.2f, i == pauseCursor ? 255 : 210, i == pauseCursor ? 230 : 210, 210);
        }
    }

    renderer.flushUI();
}
