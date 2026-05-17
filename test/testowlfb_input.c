#include "SDL.h"

static SDL_Joystick *opened_joysticks[16];

static void open_joystick(int index)
{
    SDL_Joystick *joystick;

    if (index < 0 || index >= (int)(sizeof(opened_joysticks) / sizeof(opened_joysticks[0]))) {
        SDL_Log("joy index %d out of range", index);
        return;
    }

    if (opened_joysticks[index]) {
        return;
    }

    joystick = SDL_JoystickOpen(index);
    if (!joystick) {
        SDL_Log("SDL_JoystickOpen(%d) failed: %s", index, SDL_GetError());
        return;
    }

    opened_joysticks[index] = joystick;
    SDL_Log("joy %d opened", index);
}

static void close_joysticks(void)
{
    size_t i;

    for (i = 0; i < (sizeof(opened_joysticks) / sizeof(opened_joysticks[0])); ++i) {
        if (opened_joysticks[i]) {
            SDL_JoystickClose(opened_joysticks[i]);
            opened_joysticks[i] = NULL;
        }
    }
}

static void log_joysticks(void)
{
    int count = SDL_NumJoysticks();
    int i;

    SDL_Log("joysticks: %d", count);
    for (i = 0; i < count; ++i) {
        SDL_Log("joy %d: %s", i, SDL_JoystickNameForIndex(i));
        open_joystick(i);
    }
}

static void draw_idle(SDL_Renderer *renderer)
{
    SDL_SetRenderDrawColor(renderer, 16, 24, 40, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawLine(renderer, 0, 0, 319, 239);
    SDL_RenderDrawLine(renderer, 319, 0, 0, 239);

    SDL_RenderPresent(renderer);
}

static void log_event(const SDL_Event *event, int *running)
{
    switch (event->type) {
    case SDL_QUIT:
        SDL_Log("quit");
        *running = 0;
        break;
    case SDL_KEYDOWN:
    case SDL_KEYUP:
        SDL_Log("key %s scancode=%d sym=%d",
                event->type == SDL_KEYDOWN ? "down" : "up",
                event->key.keysym.scancode,
                event->key.keysym.sym);
        break;
    case SDL_JOYDEVICEADDED:
        SDL_Log("joy added which=%d", event->jdevice.which);
        open_joystick(event->jdevice.which);
        break;
    case SDL_JOYDEVICEREMOVED:
        SDL_Log("joy removed which=%d", event->jdevice.which);
        break;
    case SDL_JOYBUTTONDOWN:
    case SDL_JOYBUTTONUP:
        SDL_Log("joy button %s which=%d button=%d",
                event->type == SDL_JOYBUTTONDOWN ? "down" : "up",
                event->jbutton.which,
                event->jbutton.button);
        break;
    case SDL_JOYAXISMOTION:
        SDL_Log("joy axis which=%d axis=%d value=%d",
                event->jaxis.which,
                event->jaxis.axis,
                event->jaxis.value);
        break;
    case SDL_JOYHATMOTION:
        SDL_Log("joy hat which=%d hat=%d value=%d",
                event->jhat.which,
                event->jhat.hat,
                event->jhat.value);
        break;
    default:
        break;
    }
}

int main(int argc, char **argv)
{
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Event event;
    int running = 1;

    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) < 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Log("video driver: %s", SDL_GetCurrentVideoDriver());
    log_joysticks();

    window = SDL_CreateWindow("owlfb input test",
                              SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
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

    draw_idle(renderer);

    while (running) {
        if (!SDL_WaitEvent(&event)) {
            SDL_Log("SDL_WaitEvent failed: %s", SDL_GetError());
            break;
        }
        log_event(&event, &running);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    close_joysticks();
    SDL_Quit();
    return 0;
}
