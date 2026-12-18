#pragma once
#include <SDL2/SDL.h>

enum SfxType {
    SFX_MINE_WOOD = 0,
    SFX_MINE_STONE,
    SFX_PLACE,
    SFX_SHOT_GUN,
    SFX_SHOT_BOW,
    SFX_EXPLOSION,
    SFX_HIT,
    SFX_EAT,
    SFX_UI,
    SFX_DOOR
};

class AudioEngine {
public:
    bool init();
    void shutdown();
    void play(SfxType sfx);
};
