#include "SDL.h"

static void draw_frame(SDL_Renderer *renderer, int tick)
{
    const int phase = (tick / 60) % 3;
    SDL_Rect box = { 40, 40, 120, 80 };

    if (phase == 0) {
        SDL_SetRenderDrawColor(renderer, 180, 32, 32, 255);
    } else if (phase == 1) {
        SDL_SetRenderDrawColor(renderer, 32, 180, 32, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 32, 64, 200, 255);
    }

    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer, &box);
    SDL_RenderDrawLine(renderer, 0, 0, 319, 239);
    SDL_RenderDrawLine(renderer, 319, 0, 0, 239);

    SDL_RenderPresent(renderer);
}

int main(int argc, char **argv)
{
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    Uint32 started;
    int tick = 0;

    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Log("video driver: %s", SDL_GetCurrentVideoDriver());

    window = SDL_CreateWindow("owlfb test", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                              320, 240, 0);
    if (!window) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer) {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    started = SDL_GetTicks();
    while ((SDL_GetTicks() - started) < 3000) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                started = 0;
                break;
            }
        }

        draw_frame(renderer, tick++);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
