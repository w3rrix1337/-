#include "game.h"
#include <SDL2/SDL.h>
#include <algorithm>
#include <csignal>

static volatile bool g_sigQuit = false;
static void onSignal(int) { g_sigQuit = true; }

int main(int, char**) {
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK) != 0) {
        return 1;
    }

#ifdef USE_GLES2
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);

    const int W = 640, H = 480;
#ifdef USE_GLES2
    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN;
#else
    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN;
#endif

    SDL_Window* win = SDL_CreateWindow("RustCraft R36S", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, flags);
    if (!win) { SDL_Quit(); return 1; }

    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    if (!ctx) { SDL_DestroyWindow(win); SDL_Quit(); return 1; }
    SDL_GL_SetSwapInterval(1);
    SDL_ShowCursor(SDL_DISABLE);

    Game game;
    if (!game.init(W, H)) {
        SDL_GL_DeleteContext(ctx);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    Uint32 prevTicks = SDL_GetTicks();
    while (game.running && !g_sigQuit) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) game.running = false;
        }

        Uint32 now = SDL_GetTicks();
        float dt = std::min(0.05f, (now - prevTicks) / 1000.0f);
        prevTicks = now;

        game.input.update();
        game.update(dt);
        game.render(now / 1000.0f);

        SDL_GL_SwapWindow(win);
    }

    game.shutdown();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
