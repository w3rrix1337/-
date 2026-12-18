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
