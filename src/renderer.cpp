#include "renderer.h"
#include "font8x8.h"
#ifdef USE_GLES2
#include <GLES2/gl2.h>
#else
#define GL_GLEXT_PROTOTYPES
#include <SDL2/SDL_opengl.h>
#endif
#include <cstdint>
#include <cstdio>

static unsigned int compileShader(GLenum type, const char* src) {
    unsigned int s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    int ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char buf[512];
        glGetShaderInfoLog(s, 512, nullptr, buf);
        std::printf("Shader err: %s\n", buf);
    }
    return s;
}

static unsigned int linkProg(const char* vs, const char* fs) {
    unsigned int v = compileShader(GL_VERTEX_SHADER, vs);
    unsigned int f = compileShader(GL_FRAGMENT_SHADER, fs);
    unsigned int p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f);
    glBindAttribLocation(p, 0, "aPos");
    glBindAttribLocation(p, 1, "aUV");
    glBindAttribLocation(p, 2, "aCol");
    glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

bool Renderer::init(int w, int h) {
    width = w; height = h;

    TextureAtlas atlas;
    atlas.generate();
    glGenTextures(1, &atlasTex);
    glBindTexture(GL_TEXTURE_2D, atlasTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, TextureAtlas::ATLAS_SIZE, TextureAtlas::ATLAS_SIZE, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, atlas.pixels.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    const char* worldVS =
        "#ifdef GL_ES\nprecision mediump float;\n#endif\n"
        "attribute vec3 aPos;\n"
        "attribute vec2 aUV;\n"
        "attribute vec4 aCol;\n"
        "uniform mat4 uMVP;\n"
        "uniform vec3 uCamPos;\n"
        "varying vec2 vUV;\n"
        "varying vec4 vCol;\n"
        "varying float vDist;\n"
        "void main() {\n"
        "  vUV = aUV;\n"
        "  vCol = aCol;\n"
        "  vec3 d = aPos - uCamPos;\n"
        "  vDist = length(d);\n"
        "  gl_Position = uMVP * vec4(aPos, 1.0);\n"
        "}\n";

    const char* worldFS =
        "#ifdef GL_ES\nprecision mediump float;\n#endif\n"
        "uniform sampler2D uTex;\n"
        "uniform vec3 uFogCol;\n"
        "uniform float uFogStart;\n"
        "uniform float uFogEnd;\n"
        "uniform float uDayLight;\n"
        "uniform float uIsWater;\n"
        "uniform float uUseTex;\n"
        "varying vec2 vUV;\n"
        "varying vec4 vCol;\n"
        "varying float vDist;\n"
        "void main() {\n"
        "  vec4 tex = (uUseTex > 0.5) ? texture2D(uTex, vUV) : vec4(1.0);\n"
        "  if (tex.a < 0.15) discard;\n"
        "  float torchGlow = (uIsWater > 0.5) ? 0.0 : vCol.a;\n"
        "  float dl = max(uDayLight, 0.22 + torchGlow * 0.85);\n"
        "  vec3 lit = tex.rgb * vCol.rgb * dl;\n"
        "  float fog = clamp((vDist - uFogStart) / (uFogEnd - uFogStart), 0.0, 1.0);\n"
        "  vec3 col = mix(lit, uFogCol, fog);\n"
        "  float alpha = (uIsWater > 0.5) ? 0.72 : 1.0;\n"
        "  gl_FragColor = vec4(col, alpha);\n"
        "}\n";

    const char* uiVS =
        "#ifdef GL_ES\nprecision mediump float;\n#endif\n"
        "attribute vec2 aPos;\n"
        "attribute vec2 aUV;\n"
        "attribute vec4 aCol;\n"
        "uniform mat4 uOrtho;\n"
        "varying vec2 vUV;\n"
        "varying vec4 vCol;\n"
        "void main() {\n"
        "  vUV = aUV; vCol = aCol;\n"
        "  gl_Position = uOrtho * vec4(aPos, 0.0, 1.0);\n"
        "}\n";

    const char* uiFS =
        "#ifdef GL_ES\nprecision mediump float;\n#endif\n"
        "uniform sampler2D uTex;\n"
        "uniform float uUseTex;\n"
        "varying vec2 vUV;\n"
        "varying vec4 vCol;\n"
        "void main() {\n"
        "  vec4 c = vCol;\n"
        "  if (uUseTex > 0.5) c *= texture2D(uTex, vUV);\n"
        "  if (c.a < 0.05) discard;\n"
        "  gl_FragColor = c;\n"
        "}\n";

    progWorld = linkProg(worldVS, worldFS);
    progUI = linkProg(uiVS, uiFS);

    static const WorldVertex cubeV[24] = {
        {0,0,1, 0,1, 255,255,255,0}, {1,0,1, 1,1, 255,255,255,0}, {1,1,1, 1,0, 255,255,255,0}, {0,1,1, 0,0, 255,255,255,0},
        {1,0,0, 0,1, 220,220,220,0}, {0,0,0, 1,1, 220,220,220,0}, {0,1,0, 1,0, 220,220,220,0}, {1,1,0, 0,0, 220,220,220,0},
        {0,1,1, 0,1, 255,255,255,0}, {1,1,1, 1,1, 255,255,255,0}, {1,1,0, 1,0, 255,255,255,0}, {0,1,0, 0,0, 255,255,255,0},
        {0,0,0, 0,1, 160,160,160,0}, {1,0,0, 1,1, 160,160,160,0}, {1,0,1, 1,0, 160,160,160,0}, {0,0,1, 0,0, 160,160,160,0},
        {1,0,1, 0,1, 235,235,235,0}, {1,0,0, 1,1, 235,235,235,0}, {1,1,0, 1,0, 235,235,235,0}, {1,1,1, 0,0, 235,235,235,0},
        {0,0,0, 0,1, 200,200,200,0}, {0,0,1, 1,1, 200,200,200,0}, {0,1,1, 1,0, 200,200,200,0}, {0,1,0, 0,0, 200,200,200,0}
    };
    static const uint16_t cubeI[36] = {
        0,1,2,0,2,3, 4,5,6,4,6,7, 8,9,10,8,10,11, 12,13,14,12,14,15, 16,17,18,16,18,19, 20,21,22,20,22,23
    };
    glGenBuffers(1, &boxVbo);
    glBindBuffer(GL_ARRAY_BUFFER, boxVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeV), cubeV, GL_STATIC_DRAW);

    glGenBuffers(1, &boxIbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, boxIbo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(cubeI), cubeI, GL_STATIC_DRAW);

    glGenBuffers(1, &uiVbo);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    return true;
}

