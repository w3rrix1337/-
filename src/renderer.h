#pragma once
#include "math.h"
#include "world.h"
#include "entities.h"
#include "textures.h"
#include <string>
#include <vector>

struct UIVert {
    float x, y;
    float u, v;
    uint8_t r, g, b, a;
};

class Renderer {
public:
    int width = 640, height = 480;
    unsigned int atlasTex = 0;
    unsigned int progWorld = 0;
    unsigned int progUI = 0;
    unsigned int boxVbo = 0, boxIbo = 0;
    unsigned int uiVbo = 0;

    std::vector<UIVert> uiBatch;
    std::vector<UIVert> uiTexBatch;

    bool init(int w, int h);
    void shutdown();

    void uploadChunk(Chunk* c);
    void freeChunk(Chunk* c);

    void beginFrame(const Vec3& skyCol);
    void renderWorld(World& world, const EntityManager& em, const Mat4& proj, const Mat4& view,
                     const Vec3& camPos, const Vec3& skyCol, float dayLight, float timeSec,
                     const RaycastHit& selHit, ItemID heldItem, float swingAnim);

    void beginUI();
    void drawRect(float x, float y, float w, float h, uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255);
    void drawRectOutline(float x, float y, float w, float h, uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255);
    void drawTile(float x, float y, float w, float h, uint8_t tileIdx, uint8_t tint = 255);
    void drawText(float x, float y, const std::string& text, float scale, uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255);
    void flushUI();
};
