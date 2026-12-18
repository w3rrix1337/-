#pragma once
#include <cstdint>
#include <string>
#include <vector>

enum BlockID : uint8_t {
    BLK_AIR = 0,
    BLK_GRASS,
    BLK_DIRT,
    BLK_STONE,
    BLK_SAND,
    BLK_LOG,
    BLK_PLANKS,
    BLK_COBBLE,
    BLK_IRON_WALL,
    BLK_RUST_WALL,
    BLK_LEAVES,
    BLK_WATER,
    BLK_GLASS,
    BLK_CONCRETE,
    BLK_COAL_ORE,
    BLK_IRON_ORE,
    BLK_SULFUR_ORE,
    BLK_HQM_ORE,
    BLK_TORCH,
    BLK_CAMPFIRE,
    BLK_FURNACE,
    BLK_WORKBENCH,
    BLK_TC,
    BLK_CHEST,
    BLK_SLEEPING_BAG,
    BLK_WOOD_DOOR_CLOSED,
    BLK_WOOD_DOOR_OPEN,
    BLK_METAL_DOOR_CLOSED,
    BLK_METAL_DOOR_OPEN,
    BLK_SPIKES,
    BLK_BARREL,
    BLK_CRATE,
    BLK_AIRDROP,
    BLK_C4_PLACED,
    BLK_COUNT
};

enum ItemID : uint16_t {
    ITEM_NONE = 0,
    ITEM_GRASS = 1,
    ITEM_DIRT,
    ITEM_STONE_BLK,
    ITEM_SAND,
    ITEM_LOG,
    ITEM_PLANKS,
    ITEM_COBBLE,
    ITEM_IRON_WALL,
    ITEM_RUST_WALL,
    ITEM_LEAVES,
    ITEM_GLASS,
    ITEM_CONCRETE,
    ITEM_TORCH,
    ITEM_CAMPFIRE,
    ITEM_FURNACE,
    ITEM_WORKBENCH,
    ITEM_TC,
    ITEM_CHEST,
    ITEM_SLEEPING_BAG,
    ITEM_WOOD_DOOR,
    ITEM_METAL_DOOR,
    ITEM_SPIKES,

    ITEM_STONE_HATCHET,
    ITEM_STONE_PICKAXE,
    ITEM_METAL_HATCHET,
    ITEM_METAL_PICKAXE,
    ITEM_HAMMER,
    ITEM_SPEAR,
    ITEM_CLEAVER,
    ITEM_BOW,
    ITEM_EOKA,
    ITEM_REVOLVER,
    ITEM_AK47,
    ITEM_C4,

    ITEM_ARROW,
    ITEM_SHELLS,
    ITEM_AMMO,
    ITEM_WOOD,
    ITEM_STONE,
    ITEM_COAL,
    ITEM_IRON_ORE,
    ITEM_METAL_FRAGS,
    ITEM_HQM_ORE,
    ITEM_HQM,
    ITEM_SULFUR_ORE,
    ITEM_SULFUR,
    ITEM_GUNPOWDER,
    ITEM_CLOTH,
    ITEM_LEATHER,
    ITEM_SCRAP,

    ITEM_BERRIES,
    ITEM_MUSHROOM,
    ITEM_RAW_MEAT,
    ITEM_COOKED_MEAT,
    ITEM_WATER_BOTTLE,
    ITEM_BANDAGE,
    ITEM_SYRINGE,
    ITEM_ARMOR_VEST,

    ITEM_COUNT
};

enum ItemCategory : uint8_t {
    CAT_BUILD = 0,
    CAT_TOOLS,
    CAT_WEAPONS,
    CAT_SURVIVAL,
    CAT_SMELT
};

struct ItemDef {
    ItemID id;
    std::string name;
    uint8_t placeBlock;
    uint8_t texIndex;
    uint16_t maxStack;
    float damage;
    float minePower;
    uint8_t toolTier;
    bool isRanged;
    bool isFood;
    float foodVal;
    float waterVal;
    float healVal;
    ItemID ammoType;
};

struct Ingredient {
    ItemID id;
    uint16_t count;
};

struct Recipe {
    ItemID output;
    uint16_t outCount;
    ItemCategory cat;
    uint8_t reqStation;
    std::vector<Ingredient> reqs;
};

struct ItemStack {
    ItemID id = ITEM_NONE;
    uint16_t count = 0;
};

const ItemDef& getItemDef(ItemID id);
const std::vector<Recipe>& getRecipes();
int getBlockMaxHP(uint8_t blk);
bool isBlockSolid(uint8_t blk);
bool isBlockTransparent(uint8_t blk);
bool isBlockLightSource(uint8_t blk);
void getBlockTex(uint8_t blk, int face, uint8_t& outTex);
