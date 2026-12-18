#include "items.h"

static std::vector<ItemDef> g_items;
static std::vector<Recipe> g_recipes;
static bool g_inited = false;

static void initItemsAndRecipes() {
    if (g_inited) return;
    g_inited = true;
    g_items.resize(ITEM_COUNT);

    auto reg = [](ItemID id, const std::string& name, uint8_t blk, uint8_t tex, uint16_t stack,
                  float dmg = 6.0f, float mine = 1.0f, uint8_t tier = 0, bool ranged = false,
                  bool food = false, float fVal = 0, float wVal = 0, float hVal = 0, ItemID ammo = ITEM_NONE) {
        g_items[id] = {id, name, blk, tex, stack, dmg, mine, tier, ranged, food, fVal, wVal, hVal, ammo};
    };

    reg(ITEM_NONE, "ПУСТО", 0, 0, 1);
    reg(ITEM_GRASS, "ДЕРН", BLK_GRASS, 1, 64);
    reg(ITEM_DIRT, "ЗЕМЛЯ", BLK_DIRT, 2, 64);
    reg(ITEM_STONE_BLK, "КАМЕННЫЙ БЛОК", BLK_STONE, 3, 64);
    reg(ITEM_SAND, "ПЕСОК", BLK_SAND, 4, 64);
    reg(ITEM_LOG, "БРЕВНО", BLK_LOG, 5, 64);
    reg(ITEM_PLANKS, "ДОСКИ", BLK_PLANKS, 7, 64);
    reg(ITEM_COBBLE, "БУЛЫЖНИК", BLK_COBBLE, 8, 64);
    reg(ITEM_IRON_WALL, "БРОНЕСТЕНА", BLK_IRON_WALL, 9, 64);
    reg(ITEM_RUST_WALL, "РЖАВАЯ СТЕНА", BLK_RUST_WALL, 10, 64);
    reg(ITEM_LEAVES, "ХВОЯ", BLK_LEAVES, 11, 64);
    reg(ITEM_GLASS, "СТЕКЛО", BLK_GLASS, 13, 64);
    reg(ITEM_CONCRETE, "БЕТОН", BLK_CONCRETE, 14, 64);
    reg(ITEM_TORCH, "ФАКЕЛ", BLK_TORCH, 19, 32, 8.0f, 1.0f);
    reg(ITEM_CAMPFIRE, "КОСТЕР", BLK_CAMPFIRE, 20, 8);
    reg(ITEM_FURNACE, "ПЕЧЬ", BLK_FURNACE, 21, 8);
    reg(ITEM_WORKBENCH, "ВЕРСТАК", BLK_WORKBENCH, 23, 8);
    reg(ITEM_TC, "ШКАФ TC", BLK_TC, 24, 4);
    reg(ITEM_CHEST, "СУНДУК", BLK_CHEST, 25, 8);
    reg(ITEM_SLEEPING_BAG, "СПАЛЬНИК", BLK_SLEEPING_BAG, 26, 4);
    reg(ITEM_WOOD_DOOR, "ДЕРЕВ. ДВЕРЬ", BLK_WOOD_DOOR_CLOSED, 27, 8);
    reg(ITEM_METAL_DOOR, "ЖЕЛЕЗ. ДВЕРЬ", BLK_METAL_DOOR_CLOSED, 28, 8);
    reg(ITEM_SPIKES, "ШИПЫ", BLK_SPIKES, 29, 32);

    reg(ITEM_STONE_HATCHET, "КАМЕН. ТОПОР", 0, 34, 1, 14.0f, 2.4f, 1);
    reg(ITEM_STONE_PICKAXE, "КАМЕН. КИРКА", 0, 35, 1, 12.0f, 2.5f, 1);
    reg(ITEM_METAL_HATCHET, "ЖЕЛЕЗ. ТОПОР", 0, 36, 1, 20.0f, 4.2f, 2);
    reg(ITEM_METAL_PICKAXE, "ЖЕЛЕЗ. КИРКА", 0, 37, 1, 17.0f, 4.5f, 2);
    reg(ITEM_HAMMER, "КИЯНКА", 0, 38, 1, 10.0f, 1.0f, 3);
    reg(ITEM_SPEAR, "КОПЬЕ", 0, 39, 1, 24.0f, 1.5f, 1);
    reg(ITEM_CLEAVER, "ТЕСАК", 0, 40, 1, 34.0f, 2.0f, 2);
    reg(ITEM_BOW, "ЛУК", 0, 41, 1, 32.0f, 1.0f, 0, true, false, 0, 0, 0, ITEM_ARROW);
    reg(ITEM_EOKA, "САМОПАЛ", 0, 42, 1, 48.0f, 1.0f, 0, true, false, 0, 0, 0, ITEM_SHELLS);
    reg(ITEM_REVOLVER, "РЕВОЛЬВЕР", 0, 43, 1, 36.0f, 1.0f, 0, true, false, 0, 0, 0, ITEM_AMMO);
    reg(ITEM_AK47, "АВТОМАТ АК", 0, 44, 1, 42.0f, 1.0f, 0, true, false, 0, 0, 0, ITEM_AMMO);
    reg(ITEM_C4, "ВЗРЫВЧАТКА С4", BLK_C4_PLACED, 45, 16, 120.0f, 1.0f);

    reg(ITEM_ARROW, "СТРЕЛЫ", 0, 46, 64);
    reg(ITEM_SHELLS, "ДРОБЬ", 0, 47, 64);
    reg(ITEM_AMMO, "ПАТРОНЫ", 0, 48, 128);
    reg(ITEM_WOOD, "ДЕРЕВО", 0, 49, 250);
    reg(ITEM_STONE, "КАМЕНЬ", 0, 50, 250);
    reg(ITEM_COAL, "УГОЛЬ", 0, 51, 250);
    reg(ITEM_IRON_ORE, "ЖЕЛ. РУДА", 0, 52, 250);
    reg(ITEM_METAL_FRAGS, "МЕТАЛЛ", 0, 53, 250);
    reg(ITEM_HQM_ORE, "РУДА МВК", 0, 54, 100);
    reg(ITEM_HQM, "СЛИТОК МВК", 0, 55, 100);
    reg(ITEM_SULFUR_ORE, "СЕРНАЯ РУДА", 0, 56, 250);
    reg(ITEM_SULFUR, "СЕРА", 0, 57, 250);
    reg(ITEM_GUNPOWDER, "ПОРОХ", 0, 58, 250);
    reg(ITEM_CLOTH, "ТКАНЬ", 0, 59, 100);
    reg(ITEM_LEATHER, "КОЖА", 0, 60, 100);
    reg(ITEM_SCRAP, "МЕТАЛЛОЛОМ", 0, 61, 250);

    reg(ITEM_BERRIES, "ЯГОДЫ", 0, 62, 32, 4, 1, 0, false, true, 12, 8, 4);
    reg(ITEM_MUSHROOM, "ГРИБЫ", 0, 63, 32, 4, 1, 0, false, true, 15, 2, 5);
    reg(ITEM_RAW_MEAT, "СЫРОЕ МЯСО", 0, 64, 32, 4, 1, 0, false, true, 12, -2, -5);
    reg(ITEM_COOKED_MEAT, "ЖАРЕН. МЯСО", 0, 65, 32, 4, 1, 0, false, true, 42, 0, 15);
    reg(ITEM_WATER_BOTTLE, "ФЛЯГА ВОДЫ", 0, 66, 8, 4, 1, 0, false, true, 0, 55, 5);
    reg(ITEM_BANDAGE, "БИНТ", 0, 67, 16, 4, 1, 0, false, true, 0, 0, 25);
    reg(ITEM_SYRINGE, "ШПРИЦ", 0, 68, 8, 4, 1, 0, false, true, 0, 0, 60);
    reg(ITEM_ARMOR_VEST, "БРОНЕЖИЛЕТ", 0, 69, 1);

    g_recipes = {
        {ITEM_PLANKS, 4, CAT_BUILD, 0, {{ITEM_WOOD, 2}}},
        {ITEM_COBBLE, 4, CAT_BUILD, 0, {{ITEM_STONE, 4}}},
        {ITEM_RUST_WALL, 2, CAT_BUILD, 0, {{ITEM_METAL_FRAGS, 6}}},
        {ITEM_IRON_WALL, 2, CAT_BUILD, 1, {{ITEM_METAL_FRAGS, 10}, {ITEM_HQM, 2}}},
        {ITEM_GLASS, 4, CAT_BUILD, 2, {{ITEM_SAND, 4}, {ITEM_COAL, 1}}},
        {ITEM_TORCH, 4, CAT_BUILD, 0, {{ITEM_WOOD, 2}, {ITEM_COAL, 1}}},
        {ITEM_CAMPFIRE, 1, CAT_BUILD, 0, {{ITEM_WOOD, 8}, {ITEM_STONE, 4}}},
        {ITEM_WORKBENCH, 1, CAT_BUILD, 0, {{ITEM_WOOD, 15}, {ITEM_STONE, 10}, {ITEM_SCRAP, 5}}},
        {ITEM_FURNACE, 1, CAT_BUILD, 0, {{ITEM_STONE, 20}, {ITEM_WOOD, 8}}},
        {ITEM_CHEST, 1, CAT_BUILD, 0, {{ITEM_WOOD, 12}, {ITEM_METAL_FRAGS, 2}}},
        {ITEM_TC, 1, CAT_BUILD, 0, {{ITEM_WOOD, 20}, {ITEM_SCRAP, 5}}},
        {ITEM_SLEEPING_BAG, 1, CAT_BUILD, 0, {{ITEM_CLOTH, 10}}},
        {ITEM_WOOD_DOOR, 1, CAT_BUILD, 0, {{ITEM_WOOD, 12}}},
        {ITEM_METAL_DOOR, 1, CAT_BUILD, 1, {{ITEM_METAL_FRAGS, 15}}},
        {ITEM_SPIKES, 2, CAT_BUILD, 0, {{ITEM_WOOD, 8}}},

        {ITEM_STONE_HATCHET, 1, CAT_TOOLS, 0, {{ITEM_WOOD, 5}, {ITEM_STONE, 5}}},
        {ITEM_STONE_PICKAXE, 1, CAT_TOOLS, 0, {{ITEM_WOOD, 5}, {ITEM_STONE, 6}}},
        {ITEM_HAMMER, 1, CAT_TOOLS, 0, {{ITEM_WOOD, 6}}},
        {ITEM_METAL_HATCHET, 1, CAT_TOOLS, 1, {{ITEM_WOOD, 6}, {ITEM_METAL_FRAGS, 10}}},
        {ITEM_METAL_PICKAXE, 1, CAT_TOOLS, 1, {{ITEM_WOOD, 6}, {ITEM_METAL_FRAGS, 12}}},

        {ITEM_SPEAR, 1, CAT_WEAPONS, 0, {{ITEM_WOOD, 8}, {ITEM_STONE, 2}}},
        {ITEM_CLEAVER, 1, CAT_WEAPONS, 1, {{ITEM_METAL_FRAGS, 12}, {ITEM_LEATHER, 2}}},
        {ITEM_BOW, 1, CAT_WEAPONS, 0, {{ITEM_WOOD, 10}, {ITEM_CLOTH, 4}}},
        {ITEM_ARROW, 4, CAT_WEAPONS, 0, {{ITEM_WOOD, 2}, {ITEM_STONE, 2}}},
        {ITEM_EOKA, 1, CAT_WEAPONS, 0, {{ITEM_WOOD, 6}, {ITEM_METAL_FRAGS, 8}}},
        {ITEM_SHELLS, 4, CAT_WEAPONS, 0, {{ITEM_STONE, 2}, {ITEM_GUNPOWDER, 2}}},
        {ITEM_REVOLVER, 1, CAT_WEAPONS, 1, {{ITEM_METAL_FRAGS, 18}, {ITEM_SCRAP, 8}}},
        {ITEM_AK47, 1, CAT_WEAPONS, 1, {{ITEM_HQM, 8}, {ITEM_METAL_FRAGS, 25}, {ITEM_WOOD, 10}, {ITEM_SCRAP, 15}}},
        {ITEM_AMMO, 6, CAT_WEAPONS, 1, {{ITEM_METAL_FRAGS, 4}, {ITEM_GUNPOWDER, 4}}},
        {ITEM_GUNPOWDER, 4, CAT_WEAPONS, 0, {{ITEM_SULFUR, 2}, {ITEM_COAL, 3}}},
        {ITEM_C4, 1, CAT_WEAPONS, 1, {{ITEM_GUNPOWDER, 12}, {ITEM_METAL_FRAGS, 8}, {ITEM_CLOTH, 4}}},

        {ITEM_BANDAGE, 1, CAT_SURVIVAL, 0, {{ITEM_CLOTH, 4}}},
        {ITEM_SYRINGE, 1, CAT_SURVIVAL, 1, {{ITEM_CLOTH, 4}, {ITEM_METAL_FRAGS, 4}, {ITEM_SCRAP, 3}}},
        {ITEM_WATER_BOTTLE, 1, CAT_SURVIVAL, 0, {{ITEM_LEATHER, 4}}},
        {ITEM_ARMOR_VEST, 1, CAT_SURVIVAL, 1, {{ITEM_LEATHER, 8}, {ITEM_METAL_FRAGS, 15}, {ITEM_CLOTH, 5}}},

        {ITEM_COOKED_MEAT, 1, CAT_SMELT, 3, {{ITEM_RAW_MEAT, 1}, {ITEM_WOOD, 1}}},
        {ITEM_METAL_FRAGS, 3, CAT_SMELT, 2, {{ITEM_IRON_ORE, 2}, {ITEM_WOOD, 2}}},
        {ITEM_SULFUR, 2, CAT_SMELT, 2, {{ITEM_SULFUR_ORE, 2}, {ITEM_WOOD, 1}}},
        {ITEM_HQM, 1, CAT_SMELT, 2, {{ITEM_HQM_ORE, 2}, {ITEM_COAL, 2}}}
    };
}