void Renderer::shutdown() {
    if (atlasTex) glDeleteTextures(1, &atlasTex);
    if (boxVbo) glDeleteBuffers(1, &boxVbo);
    if (boxIbo) glDeleteBuffers(1, &boxIbo);
    if (uiVbo) glDeleteBuffers(1, &uiVbo);
    if (progWorld) glDeleteProgram(progWorld);
    if (progUI) glDeleteProgram(progUI);
}

void Renderer::uploadChunk(Chunk* c) {
    if (!c->vboSolid) {
        glGenBuffers(1, &c->vboSolid); glGenBuffers(1, &c->iboSolid);
        glGenBuffers(1, &c->vboWater); glGenBuffers(1, &c->iboWater);
    }
    glBindBuffer(GL_ARRAY_BUFFER, c->vboSolid);
    glBufferData(GL_ARRAY_BUFFER, c->solidVerts.size() * sizeof(WorldVertex), c->solidVerts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, c->iboSolid);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, c->solidIdx.size() * sizeof(uint16_t), c->solidIdx.data(), GL_STATIC_DRAW);
    c->solidCount = (int)c->solidIdx.size();

    glBindBuffer(GL_ARRAY_BUFFER, c->vboWater);
    glBufferData(GL_ARRAY_BUFFER, c->waterVerts.size() * sizeof(WorldVertex), c->waterVerts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, c->iboWater);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, c->waterIdx.size() * sizeof(uint16_t), c->waterIdx.data(), GL_STATIC_DRAW);
    c->waterCount = (int)c->waterIdx.size();
    c->gpuDirty = false;
}

void Renderer::freeChunk(Chunk* c) {
    if (c->vboSolid) {
        glDeleteBuffers(1, &c->vboSolid); glDeleteBuffers(1, &c->iboSolid);
        glDeleteBuffers(1, &c->vboWater); glDeleteBuffers(1, &c->iboWater);
        c->vboSolid = 0;
    }
}

