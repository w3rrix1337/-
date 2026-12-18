#include "input.h"
#include <cmath>
#include <cstring>

static float applyDeadzone(float v, float dz) {
    if (std::fabs(v) < dz) return 0.0f;
    float s = (std::fabs(v) - dz) / (1.0f - dz);
    return v > 0 ? s : -s;
}

void Input::init() {
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            pad = SDL_GameControllerOpen(i);
            if (pad) break;
        }
    }
    if (!pad && SDL_NumJoysticks() > 0) {
        joy = SDL_JoystickOpen(0);
    }
}

void Input::shutdown() {
    if (pad) { SDL_GameControllerClose(pad); pad = nullptr; }
    if (joy) { SDL_JoystickClose(joy); joy = nullptr; }
}

void Input::update() {
    std::memcpy(prev, down, sizeof(down));
    std::memset(down, 0, sizeof(down));
    moveX = moveY = lookX = lookY = 0.0f;

    if (pad) {
        auto b = [&](SDL_GameControllerButton gb) { return SDL_GameControllerGetButton(pad, gb) != 0; };
        down[BTN_A] = b(SDL_CONTROLLER_BUTTON_A);
        down[BTN_B] = b(SDL_CONTROLLER_BUTTON_B);
        down[BTN_X] = b(SDL_CONTROLLER_BUTTON_X);
        down[BTN_Y] = b(SDL_CONTROLLER_BUTTON_Y);
        down[BTN_L1] = b(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        down[BTN_R1] = b(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        down[BTN_UP] = b(SDL_CONTROLLER_BUTTON_DPAD_UP);
        down[BTN_DOWN] = b(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        down[BTN_LEFT] = b(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        down[BTN_RIGHT] = b(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        down[BTN_START] = b(SDL_CONTROLLER_BUTTON_START);
        down[BTN_SELECT] = b(SDL_CONTROLLER_BUTTON_BACK);

        auto ax = [&](SDL_GameControllerAxis ga) {
            return SDL_GameControllerGetAxis(pad, ga) / 32767.0f;
        };
        moveX = applyDeadzone(ax(SDL_CONTROLLER_AXIS_LEFTX), deadzone);
        moveY = applyDeadzone(ax(SDL_CONTROLLER_AXIS_LEFTY), deadzone);
        lookX = applyDeadzone(ax(SDL_CONTROLLER_AXIS_RIGHTX), deadzone) * stickSensitivity;
        lookY = applyDeadzone(ax(SDL_CONTROLLER_AXIS_RIGHTY), deadzone) * stickSensitivity * (invertY ? -1.0f : 1.0f);
        down[BTN_L2] = ax(SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 0.35f;
        down[BTN_R2] = ax(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 0.35f;
    } else if (joy) {
        auto jb = [&](int idx) { return idx < SDL_JoystickNumButtons(joy) && SDL_JoystickGetButton(joy, idx) != 0; };
        down[BTN_A] = jb(0); down[BTN_B] = jb(1); down[BTN_X] = jb(2); down[BTN_Y] = jb(3);
        down[BTN_L1] = jb(4); down[BTN_R1] = jb(5);
        down[BTN_L2] = jb(6); down[BTN_R2] = jb(7);
        down[BTN_SELECT] = jb(8); down[BTN_START] = jb(9);
        if (SDL_JoystickNumHats(joy) > 0) {
            Uint8 h = SDL_JoystickGetHat(joy, 0);
            down[BTN_UP] = (h & SDL_HAT_UP) != 0;
            down[BTN_DOWN] = (h & SDL_HAT_DOWN) != 0;
            down[BTN_LEFT] = (h & SDL_HAT_LEFT) != 0;
            down[BTN_RIGHT] = (h & SDL_HAT_RIGHT) != 0;
        }
        auto jax = [&](int i) { return i < SDL_JoystickNumAxes(joy) ? SDL_JoystickGetAxis(joy, i) / 32767.0f : 0.0f; };
        moveX = applyDeadzone(jax(0), deadzone);
        moveY = applyDeadzone(jax(1), deadzone);
        lookX = applyDeadzone(jax(2), deadzone) * stickSensitivity;
        lookY = applyDeadzone(jax(3), deadzone) * stickSensitivity * (invertY ? -1.0f : 1.0f);
    }

    const Uint8* k = SDL_GetKeyboardState(nullptr);
    if (k[SDL_SCANCODE_A]) moveX -= 1.0f;
    if (k[SDL_SCANCODE_D]) moveX += 1.0f;
    if (k[SDL_SCANCODE_W]) moveY -= 1.0f;
    if (k[SDL_SCANCODE_S]) moveY += 1.0f;
    if (k[SDL_SCANCODE_LEFT]) { lookX -= 0.8f * stickSensitivity; down[BTN_LEFT] = true; }
    if (k[SDL_SCANCODE_RIGHT]) { lookX += 0.8f * stickSensitivity; down[BTN_RIGHT] = true; }
    if (k[SDL_SCANCODE_UP]) { lookY -= 0.7f * stickSensitivity; down[BTN_UP] = true; }
    if (k[SDL_SCANCODE_DOWN]) { lookY += 0.7f * stickSensitivity; down[BTN_DOWN] = true; }
    if (k[SDL_SCANCODE_SPACE]) down[BTN_A] = true;
    if (k[SDL_SCANCODE_LCTRL]) down[BTN_B] = true;
    if (k[SDL_SCANCODE_E]) down[BTN_X] = true;
    if (k[SDL_SCANCODE_TAB]) down[BTN_Y] = true;
    if (k[SDL_SCANCODE_Q]) down[BTN_L1] = true;
    if (k[SDL_SCANCODE_R]) down[BTN_R1] = true;
    if (k[SDL_SCANCODE_F]) down[BTN_R2] = true;
    if (k[SDL_SCANCODE_G]) down[BTN_L2] = true;
    if (k[SDL_SCANCODE_ESCAPE]) down[BTN_START] = true;
    if (k[SDL_SCANCODE_M]) down[BTN_SELECT] = true;
}