const ItemDef& getItemDef(ItemID id) {
    initItemsAndRecipes();
    if (id >= ITEM_COUNT) return g_items[ITEM_NONE];
    return g_items[id];
}

const std::vector<Recipe>& getRecipes() {
    initItemsAndRecipes();
    return g_recipes;
}

int getBlockMaxHP(uint8_t blk) {
    switch (blk) {
        case BLK_LEAVES: case BLK_TORCH: case BLK_GLASS: return 15;
        case BLK_DIRT: case BLK_GRASS: case BLK_SAND: return 30;
        case BLK_LOG: case BLK_PLANKS: case BLK_WOOD_DOOR_CLOSED: case BLK_WOOD_DOOR_OPEN:
        case BLK_CHEST: case BLK_WORKBENCH: case BLK_CAMPFIRE: case BLK_SLEEPING_BAG:
        case BLK_SPIKES: case BLK_BARREL: return 75;
        case BLK_TC: return 120;
        case BLK_STONE: case BLK_COBBLE: case BLK_CONCRETE: case BLK_FURNACE:
        case BLK_COAL_ORE: case BLK_IRON_ORE: case BLK_SULFUR_ORE: case BLK_CRATE: return 160;
        case BLK_RUST_WALL: case BLK_METAL_DOOR_CLOSED: case BLK_METAL_DOOR_OPEN:
        case BLK_HQM_ORE: case BLK_AIRDROP: return 280;
        case BLK_IRON_WALL: return 450;
        default: return 50;
    }
}