void Renderer::beginFrame(const Vec3& skyCol) {
    glViewport(0, 0, width, height);
    glClearColor(skyCol.x, skyCol.y, skyCol.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

static void setupWorldAttribs() {
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(WorldVertex), (void*)(uintptr_t)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(WorldVertex), (void*)(uintptr_t)12);
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(WorldVertex), (void*)(uintptr_t)20);
}

void Renderer::renderWorld(World& world, const EntityManager& em, const Mat4& proj, const Mat4& view,
                           const Vec3& camPos, const Vec3& skyCol, float dayLight, float timeSec,
                           const RaycastHit& selHit, ItemID heldItem, float swingAnim) {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    glUseProgram(progWorld);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlasTex);

    Mat4 vp = proj * view;
    Frustum frustum;
    frustum.extract(vp);

    int uMVP = glGetUniformLocation(progWorld, "uMVP");
    int uCam = glGetUniformLocation(progWorld, "uCamPos");
    int uFogCol = glGetUniformLocation(progWorld, "uFogCol");
    int uFogS = glGetUniformLocation(progWorld, "uFogStart");
    int uFogE = glGetUniformLocation(progWorld, "uFogEnd");
    int uDay = glGetUniformLocation(progWorld, "uDayLight");
    int uWat = glGetUniformLocation(progWorld, "uIsWater");
    int uTex = glGetUniformLocation(progWorld, "uUseTex");

    glUniform1i(glGetUniformLocation(progWorld, "uTex"), 0);
    glUniform3f(uCam, camPos.x, camPos.y, camPos.z);
    glUniform3f(uFogCol, skyCol.x, skyCol.y, skyCol.z);
    float fogEnd = world.viewDist * 16.0f - 4.0f;
    glUniform1f(uFogS, fogEnd * 0.45f);
    glUniform1f(uFogE, fogEnd);
    glUniform1f(uDay, dayLight);
    glUniform1f(uWat, 0.0f);
    glUniform1f(uTex, 1.0f);
    glUniformMatrix4fv(uMVP, 1, GL_FALSE, vp.m);

    int pcx = (int)std::floor(camPos.x / Chunk::SX);
    int pcz = (int)std::floor(camPos.z / Chunk::SZ);

    std::vector<Chunk*> visibleChunks;
    for (auto& kv : world.chunks) {
        Chunk* c = kv.second;
        if (std::abs(c->cx - pcx) > world.viewDist || std::abs(c->cz - pcz) > world.viewDist) continue;
        if (c->gpuDirty) uploadChunk(c);
        float x0 = (float)(c->cx * Chunk::SX), z0 = (float)(c->cz * Chunk::SZ);
        if (!frustum.boxVisible(x0, 0, z0, x0 + Chunk::SX, (float)Chunk::SY, z0 + Chunk::SZ)) continue;
        visibleChunks.push_back(c);
    }

    for (Chunk* c : visibleChunks) {
        if (c->solidCount == 0) continue;
        glBindBuffer(GL_ARRAY_BUFFER, c->vboSolid);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, c->iboSolid);
        setupWorldAttribs();
        glDrawElements(GL_TRIANGLES, c->solidCount, GL_UNSIGNED_SHORT, 0);
    }

    glUniform1f(uTex, 0.0f);
    glBindBuffer(GL_ARRAY_BUFFER, boxVbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, boxIbo);
    setupWorldAttribs();

    auto drawCube = [&](const Mat4& model, float r, float g, float b) {
        Mat4 mvp = vp * model;
        glUniformMatrix4fv(uMVP, 1, GL_FALSE, mvp.m);
        glUniform3f(uFogCol, skyCol.x, skyCol.y, skyCol.z);
        glVertexAttrib4f(2, r, g, b, 0.0f);
        glDisableVertexAttribArray(2);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0);
        glEnableVertexAttribArray(2);
    };

    for (const auto& e : em.entities) {
        if ((e.pos - camPos).lenSq() > fogEnd * fogEnd) continue;
        if (e.type == ENT_DROP_ITEM) {
            Mat4 m = Mat4::translate(e.pos + Vec3(-0.15f, 0.1f + std::sin(timeSec * 4.0f) * 0.08f, -0.15f)) *
                     Mat4::rotateY(timeSec * 2.0f) * Mat4::scale(Vec3(0.3f, 0.3f, 0.3f));
            drawCube(m, 0.95f, 0.85f, 0.35f);
        } else {
            float h = (e.type == ENT_BANDIT) ? 1.75f : 0.95f;
            float w = (e.type == ENT_BANDIT) ? 0.65f : 0.75f;
            Mat4 m = Mat4::translate(e.pos + Vec3(-w*0.5f, 0, -w*0.5f)) * Mat4::scale(Vec3(w, h, w));
            if (e.type == ENT_DEER) drawCube(m, 0.72f, 0.50f, 0.30f);
            else if (e.type == ENT_BOAR) drawCube(m, 0.42f, 0.30f, 0.25f);
            else if (e.type == ENT_WOLF) drawCube(m, 0.62f, 0.64f, 0.68f);
            else {
                drawCube(m, 0.28f, 0.42f, 0.58f);
                Mat4 head = Mat4::translate(e.pos + Vec3(-0.22f, h, -0.22f)) * Mat4::scale(Vec3(0.44f, 0.42f, 0.44f));
                drawCube(head, 0.85f, 0.72f, 0.58f);
            }
        }
    }

    for (const auto& p : em.projectiles) {
        Mat4 m = Mat4::translate(p.pos - Vec3(0.07f, 0.07f, 0.07f)) * Mat4::scale(Vec3(0.14f, 0.14f, 0.14f));
        drawCube(m, p.isExplosive ? 0.9f : 1.0f, p.isExplosive ? 0.2f : 0.85f, 0.2f);
    }

    for (const auto& pt : em.particles) {
        Mat4 m = Mat4::translate(pt.pos - Vec3(pt.size * 0.5f, pt.size * 0.5f, pt.size * 0.5f)) *
                 Mat4::scale(Vec3(pt.size, pt.size, pt.size));
        drawCube(m, pt.r / 255.0f, pt.g / 255.0f, pt.b / 255.0f);
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUniform1f(uWat, 1.0f);
    glUniform1f(uTex, 1.0f);
    glUniformMatrix4fv(uMVP, 1, GL_FALSE, vp.m);
    for (Chunk* c : visibleChunks) {
        if (c->waterCount == 0) continue;
        glBindBuffer(GL_ARRAY_BUFFER, c->vboWater);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, c->iboWater);
        setupWorldAttribs();
        glDrawElements(GL_TRIANGLES, c->waterCount, GL_UNSIGNED_SHORT, 0);
    }

    if (selHit.hit) {
        glUniform1f(uWat, 0.0f);
        glUniform1f(uTex, 0.0f);
        glBindBuffer(GL_ARRAY_BUFFER, boxVbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, boxIbo);
        setupWorldAttribs();
        Mat4 m = Mat4::translate(Vec3((float)selHit.bx - 0.01f, (float)selHit.by - 0.01f, (float)selHit.bz - 0.01f)) *
                 Mat4::scale(Vec3(1.02f, 1.02f, 1.02f));
        glUniformMatrix4fv(uMVP, 1, GL_FALSE, (vp * m).m);
        glDisableVertexAttribArray(2);
        glVertexAttrib4f(2, 1.0f, 1.0f, 1.0f, 0.0f);
        glPolygonOffset(-1.0f, -1.0f);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glDrawElements(GL_LINE_LOOP, 36, GL_UNSIGNED_SHORT, 0);
        glDisable(GL_POLYGON_OFFSET_FILL);
        glEnableVertexAttribArray(2);
    }

    if (heldItem != ITEM_NONE) {
        glClear(GL_DEPTH_BUFFER_BIT);
        glUniform1f(uWat, 0.0f);
        glUniform1f(uTex, 0.0f);
        glBindBuffer(GL_ARRAY_BUFFER, boxVbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, boxIbo);
        setupWorldAttribs();
        float sw = std::sin(swingAnim * RC_PI) * 0.35f;
        Mat4 vm = proj * Mat4::translate(Vec3(0.45f - sw * 0.3f, -0.42f - sw * 0.2f, -0.72f)) *
                  Mat4::rotateX(-0.35f - sw * 1.4f) * Mat4::rotateY(0.3f) *
                  Mat4::scale(Vec3(0.16f, 0.16f, 0.48f));
        glUniformMatrix4fv(uMVP, 1, GL_FALSE, vm.m);
        glDisableVertexAttribArray(2);
        const ItemDef& def = getItemDef(heldItem);
        if (def.isRanged) glVertexAttrib4f(2, 0.45f, 0.36f, 0.28f, 0);
        else if (def.placeBlock) glVertexAttrib4f(2, 0.65f, 0.48f, 0.30f, 0);
        else glVertexAttrib4f(2, 0.72f, 0.75f, 0.80f, 0);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0);
        glEnableVertexAttribArray(2);
    }
}

