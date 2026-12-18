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
```

#### `src/audio.cpp`
```cpp
#include "audio.h"
#include <cmath>
#include <cstdlib>
#include <mutex>
#include <vector>

struct ActiveVoice {
    SfxType type;
    float time = 0;
    float duration = 0.15f;
};

static SDL_AudioDeviceID g_dev = 0;
static std::mutex g_mtx;
static std::vector<ActiveVoice> g_voices;

static void audioCallback(void*, Uint8* stream, int len) {
    int16_t* out = reinterpret_cast<int16_t*>(stream);
    int samples = len / 2;
    std::lock_guard<std::mutex> lock(g_mtx);

    for (int i = 0; i < samples; ++i) {
        float mix = 0.0f;
        for (size_t v = 0; v < g_voices.size();) {
            auto& vc = g_voices[v];
            float t = vc.time / vc.duration;
            float env = 1.0f - t;
            float sample = 0.0f;
            float noise = ((float)(rand() % 2000) / 1000.0f) - 1.0f;

            switch (vc.type) {
                case SFX_MINE_WOOD:
                    sample = std::sin(vc.time * 900.0f * (1.0f - t * 0.5f)) * 0.5f + noise * 0.3f;
                    break;
                case SFX_MINE_STONE:
                    sample = std::sin(vc.time * 1700.0f) * 0.4f + noise * 0.45f;
                    break;
                case SFX_PLACE:
                    sample = std::sin(vc.time * 550.0f) * 0.6f;
                    break;
                case SFX_SHOT_GUN:
                    sample = noise * (env * env) + std::sin(vc.time * 240.0f) * 0.5f;
                    break;
                case SFX_SHOT_BOW:
                    sample = std::sin(vc.time * (1200.0f - t * 700.0f)) * 0.5f;
                    break;
                case SFX_EXPLOSION:
                    sample = (noise * 0.8f + std::sin(vc.time * 95.0f) * 0.6f) * env;
                    break;
                case SFX_HIT:
                    sample = std::sin(vc.time * 320.0f) * 0.7f + noise * 0.25f;
                    break;
                case SFX_EAT:
                    sample = noise * (std::sin(vc.time * 60.0f) > 0 ? 0.4f : 0.05f);
                    break;
                case SFX_UI:
                    sample = std::sin(vc.time * 1400.0f) * 0.3f;
                    break;
                case SFX_DOOR:
                    sample = std::sin(vc.time * 420.0f) * 0.45f;
                    break;
            }
            mix += sample * env * 0.35f;
            vc.time += 1.0f / 22050.0f;
            if (vc.time >= vc.duration) g_voices.erase(g_voices.begin() + v);
            else ++v;
        }
        if (mix > 1.0f) mix = 1.0f;
        if (mix < -1.0f) mix = -1.0f;
        out[i] = (int16_t)(mix * 16000.0f);
    }
}

bool AudioEngine::init() {
    SDL_AudioSpec want{}, have{};
    want.freq = 22050;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;
    want.callback = audioCallback;
    g_dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (g_dev == 0) return false;
    SDL_PauseAudioDevice(g_dev, 0);
    return true;
}

void AudioEngine::shutdown() {
    if (g_dev != 0) {
        SDL_CloseAudioDevice(g_dev);
        g_dev = 0;
    }
}

void AudioEngine::play(SfxType sfx) {
    if (g_dev == 0) return;
    std::lock_guard<std::mutex> lock(g_mtx);
    if (g_voices.size() > 8) return;
    float dur = 0.12f;
    if (sfx == SFX_SHOT_GUN) dur = 0.24f;
    if (sfx == SFX_EXPLOSION) dur = 0.65f;
    if (sfx == SFX_UI) dur = 0.05f;
    g_voices.push_back({sfx, 0.0f, dur});
}
```

#### `src/input.h`
```cpp
#pragma once
#include <SDL2/SDL.h>

enum Btn {
    BTN_A = 0,
    BTN_B,
    BTN_X,
    BTN_Y,
    BTN_L1,
    BTN_R1,
    BTN_L2,
    BTN_R2,
    BTN_UP,
    BTN_DOWN,
    BTN_LEFT,
    BTN_RIGHT,
    BTN_START,
    BTN_SELECT,
    BTN_COUNT
};

class Input {
public:
    float moveX = 0, moveY = 0;
    float lookX = 0, lookY = 0;
    float stickSensitivity = 1.0f;
    float deadzone = 0.16f;
    bool invertY = false;

    bool down[BTN_COUNT] = {};
    bool prev[BTN_COUNT] = {};

    SDL_GameController* pad = nullptr;
    SDL_Joystick* joy = nullptr;

    void init();
    void shutdown();
    void update();

    bool held(Btn b) const { return down[b]; }
    bool pressed(Btn b) const { return down[b] && !prev[b]; }
    bool selectStartCombo() const { return down[BTN_SELECT] && down[BTN_START]; }
};
