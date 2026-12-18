#pragma once
#include "world.h"
#include "entities.h"
#include "renderer.h"
#include "input.h"
#include "audio.h"
#include <array>
#include <string>

enum UIState {
    UI_GAME = 0,
    UI_INV_CRAFT,
    UI_CHEST,
    UI_PAUSE,
    UI_MAP
};

class Game {
public:
    static constexpr int INV_SIZE = 30;
    World world;
    EntityManager entities;
    Renderer renderer;
    Input input;
    AudioEngine audio;

    Vec3 playerPos{0, 28, 0};
    Vec3 playerVel{0, 0, 0};
    float yaw = 0, pitch = 0;
    bool onGround = false;

    float hp = 100.0f;
    float hunger = 100.0f;
    float thirst = 100.0f;
    float warmth = 85.0f;
    bool hasArmor = false;

    float timeOfDay = 0.28f;
    int dayCount = 1;
    float actionCooldown = 0.0f;
    float swingAnim = 0.0f;
    float spawnTimer = 2.0f;
    float airdropTimer = 180.0f;
    float hitFlash = 0.0f;

    std::array<ItemStack, INV_SIZE> inv{};
    int hotbarSel = 0;

    UIState uiState = UI_GAME;
    int invCursor = 0;
    int invSwapSlot = -1;
    int craftCat = 0;
    int craftCursor = 0;
    int pauseCursor = 0;
    BlockCoord openChestCoord{0, 0, 0};
    int chestCursor = 0;

    std::string toastMsg;
    float toastTimer = 0.0f;
    bool running = true;
    std::string savePath = "saves/world.dat";

    bool init(int w, int h);
    void shutdown();
    void update(float dt);
    void render(float timeSec);

    void showToast(const std::string& msg);
    bool addItem(ItemID id, uint16_t count);
    int countItem(ItemID id) const;
    bool consumeItem(ItemID id, uint16_t count);
    bool nearBlock(uint8_t blk, float radius) const;
    void saveAndNotify();
};