void Renderer::beginUI() {
    uiBatch.clear();
    uiTexBatch.clear();
}

void Renderer::drawRect(float x, float y, float w, float h, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    UIVert v[6] = {
        {x, y, 0, 0, r, g, b, a}, {x + w, y, 0, 0, r, g, b, a}, {x + w, y + h, 0, 0, r, g, b, a},
        {x, y, 0, 0, r, g, b, a}, {x + w, y + h, 0, 0, r, g, b, a}, {x, y + h, 0, 0, r, g, b, a}
    };
    uiBatch.insert(uiBatch.end(), v, v + 6);
}

void Renderer::drawRectOutline(float x, float y, float w, float h, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    drawRect(x, y, w, 2, r, g, b, a);
    drawRect(x, y + h - 2, w, 2, r, g, b, a);
    drawRect(x, y, 2, h, r, g, b, a);
    drawRect(x + w - 2, y, 2, h, r, g, b, a);
}

void Renderer::drawTile(float x, float y, float w, float h, uint8_t tileIdx, uint8_t tint) {
    float u0, v0, u1, v1;
    TextureAtlas::getTileUV(tileIdx, u0, v0, u1, v1);
    UIVert v[6] = {
        {x, y, u0, v0, tint, tint, tint, 255},
        {x + w, y, u1, v0, tint, tint, tint, 255},
        {x + w, y + h, u1, v1, tint, tint, tint, 255},
        {x, y, u0, v0, tint, tint, tint, 255},
        {x + w, y + h, u1, v1, tint, tint, tint, 255},
        {x, y + h, u0, v1, tint, tint, tint, 255}
    };
    uiTexBatch.insert(uiTexBatch.end(), v, v + 6);
}