bool isBlockSolid(uint8_t blk) {
    return blk != BLK_AIR && blk != BLK_WATER && blk != BLK_TORCH &&
           blk != BLK_WOOD_DOOR_OPEN && blk != BLK_METAL_DOOR_OPEN &&
           blk != BLK_SPIKES && blk != BLK_CAMPFIRE;
}

bool isBlockTransparent(uint8_t blk) {
    return blk == BLK_AIR || blk == BLK_WATER || blk == BLK_LEAVES ||
           blk == BLK_GLASS || blk == BLK_TORCH || blk == BLK_CAMPFIRE ||
           blk == BLK_WOOD_DOOR_OPEN || blk == BLK_METAL_DOOR_OPEN || blk == BLK_SPIKES;
}

bool isBlockLightSource(uint8_t blk) {
    return blk == BLK_TORCH || blk == BLK_CAMPFIRE || blk == BLK_FURNACE || blk == BLK_AIRDROP;
}

void getBlockTex(uint8_t blk, int face, uint8_t& outTex) {
    switch (blk) {
        case BLK_GRASS: outTex = (face == 2) ? 0 : (face == 3 ? 2 : 1); break;
        case BLK_DIRT: outTex = 2; break;
        case BLK_STONE: outTex = 3; break;
        case BLK_SAND: outTex = 4; break;
        case BLK_LOG: outTex = (face == 2 || face == 3) ? 6 : 5; break;
        case BLK_PLANKS: outTex = 7; break;
        case BLK_COBBLE: outTex = 8; break;
        case BLK_IRON_WALL: outTex = 9; break;
        case BLK_RUST_WALL: outTex = 10; break;
        case BLK_LEAVES: outTex = 11; break;
        case BLK_WATER: outTex = 12; break;
        case BLK_GLASS: outTex = 13; break;
        case BLK_CONCRETE: outTex = 14; break;
        case BLK_COAL_ORE: outTex = 15; break;
        case BLK_IRON_ORE: outTex = 16; break;
        case BLK_SULFUR_ORE: outTex = 17; break;
        case BLK_HQM_ORE: outTex = 18; break;
        case BLK_TORCH: outTex = 19; break;
        case BLK_CAMPFIRE: outTex = 20; break;
        case BLK_FURNACE: outTex = (face == 4) ? 21 : 22; break;
        case BLK_WORKBENCH: outTex = (face == 2) ? 23 : 7; break;
        case BLK_TC: outTex = 24; break;
        case BLK_CHEST: outTex = 25; break;
        case BLK_SLEEPING_BAG: outTex = 26; break;
        case BLK_WOOD_DOOR_CLOSED: case BLK_WOOD_DOOR_OPEN: outTex = 27; break;
        case BLK_METAL_DOOR_CLOSED: case BLK_METAL_DOOR_OPEN: outTex = 28; break;
        case BLK_SPIKES: outTex = 29; break;
        case BLK_BARREL: outTex = 30; break;
        case BLK_CRATE: outTex = 31; break;
        case BLK_AIRDROP: outTex = 32; break;
        case BLK_C4_PLACED: outTex = 33; break;
        default: outTex = 3; break;
    }
}