void Renderer::drawText(float x, float y, const std::string& text, float scale, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    float cx = x;
    size_t i = 0;
    while (i < text.size()) {
        uint32_t cp = Font8x8::nextUTF8(text, i);
        if (cp == '\n') { cx = x; y += 9.0f * scale; continue; }
        const uint8_t* glyph = Font8x8::getGlyph(cp);
        for (int row = 0; row < 8; ++row) {
            uint8_t bits = glyph[row];
            if (!bits) continue;
            for (int col = 0; col < 8; ++col) {
                if (bits & (0x80 >> col)) {
                    drawRect(cx + col * scale, y + row * scale, scale, scale, r, g, b, a);
                }
            }
        }
        cx += 8.0f * scale;
    }
}

void Renderer::flushUI() {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(progUI);
    Mat4 ortho = Mat4::ortho(0, (float)width, (float)height, 0, -1, 1);
    glUniformMatrix4fv(glGetUniformLocation(progUI, "uOrtho"), 1, GL_FALSE, ortho.m);
    glUniform1i(glGetUniformLocation(progUI, "uTex"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlasTex);

    auto drawBatch = [&](const std::vector<UIVert>& b, float useTex) {
        if (b.empty()) return;
        glUniform1f(glGetUniformLocation(progUI, "uUseTex"), useTex);
        glBindBuffer(GL_ARRAY_BUFFER, uiVbo);
        glBufferData(GL_ARRAY_BUFFER, b.size() * sizeof(UIVert), b.data(), GL_DYNAMIC_DRAW);
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(UIVert), (void*)(uintptr_t)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(UIVert), (void*)(uintptr_t)8);
        glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(UIVert), (void*)(uintptr_t)16);
        glDrawArrays(GL_TRIANGLES, 0, (int)b.size());
    };

    drawBatch(uiBatch, 0.0f);
    drawBatch(uiTexBatch, 1.0f);
}
```

#### `src/game.h`
```cpp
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
